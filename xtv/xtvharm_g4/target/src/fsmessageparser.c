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
*  \IMPLEMENTATION DETAILS : This file is responsible to parse a file system message that had been
*						     received from PC and to perform the necessary actions in the IRD by
*					    	 calling the fstests API.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsmessageparser.c
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01
*  Updated			   : 24/07/05 (Yoram Sabban)
*
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Ysabban $$Date: 9/05/05 3:03p $
*
******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* System include files */
#include<string.h>
#include<stdlib.h>
#include<stdio.h>

/* Project include files */
#include "xtvtypes.h"
#include "porting.h"
#include "fsbastests.h"
#include "fsadvtests.h"
#include "xtvfsadvtests.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xcom.h"
#include "filetransfer.h"
#include "priorities.h"
#include "xhdebug.h"
#include "fsmsgdef.h"
#include "fsautotests.h"
#include "fslowtests.h"
#include "fsatacmd.h"


/********************************************************************\
\Definitions
\********************************************************************/
#define FILE_NAME	   		"$Workfile: fsmessageparser.c $"
#define FILE_REVISION  		"$Revision: 3 $"
#define FILE_DATE			"$Date: 9/05/05 3:03p $"

#if (defined(MOR_PLATFORM) && defined(XTVSER_FEATURE_XADS))
/*temp hack for mor-xads not supporting this currently*/
#undef HARM_HDD_HEALTH_SUPPORT
#endif
/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;


XULONG tmpresultstr[HARM_MSG_DATA_LEN];
char mpeg_data[2][6]={"DATA","MPEG"};

#define	_GROUP_ID_            XDEBUG_G_HARM
#define	_FILE_NAME_           "fsmessageparser.c"

/*****************************************************************************\
\Functions Prototypes
\*****************************************************************************/

void SetStr2XI64(XI64 *res64,char *str);

void FSDBGmsgHandler(DBG_MSG_TYPE kind_of_msg, XULONG test_code, XTVFSSTATUS fs_rc, char *str);

int PcRead(void);
XTVFSSTATUS AutoData2Stream(void);
XSTATUS FSTestsMessageParser(HARM_MSG *item);
void    FS_PrintVer(void);
/******************** GLOBAL FUNCTIONS ****************************************/
#ifndef DISK_TRANSFER_SUPPORT
/*33 . Needs to be done before transferring disk to PC.*/
int PcRead(void){return 0;}

/*34 . Needs to be done after transferring disk back to the IRD.*/
XTVFSSTATUS AutoData2Stream(void){return 0;}

#endif

static xtvfsStatusObject statobj;

/*SWaksman 3/30/2003*/
#ifdef WITH_FS_RETURN_CALLED_API
static int isSendLogToolAPIPlusParams=0;
void setIsSendLogToolAPIPlusParams(int _isSendLogToolAPIPlusParams);
void setIsSendLogToolAPIPlusParams(int _isSendLogToolAPIPlusParams){isSendLogToolAPIPlusParams=_isSendLogToolAPIPlusParams;}
#endif /* WITH_FS_RETURN_CALLED_API */

/*============================================================================*\
  \Function FSTestsMessageParser
  \Description: A parser for the file system application.
  \Parameters: 
    _in_   item	- message item directed for the specific application.
  \Returns: XSTATUS - X_OK or X_ERROR.
\*============================================================================*/
XSTATUS FSTestsMessageParser(HARM_MSG *item)
{
	char filename[HARM_MSG_DATA_LEN],str1[50]/*,ancestordir[50]*/;
	int integer1,integer2,integer3;
	char Auto_msg[100];
	long long1,long2,result;
	unsigned long ulong1;
	XI64 x64_1,x64_2;
	char *result_str;
	char *ChrPtr2ULong=(char*)&item->data[0];
	XTVFSSTATUS fs_rc;
	XSTATUS fs_xstat;
	Nboolean b_dir;
	XTVFSFileStatus info;
	LBA lba;
	xtvfsFile handle;
	XTVFSSpaceInfo diskInfo;
	XULONG test_code;
	char param_str[HARM_MSG_DATA_LEN];
	static char drive='A';
	
#ifdef HARM_HDD_HEALTH_SUPPORT
	/* support Health tests */
	HDDHealthTest_LBARegions   LBA_Regions;
	int i = 0;
#endif /* HARM_HDD_HEALTH_SUPPORT */

#ifdef PVOD_HIDDEN_FEATURE
	/* For PVOD feature ONLY !!! */
	XTVFSHiddenSpaceInfo Hidden_DiskInfo;
#endif /* PVOD_HIDDEN_FEATURE */

	result_str=(char*)&tmpresultstr[0];

	test_code = item->add1;
	fs_rc = XTVFS_SUCCEED;
	/* Printout the STARTING message for each test */
	FSDBGmsgHandler(START_MSG, test_code, fs_rc, NULL);

	/* Initialize the param_str */
	sprintf(param_str," ");					/* NULL string */

	switch(test_code)
	{

	/* 1 . Clean disk before creating new pattern.*/
	case HARM_FS_FORMAT_DISK_TEST:   
		fs_rc=FSTests_CleanDisk();
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"drive %c:",drive);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 2 . Styling the disk as one of the disk styles.*/
	case HARM_FS_STYLE_DISK_TEST:    
		integer1=(int)ChrPtr2ULong[0];
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Style(diskstyle=%d)\n",integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

		fs_rc=FSTests_Style(integer1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Style code is %d.",integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"style %d",integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 3 . Creating directory*/
	case HARM_FS_CREATE_DIR_TEST:    
		memcpy(filename,(char*)&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Mkdir(path=%s)\n",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_Mkdir(filename);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Directory is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/* 4 . Creating file*/
	case HARM_FS_CREATE_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=(int)ChrPtr2ULong[50];
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_CreateFile(filename=%s, type=%d)\n",filename,integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_CreateFile(filename,(fileType)integer1, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s. with handle num : %d",filename,handle);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 5 . Seeking in a file*/
	case HARM_FS_SEEK_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		integer1=atoi((char*)&ChrPtr2ULong[70]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_OpenAndSeek(filename=%s, offset=%s, origin=%d)",filename,XI64ToChar(&x64_1),integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_OpenAndSeek(filename,&x64_1,integer1,&x64_2);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/* 6 . Writing to a file*/
	case HARM_FS_WRITE_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[65]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_OpenAndWrite(filename=%s, unitsize=%ld, unitsnumber=%ld)",filename,long1,long2);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		result=FSTests_OpenAndWrite(filename,long1,long2,NULL);
		if (result < 0)   /* ERROR */
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s. Num of bytes written: %ld",filename,result);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 7 . Reading from a file*/
	case HARM_FS_READ_FILE_TEST:    
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
		integer2=atoi((char*)&ChrPtr2ULong[65]);
		integer3=atoi((char*)&ChrPtr2ULong[80]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_OpenAndRead(filename=%s, numbytes=%d, numofreads=%d, compare=%d)",filename,integer1,integer2,integer3);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		result=FSTests_OpenAndRead(filename,integer1,integer2,integer3,NULL);
		if (result < 0)			/* ERROR !!! */
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s. Num of bytes read: %ld",filename,result);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 8 . Closing opened file*/
	case HARM_FS_CLOSE_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_CloseFile(filename=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_CloseFile(filename,&handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s, with handle = %d",filename,handle);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 9 . Remove directory.*/
	case HARM_FS_REMOVE_DIR_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Rmdir(filename=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_Rmdir(filename);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Directory is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*10 . Delete file.*/
	case HARM_FS_DELETE_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_DelFile(filename=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_DelFile(filename);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*11 . Rename file.*/
	case HARM_FS_RENAME_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		memcpy(str1,&ChrPtr2ULong[50],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Rename(oldfilename=%s, newfilename=%s)",filename,str1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_Rename(filename,str1,&handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Oldfile = %s, Newfile = %s.",filename, str1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s to new filename %s, with handle %d",filename,str1,handle);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*12 . Set the current working directory.*/
	case HARM_FS_SET_CWD_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_SetDirectory(path=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_SetDirectory(filename);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Directory is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*13 . Handle multiple file creation, renaming and removing.*/
	case HARM_FS_MUL_CRE_REN_TEST:   
		integer1=atoi((char*)&ChrPtr2ULong[0]);
		integer2=atoi((char*)&ChrPtr2ULong[5]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_MulCreRenaRem(type=%d, step=%d)",integer1,integer2);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_MulCreRenaRem((fileType)integer1,integer2);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Step num is %d.",integer2);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"step num %d on %s files,",integer2,mpeg_data[integer1-1]);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*14 . Get directory structure as tree*/
	case HARM_FS_GET_DIR_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetDirStruct(path=%s, sub=%d)",filename,integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GetDirStruct(filename,0,(char)integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"tree was fully retrieved");
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*15 . Rewriting disk many times - by size */
	case HARM_FS_REWRITE_DISK_TEST:    
		long1=atol((char*)&ChrPtr2ULong[0]);      /* The HowManyTimes to fill param.*/
		integer1=atoi((char*)&ChrPtr2ULong[50]);  // Size of GB to fill Disk.
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_FillDisk(howmanytimes=%ld , size=%d)",long1, integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

		sprintf(result_str,"FSTests_FillDisk_by_Size(howmanytimes = %ld , size = %d GBs)",long1, integer1);
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

		// Fill the disk "long1" times and by size length of "integer1"
		fs_rc=FSTests_FillDisk(long1, integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%ld times, with size of %d GBs",long1, integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*16 . Read mpeg file through DMA*/
	case HARM_FS_READ_MPEG_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Flush(filename=%s , user_handle=%ld)",filename,long1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_Flush(filename,long1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*17 . Open file already exist*/
	case HARM_FS_OPEN_EXIST_FILE_TEST:   
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_OpenFile(filename=%s , mode=%ld)",filename,long1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_OpenFile(filename,&integer1,long1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s with handle number %d",filename,integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*18 . Create overloaded amount of files, for error respond checking*/
	case HARM_FS_CREATE_FILES_TEST:
		long1=atol((char*)&ChrPtr2ULong[0]);
		long2=atol((char*)&ChrPtr2ULong[10]);
		integer1=atoi((char*)&ChrPtr2ULong[20]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_CreateFiles(numberoffiles=%ld , type=%ld , close=%d)",long1,long2,integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_CreateFiles(long1,(short)long2,integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%ld files",long1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*19 . Invalid handle treating*/
	case HARM_FS_INVLD_HANDL_TEST:
		integer1=atoi((char*)&ChrPtr2ULong[10]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_InvalidHandle(actiontype=%ld , invalid_handle=%d)",(long)ChrPtr2ULong[0],integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_InvalidHandle((char)ChrPtr2ULong[0],integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"num %d ",integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*20 . Get first entry in directory*/
	case HARM_FS_GET_FIRST_ENT_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GFirst(pattern=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GFirst(&statobj ,filename);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%15s   0x%s in : %s",statobj.filename,XI64ToChar(&statobj.fsize),filename);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*21 . Get next entry in directory*/
	case HARM_FS_GET_NEXT_ENT_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GNext(statobj=%ld)",(long)&statobj);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GNext(&statobj);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%15s   0x%s",statobj.filename,XI64ToChar(&statobj.fsize));
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*22 . Free resources of directory status object*/
	case HARM_FS_GET_DONE_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GDone(statobj=%ld)",(long)&statobj);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GDone(&statobj);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%s resources were freed",statobj.filename);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*23 . Multiple file managing*/
	case HARM_FS_MUL_FILE_MANAG_TEST:
		integer1=atoi((char*)&ChrPtr2ULong[0]);
		/* If it is a letter from A to F convert it to {10..15} */
		if ((ChrPtr2ULong[0] >= 'A') && (ChrPtr2ULong[0] <= 'F'))
			integer1 = ChrPtr2ULong[0] - 'A' + 10;

#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_MultipleThreads(step=%d)",integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_MultipleThreads(integer1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"Step %d was performed.",integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"step %d was performed",integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*24 . Check if the file is a directory.*/
	case HARM_FS_IS_DIR_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_IsDir(path=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_IsDir(filename,&b_dir);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
			else
		{
			if(b_dir==1)
				sprintf(param_str,"file %s is a directory",filename );
			else
				sprintf(param_str,"file %s is not a directory",filename );
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*25 . Get status of the file attribute*/
	case HARM_FS_GET_STATUS_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Stat(filename=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_Stat(filename,&info);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			//sprintf(result_str,"Inode number : %d.\n",info.st_ino);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Mode : %ld.  Link : %d.\n",info.st_mode,info.st_nlink);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			XI64GetLong(&info.st_size,&long1,&ulong1);
			//sprintf(result_str,"File size (hex)%08lx%08lx (dec)%s.\n",long1,(long)ulong1,XI64ToChar(&info.st_size));
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Last access:                    date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_atime.date&0x001f),(info.st_atime.date&0x01e0)>>5,(((info.st_atime.date&0xfe00)>>9)+1980),(info.st_atime.time&0xf800)>>11,(info.st_atime.time&0x07e0)>>5,(info.st_atime.time&0x001f)*2);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Last modification:             date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_mtime.date&0x001f),(info.st_mtime.date&0x01e0)>>5,(((info.st_mtime.date&0xfe00)>>9)+1980),(info.st_mtime.time&0xf800)>>11,(info.st_mtime.time&0x07e0)>>5,(info.st_mtime.time&0x001f)*2);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Last file status change:   date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_ctime.date&0x001f),(info.st_ctime.date&0x01e0)>>5,(((info.st_ctime.date&0xfe00)>>9)+1980),(info.st_ctime.time&0xf800)>>11,(info.st_ctime.time&0x07e0)>>5,(info.st_ctime.time&0x001f)*2);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Optimal block size for I/O : %ld.\n",info.st_blksize);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			//sprintf(result_str,"Blocks allocated for file : %ld.  File attributes : %c.\n",info.st_blocks,info.fattribute);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		}
		break;

	/*26 . Get LBA of free contiguous blocks for DMA write operation.*/
	case HARM_FS_GET_FREE_BLOCK_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*long1=atol((char*)&ChrPtr2ULong[50]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetFreeBlocks(filename=%s, numblocks=%s)",filename,XI64ToChar(&x64_1));
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GetFreeBlocks(filename,&x64_1,&lba);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"free LBA %ld for file %s",lba,filename);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*27 . Get LBA of allocated blocks for DMA read operation.*/
	case HARM_FS_GET_ALOC_BLOCK_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		SetStr2XI64(&x64_2,(char*)&ChrPtr2ULong[70]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetAllocatedBlocks(filename=%s, offset=%s, numblocks=%s)",filename,XI64ToChar(&x64_1),XI64ToChar(&x64_2));
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GetAllocatedBlocks(filename,&x64_1,&x64_2,&lba);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			XI64GetLong(&x64_2, (XLONG*)&long1,(XULONG*) &long2);
			sprintf(param_str,"\nAllocated LBA %ld of file %s was retrieved after hi=%lx lo=%lx bytes.",lba,filename,long1,long2);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*28 . Allocate space for mpeg recording and check the allocation by comparing.*/
	case HARM_FS_ALOC_SPACE_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[70]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_AllocationTest(filename=%s, numofallocations=%d, sizeofblock=%s)",filename,integer1,XI64ToChar(&x64_1));
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_AllocationTest(filename,integer1,&x64_1,&long2);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"%ld allocations for file %s performed",long2,filename);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*29 . Record MPEG stream.*/
	case HARM_FS_REC_MPEG_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		sscanf((char*)&ChrPtr2ULong[50],"%lu",&ulong1);
		integer1=atoi((char*)&ChrPtr2ULong[70]);
		integer2=atoi((char*)&ChrPtr2ULong[90]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_MPEGStreamWrite(filename=%s, user_blocksize=%lu, sleeptime=%d, numofwritings=%d)",filename,(unsigned long)ulong1,integer1,integer2);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_MPEGStreamWrite(filename,(unsigned long)ulong1,integer1,integer2,NULL);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*30 . Check the recording MPEG stream by playing it.*/
	case HARM_FS_PLAY_MPEG_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		sscanf((char*)&ChrPtr2ULong[70],"%lu",&ulong1);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_MPEGStreamRead(filename=%s, offset=%s, user_blocksize=%lu)",filename,XI64ToChar(&x64_1),(unsigned long)ulong1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_MPEGStreamRead(filename,&x64_1,(unsigned long)ulong1,NULL);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, filename);
		break;

	/*32 - Disk Information*/
	case HARM_FS_DISK_INFO_TEST:
		memcpy(filename,(char*)&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_DiskInfo(drive=%s)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_DiskInfo((char*)filename,&diskInfo );
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"Disk information for drive %s:\n",filename);
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, param_str);

			XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
			sprintf(param_str,"Disk free space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.diskfreespace));
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, param_str);

			XI64GetLong(&diskInfo.disktotalspace,&long1,&ulong1);
			sprintf(param_str,"Disk total space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.disktotalspace));
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, param_str);

			sprintf(param_str,"drive %c",drive);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
#ifdef PVOD_HIDDEN_FEATURE
		/* For the PVOD feature there is more information that should be displayed.
		   That is, the total Hidden space and the Release space.                    */
		fs_rc=FSTests_Hidden_DiskInfo((char*)filename,&Hidden_DiskInfo );
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			XI64GetLong(&Hidden_DiskInfo.totalReleasedSpace,&long1,&ulong1);
			sprintf(param_str,"HIDDEN Released disk space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&Hidden_DiskInfo.totalReleasedSpace));
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, param_str);

			XI64GetLong(&Hidden_DiskInfo.hiddenSpace,&long1,&ulong1);
			sprintf(param_str,"HIDDEN total disk space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&Hidden_DiskInfo.hiddenSpace));
		    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, param_str);

			sprintf(param_str,"drive %c",drive);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}

#endif /* PVOD_HIDDEN_FEATURE */
		break;

	/*33 - PcRead*/
	case HARM_FS_PCREAD_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"PcRead()");
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		if(PcRead()==-1)
		{
			fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*34 - AutoData2Stream*/
	case HARM_FS_AUT_DATA_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"AutoData2Stream()");
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		if(AutoData2Stream()!=XTVFS_SUCCEED)
		{
			fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*35 - GetLastError*/
	case HARM_FS_GET_LAST_ERR_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetLastError()");
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc = FSTests_GetLastError();
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*36 - FileDivide*/
	case HARM_FS_FILE_DIV_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		integer1 = atoi((char*)&ChrPtr2ULong[70]);
		memcpy(str1,&ChrPtr2ULong[72],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_FileDivide(filename=%s, size=%ld , newFileName=%s)",filename,long1,str1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_FileDivide(filename, long1, integer1, str1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"File is %s.",filename);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"%s into %ld sectors, its head is in: %s",filename,long1,str1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*37 - Automatic File-System tests */
	case HARM_FS_AUTOMATIC_TEST:
		memcpy(Auto_msg,&ChrPtr2ULong[0],100);

#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_AutoTests(Auto_msg(1)=%c, Auto_msg(2)=%c)",Auto_msg[1],Auto_msg[2]);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc = FSTests_AutoTests(Auto_msg);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

#ifdef CUT_MULTI_TASK
	/*42 - Cut multi task */ /*Shlomit Assis-Kachtan*/
	case HARM_FS_CUT_MULTI_TEST: 
		result_str = (char*)&ChrPtr2ULong[0];
		integer1 = atoi((char*)&ChrPtr2ULong[10]);
		long2 = atol((char*)&ChrPtr2ULong[20]);
		integer2 = atoi((char*)&ChrPtr2ULong[40]);

		fs_rc = FSTests_CutMultiTask(result_str, integer1, long2, integer2);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;
#endif /* CUT_MULTI_TASK */

#ifdef PHASE_3_1	
	/*43. Phase 3.1 - hard coded tests*/
	case HARM_FS_PHASE_3_1_TEST: 	
		integer1=(int)ChrPtr2ULong[0];
		fs_rc=FSTests_Phase3_1(integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*44. Phase 3.1 - Set_Preorder_size */
	case HARM_FS_SET_PRE_SIZE_TEST: 	
		sscanf((char*)&ChrPtr2ULong[0],"%lu",&ulong1);
		FSTests_Set_Preorder_size(ulong1);

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;
	
	/*45. Phase 3.1 - Get_Preorder_size */
	case HARM_FS_GET_PRE_SIZE_TEST: 	 
		FSTests_Get_Preorder_size();

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*46. Phase 3.1 - GetMaxOpenedStreams */
	case HARM_FS_GET_MAX_OPEN_TEST: 	
		FSTests_GetMaxOpenedStreams();

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*47. Phase 3.1 - CompareExtFileWithFAT */
	case HARM_FS_COMP_EXT_FILE_TEST: 	
		memcpy(filename,&ChrPtr2ULong[0],50);
		FSTests_CompareExtFileWithFAT(filename);

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/*48. Phase 3.1 - CheckFreeSpaceListVsFAT */
	case HARM_FS_CHK_FREE_SPACE_TEST: 	
		FSTests_CheckFreeSpaceListVsFAT();

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

#endif /* PHASE_3_1 */

	/* 50. - XHDD Low Init API function  */
	case HARM_FS_XHDD_LOW_INIT: 
		fs_xstat = FSTests_XHddLow_Init();
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 51. - XHDD Low Open API function  */
	case HARM_FS_XHDD_LOW_OPEN:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Open(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 52. - XHDD Low Close API function  */
	case HARM_FS_XHDD_LOW_CLOSE:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Close(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 53. - XHDD Low Get Max Drive Count API function  */
	case HARM_FS_XHDD_LOW_GETMAXDRVCOUNT:
		fs_xstat = FSTests_XHddLow_Get_Max_DriveCnt();
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 54. - XHDD Low Read API function  */
	case HARM_FS_XHDD_LOW_READ:
		// Get the params : Drive_num, LBA and Num of sectors.
		integer1 = (int)ChrPtr2ULong[0];
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[70]);

		fs_xstat = FSTests_XHddLow_Read(integer1, (LBA) long1, (XULONG) long2);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d., LBA = %ld , num_of_sectors = %ld .", integer1, long1, long2);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d., LBA = %ld , num_of_sectors = %ld .", integer1, long1, long2);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 55. - XHDD Low Write API function  */
	case HARM_FS_XHDD_LOW_WRITE:
		// Get the params : Drive_num, LBA and Num of sectors.
		integer1 = (int)ChrPtr2ULong[0];
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[70]);

		fs_xstat = FSTests_XHddLow_Write(integer1, (LBA) long1, (XULONG) long2);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d., LBA = %ld , num_of_sectors = %ld .", integer1, long1, long2);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d., LBA = %ld , num_of_sectors = %ld .", integer1, long1, long2);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 56. - XHDD Low Flush API function  */
	case HARM_FS_XHDD_LOW_FLUSH:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Flush(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 57. - XHDD Low Get Serial Number API function  */
	case HARM_FS_XHDD_LOW_GETSERIALNUM:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Get_SerialNum(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 58. - XHDD Low Get Status API function  */
	case HARM_FS_XHDD_LOW_GETSTATUS:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Get_Status(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 59. - XHDD Low Check Media Change API function  */
	case HARM_FS_XHDD_LOW_CHKMEDIACHNG:
		// Drive num
		integer1 = (int)ChrPtr2ULong[0];

		fs_xstat = FSTests_XHddLow_Check_Media_Change(integer1);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d.", integer1);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 60. - XHDD Low Abort API function  */
	case HARM_FS_XHDD_LOW_ABORT:
		fs_xstat = FSTests_XHddLow_Abort();
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 61. - XHDD Low DMA Read API function  */
	case HARM_FS_XHDD_LOW_DMA_READ:
		// Get the params : Drive_num, LBA, Num of sectors and Check_error_flag.
		integer1 = (int)ChrPtr2ULong[0];
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[70]);
		integer2 = (int)ChrPtr2ULong[100];

		fs_xstat = FSTests_XHddLow_DMA_Read(integer1, (LBA) long1, (XULONG) long2, integer2);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d, LBA = %ld , num_of_sectors = %ld , chk_flag = %d.", integer1, long1, long2, integer2);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d, LBA = %ld , num_of_sectors = %ld , chk_flag = %d.", integer1, long1, long2, integer2);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 62. - XHDD Low DMA Write API function  */
	case HARM_FS_XHDD_LOW_DMA_WRITE:
		// Get the params : Drive_num, LBA, Num of sectors and Check_error_flag.
		integer1 = (int)ChrPtr2ULong[0];
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[70]);
		integer2 = (int)ChrPtr2ULong[100];

		fs_xstat = FSTests_XHddLow_DMA_Write(integer1, (LBA) long1, (XULONG) long2, integer2);
		if(fs_xstat!=X_OK)
		{
			fs_rc = XTVFS_ERROR;
			sprintf(param_str, "drive num is = %d, LBA = %ld , num_of_sectors = %ld , chk_flag = %d.", integer1, long1, long2, integer2);
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			fs_rc = XTVFS_SUCCEED;
			sprintf(param_str, "drive num is = %d, LBA = %ld , num_of_sectors = %ld , chk_flag = %d.", integer1, long1, long2, integer2);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/*63 . Rewriting disk many times - by percent */
	case HARM_FS_REWRITE_DISK_TEST_BY_PERCENT:
		integer1=atoi((char*)&ChrPtr2ULong[0]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_FillDisk_by_percent(percent=%d)", integer1);
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

			sprintf(result_str,"FSTests_FillDisk_by_percent(percent=%d)", integer1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

		// Fill the disk by percentage of "integer1"
		fs_rc=FSTests_FillDisk_by_percent(integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str," Disk percent of %d%% ",integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

#ifdef SUPPORT_ATA_RAW_COMMAND
	/*64 . Do Bad-Sector in a File */
	long long3;
	case HARM_FS_BAD_SECTOR_IN_FILE:
		// Get the params : File name, File-Type, Offset of first sector, Total number of BS, Sectors Interval.
		memcpy(filename,&ChrPtr2ULong[0],50);       // Param-1 : File name
		long1=atol((char*)&ChrPtr2ULong[50]);       // Param-2 : Offset of first sector
		long2=atol((char*)&ChrPtr2ULong[60]);       // Param-3 : Total number of Bad-Sectors to damage
		long3=atol((char*)&ChrPtr2ULong[70]);       // Param-4 : How many sectors to skip from one to other one.

#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Bad_Sector_In_File(Filename=%s)", filename);
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

		sprintf(result_str,"Bad Sector in File(Name=%s, First sector=%ld, Total=%ld, num of Sectors=%ld)",
			filename, long1, long2, long3);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

		// Cause the Bad-Sector in the File name with all the params sent from the GUI.
		fs_rc=FSTests_Bad_Sector_In_File(filename, (XULONG)long1, (XULONG)long2, (XULONG)long3);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str," Filename = %s ",filename);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

		/*65 . Do Bad-Sector in LBA */
	case HARM_FS_BAD_SECTOR_IN_LBA :
		// Get the params : LBA.
		long1=atol((char*)&ChrPtr2ULong[0]);   // LBA number to do Bad-Sector.

#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Bad_Sector_In_LBA (LBA=%ld)", long1);
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

		sprintf(result_str,"Bad Sector in LBA (LBA=%ld)", long1);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

		// Cause the Bad-Sector in the File name with all the params sent from the GUI.
		fs_rc=FSTests_Bad_Sector_In_LBA((LBA) long1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str," LBA_Num = %ld", long1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

		/*66 . Do Bad-Sector in a Region (DFAT, VFAT, Root-Dir). */
	case HARM_FS_BAD_SECTOR_IN_REGION :
		// Get the params : What region (DFAT-1, DFAT-2, VFAT-1, VFAT-2 or Root-Dir),
		//                  Offset in the region.
		integer1=atoi((char*)&ChrPtr2ULong[0]); // Region type : 0=DFAT 1, 1=DFAT 2, 2=VFAT 1, 3=VFAT 2,
												//               4=Root Dir.
		long1=atol((char*)&ChrPtr2ULong[10]);   // Offset in the region.

#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_Bad_Sector_In_Region (Region=%d)", integer1);
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */

		sprintf(result_str,"Bad Sector in Region (Region=%d, Offset=%ld)", integer1, long1);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

		// Cause the Bad-Sector in the required Region, and offset in the Region, received from GUI.
		fs_rc=FSTests_Bad_Sector_In_Region(integer1, (XULONG)long1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str," Region_Num = %d", integer1);
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

#endif /* SUPPORT_ATA_RAW_COMMAND */

/* power state functions */
#ifdef HARM_POWER_STATE_SUPPORT

	/*200 - Initialize the power state callback.(the callback is fstests internal)*/
	/*      ask XTVFS to call callback on every power state change                */
	case HARM_FS_INIT_PWR_STAT_TEST:
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_AttachPowerObserver(void)");
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_AttachPowerObserver();
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/* 201 - Set the power state to one of the available states. */
	case HARM_FS_SET_PWR_STAT_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_SetPowerState(driveName=%s, powerState=0x%08lx)",filename,long1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_SetPowerState(filename,(XTV_POWER_STATE)long1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"State is 0x%08lx.",long1);	
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"0x%08lx state",long1);	
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 202 - Get the current power state. */
	case HARM_FS_GET_PWR_STAT_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetPowerState(driveName=%s, &long1)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GetPowerState(filename,(XTV_POWER_STATE*)&long1);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			sprintf(param_str,"State is 0x%08lx.",long1);	
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		}
		else
		{
			sprintf(param_str,"state is 0x%08lx",long1);	
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 203 - Ask XTVFS which power states are supported */
	case HARM_FS_GET_AVAIL_PS_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_GetAvailablePowerStates(driveName=%s, &integer1)",filename);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_GetAvailablePowerStates(filename,&integer1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
		{
			sprintf(param_str,"available power-states are %d",integer1);	
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		}
		break;

	/* 204 - Returns 1 if powerState enables IO operations, 0 otherwise */
	case HARM_FS_READY_PWR_STAT_TEST:
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_PowerReady(driveName=%s, powerState=0x%08lx)",filename,long1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		integer1=FSTests_PowerReady(filename,(XTV_POWER_STATE)long1);
		if(!integer1)/*can not perform IO operations*/
			sprintf(param_str,"Drive name %s Pwr-Stat 0x%08lx is not READY",filename,long1);	
		else
			sprintf(param_str,"Drive name %s Pwr-Stat 0x%08lx is READY",filename,long1);	

		FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

	/* 205 - Runs a user script of set & get power states. */
	case HARM_FS_PWR_STAT_SCRPT_TEST:
		memcpy(filename,&ChrPtr2ULong[0],200);
		memcpy(str1,&ChrPtr2ULong[200],20);
		long1=atol((char*)&ChrPtr2ULong[220]);
#ifdef WITH_FS_RETURN_CALLED_API
		if(isSendLogToolAPIPlusParams)
		{
			sprintf(result_str,"FSTests_PowerStateScriptParser(script=%s, driveName=%s, delay=%ld)",filename,str1,long1);
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		}
#endif /* WITH_FS_RETURN_CALLED_API */
		fs_rc=FSTests_PowerStateScriptParser(filename,str1,long1);
		if(fs_rc!=XTVFS_SUCCEED)
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
		else
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
		break;

#endif /* HARM_POWER_STATE_SUPPORT */

	/* 101 - Dummy close file test. */
	case HARM_FS_DUMMY_CLOSE_TEST:
		sprintf((char*)result_str,"A request was sent to close the file.\n");
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		break;

	/* 102 - Dummy create file test. */
	case HARM_FS_DUMMY_CREATE_TEST:
		sprintf((char*)result_str,"A request was sent to create the file.\n");
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		break;

#ifdef HARM_HDD_HEALTH_SUPPORT
/**********************************/
/* HDD Health Tests  - START      */
/**********************************/
	/* 300 - Health SUPPORTED test. */
	case HARM_FS_HEALTH_TESTS_SUPPORTED_TEST:
		/* run test */
		if (FSTests_HDDHealthTest_SupportedTest() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;
	
	/* 301 - Health SHORT test. */
	case HARM_FS_HEALTH_TESTS_SHORT_TEST:
		/* parse message */
		integer1=atoi((char*)&ChrPtr2ULong[0]);

		/* run test */
		if (FSTests_HDDHealthTest_ShortTest((XBOOL)integer1)!= X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 302 - Health EXTENDED test. */
	case HARM_FS_HEALTH_TESTS_EXTENED_TEST:
		/* parse message */
		integer1=atoi((char*)&ChrPtr2ULong[0]);

		/* run test */
		if (FSTests_HDDHealthTest_ExtendedTest((XBOOL)integer1) != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 303 - Health SELECTIVE test. */
	case HARM_FS_HEALTH_TESTS_SELECTIVE_TEST:
		/* parse message */
		integer1=atoi((char*)&ChrPtr2ULong[0]);
		integer2=atoi((char*)&ChrPtr2ULong[4]);
		for (i=0;i<XHARM_HDD_HEALTH_TEST_MAX_NUM_REGIONS;i++)
		{
			(LBA_Regions.LbaSection[i]).LbaStart = atoi((char*)&ChrPtr2ULong[8+(i*8)]);
			(LBA_Regions.LbaSection[i]).LbaStart = atoi((char*)&ChrPtr2ULong[8+(i*8)+4]);	
		}
		
		/* run test */
		if (FSTests_HDDHealthTest_SelectiveTest((XBOOL)integer1,integer2,&LBA_Regions) != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 304 - Health LOW-LEVEL FORMAT test. */
	case HARM_FS_HEALTH_TESTS_LOW_LEVEL_FORMAT_TEST:
		/* run test */
		if (FSTests_HDDHealthTest_LowLevelFormatTest() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 305 - Health SUPPORTED INFO test. */
	case HARM_FS_HEALTH_TESTS_SUPPORTED_INFO:
		/* run test */
		if (FSTests_HDDHealthTest_GetSupportedInfo() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 306 - Health SMART ATTRIBUTE test. */
	case HARM_FS_HEALTH_TESTS_SMART_ATTRIBUTE_INFO:
		/* run test */
		if (FSTests_HDDHealthTest_GetSmartAttributes() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 307 - Health TEMP INFO test. */
	case HARM_FS_HEALTH_TESTS_TEMPERATURE_INFO:
		/* run test */
		if (FSTests_HDDHealthTest_GetTemperature() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
	break;

	/* 308 - Health DISK-ID test. */
	case HARM_FS_HEALTH_TESTS_DISK_ID_INFO:
		/* run test */
		if (FSTests_HDDHealthTest_GetDiskID() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

	/* 309 - Health ABORT test. */
	case HARM_FS_HEALTH_TESTS_ABORT:
		/* run test */
		if (FSTests_HDDHealthTestAbort() != X_OK)
                {
                        fs_rc = XTVFS_ERROR;
			FSDBGmsgHandler(ERROR_MSG, test_code, fs_rc, param_str);
                }
		else
                {
                        fs_rc = XTVFS_SUCCEED;
			FSDBGmsgHandler(FINISH_MSG, test_code, fs_rc, param_str);
                }
		break;

/**********************************/
/* HDD Health Tests - END          */
/**********************************/
#endif /* HARM_HDD_HEALTH_SUPPORT */

	default:
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s",HelloString);
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FSTestsMessageParser() - default add1=%ld",test_code);
		break;
	}
	return X_OK;
}

/*============================================================================*\
  \Function FS_PrintVer
  \Description: Print the File-System version.
  \Parameters: None.
  \Returns: None.
\*============================================================================*/
void FS_PrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s",HelloString);
 	FSTestsPrintVer();
}

/*============================================================================*\
  \Function SetStr2XI64
  \Description: Generate string to XI64 parameter.
  \Parameters: 
	_in_   : str - the string to convert.
	_out_  : res64 - XI64 returned parameter
  \Returns: None.
\*============================================================================*/
void SetStr2XI64(XI64 *res64,char *str)
{
	char str2long[8];
	XLONG hi_long;
	XULONG lo_long;
	memcpy(str2long,&str[0],8);
	sscanf(str2long,"%lx",&hi_long);
	memcpy(str2long,&str[8],8);
	sscanf(str2long,"%lx",&lo_long);
	XI64SetLong(res64, hi_long, lo_long);
}

	/*  */
/*============================================================================*\
  \Function FSDBGmsgHandler
  \Description: Printout the Starting/Finishing/Error messages for each test. The 
                messages are detected from existing Data-Base been init with all 
				the possible messages. The message is detected depent on the test
				index and the kind of message (START,FINISH & ERROR). The function
				checks the validity of the test index (doesn't exceed the max range
				and if it is one of the Power-State test it checks that it is in a 
				valid range.
  \Parameters: 
	_in_   : str - the string to convert.
	_out_  : res64 - XI64 returned parameter
  \Returns: None.
\*============================================================================*/
void FSDBGmsgHandler(DBG_MSG_TYPE kind_of_msg, XULONG test_code, XTVFSSTATUS fs_rc, char *str)
{
	int array_indx, itest_code;
	char err_msg_str[HARM_MSG_DATA_LEN];

	/* For warning deletion ! */
	itest_code = (int) test_code;

	/* Loop on the Main print message array to get the appropriate test-code array index. */
	for (array_indx = 0; (HARM_FS_MAIN_PRINT_MSG[array_indx].Test_Id != HARM_FS_END_OF_ARRAY) &&
		                 (HARM_FS_MAIN_PRINT_MSG[array_indx].Test_Id != itest_code); array_indx++)
	{
		/* Exit this loop when you get the right test-code or you get End-Of-Array. */
	}

	/* Getting the End-Of-Array ? Error and exit ! */
	if (HARM_FS_MAIN_PRINT_MSG[array_indx].Test_Id == HARM_FS_END_OF_ARRAY)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Invalid test-code = %ld", test_code);
		return;
	}

	/* Getting the right array index ! */
	switch(kind_of_msg)
	{
  	   case START_MSG:   /* Handling the STARTING debug message */
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, HARM_FS_MAIN_PRINT_MSG[array_indx].Start_Msg);
		  break;

	   case FINISH_MSG:   /* Handling the FINISHING debug message */
          XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, HARM_FS_MAIN_PRINT_MSG[array_indx].Finish_Msg, str);
		  break;

	   case ERROR_MSG:   /* Handling the ERROR debug message */
		  sprintf ((char*)err_msg_str, "ERROR %ld - %s %d. %s", HARM_FS_MAIN_PRINT_MSG[array_indx].Main_Error.error_code, 
													 HARM_FS_MAIN_PRINT_MSG[array_indx].Main_Error.error_msg, fs_rc, str);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   default:
          XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FSDBGmsgHandler - default value = %d", kind_of_msg);
		  break;
	}
}
/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/src/fsmessageparser.c $ $Author: Ysabban $
*$Date: 9/05/05 3:03p $ $Modtime: 9/05/05 2:51p $
*$Revision: 3 $ $Workfile: fsmessageparser.c $
*$History: fsmessageparser.c $ 	File history, VSS format
 * 
 * *****************  Version 3  *****************
 * User: Ysabban      Date: 9/05/05    Time: 3:03p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/src
 * Insertion of the new data-structure for Error-Handling :
 * - The main messages (Start, Finish and Main errors) in one table.
 * - Remove the (char *) when no necessary.
 * - Change the msg handler procedure.
 * 
 * *****************  Version 2  *****************
 * User: Ysabban      Date: 8/11/05    Time: 3:32p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/src
 * 
 * *****************  Version 1  *****************
 * User: Ysabban      Date: 6/21/05    Time: 10:06a
 * Created in $/XTV/XTVHarmonizer/HarmG4/Target/HARMONIZER/src
 * Addition of the Harmonizer G4 to the VSS.
 * 
 * *****************  Version 16  *****************
 * User: Icosta       Date: 9/08/04    Time: 11:23a
 * Updated in $/XTV/XTVHarmonizer/G3Env/harmonizer/src
 * change function FSTestsMessageParser to get pointer instead of the
 * struct itself.
 * 
 * XSTATUS FSTestsMessageParser(HARM_MSG item)
 * 
 * *****************  Version 15  *****************
 * User: Shrosenb     Date: 6/28/04    Time: 5:08p
 * Updated in $/XTV/XTVHarmonizer/G3Env/harmonizer/src
 * 
 * *****************  Version 14  *****************
 * User: Shrosenb     Date: 5/09/04    Time: 2:16p
 * Updated in $/XTV/XTVHarmonizer/Environment/DTV_ST5528/XHarmonizerFS/Harmonizer/Src
 * new version string format
 * 
 * *****************  Version 13  *****************
 * User: Shrosenb     Date: 4/18/04    Time: 9:11a
 * Updated in $/XTV/XTVHarmonizer/Environment/DTV_ST5528/XHarmonizerFS/Harmonizer/Src
 * removed CUT_MULTITASK definition - it is now default
 * 
 *
 */

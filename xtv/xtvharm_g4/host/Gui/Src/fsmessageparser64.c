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
*  File Name           : fsmessageparser.c
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01
*
*  Description         : This file is responsible to parse a file system message that had been
*						 received from PC and to perform the necessary actions in the IRD by
*						 calling the FSTests API.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/Gui/Src/fsmessageparser64.c $ $Author: Obental $
*$Date: 7/20/05 10:34p $ $Modtime: 2/08/05 11:21a $
*$Revision: 1 $ $Workfile: fsmessageparser64.c $
*$History: fsmessageparser64.c $ 	File history, VSS format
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
 * User: Shrosenb     Date: 6/16/04    Time: 12:32p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/Src
 * 
 * *****************  Version 25  *****************
 * User: Swaksman     Date: 10/24/02   Time: 9:35a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Set a return value to FileDivide case.
 * 
 * *****************  Version 24  *****************
 * User: Swaksman     Date: 10/16/02   Time: 11:55a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Add file divide api support.
 * 
 * *****************  Version 23  *****************
 * User: Swaksman     Date: 10/15/02   Time: 1:39p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * new label
 * 
 * *****************  Version 22  *****************
 * User: Swaksman     Date: 9/12/02    Time: 2:18p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Correct the English.
 * 
 * *****************  Version 21  *****************
 * User: Swaksman     Date: 8/16/02    Time: 8:15a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Add GetLastError api.
 * 
 * *****************  Version 20  *****************
 * User: Shrosenb     Date: 15/08/02   Time: 15:55
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 *
 * *****************  Version 19  *****************
 * User: Swaksman     Date: 8/15/02    Time: 10:30a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Merge with S. Rosenberg.
 *
 * *****************  Version 18  *****************
 * User: Swaksman     Date: 7/15/02    Time: 7:26p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Merge Shlomi's changes & change if(ERROR) to if(!SUCCEED).
 *
 * *****************  Version 17  *****************
 * User: Shrosenb     Date: 25/06/02   Time: 10:05
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * XHARMDBG macro bug, and version ordering
 *
 * *****************  Version 16  *****************
 * User: Shrosenb     Date: 24/06/02   Time: 15:06
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * 1. Added WHAT.com
 *
 * *****************  Version 13  *****************
 * User: Swaksman     Date: 3/03/02    Time: 2:31p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 8  *****************
 * User: Swaksman     Date: 1/28/02    Time: 11:28a
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 7  *****************
 * User: Swaksman     Date: 1/14/02    Time: 11:18a
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * API for transferring the disk between the IRD & PC.
 *
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 12/20/01   Time: 12:25p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Send invalid Handle a handle from the GUI.
*/

#include<string.h>
#include <stdlib.h>
#include <stdio.h>
#include "XTVFSAPI.h"
#include "FSTestsPCWrapper.h"
//#include "Harmonizer.h"
#include "porting.h"
#include "priorities.h"
#include "FSTests.h"


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: fsmessageparser64.c $"
#define FILE_VERSION		"$Revision: 1 $"

static const char *helloString		= "@(#)	"FILE_NAME" "FILE_VERSION;

XULONG tmpresultstr[MSG_LEN];
char mpeg_data[2][6]={"DATA","MPEG"};

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

void SetStr2XI64(XI64 *res64,char *str);

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/
#ifndef DISK_TRANSFER_SUPPORT
/*33 . Needs to be done before transferring disk to PC.*/
int PcRead(){return 0;}

/*34 . Needs to be done after transferring disk back to the IRD.*/
XTVFSSTATUS AutoData2Stream(){return 0;}
#else

int PcRead();
XTVFSSTATUS AutoData2Stream();

#endif

static xtvfsStatusObject statobj;

/*extern unsigned short ScanStream(char* name);*/

/******************************************************************************
*   Function :		FSTestsMessageParser
* -----------------------------------------------------------------------------
*	Description :	A parser for the file system application.
*
*******************************************************************************
*	Parameters -
*		Input:		item	- message item directed for the specific application.
*
*		Output:		None
*
*******************************************************************************
*	Return Value:	XSTATUS
*						X_OK or X_ERROR
*
*******************************************************************************/
XSTATUS FSTestsMessageParser(message_item item)
{
	char filename[50],str1[50]/*,ancestordir[50]*/;
	int integer1,integer2,integer3;
	long long1,long2,result;
	unsigned long ulong1;
	XI64 x64_1,x64_2;
	char *result_str;
	char *ChrPtr2ULong=(char*)&item.data[0];
	XTVFSSTATUS fs;
	/*XTVCOMSTATUS cs;*/
/*	xtvfsStatusObject statobj;*/
	Nboolean b_dir;
	XTVFSFileStatus info;
	LBA lba;
	xtvfsFile handle;
	XTVFSSpaceInfo diskInfo;
	result_str=(char*)&tmpresultstr[0];

    /*XHARMDBG(("XHARMONIZER-"MODULE_NAME":>> add1=%ld\n",item.add1));*/

	switch(item.add1)
	{

	case 1:/* 1 . Clean disk before creating new pattern.*/
		sprintf(result_str,"Starting to format...\n");
		if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
			return X_ERROR;
		fs=FSTests_CleanDisk();
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Done.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 2:/* 2 . Styling the disk as one of the disk styles.*/
		integer1=(int)ChrPtr2ULong[0];
		fs=FSTests_Style(integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Disk structured as %d.\n",integer1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 3:/* 3 . Creating directory*/
		memcpy(filename,(char*)&ChrPtr2ULong[0],50);
		fs=FSTests_Mkdir(filename);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Directory %s was created\n",filename); /*and now the host directory content is as follows:\n",filename);*/
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			/*sprintf(ancestordir,"*.*");
			fs=FSTests_GetDirStruct(ancestordir,1,0);
			sprintf(result_str,"Thats all the tree.\n");
			if(SendMsg2PC(1,255,100,1,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;*/
		}
		break;
	case 4:/* 4 . Creating file*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=(int)ChrPtr2ULong[50];
		fs=FSTests_CreateFile(filename,(fileType)integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was created.\n",filename);/* and now the current working directory content is as follows:\n",filename);*/
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			/*fs=FSTests_GetDirStruct("*.*",1,0);
			sprintf(result_str,"Thats all the tree.\n");
			if(SendMsg2PC(1,255,100,1,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;*/
		}
		break;
	case 5:/* 5 . Seeking in a file*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*long1=atol((char*)&ChrPtr2ULong[50]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		integer1=atoi((char*)&ChrPtr2ULong[70]);
		fs=FSTests_OpenAndSeek(filename,&x64_1,integer1,&x64_2);
		XI64GetLong(&x64_2,(XLONG*) &long1, (XULONG*)&long2);
		sprintf(result_str,"Seek was performed for file %s. Number of bytes: hi=%lx lo=%lx\n",filename,long1,long2);
		if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
			return X_ERROR;
		break;
	case 6:/* 6 . Writing to a file*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[65]);
		result=FSTests_OpenAndWrite(filename,long1,long2,NULL);
		sprintf(result_str,"%ld bytes were written in file %s.\n",result,filename);
		if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
			return X_ERROR;
		break;
	case 7:/* 7 . Reading from a file*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
		integer2=atoi((char*)&ChrPtr2ULong[65]);
		integer3=atoi((char*)&ChrPtr2ULong[80]);
		result=FSTests_OpenAndRead(filename,integer1,integer2,integer3,NULL);
		sprintf(result_str,"%ld bytes were read in file %s.\n",result,filename);
		if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
			return X_ERROR;
		break;
	case 8:/* 8 . Closing opened file*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_CloseFile(filename,&handle);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was closed and its handle is %d.\n",filename,handle);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 9:/* 9 . Remove directory.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_Rmdir(filename);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Directory %s was removed.\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 10:/*10 . Delete file.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_DelFile(filename);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was removed.\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 11:/*11 . Rename file.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		memcpy(str1,&ChrPtr2ULong[50],50);
		fs=FSTests_Rename(filename,str1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was renamed as: %s.\n",filename,str1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 12:/*12 . Set the current working directory.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_SetDirectory(filename);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The current working directory is %s.\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 13:/*13 . Handle multiple file creation, renaming and removing.*/
		integer1=atoi((char*)&ChrPtr2ULong[0]);
		integer2=atoi((char*)&ChrPtr2ULong[5]);
		fs=FSTests_MulCreRenaRem((fileType)integer1,integer2);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Step number %d was performed on %s files.\n",integer2,mpeg_data[integer1-1]);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 14:/*14 . Get directory structure as tree*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
		fs=FSTests_GetDirStruct(filename,0,(char)integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The tree was fully retrieved.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 15:/*15 . Rewriting disk many times*/
		long1=atol((char*)&ChrPtr2ULong[0]);
		fs=FSTests_FillDisk(long1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The disk was successfully filled %ld times.\n",long1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 16:/*16 . Read mpeg file through DMA*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		fs=FSTests_Flush(filename,long1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The file was successfully flushed.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 17:/*17 . Open file already exist*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*integer1=atoi((char*)&ChrPtr2ULong[50]);*/
		long1=atol((char*)&ChrPtr2ULong[50]);
		fs=FSTests_OpenFile(filename,&integer1,long1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was opened with handle number: %d.\n",filename,integer1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 18:/*18 . Create overloaded amount of files, for error respond checking*/
		long1=atol((char*)&ChrPtr2ULong[0]);
		long2=atol((char*)&ChrPtr2ULong[10]);
		integer1=atoi((char*)&ChrPtr2ULong[20]);
		fs=FSTests_CreateFiles(long1,(short)long2,integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"%ld files were created.\n",long1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 19:/*19 . Invalid handle treating*/
		integer1=atoi((char*)&ChrPtr2ULong[10]);
		fs=FSTests_InvalidHandle((char)ChrPtr2ULong[0],integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d is the return value from the function with handle %d.\n",fs,integer1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The handle %d is O.K.\n",integer1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 20:/*20 . Get first entry in directory*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_GFirst(&statobj ,filename);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"%15s   0x%s in : %s\n",statobj.filename,XI64ToChar(&statobj.fsize),filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 21:/*21 . Get next entry in directory*/
		fs=FSTests_GNext(&statobj);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"%15s   0x%s\n",statobj.filename,XI64ToChar(&statobj.fsize));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 22:/*22 . Free resources of directory status object*/
		fs=FSTests_GDone(&statobj);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"%s resources were freed.\n",statobj.filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 23:/*23 . Multiple file managing*/
		integer1=atoi((char*)&ChrPtr2ULong[0]);
		fs=FSTests_MultipleThreads(integer1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Step %d was successfully performed.\n",integer1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 24:/*24 . Check if the file is a directory.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_IsDir(filename,&b_dir);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			if(b_dir==1)
				sprintf(result_str,"File %s is a directory.\n",filename );
			else
				sprintf(result_str,"File %s is not a directory.\n",filename );
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 25:/*25 . Get status of the file attribute*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		fs=FSTests_Stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Inode number : %d.\n",info.st_ino);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Mode : %ld.  Link : %d.\n",info.st_mode,info.st_nlink);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			XI64GetLong(&info.st_size,&long1,&ulong1);
			sprintf(result_str,"File size (hex)%08lx%08lx (dec)%s.\n",long1,(long)ulong1,XI64ToChar(&info.st_size));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Last access:                    date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_atime.date&0x001f),(info.st_atime.date&0x01e0)>>5,(((info.st_atime.date&0xfe00)>>9)+1980),(info.st_atime.time&0xf800)>>11,(info.st_atime.time&0x07e0)>>5,(info.st_atime.time&0x001f)*2);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Last modification:             date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_mtime.date&0x001f),(info.st_mtime.date&0x01e0)>>5,(((info.st_mtime.date&0xfe00)>>9)+1980),(info.st_mtime.time&0xf800)>>11,(info.st_mtime.time&0x07e0)>>5,(info.st_mtime.time&0x001f)*2);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Last file status change:   date : %d.%d.%d, time : %d:%d:%d.\n",(info.st_ctime.date&0x001f),(info.st_ctime.date&0x01e0)>>5,(((info.st_ctime.date&0xfe00)>>9)+1980),(info.st_ctime.time&0xf800)>>11,(info.st_ctime.time&0x07e0)>>5,(info.st_ctime.time&0x001f)*2);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Optimal block size for I/O : %ld.\n",info.st_blksize);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			sprintf(result_str,"Blocks allocated for file : %ld.  File attributes : %c.\n",info.st_blocks,info.fattribute);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 26:/*26 . Get LBA of free contiguous blocks for DMA write operation.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*long1=atol((char*)&ChrPtr2ULong[50]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		fs=FSTests_GetFreeBlocks(filename,&x64_1,&lba);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Free LBA %ld for file %s was retrieved.\n",lba,filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 27:/*27 . Get LBA of allocated blocks for DMA read operation.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*long1=atol((char*)&ChrPtr2ULong[50]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		/*long2=atol((char*)&ChrPtr2ULong[70]);*/
		SetStr2XI64(&x64_2,(char*)&ChrPtr2ULong[70]);
		fs=FSTests_GetAllocatedBlocks(filename,&x64_1,&x64_2,&lba);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			XI64GetLong(&x64_2, (XLONG*)&long1,(XULONG*) &long2);
			sprintf(result_str,"Allocated LBA %ld of file %s was retrieved after hi=%lx lo=%lx bytes.\n",lba,filename,long1,long2);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 28:/*28 . Allocate space for mpeg recording and check the allocation by comparing.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		integer1=atoi((char*)&ChrPtr2ULong[50]);
		/*long1=atol((char*)&ChrPtr2ULong[70]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[70]);
		fs=FSTests_AllocationTest(filename,integer1,&x64_1,&long2);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			/*XI64GetLong(&x64_2,(XLONG*) &long1, (XULONG*)&long2);*/
			sprintf(result_str,"%ld allocations for file %s were performed successfully.\n",long2,filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 29:/*29 . Record MPEG stream.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		integer1=atoi((char*)&ChrPtr2ULong[70]);
		integer2=atoi((char*)&ChrPtr2ULong[90]);

		fs=FSTests_MPEGStreamWrite(filename,(unsigned long)long1,integer1,integer2,NULL);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"MPEG stream writing for file %s was performed successfully.\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 30:/*30 . Check the recording MPEG stream by playing it.*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		/*long1=atol((char*)&ChrPtr2ULong[50]);*/
		SetStr2XI64(&x64_1,(char*)&ChrPtr2ULong[50]);
		long2=atol((char*)&ChrPtr2ULong[70]);
		fs=FSTests_MPEGStreamRead(filename,&x64_1,(unsigned long)long2,NULL);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"MPEG stream reading from file %s was performed successfully.\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
/*	case 31:     *Scan Stream*
		memcpy(filename,(char*)&ChrPtr2ULong[0],50);
		fs=(XTVFSSTATUS)ScanStream(filename);
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1,255,100,1,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		break;*/
	case 32:/*Disk Information*/
		memcpy(filename,(char*)&ChrPtr2ULong[0],50);
		fs=FSTests_DiskInfo((char*)filename,&diskInfo );
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"Disk information for drive %s:\n",filename);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
			sprintf(result_str,"Disk free space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.diskfreespace));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
			XI64GetLong(&diskInfo.disktotalspace,&long1,&ulong1);
			sprintf(result_str,"Disk total space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.disktotalspace));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 33:/*PcRead*/
		if(PcRead()==-1)
		{
			sprintf(result_str,"The function PcRead failed.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The function PcRead succeeded.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 34:/*AutoData2Stream*/
		if(AutoData2Stream()!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"The function AutoData2Stream failed.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"The function AutoData2Stream succeeded.\n");
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 35:/*GetLastError*/
		FSTests_GetLastError();
		break;
	case 36:/*FileDivide*/
		memcpy(filename,&ChrPtr2ULong[0],50);
		long1=atol((char*)&ChrPtr2ULong[50]);
		memcpy(str1,&ChrPtr2ULong[70],50);
		fs=FSTests_FileDivide(filename, long1, str1);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"%d.\n",fs);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		else
		{
			sprintf(result_str,"File %s was chopped into %ld sectors and its head is in: %s.\n",filename,long1,str1);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return X_ERROR;
		}
		break;
	case 101:
		sprintf(result_str,"A request was sent to close the file.\n");
		SendMsg2PC(1/*FSTesting*/,255,101/*close log file*/,0/*synchronize*/,(XUCHAR*)result_str);
		break;
	case 102:
		sprintf(result_str,"A request was sent to create the file.\n");
		SendMsg2PC(1,255,102,0,(XUCHAR*)result_str);
		break;
	case 0xfff:
		XHARMDBG(("XHARMONIZER-:>> %s\n",helloString));
		PrintFSTestsVer();
		break;
	default:
		SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)helloString);
		XHARMDBG(("XHARMONIZER-Err:>>default add1=%ld\n",item.add1));		
		break;
	}
	return X_OK;


}

/******************************************************************************
*   Function :		SetStr2XI64
* -----------------------------------------------------------------------------
*	Description :	Generate string to XI64 parameter
*
*******************************************************************************
*	Parameters -
*		Input:		str - the string to convert.
*
*		Output:		res64 - XI64 returned parameter
*
*******************************************************************************
*	Return Value:	None
*
*******************************************************************************/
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



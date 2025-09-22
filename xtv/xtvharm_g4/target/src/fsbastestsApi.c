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
* \IMPLEMENTATION DETAILS : This file is created to support all the BASIC File-System API.
*							It based on the FsTests42 file.
*                           These tests enable implementing the basic test on the 
*                           File-System ATP in order to check the File-System API for 
*							the QC team.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsbastestsApi.c
*  Author              : Tomer Ben Simon
*  Originated          : 07/09/09
*
*  Following is the Harmonizer functions list included in this file : 
*	General File-System tests :
*	---------------------------

******************************************************************************/

/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

//#include "xtvtypes.h"
#include "fsbastests.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "xporting.h"
//#include "alarm.h"
//#include "ms_pdl.h"
#include "priorities.h"
//#include "harm_pdl.h"
//#include "xtvdisk.h"
#ifdef HARM_HDD_HEALTH_SUPPORT
#include "xtvhd.h"
#include "xtvhdtests.h"
#endif
#include "fsbastestsApi.h"
/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("fsbastestsApi.c", HARM)
#define FILE_NAME	   		"$Workfile: fsbastestsApi.c $"
#define FILE_REVISION  		"$Revision: 4 $"
#define FILE_DATE			"$Date: 09/09/09 3:03p $"

//#define MAXOPENFILES	1000
//#define LBA_SIZE		0x200U
//#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
//#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
//#define PAGESIZE        2048
//#define CLUSTER_SIZE    32768
//#define KB              1024
//#define MB              KB*KB
//#define MODE            XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS
//#ifndef HDD_LOW_TEST
//#define OPERATION_NUMBER 1
//#else
//#define OPERATION_NUMBER 167714
//#endif


#define PDL_XCONN 0xFFFFFFFE

#define	_GROUP_ID_	    XDEBUG_G_HARM
#define	_FILE_NAME_     "fsbastestsApi.c"


/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */

/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

/*****************************************************************************\
\Variables
\*****************************************************************************/
typedef struct {
	XULONG lba;
	char flag;	
	unsigned char data[50];	
	unsigned char WR_Rd;
	char length;	
	int numOfDataChars;
} OPERATION;
#ifndef HDD_LOW_TEST
#define Eight_MB        1
#else
#define Eight_MB        8*MB
#endif
//static struct timespec g_Abstime;
static char bigBuffer0[Eight_MB + 63u];
static char bigBuffer1[Eight_MB + 63u];
//static char bigBuffer2[Eight_MB + 63u];

static OPERATION operation0[OPERATION_NUMBER];// the array of the operation RD WR
static OPERATION operation1[OPERATION_NUMBER];// the array of the operation RD WR
//static OPERATION operation2[OPERATION_NUMBER];// the array of the operation RD WR

static char g_itemExtInfo[500];
static int TASK_RUN=1;


static char bufferIdsArray0[8192][17];
static char bufferIdsArray1[8192][17];
static char drive='A';
static char FileNameTest[15]="A:\\";

#define SECTOR_BYTES 512u
#define EIGHT_SECTOR_BYTES SECTOR_BYTES*8/*4096u*/
#define BYTES_TO_WRITE 4096u
#define NUMBER_OF_WRITES 64//8192

static char eightSectorBuffer0[EIGHT_SECTOR_BYTES + 63u];
static char eightSectorBuffer1[EIGHT_SECTOR_BYTES + 63u];
//static char eightSectorBuffer2[EIGHT_SECTOR_BYTES + 63u];
static char tempbufBuffer1[BYTES_TO_WRITE + 63u];
static char tempbufBuffer2[BYTES_TO_WRITE + 63u];
static char tempbufBuffer3[BYTES_TO_WRITE + 63u];
static char Buffers[2][BYTES_TO_WRITE + 63u];
/* Buffers for read/write operations (for maxinmum 3 tasks). */
static char statBuff0[BUFFERMAXSIZE*4+16];
void dir(char* root, char* PATTERN);
XTVFSSTATUS pc_unlink(char *name, int context);
XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count);
XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count);
static void						    *Sem;


static long download_source_offset=0;
static long download_source_length=188;
static int packet_size=188;
static char download_src_url[100];
static char dirDestinationPath[50];
static char data_file[10];
static char dest_file[100];
static char append_to_file[10];



/*****************************************************************************\
\Private Functions Prototypes
\*****************************************************************************/
XTVFSSTATUS Read_32_MB_File_Start_ID_Check();
void readFromFileAndFillBuffer();
XTVFSSTATUS Read_32_MB_File_Size_Buffers_IDs(int index);
long FSTests_Write_With_Buffer_IDs();
XTVFSSTATUS fillingDeviceTest(xtvfsMode mode,char *filename);
XTVFSSTATUS writeToDevice_X_Times(char *filename,int times,int delay,int size);
unsigned long FSTests_Read_And_compare(xtvfsFile handle,int numbytes,int numofreads,int compare,char *whichBuffer);

/*============================================================================*\
  \Function Run_FS_API_Test
  \Description: #4. Run a xtvfs test from the harmonizer gui from 'make file' option
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 
	_out_   handle    - The handle to the file.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS Run_FS_API_Test(char *filename,fileType type)
{
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	xtvfsMode mode;
	xtvfsMode mode2;
	int API_TRUE;
	int API_FALSE;
	char lableName[12];			
	int delay;
	int i;

	XDEBUG_DEFINE_FUNC(Run_FS_API_Test)
	delay=X_NDS_OS_Time_Tick_Per_Sec();
		
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	mode2= XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
	if(filename[1]!=':')												
		strcpy(FileNameTest+3,filename);
	else	
		strcpy(FileNameTest,filename);
	
	sprintf(result_str,"Filename= %s    Type= %d .",HelloString,type);
	//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
#ifndef HARMONIZER_CONFIG_LLT_ON
	API_TRUE=1;
	API_FALSE=0;
	switch (type)
	{	
	case 5:		
		fs=FSTests_API(FileNameTest,mode);		
		return fs;				
	case 6:		
		fs=API42_OpenWriteRenameCloseDel(FileNameTest,mode);
		return (fs);
	case 7:		
		fs=API42_OpenWriteSeekReadRenameCloseDel(FileNameTest,mode);
		return (fs);
	case 8:		
		fs=API42_GetMaxOffset(FileNameTest,mode);
		return (fs);
	case 9:		
		fs=API42_SetSize(FileNameTest,mode);
		return (fs);
	case 0xa:		
		fs=API42_GetSize(FileNameTest,mode);
		return (fs);
	case 0xb:		
		fs=API42_Truncate(FileNameTest,mode);
		return (fs);
	case 0xc:		
		fs=API42_stat(FileNameTest,mode);
		return (fs);
	case 0xd:		
		fs=API42_MkDirRmDir(FileNameTest);		
	case 0xe:	
		fs=API42_GFirstGDone(mode,FileNameTest);			
		return (fs);
	case 0xf:		
		fs=API42_Enumerate(mode,FileNameTest);
		return (fs);
	case 0x10://16
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
        fs=XTVFS_Mount("B:");		
#endif
		return (fs);
		
	case 0x11://17
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		fs=XTVFS_UnMount("B:", XFALSE) ; /* Unmount the disk as if the disk was actually extracted*/	

		return (fs);
		
	case 0x12://18				

		fs=XTVFS_Format("B:");
#endif
		Save_ROOT_DIR_CP0_Size(FileNameTest,mode);
		return (fs);
		
	case 0x13:	//19	
		FileNameTest[0]='A';		
		return (0);
		
	case 0x14://20		
		FileNameTest[0]='B';					
		return (0);
		
	case 0x15:	//21	
		fs=FSTests_FLASH_Sanity21(XFS_CHECK_MODE_CHECK);
		return (fs);	
	case 0x16://22		
		fs=FSTests_FLASH_Sanity21(XFS_CHECK_MODE_FIX);
		return (fs);	
	case 0x17: //23		
		sprintf(result_str,"%c:",FileNameTest[0]);
		dir(result_str,"*");
		return (fs);
	case 0x18:	//24	
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
//#ifndef OLD_XTVFS
		fs=XTVFS_GetPartitionLabel("B:",lableName);
		sprintf(result_str,"Tomer!!XTVFS_GetPartitionLabel : %s .",lableName);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//#endif
		return (fs);
//#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case 0x19: //25		
//		Dump_Flash("A:\\AfBind");		
		XDEBUG_UNIT_TEST_OverwriteFlash();
		return (fs);	
#endif
	case 0x1a: //26				
		Save_ROOT_DIR_CP0_Size(FileNameTest,mode);
		return (fs);	
	case 0x1b: //27				
		Read_ROOT_DIR_CP0_Size(FileNameTest,mode);
		return (fs);		
	case 0x1c:		//28 full exactly the flash		
		fs=Fill_5_MB_InFlash(mode);
		return fs;		
	case 0x1d:		//29
		fs=GetRealSize(FileNameTest,mode2);
		return (fs);
		 
	case 0x1e: //30		
		fs=Fill_1000_Folders_InFlash(FileNameTest);
		return fs;	
	case 0x1f: //31		
		fs=Fill_1000_Files(FileNameTest,mode);
		Save_ROOT_DIR_CP0_Size(FileNameTest,mode);
		return fs;	
	case 0x20: //32		
		fs=Read_5_MB_InFlash(mode);
		return fs;		
	case 0x22: //34
		fs=fillingDeviceTest(mode,FileNameTest);
		return fs;
	case 0x23: //35
		fs=fillAndJumpIn_32_MB_File_Size();
		return fs;
	case 0x24: //36
		fs=Read_32_MB_File_Size();
		return fs;	
	case 0x25: //37
		fs=ReadAndJumpFrom_32_MB_File_Size();
		return fs;
	case 0x26: //38
		fs=Fill_4_KB_From_32_MB_FileSize();
		return fs;
	case 0x27: //39
		fs=FSTests_Write_With_Buffer_IDs();
		return fs;
	case 0x28: //40
		fs=Read_32_MB_File_Size_Buffers_IDs(0);
		return fs;
	case 0x29: //41
		readFromFileAndFillBuffer();
		return fs;
	case 0x2a: //42
		sprintf(result_str,"X_NDS_OS_Time_Tick_Per_Sec = %lu .",X_NDS_OS_Time_Tick_Per_Sec());
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);		
		XDEBUG_HIGH_REPORT_1(0u,"X_NDS_OS_Time_Tick_Per_Sec = %lu .",X_NDS_OS_Time_Tick_Per_Sec());
		return fs;
	case 0x2b: //43
		fs=Read_32_MB_File_Start_ID_Check();
		return fs;
	case 0x2c: //44
		fs=LoadScript0(0);
		return fs;		
	case 0x2d: //45
		fs=runScript0(0);
		return fs;			
	case 0x2e: //46
//		TimerTest();
		return 0;    	
	case 0x31: //49
		//StopItem_section();
		return 0;		
#ifdef PDL
	case 0x34: //52
		for (i=0;i<10;i++)
		{
			fs=PDL_OF_TOC_Test();
			if (fs)
				return fs;
		}
		return fs;

	case 0x35: //53
		fs=PDL_OF_indexobj_Test();			
		return fs;
	case 0x36: //54
		delay = atoi(filename);
		fs=PDL_OF_str_Test(delay,XFALSE);		
		return 0;	
	case 0x37: //55
		fs=ImportNffFile(PDL_XCONN,filename,0,0);		
		return 0;
	case 0x38: //56
		fs=PDL_OF_TOC_Test_Asset4();		
		return 0;
	case 0x39: //57
		fs=PDL_OF_TOC_Test_Asset4_index();		
		return 0;
	case 0x3a: //58
		delay = atoi(filename);
		PDL_OF_TOC_Test_Asset4_str(delay,XFALSE);
		//PDL_Test_Stress_Asset4_str();
		return 0;
	case 0x44: //68
		delay = atoi(filename);
		PDL_OF_TOC_Test_Asset4_str(delay,XTRUE);
		//PDL_Test_Stress_Asset4_str();
		return 0;
	
	case 0x3b: //59
		delay = atoi(filename);
		//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, filename);	
		XDEBUG_HIGH_REPORT_1(0u,"filename=%s",filename);
		fs=PDL_OF_TOC_Test_Asset4_str_With_Stop_DL(delay,XFALSE);		
		return 0;
	case 0x3c: //60
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Asset4_str_With_Stop_DL(delay,XTRUE);		
		return 0;
	case 0x3d: //61
		delay = atoi(filename);
		//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, filename);	
		XDEBUG_HIGH_REPORT_1(0u,"filename=%s",filename);
		fs=PDL_OF_TOC_Test_Tailor_str_With_Stop_DL(delay,XFALSE);
		return 0;
	case 0x3e: //62
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Tailor_str_With_Stop_DL(delay,XTRUE);
		return 0;
	case 0x3f: //63
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Asset4_Part_Str(delay,XFALSE);		
		return 0;	
	case 0x45: //69
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Asset4_Part_Str(delay,XTRUE);		
		return 0;	
	case 0x40: //64
		
		fs=ImportNffFile2MDI();		
		return 0;	
	case 0x41: //65
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Trailor_Part_Str(delay,XFALSE);		
		return 0;	
	case 0x46: //70
		delay = atoi(filename);
		fs=PDL_OF_TOC_Test_Trailor_Part_Str(delay,XTRUE);		
		return 0;
#endif //PDL		
		
	}
#endif		
	return fs;
}
#ifndef HARMONIZER_CONFIG_LLT_ON
/*============================================================================*\
  \Function FSTests_API
  \Description: #4. Run all xtvfs API tests
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 
	_out_   handle    - The handle to the file.
	_in_    FLASH     - if is equal 1 it mean to write to flash if not to disk
  \Returns: XTVFSSTATUS.
\*============================================================================*/
PUBFUNC XTVFSSTATUS FSTests_API(char *filename,xtvfsMode mode)
{
		XTVFSSTATUS fs;
		char FileNameTest[16];

		strcpy(FileNameTest,filename);
		fs=API42_OpenWriteRenameCloseDel(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		strcpy(FileNameTest,filename);
		fs=API42_OpenWriteSeekReadRenameCloseDel(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		strcpy(FileNameTest,filename);
		fs=API42_GetMaxOffset(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		strcpy(FileNameTest,filename);
		fs=API42_SetSize(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;		
		strcpy(FileNameTest,filename);
		fs=API42_GetSize(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;		
		strcpy(FileNameTest,filename);
		fs=API42_Truncate(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		strcpy(FileNameTest,filename);
		fs=API42_stat(FileNameTest,mode);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		strcpy(FileNameTest,filename);
		fs=API42_MkDirRmDir(FileNameTest);
		if(fs!=XTVFS_SUCCEED)
			return fs;	
		strcpy(FileNameTest,filename);
		fs=API42_GFirstGDone(mode,FileNameTest);
		if(fs!=XTVFS_SUCCEED)
			return fs;	
		strcpy(FileNameTest,filename);
		fs=API42_Enumerate(mode,FileNameTest);
		if(fs!=XTVFS_SUCCEED)
			return fs;	
		return XTVFS_SUCCEED;

}

/*============================================================================*\
  \Function API42_OpenWriteRenameCloseDel
  \Description: #1. Run basic xtvfs API tests Open Write Rename Close Delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_OpenWriteRenameCloseDel(char *filename,xtvfsMode mode)
{
	XTVFSSTATUS fs;
	char result_str[HARM_MSG_DATA_LEN];
	char temp[15];		
	xtvfsFile handleLocal;
	XDEBUG_DEFINE_FUNC(API42_OpenWriteRenameCloseDel)

	sprintf(result_str,"API42_OpenWriteRenameCloseDel  started path=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,10,NULL);
	if(fs!=PAGESIZE*10)
			return XTVFS_ERROR;
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(temp)-1]=48;
	temp[strlen(temp)]='\0';
	fs=FSTests_Rename(filename,temp, &handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
	strcpy(filename,temp);
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(filename,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/	
	fs=FSTests_DelFile(filename);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*--------------------------------*/			
	return fs;
}
/*============================================================================*\
  \Function API42_OpenWriteSeekReadRenameCloseDel
  \Description: #2. Run basic xtvfs API tests Open Write Seek Read Rename Close Delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/

XTVFSSTATUS API42_OpenWriteSeekReadRenameCloseDel(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	xtvfsFile handleLocal;
	
	XDEBUG_DEFINE_FUNC(API42_OpenWriteSeekReadRenameCloseDel)

	sprintf(result_str,"API42_OpenWriteSeekReadRenameCloseDel  started path=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,10,NULL);
	if(fs!=PAGESIZE*10)
			return XTVFS_ERROR;
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result2 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,9,1,NULL);
	sprintf(result_str,"Tomer!!!Read result2 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=PAGESIZE*9)
			return XTVFS_ERROR;
	
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=49;
	temp[strlen(filename)]='\0';
	fs=FSTests_Rename(filename,temp, &handleLocal);
	sprintf(result_str,"Tomer!!!Rename result2 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------CloseFile---------------------*/		
	fs=FSTests_CloseFile(temp,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/		
	fs=FSTests_DelFile(temp);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;

/*---------------------------------*/		

	return XTVFS_SUCCEED;

}

/*============================================================================*\
  \Function API42_GetMaxOffset
  \Description: #3. Run basic XTVFS api with GetMaxOffset functio
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GetMaxOffset(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
        XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;


	XDEBUG_DEFINE_FUNC(API42_GetMaxOffset)

	sprintf(result_str,"API42_GetMaxOffset  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,2,NULL);
	if(fs!=PAGESIZE*2)
		return XTVFS_ERROR;
/*------------SetMaxOffset---------------------*/
	/*XI64SetLong(&offset, 0, PAGESIZE*2);	
	fs=XTVFS_SetMaxOffset(handleLocal,&offset);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;*/
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result2 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result3 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=PAGESIZE*1)
			return XTVFS_ERROR;
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=50;
	//temp[strlen(filename)]='\0';
	fs=FSTests_Rename(filename,temp, &handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
/*------------GetMaxOffset---------------------*/
#ifdef OLD_XTVFS
	fs=XTVFS_GetMaxOffset(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE*2 )
		return XTVFS_ERROR;
#endif
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(temp,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/
	fs=FSTests_DelFile(temp);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
			
	return XTVFS_SUCCEED;					
}

/*============================================================================*\
  \Function API42_SetSize
  \Description: #3. Run basic XTVFS api with SetSize function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_SetSize(char *filename,xtvfsMode mode)
{
	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;


	XDEBUG_DEFINE_FUNC(API42_SetSize)	

	sprintf(result_str,"API42_SetSize  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,2,NULL);
	if(fs!=PAGESIZE*2)
		return XTVFS_ERROR;
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_SetSize(handleLocal,&offset);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result4 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result4 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=0)
			return XTVFS_ERROR;
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=51;
	temp[strlen(filename)]='\0';
	fs=FSTests_Rename(filename,temp, &handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
			
/*------------GetMaxOffset---------------------*/

	fs=XTVFS_GetMaxOffset(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetMaxOffset : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
#endif
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(temp,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/
	fs=FSTests_DelFile(temp);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
			
	return XTVFS_SUCCEED;

}

/*============================================================================*\
  \Function API42_GetSize
  \Description: #3. Run basic XTVFS api with API42 GetSize function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GetSize(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;
		
	XDEBUG_DEFINE_FUNC(API42_GetSize)	
	sprintf(result_str,"API42_GetSize  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,2,NULL);
	if(fs!=PAGESIZE*2)
		return XTVFS_ERROR;
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_SetSize(handleLocal,&offset);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result5 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result5 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=0)
			return XTVFS_ERROR;
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=52;
	temp[strlen(filename)]='\0';	
	fs=FSTests_Rename(filename,temp, &handleLocal);		
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
	sprintf(result_str,"Tomer!!!Rename5->>> old: %s  ",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	sprintf(result_str,"Tomer!!!Rename5->>> new: %s .",temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------GetSize---------------------*/
	fs=XTVFS_GetSize(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(temp,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/
	fs=FSTests_DelFile(temp);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
			
	return XTVFS_SUCCEED;

}

XTVFSSTATUS GetRealSize(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;
	
	XDEBUG_DEFINE_FUNC(GetRealSize)	

	sprintf(result_str,"API42_GetSize  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;

/*------------GetSize---------------------*/
	fs=XTVFS_GetSize(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;

			
	return XTVFS_SUCCEED;

}
/*============================================================================*\
  \Function API42_Truncate
  \Description: #3. Run basic XTVFS api with API42 Truncate function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_Truncate(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
        XULONG          sizeLow;
	xtvfsFile handleLocal;	
	
	XDEBUG_DEFINE_FUNC(API42_Truncate)

	sprintf(result_str,"API42_Truncate  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,2,NULL);
	if(fs!=PAGESIZE*2)
		return XTVFS_ERROR;
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_SetSize(handleLocal,&offset);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result6 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result6 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=0)
			return XTVFS_ERROR;
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(filename,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Truncate---------------------*/
#ifdef OLD_XTVFS
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_Truncate(filename,&offset);	
	XI64GetLong(&offset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!Truncate6 result : %lu  fs=%d.",sizeLow,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
#endif
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=53;
	temp[strlen(filename)]='\0';	
	fs=FSTests_Rename(filename,temp, &handleLocal);		
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
	sprintf(result_str,"Tomer!!!Rename6->>> old: %s new: %s  ",filename,temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
/*------------DelFile---------------------*/
	fs=FSTests_DelFile(temp);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
			
	return XTVFS_SUCCEED;

}

/*============================================================================*\
  \Function API42_stat
  \Description: #3. Run basic XTVFS api with API42 stat function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_stat(char *filename,xtvfsMode mode)
{	
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XTVFSFileStatus info;
	xtvfsFile handleLocal;
	
	XDEBUG_DEFINE_FUNC(API42_stat)	

	sprintf(result_str,"API42_stat  started Drive=%s!!!",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);		
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	fs=FSTests_OpenAndWrite(filename,PAGESIZE,2,NULL);
	if(fs!=PAGESIZE*2)
		return XTVFS_ERROR;
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_SetSize(handleLocal,&offset);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result7 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Read---------------------*/
	fs=FSTests_OpenAndRead(filename,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result7 : %d .",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(fs!=0)
			return XTVFS_ERROR;
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(filename,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Truncate---------------------*/
#ifdef OLD_XTVFS
	XI64SetLong(&offset, 0, PAGESIZE);	
	fs=XTVFS_Truncate(filename,&offset);	
	XI64GetLong(&offset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!Truncate7 result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
#endif
/*------------OpenFile---------------------*/
	fs=FSTests_OpenFile(filename,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Rename---------------------*/
	strcpy(temp,filename);
	temp[strlen(filename)-1]=54;
	temp[strlen(filename)]='\0';	
	fs=FSTests_Rename(filename,temp, &handleLocal);			
	sprintf(result_str,"Tomer!!!Rename7->>> old: %s  ",filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	sprintf(result_str,"Tomer!!!Rename7->>> new: %s .",temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
/*------------stat---------------------*/	
	fs=XTVFS_stat(temp, &info);	
	sprintf(result_str,"Tomer!!!stat7->>> result: %lu  XTVFSSTATUS=%d ",info.st_blocks,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(temp,&handleLocal);
	sprintf(result_str,"Tomer!!!CloseFile7->>>  XTVFSSTATUS=%d ",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------DelFile---------------------*/
	fs=FSTests_DelFile(temp);
	sprintf(result_str,"Tomer!!!DelFile7->>>  XTVFSSTATUS=%d ",fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
			
	return XTVFS_SUCCEED;

}

/*============================================================================*\
  \Function API42_MkDirRmDir
  \Description: #3. Run basic XTVFS api with API42 Mk Dir Rm Dir  function
  \Parameters:
	_in_	filename  - The file name to be created.	
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_MkDirRmDir(char *filename)
{
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	int b_dir;

	XDEBUG_DEFINE_FUNC(API42_MkDirRmDir)	

	sprintf(result_str,"API42_MkDirRmDir  started Drive=%c!!!",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------XTVFS_MkDir---------------------*/
	for (i=0;i<10;i++)
	{			
	
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_MkDir(path);
	    fs=XFS_IsDir(path,&b_dir); 			
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*------------XTVFS_RmDir---------------------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_RmDir(path);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*------------subdir---------------------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_MkDir(path);			
		sprintf(path,"%c:\\dir%c\\subdir%c",filename[0],(char)(48+i),(char)(48+i));
		fs=XTVFS_MkDir(path);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*-----------XTVFS_RmDir-subdir-------------*/
	for (i=0;i<10;i++)
	{						
		sprintf(path,"%c:\\dir%c\\subdir%c",filename[0],(char)(48+i),(char)(48+i));
		fs=XTVFS_RmDir(path);
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_RmDir(path);			
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}	
	return XTVFS_SUCCEED;

		
}

/*============================================================================*\
  \Function API42_GFirstGDone
  \Description: #3. Run basic XTVFS api with API42 GFirst GDone
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GFirstGDone(xtvfsMode mode,char* filename)
{
	xtvfsStatusObject statobj;
	char path[50];
	char path2[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	int b_dir;		
	xtvfsFile handleLocal;
	
	XDEBUG_DEFINE_FUNC(API42_GFirstGDone)	

	sprintf(result_str,"API42_GFirstGDone  started Drive=%c!!!",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*--------XTVFS_MkDir------------*/
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));		
		fs=XTVFS_MkDir(path);		
	    fs=XFS_IsDir(path,&b_dir); 
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*--------XTVFS_GFirst------------*/
	//strcpy(path2,"*.*");	
	sprintf(path2,"%c:\\*.*",filename[0]);
	fs = XTVFS_GFirst(&statobj, path2); 
	/*sprintf(result_str,"XTVFS_GFirst FileName = %s .",statobj.fname);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
		return (fs);
	}
	
/*--------XTVFS_GDone------------*/
	fs = XTVFS_GDone(&statobj);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
		return (fs);
	}
/*--------XTVFS_RmDir------------*/

	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_RmDir(path);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*--------XTVFS_GDone-subdir----------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_MkDir(path);		
		sprintf(path2,"%c:\\dir%c\\subdir%c",filename[0],(char)(48+i),(char)(48+i));
		fs=XTVFS_MkDir(path2);
		sprintf(result_str,"%s\\%c",path2,(char)(48+i));
		fs=FSTests_OpenFile(result_str,&handleLocal,mode);
		strcat(path2,"\\*.*");
		fs = XTVFS_GFirst(&statobj, path2);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path2); /* 11302 - Err rem dir */ 
			return (fs);
		}
		fs=FSTests_CloseFile(result_str,&handleLocal);
		fs=FSTests_DelFile(result_str);
		fs = XTVFS_GDone(&statobj);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path2); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	
/*--------XTVFS_RmDir-subdir-----------*/
	for (i=0;i<10;i++)
	{						
		sprintf(path,"%c:\\dir%c\\subdir%c",filename[0],(char)(48+i),(char)(48+i));
		fs=XTVFS_RmDir(path);
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_RmDir(path);			
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	return XTVFS_SUCCEED;

		
}



/*============================================================================*\
  \Function DeleteFiles0
  \Description: This callback function for test that delete file from the flash device
  \Parameters:
	_in_	path      - The path for the  file name to be deleted.
	_in_	pstat	  - The obj  that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
static int DeleteFiles0(char *path,xtvfsStatusObject *pstat)
{
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;
	char ret[15];
	XDEBUG_DEFINE_FUNC(DeleteFiles0)

	strcpy(ret,pstat->filename);	
	ret[strlen(ret)]='\0';	
	/*sprintf(result_str,"Tomer!!!ret: %s  ",ret);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
	XDEBUG_HIGH_REPORT_1(0u,"DeleteFiles0 ret= %s",ret);
	if(strcmp(ret,"TEST")==0)
	{
		sprintf(result_str,"Tomer!!!Delete file: %s  ",pstat->filename);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		//fs=pc_unlink(pstat->filename,ILLEGAL_CONTEXT);
		fs=pc_unlink(path,ILLEGAL_CONTEXT);
		
	}
	
	return 0;
}

/*============================================================================*\
  \Function API42_Enumerate
  \Description: check API42 Enumerate
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_Enumerate(xtvfsMode mode,char* filename)
{

	XI64 DirSize;
	xtvfsStatusObject statobj;
	char path[50];
	char path2[50];
	char path3[50];
	char FileNameTest[15]; 
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	int b_dir;	
	xtvfsFile handleLocal;
	
	XDEBUG_DEFINE_FUNC(API42_Enumerate)
	//delay=X_NDS_OS_Time_Tick_Per_Sec();
	sprintf(result_str,"API42_Enumerate  started Drive=%c!!!",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	//XDEBUG_HIGH_REPORT_1(0u,"API42_Enumerate %s",filename);
/*--------XTVFS_MkDir------------*/
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));		
		fs=XTVFS_MkDir(path);		
	    fs=XFS_IsDir(path,&b_dir); 		
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	

/*----XTVFS_GetDirSize----------*/
	path3[0]=filename[0];
	path3[1]=':';
	path3[2]='\0';

	fs =XTVFS_GetDirSize(path3, &DirSize); 
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path2); /* 11302 - Err rem dir */ 
		return (fs);
	}
	

/*------XTVFS_Enumerate------------*/	
	strcpy(FileNameTest,path3);
	strcpy(FileNameTest+2,"\\test");
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,mode);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
	fs=FSTests_CloseFile(FileNameTest,&handleLocal);	
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;	
	fs =XTVFS_Enumerate(path3, XTVFS_MATCH_FILES, "*",99,DeleteFiles0);	
/*--------XTVFS_GFirst------------*/
	sprintf(path2,"%s\\%s",path3,"*.*");		
	fs = XTVFS_GFirst(&statobj, path2); 	
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
		return (fs);
	}

/*------XTVFS_GNext------------*/	
	while(!XTVFS_GNext(&statobj)){}//go over all file in the folder
			
	fs = XTVFS_GDone(&statobj);
/*--------XTVFS_RmDir------------*/

	for (i=0;i<10;i++)
	{					
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));
		fs=XTVFS_RmDir(path);				
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
		
	}
	sprintf(path,"API42_Enumerate Last dir %c:\\dir%c",filename[0],(char)(48+i));
	//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	return XTVFS_SUCCEED;		
}

/*===========================Save_ROOT_DIR_CP0_Size=================================================*/
XTVFSSTATUS Save_ROOT_DIR_CP0_Size(char *filename,xtvfsMode mode)
{
	xtvfsFile handleLocal;
	XI64 place64;
	XI64 offset;	
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64 DirSize;
	XTVFSSTATUS fs;
	xtvfsStatusObject statobj;
	char path2[50];
	char path3[50];
	char data[15];
	char buffer[11];
	char result_str[HARM_MSG_DATA_LEN];

	XDEBUG_DEFINE_FUNC(Save_ROOT_DIR_CP0_Size)	

	path3[0]=filename[0];
	path3[1]=':';
	path3[2]='\0';
	strcpy(data,"DATA_OLD");
	/*--------XTVFS_GFirst------------*/
	sprintf(path2,"%s\\%s",path3,"*.*");		
	fs = XTVFS_GFirst(&statobj, path2); 	
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path2); /* 11302 - Err rem dir */ 
		return (fs);
	}

///*------XTVFS_GNext------------*/	
//	while(!XTVFS_GNext(&statobj))//find the ROOT_DIR.CP0
//	{

		sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %s ",statobj.filename);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		if(!(strcmp(statobj.filename,"ROOT_DIR.CP0")))
		{
			DirSize=statobj.fsize;
			XI64GetLong(&DirSize, &sizeHigh, &sizeLow);
			fs=FSTests_OpenFile(data,&handleLocal,mode);
			if(fs!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			sprintf(buffer,"%lu",sizeLow);			
			XTVFS_Write(handleLocal,buffer,strlen(buffer)+1,0);			
			sprintf(result_str,"XTVFS_Write ROOT_DIR.CP0 size= %s ",buffer);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			//break;
		}
//	}			
	fs = XTVFS_GDone(&statobj);
	XI64SetLong(&offset, 0, 0);
	fs=XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
	XTVFS_Read(handleLocal,buffer,sizeof(buffer));
	sscanf (buffer,"%lu",&sizeLow);
	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %lu \n",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
        	return (fs);
}
XTVFSSTATUS Read_ROOT_DIR_CP0_Size(char *filename,xtvfsMode mode)
{
	xtvfsFile handleLocal;
	XI64 place64;
	XI64 offset;	
    XULONG          sizeLow;
	XTVFSSTATUS fs;
	char path3[50];
	char data[15];
	char buffer[11];
	char result_str[HARM_MSG_DATA_LEN];

	XDEBUG_DEFINE_FUNC(Read_ROOT_DIR_CP0_Size)	

	path3[0]=filename[0];
	path3[1]=':';
	path3[2]='\0';
	strcpy(data,"DATA_OLD");
	XI64SetLong(&offset, 0, 0);
	fs=FSTests_OpenFile(data,&handleLocal,mode);
	fs=XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
	XTVFS_Read(handleLocal,buffer,sizeof(buffer));	
	sscanf (buffer,"%lu",&sizeLow);
	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %lu   \n",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
        return fs;

}
#endif
/*===========================Fill_1000_Folders_InFlash=================================================*/
XTVFSSTATUS Fill_1000_Folders_InFlash(char *filename)
{
		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i,j,k,l,m;
	XTVFSSTATUS fs;
	int b_dir;

	XDEBUG_DEFINE_FUNC(Fill_1000_Folders_InFlash)	

	i=0;
	m=0;
	sprintf(result_str,"start Fill_1000_Folders_InFlash  Drive %c ",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));		
		fs=XTVFS_MkDir(path);		
	    fs=XFS_IsDir(path,&b_dir); 	
		
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
	}
	//XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\dir%c%c",filename[0],(char)(48+j),(char)(48+k));		
		fs=XTVFS_MkDir(path);		
	    fs=XFS_IsDir(path,&b_dir); 		
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
		k++;
		if(k%10==0)
		{
			k=0;
			j++;
		}
	}
	//XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	l=0;
	for (i=100;i<1000;i++)	
	{		
		//sprintf(result_str,"%c:\\%c%c%c",Drive,(char)(48+j),(char)(48+k),(char)(48+l));		
		sprintf(path,"%c:\\dir%c%c",filename[0],(char)(48+j),(char)(48+k));
		sprintf(path,"%s%c",path,(char)(48+l));
		fs=XTVFS_MkDir(path);		
	    fs=XFS_IsDir(path,&b_dir); 		
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"ERROR in %s",path);		
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			return (fs);
		}
		l++;
		if(l%10==0)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			l=0;
			k++;
			/*m=1;*/
		}
		if(k%10==0 && l%10==0)
		{
			l=0;
			k=0;
			j++;
		}
	}
	
	sprintf(result_str,"stoped Fill_1000_Folders_InFlash Drive= %c path =%s ",filename[0],path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	return XTVFS_SUCCEED;		
}
XTVFSSTATUS Fill_1000_Files(char *filename,xtvfsMode mode)
{
	xtvfsFile handleLocal;		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i,j,k,l,m;
	XTVFSSTATUS fs;

	XDEBUG_DEFINE_FUNC(Fill_1000_Files)	

	i=0;
	m=0;
	sprintf(result_str,"start Fill_1000_Files  Drive %c ",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\d%c",filename[0],(char)(48+i));		
		fs=FSTests_OpenFile(path,&handleLocal,mode);			
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
		fs=FSTests_CloseFile(path,&handleLocal);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\d%c%c",filename[0],(char)(48+j),(char)(48+k));		
		fs=FSTests_OpenFile(path,&handleLocal,mode);	
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
		fs=FSTests_CloseFile(path,&handleLocal);
		k++;
		if(k%10==0)
		{
			k=0;
			j++;
		}
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	l=0;
	for (i=100;i<1000;i++)	
	{		
		//sprintf(result_str,"%c:\\%c%c%c",Drive,(char)(48+j),(char)(48+k),(char)(48+l));		
		sprintf(path,"%c:\\d%c%c",filename[0],(char)(48+j),(char)(48+k));
		sprintf(path,"%s%c",path,(char)(48+l));
		fs=FSTests_OpenFile(path,&handleLocal,mode);	 		
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"ERROR in %s",path);		
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			return (fs);
		}
		fs=FSTests_CloseFile(path,&handleLocal);
		l++;
		if(l%10==0)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			l=0;
			k++;
			/*m=1;*/
		}
		if(k%10==0 && l%10==0)
		{
			l=0;
			k=0;
			j++;
		}
	}
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\di%c%c",filename[0],(char)(48+j),(char)(48+k));		
		fs=FSTests_OpenFile(path,&handleLocal,mode);	
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
			return (fs);
		}
		k++;
		if(k%10==0)
		{
			k=0;
			j++;
		}
		fs=FSTests_CloseFile(path,&handleLocal);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);

	sprintf(result_str,"stoped Fill_1000_Files Drive= %c path =%s ",filename[0],path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	return XTVFS_SUCCEED;		
}
/*===========================Investigate FileName and set the parameters================================*/
/*This function Investigate  FileName with full path name and set the parameters */
void InvestigateFileName(char *filename,int *delay,int *size,int *times)
{
	char result_str[HARM_MSG_DATA_LEN];

	XDEBUG_DEFINE_FUNC(InvestigateFileName)	

	*delay=X_NDS_OS_Time_Tick_Per_Sec();
	if(strlen(filename)>0)
	{		
		if(filename[3]=='1')		
			*size=PAGESIZE/4;//half kb					
		else if(filename[3]=='2')		
			*size=PAGESIZE/2;//1 kb		
		else if(filename[3]=='3')		
			*size=PAGESIZE;  //2kb
		else if(filename[3]=='4')
			*size=1000;		 //1000 bytes
		else if(filename[3]=='5')		
			*size=2000;		 //2000 bytes
		else if(filename[3]=='6')		
			*size=4096;		 //4kb
		else
			*size=PAGESIZE;  //2kb
	}
	if(strlen(filename)>1)
	{		
		if(filename[4]<='9'&&(filename[4]!='0'))
			*delay=*delay/(filename[4]-'0');
		else
			*delay=0;		
	}
	if(strlen(filename)>2)
	{		
		if(filename[5]=='1')					
			*times=MB/(*size);
		else if(filename[5]=='2')
			*times=2*MB/(*size);
		else if(filename[5]=='3')
			*times=3*MB/(*size);
		else if(filename[5]=='4')
			*times=4*MB/(*size);
		else
			*times=(MB*5-(5*CLUSTER_SIZE))/(*size);		
	}
	if(strlen(filename)>3)
		*delay=0;
	sprintf(result_str,"filename=%s delay=%d size=%d times=%d",filename,*delay,*size,*times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
}

XTVFSSTATUS writeToDevice_X_Times(char *filename,int times,int delay,int size)
{
	char result_str[HARM_MSG_DATA_LEN];
	int fs;
	int i;
	int BytesSiezeThatRead;

	XDEBUG_DEFINE_FUNC(writeToDevice_X_Times)	

	BytesSiezeThatRead=0;
	for (i=0;i<times;i++)
	{
		sprintf(result_str,"write buffer num: %d finished",i);
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		X_NDS_OS_Time_Delay(delay);
		/*if(i==(times-1)) 
			size=size-4;*/
		fs=FSTests_OpenAndWrite(filename,size,1,NULL);
		if(fs!=size )
		{						
			sprintf(result_str,"ERROR when write %d Bytes i=%d fs=%d ",((i)*size)+(int)fs,i,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return XTVFS_ERROR;
		}
		
		/*if(filename[3]=='X')
		{
			XI64SetLong(&offset, 0, i*size);
			fs=FSTests_OpenAndSeek(filename,&offset,XFS_SEEK_MODE_SET, &result);
			X_NDS_OS_Time_Delay((X_NDS_OS_Time_Tick_Per_Sec())/10);
			fs=FSTests_Read_And_compare(handleLocal,size,1,1,NULL);		
			if(fs!=size)
			{			
				sprintf(result_str,"ERROR when Read %d Bytes i=%d fs=%d handleLocal=%d",((i-1)*size)+(int)fs,i,fs,handleLocal);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				return XTVFS_ERROR;
			}
		}		*/
	}
	sprintf(result_str,"Last Write Fill_5_MB_InFlash %s Bytes=%d ",filename,i*size);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;
}
XTVFSSTATUS fillingDeviceTest(xtvfsMode mode,char *filename)
{
	char result_str[HARM_MSG_DATA_LEN];
	int times;
	int delay;
	int size;
	int i,j;	
	XDEBUG_DEFINE_FUNC(fillingDeviceTest)	
	xtvfsFile handleLocal;
	XTVFSSTATUS fs;	
	
	filename[4]='0';
	filename[6]='\0';

	for(i=1;i<=5;i++)
	{
		filename[3]='0'+i;
		for(j=1;j<=5;j++)
		{
			filename[5]='0'+j;
			/*------------OpenFile------------------*/
			fs=FSTests_OpenFile(filename,&handleLocal,mode);
			sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s handleLocal =%d delay=%d!!!",filename,handleLocal,delay);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			if(fs!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			InvestigateFileName(filename,&delay,&size,&times);
			writeToDevice_X_Times(filename,times,delay,size);
			/*------------CloseFile---------------------*/
			fs=FSTests_CloseFile(filename,&handleLocal);
			if(fs!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			/*------------DelFile---------------------*/	
			fs=FSTests_DelFile(filename);
			if(fs!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			/*--------------------------------*/
		}
	}
	return XTVFS_SUCCEED;
}
///*===========================Fill 5MB or over to Flash/Disk================================*/
///*This function open one file and fill it 5MB */
//PUBFUNC XTVFSSTATUS Fill_5_MB_InFlash(xtvfsMode mode)
//{			
//	char result_str[HARM_MSG_DATA_LEN];
//	XTVFSSTATUS fs;	
//	int times;
//	xtvfsFile handleLocal;
//	int delay;
//	int size;
//	size=PAGESIZE;	
//	XI64 offset;
//	XI64 place64;
//	XDEBUG_DEFINE_FUNC(Fill_5_MB_InFlash);	
//	InvestigateFileName(FileNameTest,&delay,&size,&times);
//	if(FileNameTest[4]=='X')
//		delay=0;	
//	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s  times=%d!!!",FileNameTest,times);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//	
///*------------OpenFile------------------*/
//	fs=FSTests_OpenFile(FileNameTest,&handleLocal,mode);
//	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s handleLocal =%d delay=%d!!!",FileNameTest,handleLocal,delay);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//	if(fs!=XTVFS_SUCCEED)
//			return XTVFS_ERROR;
///*------------Write---------------------*/
//	XI64SetLong(&offset, 0, 0);
//	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
//	sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//	
//	fs=writeToDevice_X_Times(FileNameTest,times,delay,size);
//	if(fs!=XTVFS_SUCCEED)
//		return XTVFS_ERROR;
//	
//	fs=FSTests_CloseFile(FileNameTest,&handleLocal);
//	if(fs!=XTVFS_SUCCEED)
//			return XTVFS_ERROR;
//	return XTVFS_SUCCEED;		
//}
/*===========================Read 5MB or over from Flash/Disk================================*/
XTVFSSTATUS readFromDevice_X_Times(xtvfsFile handleLocal,int times,int delay,int size)
{
	char result_str[HARM_MSG_DATA_LEN];
	int fs;
	int i;
	int BytesSiezeThatRead;

	XDEBUG_DEFINE_FUNC(readFromDevice_X_Times)	

	BytesSiezeThatRead=0;
	for (i=1;i<=times;i++)
	{
		X_NDS_OS_Time_Delay(delay);		
		fs=FSTests_Read_And_compare(handleLocal,size,1,1,NULL);	
		BytesSiezeThatRead=BytesSiezeThatRead+fs;
		if(fs!=size)
		{		
			
			sprintf(result_str,"ERROR when Read %d Bytes i=%d fs=%d handleLocal=%d",((i-1)*size)+(int)fs,i,fs,handleLocal);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;
		}
		sprintf(result_str,"Read buffer num: %d finished",i);
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		/*if(i%100==0)
		{
			sprintf(result_str,"Read %d Bytes i=%d fs=%d handleLocal=%d",(i*size)+fs,i,fs,handleLocal);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		}*/
		
	}
	sprintf(result_str,"Last Read_5_MB_InFlash BytesSiezeThatRead= %d ",BytesSiezeThatRead);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;
}
///*============================================================================*\
//  \Function Read_5_MB_InFlash
//  \Description: This function open data file and fill it 5MB.
//  \Parameters:
//	_in_	filename	- The file name to be read from.
//	_out_	handle		- The file identifier.
//  \Returns: XTVFSSTATUS.
//\*============================================================================*/
//XTVFSSTATUS Read_5_MB_InFlash(xtvfsMode mode)
//{
//	int times;
//	int delay;
//	int size;	
//	char result_str[HARM_MSG_DATA_LEN];
//	int i;
//	XTVFSSTATUS fs;
//	XI64 offset;
//	XI64 place64;
//	xtvfsFile handleLocal;	
//
//	XDEBUG_DEFINE_FUNC(Read_5_MB_InFlash);	
//
//	size=PAGESIZE;
//	InvestigateFileName(FileNameTest,&delay,&size,&times);
//	if(!(strcmp(FileNameTest,"B:\\XXXX")))
//		delay=(X_NDS_OS_Time_Tick_Per_Sec())/15;
//		
///*------------OpenFile------------------*/
//	fs=FSTests_OpenFile(FileNameTest,&handleLocal,mode);
//	sprintf(result_str,"Read 5MB from Flash  started Drive=%s  open handleLocal=%d delay=%d size=%d times=%d!!!",FileNameTest,handleLocal,delay,size,times);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//	if(fs!=XTVFS_SUCCEED)
//			return fs;
///*------------Read---------------------*/
//	XI64SetLong(&offset, 0, 0);
//	if(strlen(FileNameTest)>3)
//	{
//		if(FileNameTest[3]<='9')
//		{
//			for(i=0;i<FileNameTest[3]-'0';i++)
//			{
//				fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
//				sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
//				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//				
//				fs=readFromDevice_X_Times(handleLocal,times,delay,size);
//				if(fs!=XTVFS_SUCCEED)
//					return fs;								
//			}
//		}
//		else
//		{
//			fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
//			sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
//			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//			fs=readFromDevice_X_Times(handleLocal,times,delay,size);
//			if(fs!=XTVFS_SUCCEED)
//				return fs;
//		}
//	}
//	else
//	{
//		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
//		sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
//		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//		fs=readFromDevice_X_Times(handleLocal,times,delay,size);
//		if(fs!=XTVFS_SUCCEED)
//			return fs;
//	}
//	fs=FSTests_CloseFile(FileNameTest,&handleLocal);
//	if(fs!=XTVFS_SUCCEED)
//		return XTVFS_ERROR;
//	return XTVFS_SUCCEED;		
//}


/*============================================================================*/
XTVFSSTATUS FSTests_FLASH_Sanity21(XFS_CHECK_MODE mode)
{
	XFS_CHECK_RESULT result;
	XTVFSSTATUS fs;
	char Ppath[3];
	char result_str[HARM_MSG_DATA_LEN];	

	XDEBUG_DEFINE_FUNC(FSTests_FLASH_Sanity21)

	Ppath[0]=drive;
	Ppath[1]=':';
	Ppath[2]='\0';	
	fs=XTVFS_CheckFileSystem (Ppath,  mode,  &result);
	sprintf(result_str,"XTVFS_CheckFileSystem  XFS_CHECK_RESULT = %d .",result);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return (fs);
}
/*============================================================================*\
  \Function FSTests_Read_And_compare
  \Description: #7 . Reading from a file with out to check if it open and compare its content 
  \Parameters:
	_in_	filename	- The file name to be read.
	_in_	numbytes	- The number of bytes to be read.
	_in_	numofreads	- The number of units to be read.
	_in_	compare		- Checks the context that been read.
	_in_	whichBuffer	- Currently is a NULL.
  \Returns: Long.
\*============================================================================*/
unsigned long FSTests_Read_And_compare(xtvfsFile handle,int numbytes,int numofreads,int compare,char *whichBuffer)
{
	char *file;
	char res_str[255];
	XTVFSSTATUS fs;
	int readnumbytes,i,j;
	unsigned long place = 0;
	//xtvfsFile handle;
	XI64 place64,offset;
	long dummy;
	unsigned long sum_of_reads=0;

	//FileIsOpen(filename,&handle);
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
						//return 0xffffffff;/*failure*/
					}
				}
			}
	}

	return sum_of_reads;
} 
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
static void XDEBUG_UNIT_TEST_OverwriteFlash()
{	
	char result_str[HARM_MSG_DATA_LEN];
	char buf[512];
	int i = 0;
	XDEBUG_DEFINE_FUNC(XDEBUG_UNIT_TEST_OverwriteFlash)	
	memset(buf, 0xff, sizeof(buf));

	for (i = 0; i <10240; i++)
		XHddLowWrite(1,  i, buf, 1);

	sprintf(result_str,"XDEBUG_UNIT_TEST_OverwriteFlash");
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	//		ResetSTB();
}
#endif
XTVFSSTATUS Read_4_KB()
{	
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	int delay;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	

	XDEBUG_DEFINE_FUNC(Read_4_KB)	

	delay=X_NDS_OS_Time_Tick_Per_Sec();
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Open file name =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	XI64SetLong(&offset, 0, 0);
	for(i=0;i<1000;i++)
	{
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
		fs=FSTests_Read_And_compare(handleLocal,4*KB,1,1,NULL);			
		if(fs!=4*KB)
		{
			sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;		
		}
		X_NDS_OS_Time_Delay(delay/5);
	}			
	
	return XTVFS_SUCCEED;		
}
PUBFUNC XTVFSSTATUS Fill_4_KB()
{
	XI64 place64;
	char result_str[HARM_MSG_DATA_LEN];
	static int i=0;
	XTVFSSTATUS fs;	
	int times;
	xtvfsFile handleLocal;
	int delay;
	int size=PAGESIZE;	
	XI64 offset;
	
	XDEBUG_DEFINE_FUNC(Fill_4_KB)	

	sprintf(result_str,"Fill_4_KB  started Drive=%s  times=%d!!!",FileNameTest,times);		
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s handleLocal =%d delay=%d!!!",FileNameTest,handleLocal,delay);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	for (i=0;i<1000;i++)
	{
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);				
		fs=FSTests_OpenAndWrite(FileNameTest,4*KB,1,NULL);
		if(fs!=4*KB)
		{						
			sprintf(result_str,"ERROR when write the 4Kb times =%d the error fs=%d ",i,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return XTVFS_ERROR;
		}
				
	}
}
XTVFSSTATUS Read_4_KB_From_32_MB_File_Size()
{	
	int delay;
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	

	XDEBUG_DEFINE_FUNC(Read_4_KB_From_32_MB_File_Size)	

	delay=X_NDS_OS_Time_Tick_Per_Sec();
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Open file name =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	XI64SetLong(&offset, 0, 0);
	for(i=0;i<8192;i++)
	{
		XI64SetLong(&offset, 0, 4*KB*i);
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
		fs=FSTests_Read_And_compare(handleLocal,4*KB,1,1,NULL);			
		if(fs!=4*KB)
		{
			sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;		
		}
		X_NDS_OS_Time_Delay(delay/12);
	}			

	sprintf(result_str,"Finished to Read i =%d  fs=%d ",i,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;		
}
PUBFUNC XTVFSSTATUS Fill_4_KB_From_32_MB_FileSize()
{
	XI64 place64;
	char result_str[HARM_MSG_DATA_LEN];
	static int i=0;
	XTVFSSTATUS fs;	
	xtvfsFile handleLocal;
	int delay;
	int size=PAGESIZE;	
	XI64 offset;
	XDEBUG_DEFINE_FUNC(Fill_4_KB_From_32_MB_FileSize)	
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	sprintf(result_str,"Fill_4_KB_From_32_MB_FileSize  started Drive=%s handleLocal =%d delay=%d!!!",FileNameTest,handleLocal,delay);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	XI64SetLong(&offset, 0, 0);
	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	for (i=0;i<8192;i++)
	{
						
		fs=FSTests_OpenAndWrite(FileNameTest,4*KB,1,NULL);
		if(fs!=4*KB)
		{						
			sprintf(result_str,"ERROR when write the 4Kb times =%d the error fs=%d ",i,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;
		}
				
	}
	sprintf(result_str,"Finished to write i =%d  fs=%d ",i,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;
}

XTVFSSTATUS ReadAndJumpFrom_32_MB_File_Size()
{	
	int startIndex;
	int endIndex;
	int index;
	int delay;
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	static xtvfsFile handleLocal=-1;	

	XDEBUG_DEFINE_FUNC(ReadAndJumpFrom_32_MB_File_Size)	

	strcpy(FileNameTest,"A:\\XXX");
	startIndex=-1;
	endIndex=8192;
	delay=X_NDS_OS_Time_Tick_Per_Sec();
/*------------OpenFile------------------*/
	if(handleLocal<5)
	{
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
	}
/*------------Read---------------------*/
	sprintf(result_str,"ReadAndJumpFrom_32_MB_File_Size =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	XI64SetLong(&offset, 0, 0);
	for(i=0;i<8192;i++)
	{
		if(i%2==0)
		{
			startIndex++;
			index=startIndex;
		}
		else
		{
			endIndex--;
			index=endIndex;
		}
		
			
		XI64SetLong(&offset, 0, 4*KB*index);
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		
		X_NDS_OS_Time_Delay(delay/15);
		fs=FSTests_Read_And_compare(handleLocal,4*KB,1,1,NULL);			
		if(fs!=4*KB)
		{
			sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;		
		}
		/*Double Read*/
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		
		X_NDS_OS_Time_Delay(delay/15);
		fs=FSTests_Read_And_compare(handleLocal,4*KB,1,1,NULL);			
		if(fs!=4*KB)
		{
			sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;		
		}
		
	}			
	startIndex=-1;
	endIndex=8192;

	sprintf(result_str,"Finished to Read i =%d  fs=%d ",i,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;		
}
PUBFUNC XTVFSSTATUS fillAndJumpIn_32_MB_File_Size()
{
	char statBuff0[131088];
	int startIndex;
	int endIndex;
	int index;
	XI64 place64;
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	int j;
	XTVFSSTATUS fs;	
	char *tempbuf;
	int delay;
	XLONG           sizeHigh;
    XULONG          sizeLow;	
	long unitsize;
	XI64 offset;							
	XI64		maxOffset;
	static xtvfsFile handleLocal=-1;

	XDEBUG_DEFINE_FUNC(fillAndJumpIn_32_MB_File_Size)	
	startIndex=-1;
	endIndex=8192;
	index=0;
	unitsize=4096;
/*------------OpenFile------------------*/
	if(handleLocal<5)
	{
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	sprintf(result_str,"fillAndJumpIn_32_MB_File_Size  started Drive=%s handleLocal =%d delay=%d!!!",FileNameTest,handleLocal,delay);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
	}
/*------------Write---------------------*/
	
	for (i=0;i<8192;i++)
	{
		if(i%2==0)
		{
			startIndex++;
			if(i==8190)
			{
				sprintf(result_str,"SUM BYTES FROM START BEFORE WROTE =%d ",startIndex*4096);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			}						
			
			index=startIndex;
		}
		else
		{
			endIndex--;
			if(i==8191)
			{
				sprintf(result_str,"SUM BYTES FROM END =%d ",endIndex*4096);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				if(((endIndex*4096)-(startIndex*4096))!=4096)
				{
					sprintf(result_str,"ERROR not =%d ",4096);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return XTVFS_ERROR;
				}

			}
			
			index=endIndex;
		}
		XI64SetLong(&offset, 0, 4*KB*index);
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);				
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"!!!!!!!!!!!!TOMER!!!!!!!SEEK FAILED!!!!! =%d \n",fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return XTVFS_ERROR;
		}
		XI64GetLong(&place64, &sizeHigh, &sizeLow);
		if(sizeLow > 33554432)
		{	
			sprintf(result_str,"!!!!!!!!!!!!TOMER!!!!!!!!ERROR!!!!!sizeLow =%s \n",XI64ToChar(&place64));
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return XTVFS_ERROR;

		}
		if(tempbuf == NULL)
        tempbuf = statBuff0;

		tempbuf[0]=(char)47;

		for (j=1;j<unitsize;j++)
			tempbuf[j]=(char) ((j&0x3f)+48);



		fs=XTVFS_Write(handleLocal,tempbuf,(int)unitsize,0);
		/*fs=FSTests_OpenAndWrite(FileNameTest,4*KB,1,NULL);*/
		if(fs!=4*KB)
		{						
			sprintf(result_str,"ERROR when write the 4Kb times =%d the error fs=%d ",i,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			return fs;
		}
		fs=XTVFS_GetSize(handleLocal,&maxOffset);
		XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
		sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		/*if(sizeLow != (i+1)*4096 )
			return XTVFS_ERROR;*/
				
	}
	/*------------GetSize---------------------*/
	fs=XTVFS_GetSize(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != 33554432 || fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
		
	/*--------------------------------*/
	sprintf(result_str,"Finished to write i =%d  fs=%d ",i,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);


	return XTVFS_SUCCEED;
}
static char tempbufBuffer2[BYTES_TO_WRITE + 63u];
XTVFSSTATUS Read_32_MB_File_Size()
{	
	char temp[17];
	char *tempbuf;
	int startIndex;
	int endIndex;
	int delay;
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	int j;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	

	XDEBUG_DEFINE_FUNC(Read_32_MB_File_Size)	

	tempbuf=(void *)(((((unsigned long)tempbufBuffer2) / 64)+1)*64);
	startIndex=-1;
	endIndex=8192;
	delay=X_NDS_OS_Time_Tick_Per_Sec();
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Read_32_MB_File_Size =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	XI64SetLong(&offset, 0, 0);	
	
	sprintf(result_str,"Seek INDEX=%d fs=%d",0,fs);
    XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	while(1)
	{
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		for(i=0;i<8192;i++)
		{
							
			/*fs=FSTests_Read_And_compare(handleLocal,4*KB,1,1,NULL);*/	
			fs=XTVFS_Read(handleLocal,tempbuf,4096);
			if(fs!=4*KB)
			{
				sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				return fs;		
			}
			if(memcmp(bufferIdsArray0[i],tempbuf,16)!=0)
			{
				memcpy(temp,tempbuf,16);
				sprintf(result_str,"ERROR IN ID COMPARE instead of %s there is %s",bufferIdsArray0[i],temp);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				return XTVFS_ERROR;
			}
			for (j=16;j<4096;j++)
			{	
				if((unsigned)tempbuf[j]!=(unsigned)((j&0x3f)+48))
				{				
					sprintf(result_str,"After %d bytes, read : %c instead of : %c.\n",j,(char)tempbuf[j],(char)((j&0x3f)+48));
					FSSecErrmsgHandler(INDX_03_READ_FILE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, result_str); /* 10702 - Err during compare */ 
					return 0xffffffff;/*failure*/				
				}
			}
			//X_NDS_OS_Time_Delay(delay/15);
		}
		sprintf(result_str,"Finished Read_32_MB_File_Size i =%d  fs=%d ",i,fs);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}

	sprintf(result_str,"Finished to Read i =%d  fs=%d ",i,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	return XTVFS_SUCCEED;		
}



long FSTests_Write_With_Buffer_IDs()
{
	char *tempbuf;
	char result_str[HARM_MSG_DATA_LEN];
	xtvfsFile handleLocal;
	XTVFSSTATUS fs;
	long writtennumbytes;
	long i;
	long j;
	long k;
	long m;
	long n;
	XI64 offset;
	XI64 place64;
	
	XDEBUG_DEFINE_FUNC(FSTests_Write_With_Buffer_IDs)	

	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);

	tempbuf=(void *)(((((unsigned long)tempbufBuffer1) / 64)+1)*64);
	sprintf(result_str,"tempbuf=0x%X",tempbuf);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

//	m=8191;
	while(1)
	{
		XI64SetLong(&offset, 0, 0);	
		XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		for(i=0;i<NUMBER_OF_WRITES;i++)
		{		
//		k=4;

			for (j=0; j<4; j++) 
			{	

				k=pow(10,j);
				m=((int)NUMBER_OF_WRITES-i)/k;
				n=m%10;
				tempbuf[j] ='0'+n;
			//tempbuf[j+4] = '0' + ((NUMBER_OF_WRITES-i)/(pow(10,j)) % 10); /* base 10 */
			//char[j]=(i >> 8*j) & 0x000000FF; /* base 16 */			
			}	
			for (j=0; j<4; j++) 
			{	
			k=pow(10,j);
			m=i/k;
			n=m%10;
			tempbuf[j+4] ='0'+n;
			//tempbuf[j] = (i/(10^j))%10 + 48; /* base 10 */
			//char[j]=(i >> 8*j) & 0x000000FF; /* base 16 */			
		//XDEBUG_FLD_LOG_4_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "j=%d, i=%d, tb[j]=%d, 10^j = %d",j,i,tempbuf[j], 10^j); 
			}
			

			memcpy(tempbuf+8,tempbuf,8);
			/*memcpy(bufferIdsArray[i],tempbuf,16);
			bufferIdsArray[i][16]='\0';
			sprintf(result_str,"IDs=%s time = %lu",bufferIdsArray[i],X_NDS_OS_Get_Time_In_Ticks());
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/

			for (j=16;j<(int)BYTES_TO_WRITE;j++)
			{
			tempbuf[j]=(char) ((j & 0x3f)+'0'); 
			}


		/*First++;
		if(First==10)
		{
			First=0;
			Second++;
			if(Second==10)
			{
				Second=0;
				Third++;
				if(Third==10)
				{
					Third=0;
					Fourth++
				}

			}
		}
		tempbuf[0]='0'+Fourth;
		tempbuf[1]='0'+Third;
		tempbuf[2]='0'+Second;
		tempbuf[3]='0'+First;*/
		//fs=XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count);
			/*fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
			XI64SetLong(&offset, 0, i*4096);	
			XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);*/
			writtennumbytes=XTVFS_Write(handleLocal,tempbuf,(int)BYTES_TO_WRITE,0);
			if(writtennumbytes<(int)BYTES_TO_WRITE)
			{
				if(writtennumbytes==-1)
				return writtennumbytes;
				else
				return (i*BYTES_TO_WRITE)+writtennumbytes;
			}
			/*fs=FSTests_CloseFile(FileNameTest,&handleLocal);
			if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;*/
		

		}

		//sprintf(result_str,"Finished to Write 32 with IDs bytes = %d  ",i*BYTES_TO_WRITE);
		//XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}
	return XTVFS_SUCCEED;
}
XTVFSSTATUS Read_32_MB_File_Size_Buffers_IDs(int buffer)
{	
	char *tempbuf;
	char temp[17];
	int startIndex;
	int endIndex;
	int index;
	int tempbufIndex;		
	char result_str[(int)HARM_MSG_DATA_LEN];
	int i;
	int j;
	int k;
	int number;
	int bufferIndex;

	XDEBUG_DEFINE_FUNC(Read_32_MB_File_Size_Buffers_IDs)	

	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	XLONG    sizeHigh;
    XULONG   sizeLow;
	xtvfsFile handleLocal;
	int maxBuffer;
	int delay;
	temp[16]=0;
	number=0;
	delay=X_NDS_OS_Time_Tick_Per_Sec();

	maxBuffer=64;
		
	tempbuf=(void *)(((((unsigned long)Buffers[buffer]) / 64)+1)*64);	
			
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Read_32_MB_File_Size_Buffers_IDs =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	
	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	XI64GetLong(&place64, &sizeHigh, &sizeLow);
	sprintf(result_str,"Seek INDEX=%d fs=%d",0,fs);
    XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	startIndex=0;
	endIndex=0;
	index=0;
	XI64SetLong(&offset, 0, 0);	
	while(1)
	{
		
		XI64SetLong(&offset, 0, 0);	
		XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
		for(k=0;k<maxBuffer;k++)
		{	

			
			/*fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
			if(fs!=XTVFS_SUCCEED)
				return fs;*/
			
			XI64SetLong(&offset, 0, k*4096);	
			XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
			for(j=0;j<3;j++)
			{
										
				bufferIndex=k+j;
				//XSTATUS XHddLowRead(/*int driveno*/0, XULONG lba, void *buffer, XUSHORT count);
				
				if((k==maxBuffer-2) && j>1)
				{					
					bufferIndex=0;
					XI64SetLong(&offset, 0, 0);	
					XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
				}
				if(k==maxBuffer-1)
				{
					if(j==0)					
						bufferIndex=k;											
					if(j==1)
					{						
						XI64SetLong(&offset, 0, 0);	
						XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
						bufferIndex=0;
					}								
					if(j==2)											
						bufferIndex=1;
					
				}
				fs=XTVFS_Read(handleLocal,tempbuf,4096);
				if(fs!=4*KB)
				{
					sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return fs;		
				}
				//XI64GetLong(&place64, &sizeHigh, &sizeLow);
				//X_NDS_OS_Time_Delay(delay/4);

				/*memcpy(temp,tempbuf,16);
				sprintf(result_str,"HANDLE = %d OFFSET = %d ID=%s",handleLocal,bufferIndex,temp);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
				/* Comparing:*/	
				if(buffer==0)
				{
					
					if(memcmp(bufferIdsArray0[bufferIndex],tempbuf,16)!=0)
					{
					memcpy(temp,tempbuf,16);
					XI64SetLong(&offset, 0, j*4096);	
					XTVFS_Seek(handleLocal,&offset,0,&place64);
					XI64GetLong(&place64, &sizeHigh, &sizeLow);
					sprintf(result_str,"HANDLE = %d ERROR IN ID COMPARE instead of %s there is %s   OFFSET = %lu",handleLocal,bufferIdsArray0[i],temp, sizeLow);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return XTVFS_ERROR;
					}
				}
				if(buffer==1)
				{
					if(memcmp(bufferIdsArray1[bufferIndex],tempbuf,16)!=0)
					{
					memcpy(temp,tempbuf,16);
					XI64SetLong(&offset, 0, j*4096);	
					XTVFS_Seek(handleLocal,&offset,0,&place64);
					XI64GetLong(&place64, &sizeHigh, &sizeLow);
					sprintf(result_str,"HANDLE = %d ERROR IN ID COMPARE instead of %s there is %s   OFFSET = %lu",handleLocal,bufferIdsArray1[i],temp, sizeLow);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return XTVFS_ERROR;
					}
				}
				for (tempbufIndex=16;tempbufIndex<4096;tempbufIndex++)
				{	
					if((unsigned)tempbuf[tempbufIndex]!=(unsigned)((tempbufIndex&0x3f)+48))
					{				
						sprintf(result_str,"After %d bytes, read : %c instead of : %c.\n",tempbufIndex,(char)tempbuf[tempbufIndex],(char)((tempbufIndex&0x3f)+48));
						FSSecErrmsgHandler(INDX_03_READ_FILE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, result_str); /* 10702 - Err during compare */ 
						return 0xffffffff;/*failure*/				
					}
				}
			}
			if(number%(200)==0)
			{				
				number=0;
			}
		}
		
	}
		
	return XTVFS_SUCCEED;		
}
void readFromFileAndFillBuffer()
{
	char *tempbuf;
				
	char result_str[(int)HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	
	
	XDEBUG_DEFINE_FUNC(readFromFileAndFillBuffer)	

	tempbuf=(void *)(((((unsigned long)tempbufBuffer3) / 64)+1)*64);	
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	for(i=0;i<8192;i++)
	{
		XI64SetLong(&offset, 0, i*4096);	
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		fs=XTVFS_Read(handleLocal,tempbuf,16);
		memcpy(bufferIdsArray0[i],tempbuf,16);
		memcpy(bufferIdsArray1[i],tempbuf,16);
		sprintf(result_str,"bufferIdsArray[%d] = %s",i,bufferIdsArray0[i]);	
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}


}
XTVFSSTATUS Read_32_MB_File_Start_ID_Check()
{	
	char *tempbuf;
	char temp[17];
	int startIndex;
	int endIndex;
	int index;		
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	int j;
	int number;
	XTVFSSTATUS fs;	
	XI64 offset;
	XI64 place64;	
	xtvfsFile handleLocal;	
	XDEBUG_DEFINE_FUNC(Read_32_MB_File_Start_ID_Check)
	temp[16]=0;
	number=0;	
	

	tempbuf=(void *)(((((unsigned long)tempbufBuffer2) / 64)+1)*64);
		
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Read_32_MB_File_Start_ID_Check =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	XI64SetLong(&offset, 0, 0);	
	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	sprintf(result_str,"Seek INDEX=%d fs=%d",0,fs);
    XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	startIndex=0;
	number=0;
	while(1)
	{
		
		//fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		//for(i=0;i<4/*8192*/;i++)
		
		endIndex=8192;
		for(i=0;i<8192;i++)
		{
			if(i%2==0)
			{
				//startIndex++;			
				if(i==8191)
				{
					sprintf(result_str,"Read_32_MB_File_Start_ID_Check Read the ID times = %d  ",i);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				}						
			
				index=startIndex;			
			}
			else
			{
				endIndex--;
				if((-1)==endIndex)
				{
					endIndex=8191;
					sprintf(result_str,"Read_32_MB_File_Start_ID_Check Start again to read from end");
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);					
				}			
				index=endIndex;			
			
			}
			XI64SetLong(&offset, 0, index*4096);	
			XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
			fs=XTVFS_Read(handleLocal,tempbuf,16);
			if(fs!=16)
			{
				sprintf(result_str,"FSTests_Read_And_compare FAILED =%d fs=%d",handleLocal,fs);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				return fs;		
			}
			
			/* Comparing:*/	
			if(memcmp(bufferIdsArray0[index+j],tempbuf,16)!=0)
			{
				memcpy(temp,tempbuf,16);
				sprintf(result_str,"ERROR IN ID COMPARE instead of %s there is %s",bufferIdsArray0[i],temp);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				return XTVFS_ERROR;
			}
		//	number++;			
		}			
		/*if(number%(200)==0)
		{*/
		//	number=0;
			sprintf(result_str,"ID READ And Compare  fine, reading number %d time=%lu ",number,X_NDS_OS_Get_Time_In_Ticks());
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		//}
			
	}
			
	return XTVFS_SUCCEED;		
}
long FSTests_Write_HDD_LOW_WRITE_IDs()
{
	char *tempbuf;
	/*char bufferIdsArray[8192][17];*/
	char result_str[HARM_MSG_DATA_LEN];
	xtvfsFile handleLocal;
	XTVFSSTATUS fs;
	long i;
	long j;
	long k;
	long m;
	long n;
	XI64 offset;
	XI64 place64;
	
	XDEBUG_DEFINE_FUNC(FSTests_Write_HDD_LOW_WRITE_IDs)	

	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);

	tempbuf=(void *)(((((unsigned long)tempbufBuffer1) / 64)+1)*64);
	sprintf(result_str,"tempbuf=0x%X",tempbuf);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

//	m=8191;
	while(1)
	{
		XI64SetLong(&offset, 0, 0);	
		XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		for(i=0;i<NUMBER_OF_WRITES;i++)
		{		


			for (j=0; j<4; j++) 
			{	

				k=pow(10,j);
				m=(NUMBER_OF_WRITES-i)/k;
				n=m%10;
				tempbuf[j] ='0'+n;
				//tempbuf[j+4] = '0' + ((NUMBER_OF_WRITES-i)/(pow(10,j)) % 10); /* base 10 */
				//char[j]=(i >> 8*j) & 0x000000FF; /* base 16 */			
			}	
			for (j=0; j<4; j++) 
			{	
				k=pow(10,j);
				m=i/k;
				n=m%10;
				tempbuf[j+4] ='0'+n;
				//tempbuf[j] = (i/(10^j))%10 + 48; /* base 10 */
				//char[j]=(i >> 8*j) & 0x000000FF; /* base 16 */			
				//XDEBUG_FLD_LOG_4_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "j=%d, i=%d, tb[j]=%d, 10^j = %d",j,i,tempbuf[j], 10^j); 
			}
			memcpy(tempbuf+8,tempbuf,8);
			memcpy(bufferIdsArray0[i],tempbuf,16);
			bufferIdsArray0[i][16]='\0';
			memcpy(bufferIdsArray1[i],tempbuf,16);
			bufferIdsArray1[i][16]='\0';
			sprintf(result_str,"IDs=%s time = %lu SECTOR=%d ",bufferIdsArray0[i],X_NDS_OS_Get_Time_In_Ticks(),1024+(i*8));
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

			for (j=16;j<(int)BYTES_TO_WRITE;j++)
			{
				tempbuf[j]=(char) ((j & 0x3f)+'0'); 
			}
			if(TASK_RUN==1)
			{
				fs=XHddLowWrite(/*int driveno*/0,/*XULONG lba*/1024+(i*8),/*void *buffer*/tempbuf,/*XUSHORT count*/8);
				if(fs!=XSTATUS_OK)
				{
					sprintf(result_str,"XHddLowWrite  FAILED  XSTATUS = %d SECTOR=%d ",fs,1024+(i*8));
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return fs;
				}
			}
			else
				return XTVFS_ERROR;				
		}

	sprintf(result_str,"Finished to Write 32 with IDs bytes = %d  ",i*BYTES_TO_WRITE);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}
	return XTVFS_SUCCEED;
}
XTVFSSTATUS Read_Hdd_Read_Buffers_IDs()
{	
	char *tempbuf;
	char temp[17];
	int startIndex;
	int endIndex;
	int index;
	char result_str[(int)HARM_MSG_DATA_LEN];
	int i;
	int j;
	int k;
	int number;

	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	XLONG    sizeHigh;
    XULONG   sizeLow;
	xtvfsFile handleLocal;	
		
	XDEBUG_DEFINE_FUNC(Read_Hdd_Read_Buffers_IDs)	
	temp[16]=0;
	number=0;
	tempbuf=(void *)(((((unsigned long)tempbufBuffer2) / 64)+1)*64);	
			
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	sprintf(result_str,"Read_32_MB_File_Size_Buffers_IDs =%s fs=%d",FileNameTest,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				

	
	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	XI64GetLong(&place64, &sizeHigh, &sizeLow);
	sprintf(result_str,"Seek INDEX=%d fs=%d",0,fs);
    XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	startIndex=0;
	endIndex=0;
	index=0;
	XI64SetLong(&offset, 0, 0);	
	while(1)
	{
		
		for(k=0;k<3;k++)
		{			
			
			XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
			for(j=0;j<3;j++)
			{
				number++;				
				fs=XHddLowRead(/*int driveno*/0, /*XULONG lba*/1024+(j*8), /*void *buffer*/tempbuf, /*XUSHORT count*/8);
				//fs=XTVFS_Read(handleLocal,tempbuf,4096);
				if(memcmp(bufferIdsArray0[j],tempbuf,16)!=0)
				{
					TASK_RUN=0;																				
					sprintf(result_str,"XHddLowRead HANDLE = %d ERROR IN ID COMPARE instead of %s there is %s   OFFSET = %d SECTOR=%d time=%lu",handleLocal,bufferIdsArray0[i],temp, j,1024+(j*8),X_NDS_OS_Get_Time_In_Ticks());
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return XTVFS_ERROR;
				}
				if(fs!=XSTATUS_OK)
				{
					TASK_RUN=0;
					sprintf(result_str,"Read_Hdd_Read_Buffers_IDs  FAILED  XSTATUS = %d  ",fs);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return fs;
				}									
				/* Comparing:*/	
				
				for (j=16;j<4096;j++)
				{	
					if((unsigned)tempbuf[j]!=(unsigned)((j&0x3f)+48))
					{		
						TASK_RUN=0;
						sprintf(result_str,"After %d bytes, read : %c instead of : %c.\n",j,(char)tempbuf[j],(char)((j&0x3f)+48));
						FSSecErrmsgHandler(INDX_03_READ_FILE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, result_str); /* 10702 - Err during compare */ 
						return 0xffffffff;/*failure*/				
					}
				}
			}
			if(number%(200)==0)
			{				
				sprintf(result_str,"TASK = %d READ times =%d time=%lu ",handleLocal,number,X_NDS_OS_Get_Time_In_Ticks());
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				number=0;
			}
		}
	}
	return XTVFS_SUCCEED;		
}
XTVFSSTATUS LoadScript0()
{
	char *pBuffer;	
	char *p;
	int lineIndex;
	int counterOfDataChars;	
	char result_str[HARM_MSG_DATA_LEN];	
	XTVFSSTATUS fs;
	XI64 size;	
	XLONG    sizeHigh;
    XULONG   sizeLow;
	xtvfsFile handleLocal;	
	int delay;

	XDEBUG_DEFINE_FUNC(LoadScript0)	

	counterOfDataChars=0;
	delay=X_NDS_OS_Time_Tick_Per_Sec();
	lineIndex=0;
	
	pBuffer=(void *)(((((unsigned long)bigBuffer0) / 64)+1)*64);
		
	sprintf(result_str,"LoadScript = %s ",FileNameTest);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(FileNameTest,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/		
	XTVFS_GetSize(handleLocal,&size);
	XI64GetLong(&size, &sizeHigh, &sizeLow);

	sprintf(result_str,"size = %lu ",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	
	fs=XTVFS_Read(handleLocal,pBuffer,sizeLow);
	
	if(fs!=sizeLow)
	{
		sprintf(result_str,"XTVFS_Read  =%d fs=%d",handleLocal,fs);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		return fs;		
	}
	
	p=pBuffer;	
	
	while((memcmp(p,"first",5)!=0))
	{	
		//X_NDS_OS_Time_Delay(delay);
		memcpy(&operation0[lineIndex].WR_Rd,p,1);
		/*sprintf(result_str,"operation: WR_Rd=%c",operation[lineIndex].WR_Rd);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+2;
		operation0[lineIndex].lba = strtol(p,&p,10);	
		/*sprintf(result_str,"operation: lba=%lu",operation[lineIndex].lba);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+1;
		while(*(p+counterOfDataChars) != '-')
			counterOfDataChars++;
		/*sprintf(result_str,"operation: numOfDataChars=%d",counterOfDataChars);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/

		memcpy(operation0[lineIndex].data,p,counterOfDataChars);
		/*sprintf(result_str,"operation: data=%s",operation[lineIndex].data);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+counterOfDataChars+1;
		operation0[lineIndex].numOfDataChars=counterOfDataChars;
		/*sprintf(result_str,"operation: numOfDataChars=%d",operation[lineIndex].numOfDataChars);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		counterOfDataChars=0;		
		operation0[lineIndex].length = *p - 48;
		
		/*sprintf(result_str,"operation: length=%d",operation[lineIndex].length);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p++;
		if(*(p)=='-')
		{
			operation0[lineIndex].flag=(char)1;
			p=p+2;
		}
		else
		{
			operation0[lineIndex].flag=(char)0;
		}		
		while(1)
		{
			p++;
			if((memcmp(p,"W-",2)==0)||(memcmp(p,"R-",2)==0)||(memcmp(p,"first",5)==0))
				break;
		}
		if((lineIndex%1000)==0)
		{
			sprintf(result_str,"lineIndex=%d ",lineIndex);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		}
			lineIndex++;
		
	}		
	
	sprintf(result_str,"Finished to load the script!!!! lineIndex=%d ",lineIndex);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile(FileNameTest,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
	//fs=XTVFS_Format("A:");
	//runScript0(0);
	return XTVFS_SUCCEED;		
}
XTVFSSTATUS runScript0()
{
	XTVFSSTATUS fs;
	int j;
	int lineIndex;
	char result_str[HARM_MSG_DATA_LEN];
	char *pEightSectorBuffer;
	char temp[50];

	XDEBUG_DEFINE_FUNC(runScript0)	

	sprintf(result_str,"runScript = %s ",FileNameTest);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	pEightSectorBuffer=(void *)(((((unsigned long)eightSectorBuffer0) / 64)+1)*64);
	for (j=0;j<(int)EIGHT_SECTOR_BYTES;j++)
	{
		pEightSectorBuffer[j]=(char) ((j & 0x3f)+'0'); 
	}					
	while(1)
	{
		for(lineIndex=0;lineIndex<OPERATION_NUMBER;lineIndex++)
		{			
			
			if(operation0[lineIndex].WR_Rd=='R')
			{
				/*sprintf(result_str,"XHddLowRead: sector = %lu ",operation[lineIndex].lba);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
				fs=XHddLowRead(/*int driveno*/0,/*XULONG lba*/operation0[lineIndex].lba, /*void *buffer*/pEightSectorBuffer, /*XUSHORT count*/(XUSHORT)(operation0[lineIndex].length) );
				if(fs!=XSTATUS_OK)
				{
					sprintf(result_str,"XHddLowRead  FAILED  XSTATUS = %d SECTOR=%d ",fs,operation0[lineIndex].lba);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return fs;
				}
			
				if(operation0[lineIndex].flag == 1)
				{
					if(memcmp(pEightSectorBuffer,operation0[lineIndex].data,operation0[lineIndex].numOfDataChars)!=0)
					{
						memcpy(temp,pEightSectorBuffer,operation0[lineIndex].numOfDataChars);
						sprintf(result_str,"XHddLowRead ERROR IN ID COMPARE instead of %s there is %s    lineIndex= %d SECTOR=%d /*time=%lu*/",operation0[lineIndex].data,temp, lineIndex,operation0[lineIndex].lba/*,X_NDS_OS_Get_Time_In_Ticks()*/);
						XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
						return XTVFS_ERROR;
					}
				}
			}
			if(operation0[lineIndex].WR_Rd=='W')
			{
				memcpy(pEightSectorBuffer,operation0[lineIndex].data,operation0[lineIndex].numOfDataChars);
				/*sprintf(result_str,"XHddLowWrite: sector = %lu ",operation[lineIndex].lba);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/				
				fs=XHddLowWrite(/*int driveno*/0,/*XULONG lba*/operation0[lineIndex].lba,/*void *buffer*/pEightSectorBuffer,(XUSHORT)(operation0[lineIndex].length));
				if(fs!=XSTATUS_OK)
				{
					sprintf(result_str,"XHddLowWrite  FAILED  XSTATUS = %d SECTOR=%d ",fs,operation0[lineIndex].lba);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					//return fs;
				}

			}
			/*if((lineIndex%50000)==0)
			{
				sprintf(result_str,"lineIndex=%d ",lineIndex);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			}*/
		}
		sprintf(result_str,"FINISHED TO RUN SCRIPT  lineIndex= %d SECTOR=%d ",lineIndex,operation0[lineIndex-1].lba);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}
	return XTVFS_SUCCEED;
}
XTVFSSTATUS LoadScript1()
{
	char *pBuffer;	
	char *p;
	int lineIndex;
	int counterOfDataChars;	
	char result_str[HARM_MSG_DATA_LEN];	
	XTVFSSTATUS fs;
	XI64 size;	
	XLONG    sizeHigh;
    XULONG   sizeLow;
	xtvfsFile handleLocal;	
	int delay;

	XDEBUG_DEFINE_FUNC(LoadScript1)	
	counterOfDataChars=0;
	delay=X_NDS_OS_Time_Tick_Per_Sec();
	lineIndex=0;
	
	pBuffer=(void *)(((((unsigned long)bigBuffer1) / 64)+1)*64);
		
	sprintf(result_str,"LoadScript = %s ",FileNameTest);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile("A:\\SCRIPT2.CAP"/*FileNameTest*/,&handleLocal,MODE);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/		
	XTVFS_GetSize(handleLocal,&size);
	XI64GetLong(&size, &sizeHigh, &sizeLow);

	sprintf(result_str,"size = %lu ",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);				
	
	fs=XTVFS_Read(handleLocal,pBuffer,sizeLow);
	
	if(fs!=sizeLow)
	{
		sprintf(result_str,"XTVFS_Read  =%d fs=%d",handleLocal,fs);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		return fs;		
	}
	
	p=pBuffer;	
	
	while((memcmp(p,"first",5)!=0))
	{	
		//X_NDS_OS_Time_Delay(delay);
		memcpy(&operation1[lineIndex].WR_Rd,p,1);
		/*sprintf(result_str,"operation: WR_Rd=%c",operation[lineIndex].WR_Rd);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+2;
		operation1[lineIndex].lba = strtol(p,&p,10);	
		/*sprintf(result_str,"operation: lba=%lu",operation[lineIndex].lba);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+1;
		while(*(p+counterOfDataChars) != '-')
			counterOfDataChars++;
		/*sprintf(result_str,"operation: numOfDataChars=%d",counterOfDataChars);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/

		memcpy(operation1[lineIndex].data,p,counterOfDataChars);
		/*sprintf(result_str,"operation: data=%s",operation[lineIndex].data);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p=p+counterOfDataChars+1;
		operation1[lineIndex].numOfDataChars=counterOfDataChars;
		/*sprintf(result_str,"operation: numOfDataChars=%d",operation[lineIndex].numOfDataChars);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		counterOfDataChars=0;		
		operation1[lineIndex].length = *p - 48;
		
		/*sprintf(result_str,"operation: length=%d",operation[lineIndex].length);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
		p++;
		if(*(p)=='-')
		{
			operation1[lineIndex].flag=(char)1;
			p=p+2;
		}
		else
		{
			operation1[lineIndex].flag=(char)0;
		}		
		while(1)
		{
			p++;
			if((memcmp(p,"W-",2)==0)||(memcmp(p,"R-",2)==0)||(memcmp(p,"first",5)==0))
				break;
		}
		if((lineIndex%1000)==0)
		{
			sprintf(result_str,"lineIndex=%d ",lineIndex);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		}
			lineIndex++;
		
	}		
	
	sprintf(result_str,"Finished to load the script!!!! lineIndex=%d ",lineIndex);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	/*------------CloseFile---------------------*/
	fs=FSTests_CloseFile("A:\\SCRIPT2.CAP"/*FileNameTest*/,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
	//fs=XTVFS_Format("A:");
	/*runScript1(1);*/
	return XTVFS_SUCCEED;		
}
XTVFSSTATUS runScript1()
{
	XTVFSSTATUS fs;
	int j;
	int lineIndex;
	char result_str[HARM_MSG_DATA_LEN];
	char *pEightSectorBuffer;
	char temp[50];

	XDEBUG_DEFINE_FUNC(runScript1)	

	sprintf(result_str,"runScript = %s ",FileNameTest);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	pEightSectorBuffer=(void *)(((((unsigned long)eightSectorBuffer1) / 64)+1)*64);
	for (j=0;j<(int)EIGHT_SECTOR_BYTES;j++)
	{
		pEightSectorBuffer[j]=(char) ((j & 0x3f)+'0'); 
	}					
	while(1)
	{
		for(lineIndex=0;lineIndex<OPERATION_NUMBER;lineIndex++)
		{			
			
			if(operation1[lineIndex].WR_Rd=='R')
			{
				/*sprintf(result_str,"XHddLowRead: sector = %lu ",operation[lineIndex].lba);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
				fs=XHddLowRead(/*int driveno*/0,/*XULONG lba*/operation1[lineIndex].lba, /*void *buffer*/pEightSectorBuffer, /*XUSHORT count*/(XUSHORT)(operation1[lineIndex].length) );
				if(fs!=XSTATUS_OK)
				{
					sprintf(result_str,"XHddLowRead  FAILED  XSTATUS = %d SECTOR=%d ",fs,operation1[lineIndex].lba);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					return fs;
				}
			
				if(operation1[lineIndex].flag == 1)
				{
					if(memcmp(pEightSectorBuffer,operation1[lineIndex].data,operation1[lineIndex].numOfDataChars)!=0)
					{
						memcpy(temp,pEightSectorBuffer,operation1[lineIndex].numOfDataChars);
						sprintf(result_str,"XHddLowRead ERROR IN ID COMPARE instead of %s there is %s    lineIndex= %d SECTOR=%d /*time=%lu*/",operation1[lineIndex].data,temp, lineIndex,operation1[lineIndex].lba/*,X_NDS_OS_Get_Time_In_Ticks()*/);
						XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
						return XTVFS_ERROR;
					}
				}
			}
			if(operation1[lineIndex].WR_Rd=='W')
			{
				memcpy(pEightSectorBuffer,operation1[lineIndex].data,operation1[lineIndex].numOfDataChars);
				/*sprintf(result_str,"XHddLowWrite: sector = %lu ",operation[lineIndex].lba);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/				
				fs=XHddLowWrite(/*int driveno*/0,/*XULONG lba*/operation1[lineIndex].lba,/*void *buffer*/pEightSectorBuffer,(XUSHORT)(operation1[lineIndex].length));
				if(fs!=XSTATUS_OK)
				{
					sprintf(result_str,"XHddLowWrite  FAILED  XSTATUS = %d SECTOR=%d ",fs,operation1[lineIndex].lba);
					XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
					//return fs;
				}

			}
			/*if((lineIndex%50000)==0)
			{
				sprintf(result_str,"lineIndex=%d ",lineIndex);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			}*/
		}
		sprintf(result_str,"FINISHED TO RUN SCRIPT  lineIndex= %d SECTOR=%d ",lineIndex,operation1[lineIndex-1].lba);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	}
	return XTVFS_SUCCEED;
}
XTVFSSTATUS LoadScript2()
{
	return XTVFS_SUCCEED;		
}
XTVFSSTATUS runScript2()
{

	return XTVFS_SUCCEED;
}
//static XSTATUS AlarmRelProc(_in_ ALARM_REL *pTimer)
//{
//	struct timespec abstime;
//	char result_str[HARM_MSG_DATA_LEN];
//
//	clock_gettime( CLOCK_REALTIME, &abstime );	
//	sprintf(result_str,"abstime=%lu ::: %lu",abstime.tv_sec,abstime.tv_nsec);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//	sprintf(result_str,"pTimer=%lu ::: %lu",g_Abstime.tv_sec,g_Abstime.tv_nsec);
//	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
//
//}
//void TimerTest() 
//{
//	struct timespec abstime;
//	ALARM_REL Timer;
//	int timer_time=0;
//	int i;
//	int delay;
//	char result_str[HARM_MSG_DATA_LEN];
//
//	delay=X_NDS_OS_Time_Tick_Per_Sec();
//	Timer.timer_proc=AlarmRelProc;
//	
//	ALARM_Init();
//	for(i=0;i<10;i++)
//	{
//		timer_time=timer_time+100;
//		Timer.milli=timer_time;
//		clock_gettime( CLOCK_REALTIME, &g_Abstime );
//		ALARM_SetREL(&Timer);
//
//		X_NDS_OS_Time_Delay(delay*5);
//	}
//	timer_time=0;
//	for(i=1;i<11;i++)
//	{
//		timer_time=timer_time+100;
//		Timer.milli=timer_time;
//		clock_gettime( CLOCK_REALTIME, &g_Abstime );
//		ALARM_SetREL(&Timer);
//		X_NDS_OS_Time_Delay(delay/(100*i));
//		ALARM_ClearREL(&Timer);
//		X_NDS_OS_Time_Delay(delay*5);
//	}
//	timer_time=0;
//	for(i=1;i<9;i++)
//	{
//		//timer_time=timer_time+100;
//		Timer.milli=100;
//		ALARM_SetREL(&Timer);
//		X_NDS_OS_Time_Delay(delay/10);
//		ALARM_ClearREL(&Timer);
//		X_NDS_OS_Time_Delay(delay*5);
//	}
//}
/*===========================Fill 5MB or over to Flash/Disk================================*/
/*This function open one file and fill it 5MB */
PUBFUNC XTVFSSTATUS Fill_5_MB_InFlash(xtvfsMode mode)
{			
	char result_str[HARM_MSG_DATA_LEN];
	XTVFSSTATUS fs;	
	int times;
	xtvfsFile handleLocal;
	int delay;
	int size;
	
	XI64 offset;
	XI64 place64;
	//char FileNameTest[15];
	XDEBUG_DEFINE_FUNC(Fill_5_MB_InFlash)	
	size=PAGESIZE;
	strcpy(FileNameTest,TEST_FILE_NAME);
	InvestigateFileName(TEST_FILE_NAME,&delay,&size,&times);
	//if(FileNameTest[4]=='X')
	delay=0;	
	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s  times=%d!!!",TEST_FILE_NAME,times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(TEST_FILE_NAME,&handleLocal,mode);
	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s handleLocal =%d delay=%d!!!",TEST_FILE_NAME,handleLocal,delay);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
/*------------Write---------------------*/
	XI64SetLong(&offset, 0, 0);
	fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	fs=writeToDevice_X_Times(TEST_FILE_NAME,times,delay,size);
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
	
	fs=FSTests_CloseFile(TEST_FILE_NAME,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
			return XTVFS_ERROR;
	return XTVFS_SUCCEED;		
}
/*============================================================================*\
  \Function Read_5_MB_InFlash
  \Description: This function open data file and fill it 5MB.
  \Parameters:
	_in_	filename	- The file name to be read from.
	_out_	handle		- The file identifier.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS Read_5_MB_InFlash(xtvfsMode mode)
{
	int times;
	int delay;
	int size;	
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS fs;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	

	XDEBUG_DEFINE_FUNC(Read_5_MB_InFlash) 	

	size=PAGESIZE;
	InvestigateFileName(TEST_FILE_NAME,&delay,&size,&times);
	if(!(strcmp(TEST_FILE_NAME,"B:\\XXXX")))
		delay=(X_NDS_OS_Time_Tick_Per_Sec())/15;
		
/*------------OpenFile------------------*/
	fs=FSTests_OpenFile(TEST_FILE_NAME,&handleLocal,mode);
	sprintf(result_str,"Read 5MB from Flash  started Drive=%s  open handleLocal=%d delay=%d size=%d times=%d!!!",TEST_FILE_NAME,handleLocal,delay,size,times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(fs!=XTVFS_SUCCEED)
			return fs;
/*------------Read---------------------*/
	XI64SetLong(&offset, 0, 0);
	if(strlen(TEST_FILE_NAME)>3)
	{
		/*if(TEST_FILE_NAME[3]<='9')
		{
			for(i=0;i<TEST_FILE_NAME[3]-'0';i++)
			{
				fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
				sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				
				fs=readFromDevice_X_Times(handleLocal,times,delay,size);
				if(fs!=XTVFS_SUCCEED)
					return fs;								
			}
		}
		else
		{*/
			fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
			sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			fs=readFromDevice_X_Times(handleLocal,times,delay,size);
			if(fs!=XTVFS_SUCCEED)
				return fs;
		//}
	}
	else
	{
		fs=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		sprintf(result_str,"Seek and start to read the file  handleLocal=%d fs=%d",handleLocal,fs);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		fs=readFromDevice_X_Times(handleLocal,times,delay,size);
		if(fs!=XTVFS_SUCCEED)
			return fs;
	}
	fs=FSTests_CloseFile(TEST_FILE_NAME,&handleLocal);
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
	return XTVFS_SUCCEED;		
}


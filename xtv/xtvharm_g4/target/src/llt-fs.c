/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
Description:
~~~~~~~~~~~~

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/

#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "fsbastests.h"
#include "lowleveltests.h"
#include "llt-fs.h"
#include "xtvfsapi.h"
#include "xporting.h"

XDEBUG_DEFINE_FILE(__FILE__, LLT);
static XTVFSSTATUS status;


#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
static char Drive[3]="B:";
static	char filename[15] = "B:\\XXX";
#else
static char Drive[3]="A:";
static	char filename[15] = "A:\\XXX";
#endif
static char filenameTemp[15];

#define mode XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS
void GetRealSize(void);
XTVFSSTATUS pc_unlink(char *name, int context);
unsigned long FSTests_Read_And_compare(xtvfsFile handle,int numbytes,int numofreads,int compare,char *whichBuffer);
XTVFSSTATUS readFromDevice_X_Times(xtvfsFile handleLocal,int times,int delay,int size);
XTVFSSTATUS FSTests_MultipleThreads(int step);

void LLT_FS_XTVFS_Format(void)
{
	XDEBUG_DEFINE_FUNC(LLT_FS_XTVFS_Format);
	status=XTVFS_Format(Drive);
	
	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_XTVFS_Format, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_XTVFS_Format, E_LLT_TEST_STATUS_FAILED);
	}
	
}
void LLT_FS_XTVFS_SetPartLbl(void)
{
	char lableName[12]="TEST";	
	char lableNameTemp[12];
	XDEBUG_DEFINE_FUNC(LLT_FS_XTVFS_GetPartLbl);
	/*status=XTVFS_GetPartitionLabel(Drive,lableName);
	XERR_GO(status == XSTATUS_OK);
	XDEBUG_HIGH_REPORT_1(0u,"%s",lableName);*/

	status=XTVFS_SetPartitionLabel (Drive,lableName);
	XDEBUG_HIGH_REPORT_1(0u,"XTVFS_SetPartitionLabel %s",lableName);
	XERR_GO(status == XSTATUS_OK);
	
	status=XTVFS_GetPartitionLabel(Drive,lableNameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"XTVFS_GetPartitionLabel %s",lableNameTemp);
	XERR_GO(status == XSTATUS_OK);
	
	if(strcmp(lableNameTemp,lableName))
		status=XTVFS_ERROR;
	/*status=XTVFS_SetPartitionLabel (Drive,lableName);*/
	
XDEBUG_EXIT_POINT_N:
	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_XTVFS_SetPartLbl, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_XTVFS_SetPartLbl, E_LLT_TEST_STATUS_FAILED);
	}

}

void LLT_FS_API42_OpWrRe(void/*char *filenameTemp,xtvfsMode mode*/)
{
	//XTVFSSTATUS status;
	char result_str[HARM_MSG_DATA_LEN];
	char temp[15];		
	xtvfsFile handleLocal;
	strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_OpWrRe);
	sprintf(result_str,"LLT_FS_API42_OpWrRe  started path=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,10,NULL);
	if(status!=PAGESIZE*10)
			XERR_GO(status == XSTATUS_OK);
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(temp)-1]=48;
	temp[strlen(temp)]='\0';
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
	strcpy(filenameTemp,temp);
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(filenameTemp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/	
	status=FSTests_DelFile(filenameTemp);
	if(status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);
		
/*--------------------------------*/	

	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_OpWrRe, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_OpWrRe, E_LLT_TEST_STATUS_FAILED);
	}

}
void LLT_FS_API42_OpnWrSkRdRe(void)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	xtvfsFile handleLocal;
	strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_OpnWrSkRdRe);

	sprintf(result_str,"LLT_FS_API42_OpnWrSkRdRe  started path=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,10,NULL);
	if(status!=PAGESIZE*10)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result2 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,9,1,NULL);
	sprintf(result_str,"Tomer!!!Read result2 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=PAGESIZE*9)
			XERR_GO(status == XSTATUS_OK);
	
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=49;
	temp[strlen(filenameTemp)]='\0';
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);
	sprintf(result_str,"Tomer!!!Rename result2 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------CloseFile---------------------*/		
	status=FSTests_CloseFile(temp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/		
	status=FSTests_DelFile(temp);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);

/*---------------------------------*/	
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_OpnWrSkRdRe, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_OpnWrSkRdRe, E_LLT_TEST_STATUS_FAILED);
	}
	
}
/*============================================================================*\
  \Function LLT_FS_API42_GetMax
  \Description: #3. Run basic XTVFS api with GetMaxOffset functio
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_GetMax(void)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;
strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(LLT_FS_API42_GetMax);	

	sprintf(result_str,"LLT_FS_API42_GetMax  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,2,NULL);
	if(status!=PAGESIZE*2)
		XERR_GO(status == XSTATUS_OK);
/*------------SetMaxOffset---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_SetMaxOffset(handleLocal,&offset);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result2 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result3 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=PAGESIZE*0)
			XERR_GO(status == XSTATUS_OK);
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=50;
	//temp[strlen(filenameTemp)]='\0';
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
/*------------GetMaxOffset---------------------*/
//#ifndef OLD_XTVFS
	status=XTVFS_GetMaxOffset(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!XTVFS_GetMaxOffset result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE*1 )
		XERR_GO(status == XSTATUS_OK);
//#endif
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(temp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/
	status=FSTests_DelFile(temp);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		LLT_SetTestResult(LLT_FS_API42_GetMax, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_GetMax, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
}
/*============================================================================*\
  \Function LLT_FS_API42_SetSize
  \Description: #3. Run basic XTVFS api with SetSize function
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_SetSize(void)
{
	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;

strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_SetSize);	

	sprintf(result_str,"LLT_FS_API42_SetSize  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,2,NULL);
	if(status!=PAGESIZE*2)
		XERR_GO(status == XSTATUS_OK);
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_SetSize(handleLocal,&offset);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result4 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result4 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=0)
			XERR_GO(status == XSTATUS_OK);
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=51;
	temp[strlen(filenameTemp)]='\0';
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	

			
/*------------GetMaxOffset---------------------*/

	status=XTVFS_GetMaxOffset(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetMaxOffset : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);

/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(temp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/
	status=FSTests_DelFile(temp);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_SetSize, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_SetSize, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");

}
void LLT_FS_API42_GetSize(void)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;
	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(LLT_FS_API42_GetSize);	
	sprintf(result_str,"LLT_FS_API42_GetSize  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,2,NULL);
	if(status!=PAGESIZE*2)
		XERR_GO(status == XSTATUS_OK);
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_SetSize(handleLocal,&offset);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result5 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result5 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=0)
			XERR_GO(status == XSTATUS_OK);
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=52;
	temp[strlen(filenameTemp)]='\0';	
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);		
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
	sprintf(result_str,"Tomer!!!Rename5->>> old: %s  ",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	sprintf(result_str,"Tomer!!!Rename5->>> new: %s .",temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------GetSize---------------------*/
	status=XTVFS_GetSize(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(temp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/
	status=FSTests_DelFile(temp);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_GetSize, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_GetSize, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");

}
void GetRealSize(/*char *filenameTemp,xtvfsMode mode*/)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64		maxOffset;
	xtvfsFile handleLocal;
	
	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(GetRealSize);	

	sprintf(result_str,"GetRealSize  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);

/*------------GetSize---------------------*/
	status=XTVFS_GetSize(handleLocal,&maxOffset);
	XI64GetLong(&maxOffset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!GetSize result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);

			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_OpnWrSkRdRe, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_OpnWrSkRdRe, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");

}
/*============================================================================*\
  \Function LLT_FS_API42_Truncate
  \Description: #3. Run basic XTVFS api with LLT_FS_API42 Truncate function
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_Truncate(void)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XTVFSFileStatus info;
	xtvfsFile handleLocal;	
	
	strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_Truncate);	

	sprintf(result_str,"LLT_FS_API42_Truncate  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,2,NULL);
	if(status!=PAGESIZE*2)
		XERR_GO(status == XSTATUS_OK);
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_SetSize(handleLocal,&offset);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result6 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result6 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=0)
			XERR_GO(status == XSTATUS_OK);
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(filenameTemp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Truncate---------------------*/
//#ifndef OLD_XTVFS
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_Truncate(filenameTemp,&offset);	
	XI64GetLong(&offset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!Truncate6 result : %lu  status=%d.",sizeLow,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);
//#endif
/*------------stat---------------------*/	
	status=XTVFS_stat(filenameTemp, &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!stat7->>> result: %lu  XTVFSSTATUS=%d ",sizeLow,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED||sizeLow!=PAGESIZE)
			XERR_GO(status == XSTATUS_OK);	

/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=53;
	temp[strlen(filenameTemp)]='\0';	
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);		
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
	sprintf(result_str,"Tomer!!!Rename6->>> old: %s new: %s  ",filenameTemp,temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
/*------------DelFile---------------------*/
	status=FSTests_DelFile(temp);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_Truncate, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_Truncate, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
	

}
/*============================================================================*\
  \Function LLT_FS_API42_stat
  \Description: #3. Run basic XTVFS api with LLT_FS_API42 stat function
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_stat(void)
{	
	char result_str[HARM_MSG_DATA_LEN];
	//XTVFSSTATUS status;
	char temp[15];
	XI64 result;
	XI64 offset;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XTVFSFileStatus info;
	xtvfsFile handleLocal;
	
	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(LLT_FS_API42_stat);	

	sprintf(result_str,"LLT_FS_API42_stat  started Drive=%s!!!",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);		
/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Write---------------------*/
	status=FSTests_OpenAndWrite(filenameTemp,PAGESIZE,2,NULL);
	if(status!=PAGESIZE*2)
		XERR_GO(status == XSTATUS_OK);
/*------------SetSize---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_SetSize(handleLocal,&offset);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Seek---------------------*/
	XI64SetLong(&offset, 0, PAGESIZE);
	status=FSTests_OpenAndSeek(filenameTemp,&offset,XFS_SEEK_MODE_SET, &result);
	XI64GetLong(&result, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!seek result7 : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Read---------------------*/
	status=FSTests_OpenAndRead(filenameTemp,PAGESIZE,1,1,NULL);	
	sprintf(result_str,"Tomer!!!read result7 : %d .",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);	
	if(status!=0)
			XERR_GO(status == XSTATUS_OK);
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(filenameTemp,&handleLocal);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Truncate---------------------*/

	XI64SetLong(&offset, 0, PAGESIZE);	
	status=XTVFS_Truncate(filenameTemp,&offset);	
	XI64GetLong(&offset, &sizeHigh, &sizeLow);
	sprintf(result_str,"Tomer!!!Truncate7 result : %lu .",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(sizeLow != PAGESIZE || status!=XTVFS_SUCCEED)
		XERR_GO(status == XSTATUS_OK);

/*------------OpenFile---------------------*/
	status=FSTests_OpenFile(filenameTemp,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------Rename---------------------*/
	strcpy(temp,filenameTemp);
	temp[strlen(filenameTemp)-1]=54;
	temp[strlen(filenameTemp)]='\0';	
	status=FSTests_Rename(filenameTemp,temp, &handleLocal);			
	sprintf(result_str,"Tomer!!!Rename7->>> old: %s  ",filenameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	sprintf(result_str,"Tomer!!!Rename7->>> new: %s .",temp);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
/*------------stat---------------------*/	
	status=XTVFS_stat(temp, &info);	
	sprintf(result_str,"Tomer!!!stat7->>> result: %lu  XTVFSSTATUS=%d ",info.st_blocks,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
/*------------CloseFile---------------------*/
	status=FSTests_CloseFile(temp,&handleLocal);
	sprintf(result_str,"Tomer!!!CloseFile7->>>  XTVFSSTATUS=%d ",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
/*------------DelFile---------------------*/
	status=FSTests_DelFile(temp);
	sprintf(result_str,"Tomer!!!DelFile7->>>  XTVFSSTATUS=%d ",status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
			
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_stat, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_stat, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
}
/*============================================================================*\
  \Function LLT_FS_API42_MkDirRmDir
  \Description: #3. Run basic XTVFS api with LLT_FS_API42 Mk Dir Rm Dir  function
  \Parameters:
	_in_	filenameTemp  - The file name to be created.	
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_MkDirRmDir(void)
{
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	//XTVFSSTATUS status;
	int b_dir;

	strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_MkDirRmDir);	

	sprintf(result_str,"LLT_FS_API42_MkDirRmDir  started Drive=%c!!!",filenameTemp[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*------------XTVFS_MkDir---------------------*/
	for (i=0;i<10;i++)
	{			
	
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_MkDir(path);
	    status=XFS_IsDir(path,&b_dir); 			
		if(status!=XTVFS_SUCCEED)
		{			
			XDEBUG_HIGH_REPORT_1(0u,"path= %s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*------------XTVFS_RmDir---------------------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_RmDir(path);
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u," %s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*------------subdir---------------------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_MkDir(path);			
		sprintf(path,"%c:\\dir%c\\subdir%c",filenameTemp[0],(char)(48+i),(char)(48+i));
		status=XTVFS_MkDir(path);
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*-----------XTVFS_RmDir-subdir-------------*/
	for (i=0;i<10;i++)
	{						
		sprintf(path,"%c:\\dir%c\\subdir%c",filenameTemp[0],(char)(48+i),(char)(48+i));
		status=XTVFS_RmDir(path);
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_RmDir(path);			
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}	
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_MkDirRmDir, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_MkDirRmDir, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
		
}
/*============================================================================*\
  \Function LLT_FS_API42_GFirstGDone
  \Description: #3. Run basic XTVFS api with LLT_FS_API42 GFirst GDone
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_GFirstGDone(void)
{
	xtvfsStatusObject statobj;
	char path[50];
	char path2[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	//XTVFSSTATUS status;
	int b_dir;		
	xtvfsFile handleLocal;
	
	strcpy(filenameTemp,filename);
	XDEBUG_DEFINE_FUNC(LLT_FS_API42_GFirstGDone);	

	sprintf(result_str,"LLT_FS_API42_GFirstGDone  started Drive=%c!!!",filenameTemp[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
/*--------XTVFS_MkDir------------*/
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));		
		status=XTVFS_MkDir(path);		
	    status=XFS_IsDir(path,&b_dir); 
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*--------XTVFS_GFirst------------*/
	//strcpy(path2,"*.*");	
	sprintf(path2,"%c:\\*.*",filenameTemp[0]);
	status = XTVFS_GFirst(&statobj, path2); 
	/*sprintf(result_str,"XTVFS_GFirst filenameTemp = %s .",statobj.fname);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
	if(status!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"%s",path2);
		XERR_GO(status == XSTATUS_OK);
	}
	
/*--------XTVFS_GDone------------*/
	status = XTVFS_GDone(&statobj);
	if(status!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"XTVFS_GDone status=%d",status);
		XERR_GO(status == XSTATUS_OK);
	}
/*--------XTVFS_RmDir------------*/

	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_RmDir(path);
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_RmDir status=%d",status);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*--------XTVFS_GDone-subdir----------*/
	for (i=0;i<10;i++)
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_MkDir(path);		
		sprintf(path2,"%c:\\dir%c\\subdir%c",filenameTemp[0],(char)(48+i),(char)(48+i));
		status=XTVFS_MkDir(path2);
		sprintf(result_str,"%s\\%c",path2,(char)(48+i));
		status=FSTests_OpenFile(result_str,&handleLocal,mode);
		strcat(path2,"\\*.*");
		status = XTVFS_GFirst(&statobj, path2);
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_GFirst status=%d",status);
			XERR_GO(status == XSTATUS_OK);
		}
		status=FSTests_CloseFile(result_str,&handleLocal);
		status=FSTests_DelFile(result_str);
		status = XTVFS_GDone(&statobj);
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_GDone status=%d",status);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	
/*--------XTVFS_RmDir-subdir-----------*/
	for (i=0;i<10;i++)
	{						
		sprintf(path,"%c:\\dir%c\\subdir%c",filenameTemp[0],(char)(48+i),(char)(48+i));
		status=XTVFS_RmDir(path);
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_RmDir(path);			
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_RmDir status=%d",status);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_GFirstGDone, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_GFirstGDone, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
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
	//XTVFSSTATUS status;
	char ret[15];
	XDEBUG_DEFINE_FUNC(DeleteFiles0);

	strcpy(ret,pstat->filename);	
	ret[strlen(ret)]='\0';	
	/*sprintf(result_str,"Tomer!!!ret: %s  ",ret);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);*/
	XDEBUG_HIGH_REPORT_1(0u,"DeleteFiles0 ret= %s",ret);
	if(strcmp(ret,"TEST")==0)
	{
		sprintf(result_str,"Tomer!!!Delete file: %s  ",pstat->filename);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		//status=pc_unlink(pstat->filenameTemp,ILLEGAL_CONTEXT);
		status=pc_unlink(path,ILLEGAL_CONTEXT);
		
	}
	
	return 0;
}

/*============================================================================*\
  \Function LLT_FS_API42_Enumerate
  \Description: check LLT_FS_API42 Enumerate
  \Parameters:
	_in_	filenameTemp  - The file name to be created.
	_in_	type	  - The test that should run. 	
	_in_    FLASH     - if is equal 0 it's mean to write to disk if not to Flash
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_FS_API42_Enumerate(void)
{

	XI64 DirSize;
	xtvfsStatusObject statobj;
	char path[50];
	char path2[50];
	char path3[50];	
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	//XTVFSSTATUS status;
	int b_dir;	
	xtvfsFile handleLocal;
	
	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(LLT_FS_API42_Enumerate);
	//delay=X_NDS_OS_Time_Tick_Per_Sec();
	sprintf(result_str,"LLT_FS_API42_Enumerate  started Drive=%c!!!",filenameTemp[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_FS_API42_Enumerate %s",filenameTemp);
/*--------XTVFS_MkDir------------*/
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));		
		status=XTVFS_MkDir(path);		
	    status=XFS_IsDir(path,&b_dir); 		
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status == XSTATUS_OK);
		}
	}
	

/*----XTVFS_GetDirSize----------*/
	path3[0]=filenameTemp[0];
	path3[1]=':';
	path3[2]='\0';

	status =XTVFS_GetDirSize(path3, &DirSize); 
	if(status!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"%s",path3);
		XERR_GO(status == XSTATUS_OK);
	}
	

/*------XTVFS_Enumerate------------*/	
	strcpy(path,path3);
	strcpy(path3+2,"\\test");
	status=FSTests_OpenFile(path3,&handleLocal,mode);
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
	status=FSTests_CloseFile(path3,&handleLocal);	
	if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);	
	status =XTVFS_Enumerate(path, XTVFS_MATCH_FILES, "*",99,DeleteFiles0);	
/*--------XTVFS_GFirst-------------*/
	sprintf(path2,"%s\\%s",path,"*.*");		
	status = XTVFS_GFirst(&statobj, path2); 	
	if(status!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"%s",path2);
		XERR_GO(status == XSTATUS_OK);
	}

/*------XTVFS_GNext------------*/	
	while(!XTVFS_GNext(&statobj)){}//go over all file in the folder
			
	status = XTVFS_GDone(&statobj);
/*--------XTVFS_RmDir------------*/

	for (i=0;i<10;i++)
	{					
		sprintf(path,"%c:\\dir%c",filenameTemp[0],(char)(48+i));
		status=XTVFS_RmDir(path);				
		if(status!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status == XSTATUS_OK);
		}
		
	}
	sprintf(path,"LLT_FS_API42_Enumerate Last dir %c:\\dir%c",filenameTemp[0],(char)(48+i));
	//XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_API42_Enumerate, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_API42_Enumerate, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
}

/*===========================Save_ROOT_DIR_CP0_Size=================================================*/
void LLT_FS_Save_ROOT_DIR(void)
{
	xtvfsFile handleLocal;
	XI64 place64;
	XI64 offset;	
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XI64 DirSize;
	//XTVFSSTATUS status;
	xtvfsStatusObject statobj;
	char path2[50];
	char path3[50];
	char data[15];
	char buffer[11];
	char result_str[HARM_MSG_DATA_LEN];

	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(Save_ROOT_DIR_CP0_Size);	

	path3[0]=filenameTemp[0];
	path3[1]=':';
	path3[2]='\0';
	strcpy(data,"DATA_OLD");
	/*--------XTVFS_GFirst------------*/
	sprintf(path2,"%s\\%s",path3,"*.*");		
	status = XTVFS_GFirst(&statobj, path2); 	
	if(status!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u,"%s",path2);
		XERR_GO(status == XSTATUS_OK);
	}


	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %s ",statobj.filename);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	if(!(strcmp(statobj.filename,"ROOT_DIR.CP0")))
	{
		DirSize=statobj.fsize;
		XI64GetLong(&DirSize, &sizeHigh, &sizeLow);
		status=FSTests_OpenFile(data,&handleLocal,mode);
		if(status!=XTVFS_SUCCEED)
			XERR_GO(status == XSTATUS_OK);
		sprintf(buffer,"%lu",sizeLow);			
		XTVFS_Write(handleLocal,buffer,strlen(buffer)+1,0);			
		sprintf(result_str,"XTVFS_Write ROOT_DIR.CP0 size= %s ",buffer);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		
	}

	status = XTVFS_GDone(&statobj);
	XI64SetLong(&offset, 0, 0);
	status=XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
	XTVFS_Read(handleLocal,buffer,sizeof(buffer));
	sscanf (buffer,"%lu",&sizeLow);
	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %lu \n",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
    XERR_GO(status == XSTATUS_OK);
	
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Save_ROOT_DIR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Save_ROOT_DIR, E_LLT_TEST_STATUS_FAILED);
	}
	//XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!!!!!!LLT_Reboot!!!!!!!!!!!!!!");
	
	LLT_SetResume(LLT_FS_Read_ROOT_DIR);
	//ResetSTB();
	
	//dir(Drive,"*");
	LLT_Reboot();
}
void LLT_FS_Read_ROOT_DIR(void)
{
	xtvfsFile handleLocal;
	XI64 place64;
	XI64 offset;	
    XULONG          sizeLow;
	XULONG          sizeLow1;
	XLONG           sizeHigh;
	//XTVFSSTATUS status;
	XTVFSFileStatus info;
	char path3[50];
	char data[15];
	char buffer[11];
	char result_str[HARM_MSG_DATA_LEN];

	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(Read_ROOT_DIR_CP0_Size);	

	path3[0]=filenameTemp[0];
	path3[1]=':';
	path3[2]='\0';
	strcpy(data,"DATA_OLD");
	XI64SetLong(&offset, 0, 0);
	status=FSTests_OpenFile(data,&handleLocal,mode);
	status=XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
	XTVFS_Read(handleLocal,buffer,sizeof(buffer));	
	sscanf (buffer,"%lu",&sizeLow);
	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %lu   \n",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	/*------------stat---------------------*/	
	status=XTVFS_stat("ROOT_DIR.CP0", &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow1);
	
	sprintf(result_str,"Tomer!!!stat7->>> result: %lu  XTVFSSTATUS=%d ",sizeLow1,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	if(status!=XTVFS_SUCCEED ||sizeLow1!=sizeLow)
			XERR_GO(status == XSTATUS_OK);	
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Read_ROOT_DIR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Read_ROOT_DIR, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
	//LLT_SetTestResult(LLT_Reboot, E_LLT_TEST_STATUS_PASSED);

}
void LLT_FS_Read_ROOT_DIR1(void)
{
	xtvfsFile handleLocal;
	XI64 place64;
	XI64 offset;	
    XULONG          sizeLow;
	XULONG          sizeLow1;
	XLONG           sizeHigh;
	//XTVFSSTATUS status;
	XTVFSFileStatus info;
	char path3[50];
	char data[15];
	char buffer[11];
	char result_str[HARM_MSG_DATA_LEN];

	strcpy(filenameTemp,filename);

	XDEBUG_DEFINE_FUNC(Read_ROOT_DIR_CP0_Size);	

	path3[0]=filenameTemp[0];
	path3[1]=':';
	path3[2]='\0';
	strcpy(data,"DATA_OLD");
	XI64SetLong(&offset, 0, 0);
	status=FSTests_OpenFile(data,&handleLocal,mode);
	status=XTVFS_Seek(handleLocal,&offset,XFS_SEEK_MODE_SET,&place64);
	XTVFS_Read(handleLocal,buffer,sizeof(buffer));	
	sscanf (buffer,"%lu",&sizeLow);
	sprintf(result_str,"XTVFS_Read ROOT_DIR.CP0 size= %lu   \n",sizeLow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	/*------------stat---------------------*/	
	status=XTVFS_stat("ROOT_DIR.CP0", &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow1);
	
	sprintf(result_str,"Tomer!!!stat7->>> result: %lu  XTVFSSTATUS=%d ",sizeLow1,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	if(status!=XTVFS_SUCCEED ||sizeLow1!=sizeLow)
			XERR_GO(status == XSTATUS_OK);	

	LLT_FS_Remove_1000();
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Read_ROOT_DIR1, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Read_ROOT_DIR1, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
	//LLT_SetTestResult(LLT_Reboot, E_LLT_TEST_STATUS_PASSED);

}
/*===========================Fill 5MB or over to Flash/Disk================================*/
/*This function open one file and fill it 5MB */
void LLT_FS_Fill_5_MB(void)
{			
	char result_str[HARM_MSG_DATA_LEN];	
	char fileNameTemp[15];
	int times;
	xtvfsFile handleLocal;
	int delay;
	int size;

	strcpy(fileNameTemp,filename);

	
	size=PAGESIZE;	
	XI64 offset;
	XI64 place64;
	XDEBUG_DEFINE_FUNC(Fill_5_MB_InFlash);	
	InvestigateFileName(fileNameTemp,&delay,&size,&times);
	if(fileNameTemp[4]=='X')
		delay=0;	
	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s  times=%d!!!",fileNameTemp,times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
/*------------OpenFile------------------*/
	status=FSTests_OpenFile(fileNameTemp,&handleLocal,mode);
	sprintf(result_str,"Fill_5_MB_InFlash  started Drive=%s handleLocal =%d delay=%d!!!",fileNameTemp,handleLocal,delay);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	XERR_GO(status == XSTATUS_OK);	

/*------------Write---------------------*/
	XI64SetLong(&offset, 0, 0);
	status=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
	sprintf(result_str,"Seek and start to Write the file  handleLocal=%d status=%d",handleLocal,status);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	status=writeToDevice_X_Times(fileNameTemp,times,delay,size);
	XERR_GO(status == XSTATUS_OK);	
	
	status=FSTests_CloseFile(fileNameTemp,&handleLocal);
	XERR_GO(status == XSTATUS_OK);	

	//dir(Drive,"*");
	XDEBUG_EXIT_POINT_N:

	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Fill_5_MB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Fill_5_MB, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");		
}
/*===========================Investigate filenameTemp and set the parameters================================*/
/*This function Investigate  filenameTemp with full path name and set the parameters */
void InvestigateFileName(char *fileNameTemp,int *delay,int *size,int *times)
{
	char result_str[HARM_MSG_DATA_LEN];

	XDEBUG_DEFINE_FUNC(InvestigateFileName);	

	*delay=X_NDS_OS_Time_Tick_Per_Sec();
	if(strlen(fileNameTemp)>0)
	{		
		if(fileNameTemp[3]=='1')		
			*size=PAGESIZE/4;//half kb					
		else if(fileNameTemp[3]=='2')		
			*size=PAGESIZE/2;//1 kb		
		else if(fileNameTemp[3]=='3')		
			*size=PAGESIZE;  //2kb
		else if(fileNameTemp[3]=='4')
			*size=1000;		 //1000 bytes
		else if(fileNameTemp[3]=='5')		
			*size=2000;		 //2000 bytes
		else if(fileNameTemp[3]=='6')		
			*size=4096;		 //4kb
		else
			*size=PAGESIZE;  //2kb
	}
	if(strlen(fileNameTemp)>1)
	{		
		if(fileNameTemp[4]<='9'&&(fileNameTemp[4]!='0'))
			*delay=*delay/(fileNameTemp[4]-'0');
		else
			*delay=0;		
	}
	if(strlen(fileNameTemp)>2)
	{		
		if(fileNameTemp[5]=='1')					
			*times=MB/(*size);
		else if(fileNameTemp[5]=='2')
			*times=2*MB/(*size);
		else if(fileNameTemp[5]=='3')
			*times=3*MB/(*size);
		else if(fileNameTemp[5]=='4')
			*times=4*MB/(*size);
		else
			*times=(MB*5-(5*CLUSTER_SIZE))/(*size);		
	}
	if(strlen(fileNameTemp)>3)
		*delay=0;
	sprintf(result_str,"fileNameTemp=%s delay=%d size=%d times=%d",fileNameTemp,*delay,*size,*times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
}

XTVFSSTATUS writeToDevice_X_Times(char *fileNameTemp,int times,int delay,int size)
{
	int status1;
	int i;
	int BytesSiezeThatRead;
	char tempbuf[CLUSTER_SIZE];
	XI64 null64;
	xtvfsFile handle;
	XDEBUG_DEFINE_FUNC(writeToDevice_X_Times);	

	//mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	BytesSiezeThatRead=0;

	XFS_Open(filename,mode,&null64,&handle);
	for (i=0;i<size;i++)
			tempbuf[i]=(char) ((i&0x3f)+48);
	XDEBUG_HIGH_REPORT_3(0u,"Filename = %s times = %d size = %d",fileNameTemp,times,size);
	for (i=0;i<times;i++)
	{				
		status1=XTVFS_Write(handle,tempbuf,size,0);		
		if(status1!=size )
		{									
			XDEBUG_HIGH_REPORT_3(0u,"ERROR when write %d Bytes i=%d status=%d ",((i)*size)+(int)status1,i,status1);
			return XTVFS_ERROR;
		}				
	}	
	XDEBUG_HIGH_REPORT_2(0u,"Last Write Fill_5_MB_InFlash %s Bytes=%d ",fileNameTemp,i*size);
	return XTVFS_SUCCEED;
}

void LLT_FS_XTVFS_CheckFileSystem(void)
{
	XFS_CHECK_RESULT result;
	XTVFSSTATUS status1;	
	XFS_CHECK_MODE mode_CheckFileSystem;

	XDEBUG_DEFINE_FUNC(LLT_FS_XTVFS_CheckFileSystem);	
	
	mode_CheckFileSystem =XFS_CHECK_MODE_CHECK;

	status1=XTVFS_CheckFileSystem (Drive,  mode_CheckFileSystem,  &result);
	XDEBUG_HIGH_REPORT_1(0u,"XTVFS_CheckFileSystem  XFS_CHECK_RESULT = %d .",result);
	XERR_GO(status1 == XSTATUS_OK);
	
	mode_CheckFileSystem =XFS_CHECK_MODE_FIX;
	status1=XTVFS_CheckFileSystem (Drive,  mode_CheckFileSystem,  &result);
	XDEBUG_HIGH_REPORT_1(0u,"XTVFS_CheckFileSystem  XFS_CHECK_RESULT = %d .",result);

	XDEBUG_EXIT_POINT_N:

	if (status1 == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_XTVFS_CheckFileSystem, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_XTVFS_CheckFileSystem, E_LLT_TEST_STATUS_FAILED);
	}
	//dir(Drive,"*");
}
void LLT_FS_XTVFS_GetPartLbl(void)
{
	char lableName[12]="TEST";	
	char lableNameTemp[12];
	XDEBUG_DEFINE_FUNC(LLT_FS_XTVFS_GetPartLbl);
	
	status=XTVFS_GetPartitionLabel(Drive,lableNameTemp);
	XDEBUG_HIGH_REPORT_1(0u,"XTVFS_GetPartitionLabel %s",lableNameTemp);
	XERR_GO(status == XSTATUS_OK);
	
	if(strcmp(lableNameTemp,lableName))
	{
		XDEBUG_HIGH_REPORT_2(0u,"PartitionLabel %s does not equal to lableName",lableNameTemp,lableName);
		status=XTVFS_ERROR;
	}
	
	
XDEBUG_EXIT_POINT_N:
	if (status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_XTVFS_GetPartLbl, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_XTVFS_GetPartLbl, E_LLT_TEST_STATUS_FAILED);
	}
}

/*===========================Fill_1000_Folders_InFlash=================================================*/
void LLT_FS_Fill_1000(void)
{
		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i,j,k,l,m;
	XTVFSSTATUS status1;

	XDEBUG_DEFINE_FUNC(LLT_FS_Fill_1000);	

	i=0;
	m=0;
	sprintf(result_str,"start LLT_FS_Fill_1000  Drive %c ",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));		
		status1=XTVFS_MkDir(path);		
	    	
		
		if(status1!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_MkDir failed = %d",status1);			
			XERR_GO(status1 == XSTATUS_OK);
		}
	}
	//XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\dir%c%c",filename[0],(char)(48+j),(char)(48+k));		
		status1=XTVFS_MkDir(path);		
	    
		if(status1!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_MkDir failed = %d",status1);
			XERR_GO(status1 == XSTATUS_OK);
		}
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
		sprintf(path,"%c:\\dir%c%c",filename[0],(char)(48+j),(char)(48+k));
		sprintf(path,"%s%c",path,(char)(48+l));
		status1=XTVFS_MkDir(path);		
	    
		if(status1!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"ERROR in %s",path);		
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status1 == XSTATUS_OK);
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
	
XDEBUG_EXIT_POINT_N:
	if (status1 == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Fill_1000, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Fill_1000, E_LLT_TEST_STATUS_FAILED);
	}
}
void LLT_FS_Remove_1000(void)
{
		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	int i,j,k,l,m;
	XTVFSSTATUS status1;

	XDEBUG_DEFINE_FUNC(LLT_FS_Remove_1000);	

	i=0;
	m=0;
	sprintf(result_str,"start LLT_FS_Remove_1000  Drive %c  DIR:",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	/*//dir(Drive,"*");*/
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\dir%c",filename[0],(char)(48+i));		
		status1=XTVFS_RmDir(path);		
	   
		
		if(status1!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_RmDir failed = %d",status1);
			XERR_GO(status1 == XSTATUS_OK);
		}
	}
	//XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\dir%c%c",filename[0],(char)(48+j),(char)(48+k));		
		status1=XTVFS_RmDir(path);		
	    	
		if(status1!=XTVFS_SUCCEED)
		{
			XDEBUG_HIGH_REPORT_1(0u,"XTVFS_RmDir failed = %d",status1);
			XERR_GO(status1 == XSTATUS_OK);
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
		status1=XTVFS_RmDir(path);		
	   	
		if(status1!=XTVFS_SUCCEED)
		{
			sprintf(result_str,"ERROR in %s",path);		
			XDEBUG_HIGH_REPORT_1(0u,"%s",path);
			XERR_GO(status1 == XSTATUS_OK);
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
	
	sprintf(result_str,"stoped LLT_FS_Remove_1000 Drive= %c path =%s ",filename[0],path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	
	XDEBUG_EXIT_POINT_N:
	if (status1 == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_FS_Remove_1000, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_FS_Remove_1000, E_LLT_TEST_STATUS_FAILED);
	}
}
void LLT_Remove_1000_Files(void)
{
	xtvfsFile handleLocal;		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	char data[15];
	char buffer[11];
	int i,j,k,l,m;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XTVFSSTATUS status1;
	XTVFSFileStatus info;


	XDEBUG_DEFINE_FUNC(Fill_1000_Files);	

	strcpy(data,"DATA_OLD");
	i=0;
	m=0;
	sprintf(result_str,"start Fill_1000_Files  Drive %c ",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\d%c",filename[0],(char)(48+i));		
		status1=XTVFS_Delete(filename);
		XERR_GO(status1 == XSTATUS_OK);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\d%c%c",filename[0],(char)(48+j),(char)(48+k));		
		status1=XTVFS_Delete(filename);
		XERR_GO(status1 == XSTATUS_OK);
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
		status1=XTVFS_Delete(filename);
		XERR_GO(status1 == XSTATUS_OK);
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
		status1=XTVFS_Delete(filename);
		XERR_GO(status1 == XSTATUS_OK);
		k++;
		if(k%10==0)
		{
			k=0;
			j++;
		}
		status1=FSTests_CloseFile(path,&handleLocal);
		XERR_GO(status1 == XSTATUS_OK);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);

	sprintf(result_str,"stoped remove 1000_Files Drive= %c path =%s ",filename[0],path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	status1=XTVFS_stat("ROOT_DIR.CP0", &info);
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);

	status1=FSTests_OpenFile(data,&handleLocal,mode);
	if(status1!=XTVFS_SUCCEED)
		XERR_GO(status1 == XSTATUS_OK);
	sprintf(buffer,"%lu",sizeLow);			
	XTVFS_Write(handleLocal,buffer,strlen(buffer)+1,0);			
	sprintf(result_str,"XTVFS_Write ROOT_DIR.CP0 size= %s ",buffer);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	XDEBUG_EXIT_POINT_N:
	if (status1 == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Fill_1000_Files, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Fill_1000_Files, E_LLT_TEST_STATUS_FAILED);
	}
	LLT_SetResume(LLT_FS_Read_ROOT_DIR1);
		
	LLT_Reboot();	
}
void LLT_Fill_1000_Files(void)
{
	xtvfsFile handleLocal;		
	char path[50];
	char result_str[HARM_MSG_DATA_LEN];
	char data[15];
	char buffer[11];
	int i,j,k,l,m;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XTVFSSTATUS xtvfs_status;
	XTVFSFileStatus info;


	XDEBUG_DEFINE_FUNC(Fill_1000_Files);	

	strcpy(data,"DATA_OLD");
	i=0;
	m=0;
	sprintf(result_str,"start Fill_1000_Files  Drive %c ",filename[0]);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	for (i=0;i<10;i++)	
	{			
		sprintf(path,"%c:\\d%c",filename[0],(char)(48+i));		
		xtvfs_status=FSTests_OpenFile(path,&handleLocal,mode);			
		XERR_GO(xtvfs_status == XSTATUS_OK);
		/*------------Write---------------------*/
		xtvfs_status=FSTests_OpenAndWrite(path,PAGESIZE,1,NULL);
		if(xtvfs_status!=PAGESIZE)
			XERR_GO(xtvfs_status == XSTATUS_OK);
		xtvfs_status=FSTests_CloseFile(path,&handleLocal);
		XERR_GO(xtvfs_status == XSTATUS_OK);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);
	j=1;
	k=0;
	for (i=10;i<100;i++)	
	{		
		sprintf(path,"%c:\\d%c%c",filename[0],(char)(48+j),(char)(48+k));		
		xtvfs_status=FSTests_OpenFile(path,&handleLocal,mode);	
		XERR_GO(xtvfs_status == XSTATUS_OK);
		/*------------Write---------------------*/
		xtvfs_status=FSTests_OpenAndWrite(path,PAGESIZE,1,NULL);
		if(xtvfs_status!=PAGESIZE)
			XERR_GO(xtvfs_status == XSTATUS_OK);
		xtvfs_status=FSTests_CloseFile(path,&handleLocal);
		XERR_GO(xtvfs_status == XSTATUS_OK);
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
		xtvfs_status=FSTests_OpenFile(path,&handleLocal,mode);	 		
		XERR_GO(xtvfs_status == XSTATUS_OK);
		/*------------Write---------------------*/
		xtvfs_status=FSTests_OpenAndWrite(path,PAGESIZE,1,NULL);
		if(xtvfs_status!=PAGESIZE)
			XERR_GO(xtvfs_status == XSTATUS_OK);
		xtvfs_status=FSTests_CloseFile(path,&handleLocal);
		XERR_GO(xtvfs_status == XSTATUS_OK);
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
		xtvfs_status=FSTests_OpenFile(path,&handleLocal,mode);	
		XERR_GO(xtvfs_status == XSTATUS_OK);
		
		xtvfs_status=FSTests_OpenAndWrite(path,PAGESIZE,1,NULL);
		if(xtvfs_status!=PAGESIZE)
			XERR_GO(xtvfs_status == XSTATUS_OK);
		k++;
		if(k%10==0)
		{
			k=0;
			j++;
		}
		xtvfs_status=FSTests_CloseFile(path,&handleLocal);
		XERR_GO(xtvfs_status == XSTATUS_OK);
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s",path);

	sprintf(result_str,"stoped Fill_1000_Files Drive= %c path =%s ",filename[0],path);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	xtvfs_status=XTVFS_stat("ROOT_DIR.CP0", &info);
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);

	xtvfs_status=FSTests_OpenFile(data,&handleLocal,mode);
	if(xtvfs_status!=XTVFS_SUCCEED)
		XERR_GO(xtvfs_status == XSTATUS_OK);
	sprintf(buffer,"%lu",sizeLow);			
	XTVFS_Write(handleLocal,buffer,strlen(buffer)+1,0);			
	sprintf(result_str,"XTVFS_Write ROOT_DIR.CP0 size= %s ",buffer);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);

	XDEBUG_EXIT_POINT_N:
	if (xtvfs_status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Fill_1000_Files, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Fill_1000_Files, E_LLT_TEST_STATUS_FAILED);
	}
	LLT_SetResume(LLT_FS_Read_ROOT_DIR1);
		
	LLT_Reboot();
}
void LLT_SetResu_Rd_Rt_D(void)
{
	LLT_SetTestResult(LLT_SetResu_Rd_Rt_D, E_LLT_TEST_STATUS_PASSED);
	LLT_SetResume(LLT_FS_Read_ROOT_DIR1);		
	LLT_Reboot();

}
unsigned long FSTests_Read_And_compare(xtvfsFile handle,int numbytes,int numofreads,int compare,char *whichBuffer)
{
	char file[2049];
	char res_str[255];
	XTVFSSTATUS fs;
	int readnumbytes,i,j;
	unsigned long place = 0;
	//xtvfsFile handle;
	XI64 place64,offset;
	long dummy;
	unsigned long sum_of_reads=0;
XDEBUG_DEFINE_FUNC(FSTests_Read_And_compare);
	//FileIsOpen(filename,&handle);
	if(compare)
	{
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(handle,&offset,(XFS_SEEK_MODE)1,&place64);
		XI64GetLong(&place64, &dummy, (XULONG*)&place);
		if(fs!=XTVFS_SUCCEED)
		{
			
			return 0xffffffff;/*failure*/
		}
	}
	//file=whichBuffer;
	/*if(file==NULL)
		file=statBuff0;*/

	for(/*place=0,*/j=0;j<numofreads;j++)
	{
		readnumbytes=XTVFS_Read(handle,file,numbytes);
		sum_of_reads+=readnumbytes;
		/* Comparing:*/
		if(compare)
			for (i=1;i<(readnumbytes);i++)
			{
				place++;
				if((unsigned)file[i]!=(place&0x3f)+48)
				{
					if(file[i]==(char)47)
						place=0;
					else
					{
						sprintf(res_str,"After %d bytes, read : %c instead of : %c.\n",i,(char)file[i],(char)((place&0x3f)+48));
						XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
						//return 0xffffffff;/*failure*/
					}
				}
			}
	}

	return sum_of_reads;
} 
XTVFSSTATUS readFromDevice_X_Times(xtvfsFile handleLocal,int times,int delay,int size)
{
	char result_str[CLUSTER_SIZE];
	int fs;
	int i;
	int j;
	int BytesSiezeThatRead=0;

	XDEBUG_DEFINE_FUNC(readFromDevice_X_Times);	
	XDEBUG_HIGH_REPORT_2(0u," Read_5_MB_InFlash times = %d size=%d ",times,size);
	BytesSiezeThatRead=0;
	for (i=1;i<=times;i++)
	{
		X_NDS_OS_Time_Delay(delay);		
		//fs=FSTests_Read_And_compare(handleLocal,size,1,1,NULL);	
		fs=XTVFS_Read(handleLocal,result_str,size);
		BytesSiezeThatRead=BytesSiezeThatRead+fs;
		if(fs!=size)
		{		
			
			//sprintf(result_str,"ERROR when Read %d Bytes i=%d fs=%d handleLocal=%d",((i-1)*size)+(int)fs,i,fs,handleLocal);
			XDEBUG_HIGH_REPORT_4(0u,"ERROR when Read %d Bytes i=%d fs=%d handleLocal=%d",((i-1)*size)+(int)fs,i,fs,handleLocal);
			XTVFS_Close(handleLocal);
			XERR_GO(fs == size);	
		}
		for ( j=0 ; j < size ; j++)
		{			
			if(result_str[j]!=(j&0x3f)+48)
			{								
				XDEBUG_HIGH_REPORT_3(0u,"After %d bytes, read : %c instead of : %c.\n",j,(char)result_str[j],(char)((j&0x3f)+48));
				XTVFS_Close(handleLocal);
				XERR_GO(result_str[j] == (j&0x3f)+48);				
			}
		}
		if(i%100==0)
		{
			//sprintf(result_str,"Read %d Bytes i=%d fs=%d handleLocal=%d",(i*size)+fs,i,fs,handleLocal);
			XDEBUG_HIGH_REPORT_4(0u,"Read %d Bytes i=%d fs=%d handleLocal=%d",(i*size)+fs,i,fs,handleLocal);
		}
		
	}
	XTVFS_Close(handleLocal);
	
	
	//sprintf(result_str,"Last Read_5_MB_InFlash BytesSiezeThatRead= %d ",BytesSiezeThatRead);
	XDEBUG_HIGH_REPORT_1(0u,"Last Read_5_MB_InFlash BytesSiezeThatRead= %d ",BytesSiezeThatRead);
	return XTVFS_SUCCEED;
XDEBUG_EXIT_POINT_N:
	return XTVFS_ERROR;
}
/*============================================================================*\
  \Function Read_5_MB_InFlash
  \Description: This function open data file and fill it 5MB.
  \Parameters:
	_in_	filename	- The file name to be read from.
	_out_	handle		- The file identifier.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
void LLT_Read_5_MB(void)
{
	int times;
	int delay;
	int size;	
	char result_str[HARM_MSG_DATA_LEN];
	int i;
	XTVFSSTATUS xtvfs_status;
	XI64 offset;
	XI64 place64;
	xtvfsFile handleLocal;	

	XDEBUG_DEFINE_FUNC(LLT_Read_5_MB);	

	size=PAGESIZE;
	InvestigateFileName(filename,&delay,&size,&times);
	if(!(strcmp(filename,"B:\\XXXX")))
		delay=(X_NDS_OS_Time_Tick_Per_Sec())/15;
		
/*------------OpenFile------------------*/
	xtvfs_status=FSTests_OpenFile(filename,&handleLocal,mode);
	sprintf(result_str,"Read 5MB from Flash  started Drive=%s  open handleLocal=%d delay=%d size=%d times=%d!!!",filename,handleLocal,delay,size,times);
	XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
	XERR_GO(xtvfs_status == XSTATUS_OK);
/*------------Read---------------------*/
	XI64SetLong(&offset, 0, 0);
	if(strlen(filename)>3)
	{
		if(filename[3]<='9')
		{
			for(i=0;i<filename[3]-'0';i++)
			{
				xtvfs_status=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
				sprintf(result_str,"Seek and start to read the file  handleLocal=%d xtvfs_status=%d",handleLocal,xtvfs_status);
				XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
				
				xtvfs_status=readFromDevice_X_Times(handleLocal,times,delay,size);
				XERR_GO(xtvfs_status == XSTATUS_OK);							
			}
		}
		else
		{
			xtvfs_status=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
			sprintf(result_str,"Seek and start to read the file  handleLocal=%d xtvfs_status=%d",handleLocal,xtvfs_status);
			XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
			xtvfs_status=readFromDevice_X_Times(handleLocal,times,delay,size);
			XERR_GO(xtvfs_status == XSTATUS_OK);
		}
	}
	else
	{
		xtvfs_status=XTVFS_Seek(handleLocal,&offset,(XFS_SEEK_MODE)0,&place64);
		sprintf(result_str,"Seek and start to read the file  handleLocal=%d xtvfs_status=%d",handleLocal,xtvfs_status);
		XDEBUG_HIGH_REPORT_1(0u,"%s",result_str);
		xtvfs_status=readFromDevice_X_Times(handleLocal,times,delay,size);
		XERR_GO(xtvfs_status == XSTATUS_OK);
	}
	//status=FSTests_CloseFile(filename,&handleLocal);
	
	XDEBUG_EXIT_POINT_N:
	if (xtvfs_status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Read_5_MB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Read_5_MB, E_LLT_TEST_STATUS_FAILED);
	}				
}
void LLT_Write_5MB_Read_2KB(void)
{
	XTVFSSTATUS xtvfs_status;
	xtvfs_status = FSTests_MultipleThreads(23);
	if (xtvfs_status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_2KB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_2KB, E_LLT_TEST_STATUS_FAILED);
	}			
}
void LLT_Write_5MB_Read_05KB(void)
{
	XTVFSSTATUS xtvfs_status;
	xtvfs_status = FSTests_MultipleThreads(24);
	if (xtvfs_status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_05KB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_05KB, E_LLT_TEST_STATUS_FAILED);
	}		
}
void LLT_Write_5MB_Read_4KB(void)
{
	XTVFSSTATUS xtvfs_status;
	xtvfs_status = FSTests_MultipleThreads(25);
	if (xtvfs_status == XTVFS_SUCCEED)
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_4KB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_Write_5MB_Read_4KB, E_LLT_TEST_STATUS_FAILED);
	}		
}

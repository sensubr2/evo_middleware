/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Catalog management unit test
*  File Name           :  appcatalog_stubs.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  stubs to functions accessed by appcatalog.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "api_ffs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"

#include "apirtc.h"


static ApplicationInfo* appInfoStubs[5] = {0};
static USHORT callCountHeader = 0, callCountCreateDirName = 0, callCountDeleteDir = 0,
			callCountDeleteElement = 0, callCountAppInfoDestroy = 0, callCountIncrementPtr =0;
static BOOLEAN FAIL_MALLOC = FALSE, FAIL_DELETE_DIR = FALSE;

int genericFlag = 0;
int failurecaseFlag = 0;
int callCountCurrentElement = 0;


static void createApplicationInfoStub(ApplicationInfo** appInfo);


LocalDataSource* Test_getTheLocalDataSource();
UBYTE* Test_getIsInitialised();
void set_theLocalDataSource(BOOLEAN val);
void set_isInitialised(BOOLEAN val);

USHORT getCount(int indx);
void createAppInfoStubs(void);
void destroyAppInfoStubs(void);
void updateDownloadStatus(int indx, DownLoadStatus status);
void updateDirDelErrorFlag(BOOLEAN value);
void updateMallocErrorFlag(BOOLEAN value);
void resetCount(void);
void* APIMalloc(unsigned int size);
void APIFree(void *ptr);
STATUS APISendSelfEvent (unsigned long event, void *payload, int payload_length);

/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	if(FAIL_MALLOC)
	{
		printf("\nstub:: not allocating memory\n");
	}
	else
	{
		ptr = malloc(size);
		printf("\nstub:: allocated 0x%x\n",ptr);
	}
	return ptr;
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing 0x%x\n",ptr);
	if(ptr)
		free(ptr);
}


void set_theLocalDataSource(BOOLEAN val)
{
	LocalDataSource* ld = NULL;
	
	ld = Test_getTheLocalDataSource();

	ld->isModified = val;
	ld->ndsTime.mjd = val;
	ld->ndsTime.mutc = val;
	ld->numRecords = 2;
}

void set_isInitialised(BOOLEAN val)
{
	UBYTE* isInit = NULL;

	isInit = Test_getIsInitialised();

	*isInit = val;
}


/*following have been added to resolve linking errors.*/

STATUS AppInfo_Destroy(ApplicationInfo* appInfo)
{
	callCountAppInfoDestroy++;
	return OK;
}

ListError AppInfoList_Destroy(AppInfoList** list)
{
	if(genericFlag == 2)
		return LIST_NULL;
	else
		return LIST_OK;
}

STATUS APISendSelfEvent (unsigned long event, void *payload, int payload_length)
{
	return 0;
}

ListError AppInfoList_GetElementAtIndex(AppInfoList * list, LONG idx, ApplicationInfo ** appInfo)
{
	if(failurecaseFlag == 2)
	{
		*appInfo = appInfoStubs[2];		
	}
	return LIST_OK;
}

ListError AppInfoList_CurrentPointerToHead(AppInfoList* list)
{
	if(callCountHeader == 1)/*for clean test case with empty list.*/
		callCountCurrentElement =5;
	
	callCountHeader++;
	return LIST_OK;
}

ListError AppInfoList_GetCurrentElement(AppInfoList* list, ApplicationInfo** appInfo)
{
	if(genericFlag == 100) /* 100 - to create list*/
	{
	
		if(callCountCurrentElement > 4)
		{
			callCountCurrentElement = 0;
			*appInfo = NULL;
		}
		else
		{
			*appInfo = appInfoStubs[callCountCurrentElement];
		}
		callCountCurrentElement++;
	}
	else
	{
		switch(genericFlag)
		{
			case 3:
				*appInfo = appInfoStubs[1];
				break;
			case 4:
				*appInfo = appInfoStubs[2];
				break;
			case 5:
				*appInfo = appInfoStubs[3];
				break;
			case 6:
				*appInfo = NULL;
				break;		
			default:
				*appInfo = appInfoStubs[4];
			break;
		}
	}
	
	return LIST_OK;
}

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
	FFS_ERROR status = FFS_ERR_OK;
	callCountDeleteDir++;

	if(FAIL_DELETE_DIR)
	{
		status = FFS_ERR_OUT_OF_SPACE;
	}
	
	return status;
}

ListError AppInfoList_DeleteCurrentElement(AppInfoList* list)
{
	callCountDeleteElement++;
	AppInfo_Destroy(NULL);

	return LIST_OK;
}

ListError AppInfoList_IncrementCurrentPointer(AppInfoList* list)
{
	return LIST_OK;
}

ListError AppInfoList_Create(AppInfoList** list)
{
	return LIST_OK;
}

ListError AppInfoList_AddElement(AppInfoList* list,ApplicationInfo* appInfo)
{
	return LIST_OK;
}

ListError AppInfoList_GetSerializedListSize(AppInfoList* list,ULONG* data)
{
	if(failurecaseFlag == 1)
		*data = 0;
	else
		*data = 3;
	return LIST_OK;
}

ListError AppInfoList_GetNumElements(AppInfoList* list,ULONG* data)
{
	if(failurecaseFlag == 1)
		*data = 0;
	else
		*data = 3;
	return LIST_OK;
}

ListError AppInfoList_FilterElements(AppDataSource dataSource, appCatalogFilter* appCatalogFilterParam)
{
	if(failurecaseFlag == 1)
		return LIST_ERROR;
	else
		return LIST_OK;
}

ListError AppInfoList_SetCurrentPointerIndex(AppInfoList* list, ULONG idx)
{
	return LIST_OK;
}

USHORT AppInfo_GetSerializedSize(ApplicationInfo* appInfo)
{
	return LIST_OK;
}

void CloneString(char** dst,char* src)
{
}

STATUS AppInfo_Serialize(ApplicationInfo* appInfo, UBYTE** data, ULONG* length)
{
	UBYTE* temp = APIMalloc(10 * sizeof(char));

	*length = 10;
	strcpy((char *)temp,"testdata");
	*data = temp;
	return OK;
}

STATUS AppInfo_DeSerialize(ApplicationInfo** appInfo, UBYTE* buffer, ULONG lenghth)
{
	*appInfo = appInfoStubs[2];	
	return OK;
}

STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData)
{
	return OK;
}

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
	if(genericFlag == 1)
		return ERROR;
	else		
    	return OK;
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
	return OK;
}

FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
	if(genericFlag == 10)
		return FFS_ERR_FILE;
	else
		return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create, ULONG *file_id, const ULONG open_flag)
{
	int static temp = 0;
	if(genericFlag == 11)
	{
		*file_id = 0;
		return FFS_ERR_FILE;
	}
	else if(genericFlag == 12 && temp == 0)
	{
		temp = 1;
		return FFS_ERR_FILE_NOT_FOUND;
	}
	else if(genericFlag == 12 && temp == 1)
	{
		temp = 0;
		return FFS_ERR_OK;
	}
	else if(genericFlag == 15 && temp == 0)
	{
		temp++;
		return FFS_ERR_OK;
	}
	else if(genericFlag == 15 && temp == 1)
	{
		temp = 0;
		return FFS_ERR_FILE_NOT_FOUND;
	}
	else
	{
		return FFS_ERR_OK;
	}
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,ULONG write_flag)
{
	if(genericFlag == 13 || failurecaseFlag == 3)
		return FFS_ERR_FILE;
	else
		return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
                        UBYTE *data,  ULONG * length)
{
	ULONG temp = 123;

	
	if(genericFlag == 13)
	{
		return FFS_ERR_FILE;
	}
	else if(genericFlag == 14)
	{
		return FFS_ERR_END_OF_FILE;
	}
	else
	{
		*data = temp;	
		return FFS_ERR_OK;
	}
}
FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_GetNoOfActiveFileNames (UBYTE *dir_name, ULONG *no_of_active_files)
{
	if(genericFlag == 8 || genericFlag == 9)
		*no_of_active_files = 2;
	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_GetAllActiveFileNames( UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
	if(genericFlag == 9)
	{
		ffs_active_file_info->no_of_active_files = 2;
		strcpy((char *)ffs_active_file_info->p_active_file_names[0].file_name, "test/appstore/");
		strcpy((char *)ffs_active_file_info->p_active_file_names[1].file_name, "appstore/");

	}

	return FFS_ERR_OK;
}


void createAppInfoStubs()
{
	
	createApplicationInfoStub(&appInfoStubs[0]);
	createApplicationInfoStub(&appInfoStubs[1]);
	createApplicationInfoStub(&appInfoStubs[2]);
	createApplicationInfoStub(&appInfoStubs[3]);
	createApplicationInfoStub(&appInfoStubs[4]);
	
	appInfoStubs[0]->providerID = 1;
	appInfoStubs[0]->appID = 1;
	appInfoStubs[0]->version = (UBYTE*)"1.0";
	appInfoStubs[0]->downLoadState = DOWNLOAD_FINISHED;
	appInfoStubs[0]->storageData.size = 10;
		
	appInfoStubs[1]->providerID = 1;
	appInfoStubs[1]->appID = 2;
	appInfoStubs[1]->version = (UBYTE*)"1.0";
	appInfoStubs[1]->downLoadState = DOWNLOAD_FINISHED;
	appInfoStubs[1]->storageData.size = 10;

	appInfoStubs[2]->providerID = 1;
	appInfoStubs[2]->appID = 3;
	appInfoStubs[2]->version = (UBYTE*)"1.0";
	appInfoStubs[2]->downLoadState = DOWNLOAD_FINISHED;
	appInfoStubs[2]->numFiles = 2;
	appInfoStubs[2]->files = APIMalloc(appInfoStubs[2]->numFiles * sizeof(UBYTE*));
	if(appInfoStubs[2]->files)
	{
		appInfoStubs[2]->files[0] = (UBYTE*)APIMalloc(10*sizeof(char));
		strcpy((char*)appInfoStubs[2]->files[0],(char*)"testfile1.1");
	
		appInfoStubs[2]->files[1] = (UBYTE*)APIMalloc(10*sizeof(UBYTE));
		strcpy((char *)appInfoStubs[2]->files[1],(char*)"testfile1.2");	
	}
	appInfoStubs[2]->signallingData.transportData.URI = (UBYTE *)APIMalloc(10 * sizeof(char));
	appInfoStubs[2]->signallingData.transportData.rootDir = (UBYTE *)APIMalloc(10 * sizeof(char));
	appInfoStubs[2]->storageData.size = 10;

	appInfoStubs[3]->providerID = 1;
	appInfoStubs[3]->appID = 4;
	appInfoStubs[3]->version = (UBYTE*)"1.0";
	appInfoStubs[3]->downLoadState = DOWNLOAD_FINISHED;
	appInfoStubs[3]->storageData.size = 10;

	appInfoStubs[4]->providerID = 1;
	appInfoStubs[4]->appID = 5;
	appInfoStubs[4]->version = (UBYTE*)"1.0";
	appInfoStubs[4]->downLoadState = DOWNLOAD_FINISHED;
	appInfoStubs[4]->storageData.size = 10;

	
}

void destroyAppInfoStubs()
{
	APIFree(appInfoStubs[0]);
	APIFree(appInfoStubs[1]);
	
	APIFree(appInfoStubs[2]->files[0]);
	APIFree(appInfoStubs[2]->files[1]);
	APIFree(appInfoStubs[2]->files);
	APIFree(appInfoStubs[2]->signallingData.transportData.URI);
	APIFree(appInfoStubs[2]->signallingData.transportData.rootDir);
	APIFree(appInfoStubs[2]);
	APIFree(appInfoStubs[3]);
	APIFree(appInfoStubs[4]);
}

void updateDownloadStatus(int indx, DownLoadStatus status)
{
	appInfoStubs[indx]->downLoadState = status;
}

void updateDirDelErrorFlag(BOOLEAN value)
{
	FAIL_DELETE_DIR = value;
}

void updateMallocErrorFlag(BOOLEAN value)
{
	FAIL_MALLOC = value;
}

void resetCount()
{
	callCountHeader = 0;
	callCountCurrentElement = 0;
	callCountCreateDirName = 0;
	callCountDeleteDir = 0;
	callCountDeleteElement = 0;
	callCountAppInfoDestroy = 0;
	callCountIncrementPtr =0;
	FAIL_MALLOC = FALSE;
	FAIL_DELETE_DIR = FALSE;
}

USHORT getCount(int indx)
{
	USHORT count;
	switch(indx)
	{
		case 0:/*callCountHeader*/
			count = callCountHeader;
			break;
		case 1:/*callCountCurrentElement*/
			count = callCountCurrentElement;
			break;
		case 2:/*callCountCreateDirName*/
			count = callCountCreateDirName;
			break;
		case 3:/*callCountDeleteDir*/
			count = callCountDeleteDir;
			break;
		case 4:/*callCountDeleteElement*/
			count = callCountDeleteElement;
			break;
		case 5:/*callCountAppInfoDestroy*/
			count = callCountAppInfoDestroy;
			break;
		case 6:/*callCountIncrementPtr*/
			count = callCountIncrementPtr;
			break;
		default:
			count = -1;
	}
	return count;
}

static void createApplicationInfoStub(ApplicationInfo** appInfo)
{
	ApplicationInfo* aInfo;
	aInfo = APIMalloc(sizeof(ApplicationInfo));
	memset(aInfo,0,sizeof(ApplicationInfo));

	*appInfo = aInfo;
}

STATUS AppInfo_Clone(ApplicationInfo* inAppInfo,ApplicationInfo** cloneAppInfo)
{
	int i = 0;
	ApplicationInfo *appInfo = NULL;
	if(inAppInfo)
	{
		appInfo = APIMalloc(sizeof(ApplicationInfo));
		memset(appInfo,0,sizeof(ApplicationInfo));
		appInfo->providerID = inAppInfo->providerID;
		appInfo->appID = inAppInfo->appID;
		if(inAppInfo->version)
		{
			appInfo->version = APIMalloc((strlen(inAppInfo->version) +1)* sizeof(UBYTE));
			strcpy(appInfo->version,inAppInfo->version);
		}
		appInfo->type = inAppInfo->type;
		appInfo->signallingData.transportData.protocol = inAppInfo->signallingData.transportData.protocol;
		if(inAppInfo->signallingData.transportData.URI)
		{
			appInfo->signallingData.transportData.URI = APIMalloc((strlen(inAppInfo->signallingData.transportData.URI)+1) * sizeof(UBYTE));
			strcpy(appInfo->signallingData.transportData.URI,inAppInfo->signallingData.transportData.URI);
		}
		if(inAppInfo->signallingData.transportData.rootDir)
		{
			appInfo->signallingData.transportData.rootDir = APIMalloc((strlen(inAppInfo->signallingData.transportData.rootDir)+1) * sizeof(UBYTE));
			strcpy(appInfo->signallingData.transportData.rootDir,inAppInfo->signallingData.transportData.rootDir);
		}

		appInfo->signallingData.transportData.appFileList.numFiles = inAppInfo->signallingData.transportData.appFileList.numFiles;
		if(inAppInfo->signallingData.transportData.appFileList.fileUrl)
		{
			appInfo->signallingData.transportData.appFileList.numFiles = inAppInfo->signallingData.transportData.appFileList.numFiles;
			appInfo->signallingData.transportData.appFileList.fileUrl = APIMalloc(inAppInfo->signallingData.transportData.appFileList.numFiles * sizeof(UBYTE*));
			for(i=0; i < inAppInfo->signallingData.transportData.appFileList.numFiles; i++)
			{
				appInfo->signallingData.transportData.appFileList.fileUrl[i] = APIMalloc(strlen(inAppInfo->signallingData.transportData.appFileList.fileUrl[i])+1);
				strcpy(appInfo->signallingData.transportData.appFileList.fileUrl[i],inAppInfo->signallingData.transportData.appFileList.fileUrl[i]);
			}
		}
		if(inAppInfo->editorialData.numIconInfos>0)
		{
			appInfo->editorialData.numIconInfos = inAppInfo->editorialData.numIconInfos;
			appInfo->editorialData.IconInfos[0].location = APIMalloc(strlen(inAppInfo->editorialData.IconInfos[0].location)+1);
			strcpy(appInfo->editorialData.IconInfos[0].location,inAppInfo->editorialData.IconInfos[0].location);
		}		
		appInfo->storageData.isRequired = inAppInfo->storageData.isRequired;
		appInfo->downLoadState = inAppInfo->downLoadState;
		appInfo->refCount = 0;

		*cloneAppInfo = appInfo;
		printf("AppInfo_Clone stub: *cloneAppInfo [0x%x]\n",*cloneAppInfo);
	}
	return 0;
}



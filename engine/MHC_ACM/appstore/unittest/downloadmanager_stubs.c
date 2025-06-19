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
*  Task/Module Name    :  DownloadManager unit test
*  File Name           :  downloadmanager_stubs.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  stubs for API calls made outside downloadmanager.c.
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

#include "CUnit.h"

#include "type.h"
#include "apitype.h"
#include "unzip.h"

typedef ULONG       OBJ_TAG;

#include "api_ffs.h"
#include "appinfo.h"
#include "datasource.h"
#include "serviceaccesslayer.h"
#include "downloadmanager.h"
#include "downloadmanager_stubs.h"
#include "manifest.h"


static BOOLEAN FAIL_MALLOC = FALSE;
static int FAIL_MALLOC_count = 0;
static int ldsOpenCount = 0;
static int ldsCloseCount = 0;
static int ldsCleanCount = 0;
static BOOLEAN failFFSDelete = FALSE;
static DM_TestID currentTestID = TESTID_NONE;
static BOOLEAN failFFSCreateDir = FALSE;
static BOOLEAN failFFSOpen = FALSE;
static BOOLEAN failFFSWrite = FALSE;
static BOOLEAN failGetFileInfo = FALSE;
static BOOLEAN failFFSRead = FALSE;
static BOOLEAN failHandleManifestFile = FALSE;
static unzFile unzOpen_file = NULL;
static int unzGoToFirstFile_status = UNZ_OK;
static int unzLocateFile_status = UNZ_OK;
static int unzGetCurrentFileInfo_status = UNZ_OK;
static unz_file_info unzGetCurrentFileInfo_fInfo;
static int unzReadCurrentFile_size = 0;
static int unzOpenCurrentFile_status = UNZ_OK;
static FFS_ERROR APIFFS_Close_status = FFS_ERR_OK;
static FFS_ERROR APIFFS_Delete_status = FFS_ERR_OK;
static BOOLEAN checkDownloadStatus = FALSE;
static int downloadStatus = 0;
static ApplicationInfo ldsAppInfoArr[2];
static int unzClose_status = 0;
static int unzCloseCurrentFile_status=0;

void* APIMalloc(unsigned int size);
void APIFree(void *ptr);

void resetAllCounts(StubsAPICallCount *apiCallCount)
{
	ldsOpenCount = 0;
	ldsCloseCount =0;
	ldsCleanCount = 0;
	currentTestID = TESTID_NONE;
	FAIL_MALLOC = FALSE;
	failFFSDelete = FALSE;
	failFFSCreateDir = FALSE;
	failFFSOpen = FALSE;
	failFFSWrite = FALSE;
	failGetFileInfo = FALSE;
	failFFSRead = FALSE;
	failHandleManifestFile = FALSE;
	unzOpen_file = NULL;
	unzGoToFirstFile_status = UNZ_OK;
	unzLocateFile_status = UNZ_OK;
	unzGetCurrentFileInfo_status = UNZ_OK;
	unzGetCurrentFileInfo_fInfo.uncompressed_size = 0U;
	unzReadCurrentFile_size = 0;
	unzOpenCurrentFile_status = UNZ_OK;
	APIFFS_Close_status = FFS_ERR_OK;
	APIFFS_Delete_status = FFS_ERR_OK;
	checkDownloadStatus = FALSE;
	downloadStatus = 0;
	FAIL_MALLOC_count = 0;
	unzClose_status = 0;
	unzCloseCurrentFile_status = 0;

	if(apiCallCount)
	{
		ldsOpenCount = apiCallCount->ldsOpenCount;
		ldsCloseCount =apiCallCount->ldsCloseCount;
		ldsCleanCount = apiCallCount->ldsCleanCount;
		FAIL_MALLOC = apiCallCount->FAIL_MALLOC;
		currentTestID = apiCallCount->testID;
		failFFSDelete = apiCallCount->failFFSDelete;
		failFFSCreateDir = apiCallCount->failFFSCreateDir;
		failFFSOpen = apiCallCount->failFFSOpen;
		failFFSWrite = apiCallCount->failFFSWrite;
		failGetFileInfo = apiCallCount->failGetFileInfo;
		failFFSRead = apiCallCount->failFFSRead;
		failHandleManifestFile = apiCallCount->failHandleManifestFile;
		unzOpen_file = apiCallCount->unzOpen_file;
		unzGoToFirstFile_status = apiCallCount->unzGoToFirstFile_status;
		unzLocateFile_status = apiCallCount->unzLocateFile_status;
		unzGetCurrentFileInfo_status = apiCallCount->unzGetCurrentFileInfo_status;
		unzGetCurrentFileInfo_fInfo.uncompressed_size = apiCallCount->unzGetCurrentFileInfo_fInfo.uncompressed_size;
		unzReadCurrentFile_size = apiCallCount->unzReadCurrentFile_size;
		unzOpenCurrentFile_status = apiCallCount->unzOpenCurrentFile_status;
		APIFFS_Close_status = apiCallCount->APIFFS_Close_status;
		APIFFS_Delete_status = apiCallCount->APIFFS_Delete_status;
		checkDownloadStatus = apiCallCount->checkDownloadStatus;
		downloadStatus = apiCallCount->downloadStatus;
		FAIL_MALLOC_count = apiCallCount->FAIL_MALLOC_count;
		unzClose_status = apiCallCount->unzClose_status;
		unzCloseCurrentFile_status = apiCallCount->unzCloseCurrentFile_status;
	}
}
/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	printf("\nAPIMalloc stub :: size %d, FAIL_MALLOC_count [%d] \n",size,FAIL_MALLOC_count);
	if(FAIL_MALLOC && --FAIL_MALLOC_count < 1)
	{
		FAIL_MALLOC_count = 0;
		printf("\nAPIMalloc stub:: not allocating memory\n");
	}
	else
	{
		ptr = (void *)malloc(size);
		printf("\nAPIMalloc stub:: allocated 0x%x\n",ptr);
	}
	return ptr;
}
void APIFree(void *ptr)
{
	printf("\nAPIFree stub:: freeing 0x%x\n",ptr);
	free(ptr);
}

STATUS AppInfo_Destroy(ApplicationInfo *appInfo)
{
	return 0;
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
void CloneString(char** dst,char* src)
{
	if(dst && src)
	{
		*dst = APIMalloc(strlen(src)+1);
		strcpy(*dst,src);
	}
}

STATUS LocalDataSource_Open()
{
	STATUS status = LOCAL_DATASOURCE_OK;
	if(TESTID_SALREPLYHANDLER == currentTestID)
	{
		status = ldsOpenCount++ == 0 ? LOCAL_DATASOURCE_ERROR_READING_FILE : LOCAL_DATASOURCE_OK;
	}
	else
	{
		switch(ldsOpenCount++)
		{
			case 0:
				status = LOCAL_DATASOURCE_ERROR_READING_FILE;
				break;
			case 1:
				status= LOCAL_DATABASE_GENERAL_ERROR;
				break;
			case 2:
				status = LOCAL_DATASOURCE_ERROR_CREATING_FILE;
				break;
			case 3:
				status = LOCAL_DATASOURCE_ERROR_READING_FILE;
				break;
			case 4:
				status = LOCAL_DATASOURCE_ERROR_WRITING_FILE;
				break;
			case 5:
				status = LOCAL_DATASOURCE_ALREADY_OPEN;
				break;
			case 6:
				status = LOCAL_DATASOURCE_NO_APP_IN_DATABASE;
				break;
			case 7:
			default:
				status = LOCAL_DATASOURCE_OK;
		}
	}
	return status;
}

STATUS LocalDataSource_GetLastDownloadTime(ULONG* lastDownloadTime)
{
	return OK;
}

STATUS LocalDataSource_Close()
{
	STATUS status = LOCAL_DATASOURCE_OK;
	status = ldsCloseCount++ == 0 ? ERROR : LOCAL_DATASOURCE_OK;
	return status;
}

STATUS LocalDataSource_RemovebyID(ULONG providerID, ULONG appID, UBYTE *version)
{
	return 0;
}
STATUS LocalDataSource_Delete(ApplicationInfo* appInfo)
{
	return 0;
}

STATUS LocalDataSource_DeleteAll()
{
	return 0;
}
STATUS LocalDataSource_UpdateAppInfoDetails(ULONG providerID, ULONG appID, UBYTE *version, UBYTE *uri, UBYTE *rootDirName)
{
	return 0;
}
STATUS LocalDataSource_Clean()
{
	STATUS status = LOCAL_DATASOURCE_OK;
	switch(ldsCleanCount++)
	{
		case 0:
			status = ERROR;
			break;
		case 1:
		default:
			status = LOCAL_DATASOURCE_OK;
	}
	return status;
}
STATUS LocalDataSource_UpdateDownloadTime()
{
	return 0;
}
UBYTE* Datasource_Utility_createDirName(ApplicationInfo* appInfo, UBYTE isNewDirPath)
{
	UBYTE *mockroot = APIMalloc(sizeof("mock.root.dir")+1);
	if(mockroot)
		strcpy(mockroot,"mock.root.dir");

	return mockroot;
}
STATUS LocalDataSource_FindbyID(ULONG providerID, ULONG appID, ApplicationInfo** aInfo)
{
	if(providerID == ldsAppInfoArr[0].providerID && appID == ldsAppInfoArr[0].appID)
	{
		*aInfo = &ldsAppInfoArr[0];
	}
	else if(providerID == ldsAppInfoArr[1].providerID && appID == ldsAppInfoArr[1].appID)
	{
		*aInfo = &ldsAppInfoArr[1];
	}
	else
	{
		*aInfo = NULL;
	}
	return 0;
}
STATUS LocalDataSource_Add(ApplicationInfo* appInfo)
{
	return 0;
}

STATUS LocalDataSource_MarkOldApplicationInvalid(ApplicationInfo* applicationInfo)
{
	return 0;
}

void SAL_NotifyDownloadStatus(ULONG event, AppDownloadList* appDownloadInfo)
{
	int i;
	printf("SAL_NotifyDownloadStatus event %u\n",event);
	if(checkDownloadStatus)
	{
		CU_ASSERT_EQUAL(event, downloadStatus);
	}
	if(appDownloadInfo)
	{
		 for(i = 0; i < appDownloadInfo->numApps; i++)
		 {
		 	if(appDownloadInfo->appInfos[i] != NULL)
		 	{
		 		/*these appinfos were created in the testcase using only one apimallloc*/
		 		APPDOWNLOADMANAGER_FREE(appDownloadInfo->appInfos[i]);
		 	}
		 }

		APPDOWNLOADMANAGER_FREE(appDownloadInfo->appInfos);
		APPDOWNLOADMANAGER_FREE(appDownloadInfo);
	}
}
STATUS SAL_RequestService(SalRequestData* reqData)
{
	return 0;
}
BOOLEAN SAL_isURIValid(UBYTE* URI)
{
	return TRUE;
}

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
	FFS_ERROR status = FFS_ERR_OK;

	if(failFFSDelete)
	{
		status = FFS_ERR_FLASH_FAILED;
	}

	return status;
}

FFS_ERROR APIFFS_Delete(const UBYTE * filename)
{
	return APIFFS_Delete_status;
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create, ULONG *file_id, const ULONG open_flag)
{
	FFS_ERROR status = FFS_ERR_OK;
	if(failFFSOpen)
	{
		status = FFS_ERR_OUT_OF_SPACE;
	}
	return status;
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
	return APIFFS_Close_status;
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,ULONG write_flag)
{
	FFS_ERROR status = FFS_ERR_OK;
	if(failFFSWrite)
	{
		status = FFS_ERR_END_OF_FILE;
	}
	printf("APIFFS_Write failFFSWrite %d, status %d\n",failFFSWrite,status);
	return status;
}

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size)
{
	FFS_ERROR status = FFS_ERR_OK;
	*file_size = 10;
	if(failGetFileInfo)
	{
		status = FFS_ERR_FILE;
	}
	printf("APIFFS_GetFileInfo failGetFileInfo %d, status %d\n",failGetFileInfo,status);

	return status;
}


FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
                           UBYTE *data,  ULONG * length)
{
	FFS_ERROR status = FFS_ERR_OK;
	if(failFFSRead)
	{
		status = FFS_ERR_FILE;
	}
	printf("APIFFS_Read failFFSRead %d, status %d\n",failFFSRead,status);
	return status;
}

STATUS HTTPDataSource_handleManifestFile(UBYTE *fileData, ApplicationInfo* appInfo)
{
	FFS_ERROR status = OK;
	if(failHandleManifestFile)
	{
		status = ERROR;
	}
	printf("HTTPDataSource_handleManifestFile failHandleManifestFile %d, status %d\n",failHandleManifestFile,status);
	return status;

}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
	FFS_ERROR status = FFS_ERR_DIR_ALREADY_EXISTS;
	printf("APIFFS_CreateDirectory '%s'\n",dir_name);
	if(TESTID_SALREPLYHANDLER == currentTestID)
	{
		status = FFS_ERR_FLASH_FAILED;
		if(strstr(dir_name,"approot") || strstr(dir_name,"appstore") || strstr(dir_name,"1.5.2") || strstr(dir_name,"1.4.2"))
		{
			status = FFS_ERR_DIR_ALREADY_EXISTS;
		}
	}
	if(failFFSCreateDir)
	{
		status= FFS_ERR_OUT_OF_SPACE;
	}
	return status;
}

STATUS Test_downloadEventHandler(ULONG event, void* payload)
{
	return 0;
}

int Cunit_acm_init_suite_downloadMgr( void )
{
	static UBYTE* fileListArr[2];

	memset(ldsAppInfoArr,0,2*sizeof(ApplicationInfo));
	ldsAppInfoArr[0].providerID = 1;
	ldsAppInfoArr[0].appID = 6;
	ldsAppInfoArr[0].type = APPTYPE_JAVA;
	ldsAppInfoArr[0].version = "2";
	ldsAppInfoArr[0].signallingData.transportData.protocol = PROTOCOL_DSMCC;
	ldsAppInfoArr[0].signallingData.transportData.URI = "dvb://a.b.c";
	ldsAppInfoArr[0].signallingData.transportData.rootDir = "approot/";
	ldsAppInfoArr[0].refCount = 1;

	ldsAppInfoArr[1].providerID = 1;
	ldsAppInfoArr[1].appID = 7;
	ldsAppInfoArr[1].type = APPTYPE_HTML;
	ldsAppInfoArr[1].version = "2";
	ldsAppInfoArr[1].signallingData.transportData.protocol = PROTOCOL_DSMCC;
	ldsAppInfoArr[1].signallingData.transportData.URI = "dvb://a.b.c";
	ldsAppInfoArr[1].signallingData.transportData.rootDir = "approot/";
	ldsAppInfoArr[1].refCount = 1;
	ldsAppInfoArr[1].signallingData.transportData.protocol = PROTOCOL_HTTP;
	ldsAppInfoArr[1].signallingData.transportData.URI= "http://ip/";
	ldsAppInfoArr[1].signallingData.transportData.appFileList.numFiles = 2;
	ldsAppInfoArr[1].signallingData.transportData.appFileList.fileUrl = fileListArr;
	fileListArr[0] = "http://ip/appfile.fdr";
	fileListArr[1] = "http://ip/config.txt";

	return 0;
}

int Cunit_acm_clean_suite_downloadMgr( void )
{
	return 0;
}

unzFile unzOpen (const char *path)
{
	return unzOpen_file;
}

int unzGoToFirstFile (unzFile file)
{
	return unzGoToFirstFile_status;
}

int unzClose (unzFile file)
{
	return unzClose_status;
}

int unzGetCurrentFileInfo(unzFile file,
                                          unz_file_info * pfile_info,
                                          char * szFileName, uLong fileNameBufferSize,
                                          void *extraField, uLong extraFieldBufferSize,
                                          char* szComment,  uLong commentBufferSize)
{
	if(pfile_info)
	{
		printf("unzGetCurrentFileInfo: setting size\n");
		pfile_info->uncompressed_size = unzGetCurrentFileInfo_fInfo.uncompressed_size;
	}
	printf("unzGetCurrentFileInfo: status [%d,]\n",unzGetCurrentFileInfo_status);
	return unzGetCurrentFileInfo_status;
}

int unzOpenCurrentFile (unzFile file)
{
	return unzOpenCurrentFile_status;
}

int unzReadCurrentFile  (unzFile file, voidp buf, unsigned len)
{
	return unzReadCurrentFile_size;
}

int unzCloseCurrentFile (unzFile file)
{
	return unzCloseCurrentFile_status;
}

int unzLocateFile (unzFile file, const char *szFileName, int iCaseSensitivity)
{
	return unzLocateFile_status;
}
STATUS LocalDataSource_MatchAndUpdateAppInfoDetails(LDS_matchAndUpdate fun, void *data )
{
	return LOCAL_DATASOURCE_OK;
}

STATUS Manifest_2_0_Clone(Manifest_2_0 *parent, Manifest_2_0 **child)
{
	return OK;
}

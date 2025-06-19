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
*  File Name           :  downloadmanager_stubs.h
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  support file.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

typedef enum 
{
	TESTID_NONE,
	TESTID_CLEAN,
	TESTID_GET_LASTDOWNLOADTIME,
	TESTID_SET_EVENTHANDLER,
	TESTID_DELETEAPP,
	TESTID_DELETE,
	TESTID_HANDLEDSMCCTIMEOUT,
	TESTID_CANCELALLDOWNLOAD,
	TESTID_SHUTDOWN,
	TESTID_DOWNLOAD,
	TESTID_DOWNLOADAPPS,
	TESTID_SALREPLYHANDLER,
	TESTID_APPDOWNLOADSTATUSHANDLER
	
}DM_TestID;

typedef struct _stubsAPICallCount
{
	DM_TestID testID;
	BOOLEAN FAIL_MALLOC;
	int ldsOpenCount;
	int ldsCloseCount;
	int ldsCleanCount;
	BOOLEAN failFFSDelete;
	BOOLEAN failFFSCreateDir;
	BOOLEAN failFFSOpen;
	BOOLEAN failFFSWrite;
	BOOLEAN failGetFileInfo;
	BOOLEAN failFFSRead;
	BOOLEAN failHandleManifestFile;
	unzFile unzOpen_file;
	int unzGoToFirstFile_status;
	int unzLocateFile_status;
	int unzGetCurrentFileInfo_status;
	unz_file_info unzGetCurrentFileInfo_fInfo;
	int unzReadCurrentFile_size;
	int unzOpenCurrentFile_status;
	FFS_ERROR APIFFS_Close_status;
	FFS_ERROR APIFFS_Delete_status;
	BOOLEAN checkDownloadStatus;
	int downloadStatus;
	int FAIL_MALLOC_count;
	int unzClose_status;
	int unzCloseCurrentFile_status;
}StubsAPICallCount;


#ifndef APPDOWNLOADMANAGER_FREE 
#define APPDOWNLOADMANAGER_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
#endif
void resetAllCounts(StubsAPICallCount *apiCallCount);
DOWLOADEVENTHANDLER Test_getDownloadEventHandler();
STATUS Test_downloadEventHandler(ULONG event, void* payload);
DownloadManager* Test_getDownloadManager();
int Cunit_acm_init_suite_downloadMgr( void );
int Cunit_acm_clean_suite_downloadMgr( void );



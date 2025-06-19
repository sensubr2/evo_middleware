/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems
*

*			 P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name 	   	:  MHC_ACM
*  Task/Module Name	    :  Download management for AppStore
*  File Name		   	:  downloadmanager.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Download management for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _APP_DOWNLOADMANAGER_H_
#define _APP_DOWNLOADMANAGER_H_

#ifdef FEATURE_APPSTORE

typedef enum{
	DM_STATE_IDLE,
	DM_STATE_TUNING,
	DM_STATE_ACQUIRING_DSMCC_FILELIST,
	DM_STATE_ACQUIRING_DSMCC_FILE,
	DM_STATE_ACQUIRING_HTTP_FILE,
	DM_STATE_ZOMBIE
}DownloadManagerState;

typedef enum 
{
    DOWNLOAD_MANAGER_OK                         = 0,
    DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS = 1,
    DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED    = 2
} DOWNLOAD_MANAGER_ERROR_CODES;

typedef struct _fileListNode{
	UBYTE* fileName;
	UBYTE isSaved;
	struct _fileListNode* next;
}FileListNode;

typedef FileListNode FileList;

typedef struct _appQueueNode{
/*Array of application info's for this download request.*/
	ApplicationInfo** appInfos;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
/*Directory names array of old version application info's.
 *For first time download the directory name will be null.*/
	UBYTE** appDirectory;
#endif
	ULONG numberOfAppInfos;
/*index of currently downloading app info in 'appInfos' array.
 *Default value is '-1'*/
	ULONG currentIndex;
	BOOLEAN transanctionMode;
	ULONG requestID;/*request id for the current request, it is sent by client.*/
	struct _appQueueNode* next;
}AppQueueNode;

typedef AppQueueNode AppQueueList;

typedef struct _downloadManager{
	DownloadManagerState state;
	AppQueueList* appDownloadQueue;
	UBYTE** fileListToSave;
	ULONG   numFiles;
	ULONG   currentFileIndex;
	UBYTE*	dsmccBase;
	UBYTE*  currentRootDir;
	BOOLEAN transactionMode;
}DownloadManager;

typedef STATUS(*DOWLOADEVENTHANDLER)(ULONG event, void* payload);

STATUS DownloadManager_Destroy(void);
STATUS DownloadManager_Download(ApplicationInfo* appInfo, ULONG requestID);
STATUS DownloadManager_CancelAllDownload(void);
STATUS DownloadManager_Clean(void);
STATUS DownloadManager_DeleteAll(void);
STATUS DownloadManager_Delete(ApplicationInfo* appInfo);
STATUS DownloadManager_GetLastDownloadTime(ULONG* lastDownloadTime);
STATUS DownloadManager_DownloadApps(ApplicationInfo **appInfoList, ULONG numberOfAppInfos, BOOLEAN transanctionMode);
STATUS DownloadManager_shutdown(void);
STATUS DownloadManager_HandleDSMCCTimeOut(void);
STATUS AppDownloadStatusHandler(ULONG event, void* payload);
STATUS DownloadManager_SetEventHandler(DOWLOADEVENTHANDLER eventhandler);
STATUS DownloadManager_SetComponetHandler(DOWLOADEVENTHANDLER eventhandler);
#ifdef FEATURE_CMAF
/****************************************************************************
 *
 *  Function Name 		: DownloadManager_ParseEPGManifest
 *  Description  		: Parses the manifest json file stored in mnt/flash and populates
 *                  			   the appInfo structure with the webintents read from the file
 *  Parameters    		: appInfo    (output) Populate web intents
 *  Changes       		:
 *  Returns      	 	: STATUS          OK if successful
 *
 ******************************************************************************/
STATUS DownloadManager_ParseEPGManifest(ApplicationInfo* app_info);
#endif /*FEATURE_CMAF*/



#endif /*FEATURE_APPSTORE*/
#endif


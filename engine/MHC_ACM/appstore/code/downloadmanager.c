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
*  Task/Module Name    :  Download management releated functions
*  File Name           :  downloadmanager.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Download management releated functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "type.h"
#include <sys/stat.h>
#include <unistd.h>

#ifdef FEATURE_APPSTORE

#include "apitype.h"
#include "string.h"

#include "api_cmm.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "unzip.h"

#include "appinfo.h"
#include "datasource.h"
#include "serviceaccesslayer.h"
#include "downloadmanager.h"
#include "applog.h"
#include "manifest.h"

/* CMCF */
#include "unzip_util.h"

/* AppEngine */
#ifdef FEATURE_OPEN_APP_SUPPORT
#include "packagedapp.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/************************************************/
#define APPDOWNLOADMANAGER_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

#define APPSTORE_DATA_BASE_FILE_SIZE_KBYTES (100)
#define APPCERT_DATA_SIZE_KBYTES (512)
#if defined(FEATURE_NGBH_SUPPORT) || defined(FEATURE_OPEN_APP_SUPPORT)
#define FLASH_PATH "/mnt/flash/"
#endif
DownloadManager theDownloadManager = {DM_STATE_IDLE,NULL,NULL,0,0,NULL,NULL,FALSE};

#ifdef FEATURE_CMAF
    #define MANIFEST_FILE_PATH "/NDS/config/EPGmanifest.json"
    #define POSIX_ERROR             (-1)
#endif /*FEATURE_CMAF*/

extern BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void);

static STATUS addToQueueAndStartFirstDownload(ApplicationInfo** appInfoList, ULONG numberOfApps, BOOLEAN transactionMode, ULONG requestID, ULONG appCertIndex, BOOLEAN isAppCertSizeExceeded);
static void AbortCurrentDownload(void);
/*static void notifyDownloadStatus(ULONG downloadStatus, ULONG numOfApps, ApplicationInfo** appinfo);*/
static ULONG updateAppDownloadList(AppDownloadList** appdownloadlist);
static void FinishedCurrentDownload(void);
static STATUS updateAppStatusInLDS(void);
static void updateLDSForCanceldRequest(void);
static ApplicationInfo* getNextApp(void);
static ApplicationInfo* getCurrentAppInfo(void);
static void startNextDownloadRequest(void);
static STATUS addCurrentRequestAppsToLDS(void);
static void startNextAppDownload(void);

BOOLEAN deleteDirecoryRecursively(UBYTE *fullpath);
BOOLEAN createDirecoryRecursively(UBYTE *fullpath);

static DOWLOADEVENTHANDLER f_downloadeventhandler_function = NULL;
static DOWLOADEVENTHANDLER f_downloadeventhandler_component_function = NULL;
static BOOLEAN f_CertAppSizeExceeded = FALSE;

#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
static STATUS deleteOldAppDirectory(void);
#endif

#ifdef FEATURE_CMAF
static void installCRXArchive(ApplicationInfo* currentAppInfo);
static STATUS saveIconFile(ApplicationInfo* currentAppInfo, void* fileData, ULONG fileDataLength);
static void readIconFile(UBYTE* fileName, UBYTE* iconFileName, void** iconData, ULONG* iconDataLength);
static LONG LDS_UpdateManifest(ApplicationInfo *appInfo, void *data);
#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS extractCRXArchive(ApplicationInfo* currentAppInfo);
#endif
#endif

BOOLEAN DownloadManager_isCRXArchive(UBYTE* fileName);

/*******************************************************************
*		Private Function defines
*
*******************************************************************/
#ifdef FEATURE_NGBH_SUPPORT
static ULONG downloadunzip(UBYTE* unzipfilename)
{
  USHORT index_zip =0;
  BOOLEAN Unzip_Use = FALSE;
  UBYTE  *path =NULL;
  FFS_ERROR IOerror = FFS_ERR_OK;
  while(unzipfilename[index_zip])
	{
	  EPGE_DBG(("unzipfilename[index_zip] %c",unzipfilename[index_zip]));
	  if(*(unzipfilename + index_zip) == '.')
		{
			if ((!strcmp((const char *)unzipfilename+index_zip+1,"zip"))||(!strcmp((const char *)unzipfilename+index_zip+1,"ZIP")))
		     {
				EPGE_DBG((" unzip file is useful"));
				Unzip_Use = TRUE;
				break;
			  }
		}
         index_zip++;
        }
		if(Unzip_Use)
		 {
			path = APIMalloc(MAX_FILENAME);
			if(!path)
			 {
				EPGE_DBG((" downloadunzip APIMalloc failed"));
			 }
            strcpy((char *)path,FLASH_PATH);
			strcat((char *)path,(const char *)theDownloadManager.currentRootDir);
			strncat((char *)path,(const char *)"/",MAX_FILENAME-strlen((const char *)path));
			EPGE_DBG(("unzip path %s",path));
			IOerror = unzip_directory(path, unzipfilename);
            if(IOerror != FFS_ERR_OK)
            {
              EPGE_DBG(("Failed to upzip to file - %s, error code = %d",unzipfilename,IOerror));
			}
          }
return IOerror;
}
#endif
BOOLEAN createDirecoryRecursively(UBYTE *fullpath)
{
	USHORT dir_index = 0;
	UBYTE *dir_found = NULL;
	UBYTE *tempFilepath = NULL;
	FFS_ERROR IOerror;

	tempFilepath = APIMalloc(MAX_FILENAME);

	if(tempFilepath != NULL)
	{
		memset(tempFilepath, 0, MAX_FILENAME);
		dir_found = (UBYTE *)strstr((const char*)fullpath, (const char*)"/");
		if(dir_found != NULL)
		{
			while(dir_found)
			{
				for(;fullpath[dir_index] != *dir_found; dir_index++)
				{
					tempFilepath[dir_index] = fullpath[dir_index];
				}
				tempFilepath[dir_index + 1] = '\0';
				IOerror = APIFFS_CreateDirectory(tempFilepath);
				EPGE_DBG(("APIFFS_CreateDirectory for Filepath[%s] returned %d", tempFilepath, IOerror));

				if(IOerror == FFS_ERR_OK || IOerror == FFS_ERR_DIR_ALREADY_EXISTS)
				{
					dir_found = (UBYTE *)strstr((const char*)(fullpath + dir_index + 1), (const char*)"/");
					tempFilepath[dir_index++] = '/';
					tempFilepath[dir_index + 1] = '\0';
				}
				else
				{
					EPGE_DBG(("APIFFS_CreateDirectory falied to create directory %s", tempFilepath));
					APPDOWNLOADMANAGER_FREE(tempFilepath);
					return FALSE;
				}
			}
		}
		else
		{
			EPGE_DBG(("No directory to be created...."));
		}
		APPDOWNLOADMANAGER_FREE(tempFilepath);
	}
	else
	{
		EPGE_DBG(("Memory allocation failed for file path"));
		return FALSE;
	}
	return TRUE;
}


BOOLEAN deleteDirecoryRecursively(UBYTE *fullpath)
{
	USHORT dir_index = 0;
	UBYTE *dir_found = NULL;
	UBYTE *localCopyFilepath = NULL;
	FFS_ERROR IOerror;

	localCopyFilepath = APIMalloc(MAX_FILENAME);

	if(localCopyFilepath != NULL)
	{
		strcpy((char *)localCopyFilepath, (const char*)fullpath);
		dir_index = strlen((const char *)localCopyFilepath);
		dir_found = (UBYTE *)strstr((const char*)fullpath, (const char*)"/");
		if(dir_found != NULL)
		{
			/*Ignore first / as it is for file*/
			while(localCopyFilepath[dir_index] != '/')
			{
				dir_index --;
			}
			localCopyFilepath[dir_index] = '\0';
			while(dir_found)
			{
				IOerror = APIFFS_DeleteDirectory(localCopyFilepath);
				EPGE_DBG(("APIFFS_DeleteDirectory returned %d",IOerror));
				if((IOerror == FFS_ERR_OK))
				{
					while((localCopyFilepath[dir_index] != '/') && (dir_index != 0))
					{
						dir_index --;
					}
					localCopyFilepath[dir_index] = '\0';
					if(dir_index != 0)
					{
					    dir_found = (UBYTE *)strstr((const char*)localCopyFilepath, (const char*)"/");
					}
					else
					{
					    dir_found = NULL;
					}
				}
				else
				{
					EPGE_DBG(("Couldn't delete [%s] directory", localCopyFilepath));
					break;
				}
			}
			if(localCopyFilepath[0] != '\0')
			{
				IOerror = APIFFS_DeleteDirectory(localCopyFilepath);
				EPGE_DBG(("APIFFS_DeleteDirectory returned %d",IOerror));
				if((IOerror != FFS_ERR_OK))
				{
					EPGE_DBG(("Couldn't delete [%s] directory", localCopyFilepath));
				}
			}
		}
		else
		{
			EPGE_DBG(("No directory to be deleted...."));
		}
		APPDOWNLOADMANAGER_FREE(localCopyFilepath);
	}
	else
	{
		EPGE_DBG(("Memory allocation failed for file path"));
		return FALSE;
	}
	return TRUE;
}


static void RollbackSavedFiles(void)
{
	FFS_ERROR IOerror;

	/* Must delete all the file stored in flash by deleting current app directory.*/
	/*  Must free currentRootDir name.*/
	EPGE_ENTRY_DBG(("RollbackSavedFiles"));
	if(theDownloadManager.currentRootDir != NULL)
	{
		strncat((char *)theDownloadManager.currentRootDir,(const char *)"/",MAX_FILENAME-strlen((const char *)theDownloadManager.currentRootDir));
		EPGE_DBG(("deleting current root dir : %s", theDownloadManager.currentRootDir));
		IOerror = APIFFS_DeleteDirectory(theDownloadManager.currentRootDir);
		if(IOerror != FFS_ERR_OK)
		{
			EPGE_DBG(("Failed to delete dir - %s, error code = %d",theDownloadManager.currentRootDir,IOerror));
		}

		APPDOWNLOADMANAGER_FREE(theDownloadManager.currentRootDir);
		theDownloadManager.currentRootDir = NULL;
	}
	EPGE_EXIT_DBG(("RollbackSavedFiles"));
}

static void FreeCurrentFileList(void)
{
	ULONG i;
	EPGE_ENTRY_DBG(("FreeCurrentFileList"));
	for(i=0;i<theDownloadManager.numFiles;i++)
	{
		EPGE_DBG(("Freeing file %s",theDownloadManager.fileListToSave[i]));
		APPDOWNLOADMANAGER_FREE(theDownloadManager.fileListToSave[i]);
	}

	APPDOWNLOADMANAGER_FREE(theDownloadManager.fileListToSave);
	theDownloadManager.fileListToSave = NULL;
	theDownloadManager.numFiles = 0;
	theDownloadManager.currentFileIndex = 0;
	EPGE_EXIT_DBG(("FreeCurrentFileList"));
}

static void DownloadCarouselApp(ApplicationInfo* appInfo)
{
	SalTuneRequestData reqData;

	EPGE_ENTRY_DBG(("DownloadCarouselApp"));

	reqData.type = REQUEST_SERVICE_TUNE;
	reqData.client = CLIENT_DOWNLOADMANAGER;
	CloneString((char **)&reqData.dvbUrl, (char *)appInfo->signallingData.transportData.URI);
	SAL_RequestService((SalRequestData*)&reqData);
	theDownloadManager.state = DM_STATE_TUNING;

	EPGE_EXIT_DBG(("DownloadCarouselApp"));
}

#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
#ifdef FEATURE_NGBH_SUPPORT
static STATUS  DownloadHttpApp(ApplicationInfo* appInfo)
{
	SalFileAcquireRequestData reqData;
	UBYTE* firstapp = NULL;
	UBYTE *rootdir = NULL;
	USHORT i = 0;
	STATUS status = ERROR;
	UBYTE *URL = NULL;
	UBYTE *URLExtn = NULL;
	UBYTE *URLBase = NULL;
	ULONG extnlen = 0;
	ULONG baselen = 0;

	EPGE_ENTRY_DBG(("DownloadHttpApp"));

	EPGE_DBG(("DownloadHttpApp - numfiles  %d", appInfo->transportDesc.httpTransport.count));
	if(appInfo->transportDesc.httpTransport.count> 0)
	{
		/* check if valid uri */
		/*if(SAL_isURIValid(appInfo->signallingData.transportData.URI) == TRUE)*/
		{
			/* create a directory pathname for each app */
			rootdir = Datasource_Utility_createDirName(appInfo,1);
			if(rootdir != NULL)
			{
				EPGE_DBG(("DownloadHttpApp - root dir %s", rootdir));
				theDownloadManager.currentRootDir = rootdir;
				/*fileListToSave  and number of files updated for every app and freed before next app*/
				theDownloadManager.numFiles = appInfo->transportDesc.httpTransport.count;
				theDownloadManager.fileListToSave = APIMalloc(theDownloadManager.numFiles * sizeof(UBYTE*));
				URLExtn = appInfo->transportDesc.httpTransport.URLExtn;
				URLBase = appInfo->transportDesc.httpTransport.URLBase;
				extnlen = strlen(URLExtn);
				baselen = strlen(URLBase);
				if(URLExtn && URLBase)
				{
					URL = APIMalloc(extnlen + baselen + 2);
					strcpy(URL, URLBase);
					URL[baselen] = '/';
					strcpy(URL + baselen + 1, URLExtn);
					theDownloadManager.fileListToSave[0] = URL;
				}
				theDownloadManager.currentFileIndex = 0;
				theDownloadManager.dsmccBase = NULL;
				reqData.type = REQUEST_ACQUIRE_HTTP_FILE;
				reqData.client = CLIENT_DOWNLOADMANAGER;

				firstapp = theDownloadManager.fileListToSave[0];
				EPGE_DBG(("DownloadHttpApp - first file to download - %s\n", firstapp));

				CloneString((char **)&reqData.fileName, (char *)firstapp);
				SAL_RequestService((SalRequestData*)&reqData);
				theDownloadManager.state = DM_STATE_ACQUIRING_HTTP_FILE;
				status = OK;
			}
		}
	}


	EPGE_EXIT_DBG(("DownloadHttpApp"));

	return status;
}
#else

static STATUS  DownloadHttpApp(ApplicationInfo* appInfo)
{
	SalFileAcquireRequestData reqData;
	UBYTE* firstapp = NULL;
	UBYTE *rootdir = NULL;
	USHORT i = 0;
	STATUS status = ERROR;

	EPGE_ENTRY_DBG(("DownloadHttpApp"));

	EPGE_DBG(("DownloadHttpApp - numfiles  %d", appInfo->signallingData.transportData.appFileList.numFiles));
	if(appInfo->signallingData.transportData.appFileList.numFiles > 0)
	{
		/* check if valid uri */
		if(SAL_isURIValid(appInfo->signallingData.transportData.URI) == TRUE)
		{
			/* create a directory pathname for each app */
			rootdir = Datasource_Utility_createDirName(appInfo,1);
			if(rootdir != NULL)
			{
				EPGE_DBG(("DownloadHttpApp - root dir %s", rootdir));
				theDownloadManager.currentRootDir = rootdir;
				/*fileListToSave  and number of files updated for every app and freed before next app*/
				theDownloadManager.numFiles = appInfo->signallingData.transportData.appFileList.numFiles;
				theDownloadManager.fileListToSave = APIMalloc(theDownloadManager.numFiles * sizeof(UBYTE*));
				for(i=0;i<theDownloadManager.numFiles;i++)
				{
					CloneString((char**)&(theDownloadManager.fileListToSave[i]),(char*)appInfo->signallingData.transportData.appFileList.fileUrl[i]);
					EPGE_DBG(("DownloadHttpApp File list - %s",theDownloadManager.fileListToSave[i]));
				}
				theDownloadManager.currentFileIndex = 0;
				theDownloadManager.dsmccBase = NULL;
				if(DownloadManager_isCRXArchive(appInfo->signallingData.transportData.appFileList.fileUrl[0]))
				{
#ifdef FEATURE_CMAF
					installCRXArchive(appInfo);
					status = OK;
#else

					status = ERROR;
#endif
				}
				else
				{
					reqData.type = REQUEST_ACQUIRE_HTTP_FILE;
					reqData.client = CLIENT_DOWNLOADMANAGER;

					firstapp = appInfo->signallingData.transportData.appFileList.fileUrl[0];
					EPGE_DBG(("DownloadHttpApp - first file to download - %s\n", firstapp));

					CloneString((char **)&reqData.fileName, (char *)firstapp);
					SAL_RequestService((SalRequestData*)&reqData);
					theDownloadManager.state = DM_STATE_ACQUIRING_HTTP_FILE;
					status = OK;
				}
			}
		}
	}


	EPGE_EXIT_DBG(("DownloadHttpApp"));

	return status;
}


#endif /*FEATURE_NGBH_SUPPORT*/
#endif

BOOLEAN DownloadManager_isCRXArchive(UBYTE* fullFileName)
{
	BOOLEAN status =FALSE;
	char *extention = NULL;
	char* fileName = NULL;
	EPGE_DBG(("DownloadManager_isCRXArchive: checking filename [%s]",fullFileName));

	if(NULL == fullFileName)
	{
		EPGE_ERROR_DBG(("NULL parameter."));
	}/*Even if the file in FFS it is expected to be in some folder.*/
	else if(NULL == (fileName = strrchr((char*)fullFileName,'/')) || strlen(fileName) < 6)
	{/*atleast 1 charter filename and extention, ex: a.crx*/
		EPGE_ERROR_DBG(("fileName not found."));
	}
	else if( NULL == (extention = strrchr((char*)fileName, '.')))
	{
		EPGE_ERROR_DBG(("file without extention."));
	}
	else if(strcmp(".crx",extention) != 0 && strcmp(".CRX",extention) != 0)
	{/*a valid extention is expected either to be fully in lower case or fully in upper case.*/
		EPGE_ERROR_DBG(("not a crx archive"));
	}
	else
	{
		EPGE_DBG(("file is a crx archive."));
		status = TRUE;
	}
	return status;
}

static STATUS DownloadApp(ApplicationInfo* appInfo)
{
	STATUS status = ERROR;
	if(appInfo->signallingData.transportData.protocol == PROTOCOL_DSMCC)
	{
		DownloadCarouselApp(appInfo);
		status = OK;
	}
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
	else if(appInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
	{
		status = DownloadHttpApp(appInfo);
	}
#endif

	return status;
}

static void AbortCurrentDownload()
{
	EPGE_ENTRY_DBG(("AbortCurrentDownload"));

	RollbackSavedFiles();
	FreeCurrentFileList();
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	APPDOWNLOADMANAGER_FREE(theDownloadManager.appDownloadQueue->appDirectory[theDownloadManager.appDownloadQueue->currentIndex]);
#endif

	startNextAppDownload();

	EPGE_EXIT_DBG(("AbortCurrentDownload"));
}

static void FinishedCurrentDownload()
{
	UBYTE *fullFileName;

	ApplicationInfo* currentAppInfo = getCurrentAppInfo();

	EPGE_ENTRY_DBG(("FinishedCurrentDownload_group"));

	FreeCurrentFileList();

	/* Save the app info in local DB */
	fullFileName = APIMalloc(MAX_FILENAME);

    	strncpy((char *)fullFileName,(const char *)"file:/STB_FFS/",MAX_FILENAME);
  //  	strncpy((char *)fullFileName,(const char *)"file:/mnt/flash/",MAX_FILENAME);
    	strncat((char *)fullFileName,(const char *)theDownloadManager.currentRootDir,MAX_FILENAME-strlen((const char *)fullFileName));
	if((currentAppInfo->type == APPTYPE_UNKNOWN) || (currentAppInfo->type == APPTYPE_TALKING_OSD))
	{
	    if(currentAppInfo->signallingData.transportData.rootDir)
	    {
	        strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
	        strncat((char *)fullFileName,(const char *)(currentAppInfo->signallingData.transportData.rootDir),MAX_FILENAME-strlen((const char *)fullFileName));
	    }
	}
	if(currentAppInfo->signallingData.transportData.rootDir)
	{
		EPGE_DBG(("freeing root directory to update the new root directory"));
		APPDOWNLOADMANAGER_FREE(currentAppInfo->signallingData.transportData.rootDir);
		currentAppInfo->signallingData.transportData.rootDir= NULL;
	}

	EPGE_DBG(("modifying root directory for application as - %s",fullFileName));
	CloneString((char **)&(currentAppInfo->signallingData.transportData.rootDir),(char *)fullFileName);
	APPDOWNLOADMANAGER_FREE(fullFileName);

	currentAppInfo->downLoadState = DOWNLOAD_FINISHED;
	startNextAppDownload();

	EPGE_EXIT_DBG(("FinishedCurrentDownload_group"));
}

#ifdef FEATURE_CMAF
static LONG LDS_UpdateManifest(ApplicationInfo *appInfo, void *data)
{
        ApplicationInfo *matchappinfo = (ApplicationInfo *)data;
        if((appInfo->appID == matchappinfo->appID) && (appInfo->providerID== matchappinfo->providerID))
        {
                EPGE_DBG(("LDS_UpdateManifest appInfo[%p] matchappinfo[%p] ", appInfo, matchappinfo));
                EPGE_DBG(("LDS_UpdateManifest : Updating manifest info on LDS appId = %d provId = %d\n", appInfo->appID, appInfo->providerID));
                Manifest_2_0_Clone(matchappinfo->manifest, &(appInfo->manifest));
                return 0;
        }
        return 0;
}
#endif

static STATUS updateAppStatusInLDS()
{
	STATUS ldsStatus = LOCAL_DATASOURCE_OK;
	ULONG count = 0, successCount = 0;
	ApplicationInfo *tempAppInfo = NULL;
	BOOLEAN updateDownloadTime = FALSE;
	BOOLEAN downloadSessionFailed = FALSE;	

	ldsStatus = LocalDataSource_Open();
	EPGE_DBG(("updateAppStatusInLDS: lds open %d",ldsStatus));
	if(LOCAL_DATASOURCE_OK == ldsStatus || LOCAL_DATASOURCE_ALREADY_OPEN == ldsStatus || LOCAL_DATASOURCE_NO_APP_IN_DATABASE == ldsStatus)
	{

		EPGE_DBG(("updating lds with download status"));

		if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
		{
			/* check if the session is a failure, if so, record only the failed app. */
			for(count=0, successCount = 0;count < theDownloadManager.appDownloadQueue->numberOfAppInfos; count++)
			{
				tempAppInfo = theDownloadManager.appDownloadQueue->appInfos[count];
				
				EPGE_DBG(("errorcode Check:: app %d.%d, download status %d, errorcode: %d",tempAppInfo->providerID,tempAppInfo->appID,tempAppInfo->downLoadState,tempAppInfo->errorcode ));
				
				if(0 != tempAppInfo->errorcode)
				{
					EPGE_DBG(("updating lds for Error ridden app "));
					LocalDataSource_UpdateAppInfoDetails(tempAppInfo->providerID, tempAppInfo->appID,
																		tempAppInfo->version, tempAppInfo->signallingData.transportData.URI,
																		tempAppInfo->signallingData.transportData.rootDir,tempAppInfo->errorcode);
					downloadSessionFailed = TRUE;
#ifdef FEATURE_CMAF
					LocalDataSource_MatchAndUpdateAppInfoDetails(LDS_UpdateManifest, tempAppInfo);
#endif
				}

			}
		}
		
		if(downloadSessionFailed == FALSE)
		{
				/* if session is a success, record all the DOWNLOAD_FINISHED apps. */
			for(count=0, successCount = 0;count < theDownloadManager.appDownloadQueue->numberOfAppInfos; count++)
			{
				tempAppInfo = theDownloadManager.appDownloadQueue->appInfos[count];
				EPGE_DBG(("app %d.%d, download status %d, errorcode: %d",tempAppInfo->providerID,tempAppInfo->appID,tempAppInfo->downLoadState,tempAppInfo->errorcode ));

				if(DOWNLOAD_FINISHED == tempAppInfo->downLoadState) 
				{
					EPGE_DBG(("updating lds...  "));
					LocalDataSource_UpdateAppInfoDetails(tempAppInfo->providerID, tempAppInfo->appID,
	 						                                        	tempAppInfo->version, tempAppInfo->signallingData.transportData.URI,
			                                        					tempAppInfo->signallingData.transportData.rootDir,tempAppInfo->errorcode);
#ifdef FEATURE_CMAF
				LocalDataSource_MatchAndUpdateAppInfoDetails(LDS_UpdateManifest, tempAppInfo);
#endif
				successCount++;
			}

			}
		}

		if((successCount == theDownloadManager.appDownloadQueue->numberOfAppInfos)
			|| (successCount > 0 && FALSE == theDownloadManager.appDownloadQueue->transanctionMode))
		{
			updateDownloadTime = TRUE;
		}

		ldsStatus = LocalDataSource_Clean();
		EPGE_DBG(("clean lds status %d",ldsStatus));

		if(TRUE == updateDownloadTime)
		{
			ldsStatus = LocalDataSource_UpdateDownloadTime();
			EPGE_DBG(("update download time status %d",ldsStatus));
		}

		ldsStatus = LocalDataSource_Close();
		EPGE_DBG(("lds close status %d",ldsStatus));

	}

	EPGE_DBG(("updateAppStatusInLDS: lds status %d",ldsStatus));

	return ldsStatus;
}

static void updateLDSForCanceldRequest()
{
	ULONG count = 0;
	EPGE_DBG(("updateLDSForCanceldRequest: marking apps status as invalid."));
	if(TRUE == theDownloadManager.transactionMode)
	{/*this check is required because 'cancle all downloads' can be invoked from zombi state for both transaction modes.
	     So, when transaction mode is 'false', download manager must allow partial downloads.*/
		for(count = 0; count < theDownloadManager.appDownloadQueue->numberOfAppInfos ; count++)
		{
			theDownloadManager.appDownloadQueue->appInfos[count]->downLoadState = DOWNLOAD_STATUS_INVALID;
		}
	}
	EPGE_DBG(("updateLDSForCanceldRequest: updating lds."));
	updateAppStatusInLDS();
}


STATUS DownloadManager_Destroy()
{
	EPGE_ENTRY_DBG(("DownloadManager_Destroy"));
	EPGE_EXIT_DBG(("DownloadManager_Destroy"));
	return OK;
}

STATUS DownloadManager_HandleDSMCCTimeOut()
{
    EPGE_ENTRY_DBG(("DownloadManager_HandleDSMCCTimeOut"));
    EPGE_DBG(("DownloadManager_HandleDSMCCTimeOut state[%d]", theDownloadManager.state));
    if( (theDownloadManager.state == DM_STATE_TUNING) || (theDownloadManager.state == DM_STATE_ACQUIRING_DSMCC_FILELIST) )
    {
        if(theDownloadManager.transactionMode == TRUE)
        {
            EPGE_DBG(("DownloadManager_HandleDSMCCTimeOut theDownloadManager.transactionMode == TRUE"));
            theDownloadManager.state = DM_STATE_IDLE;
            DownloadManager_CancelAllDownload();
        }
        else
        {
            EPGE_DBG(("DownloadManager_HandleDSMCCTimeOut theDownloadManager.transactionMode != TRUE"));
            AbortCurrentDownload();
        }
    }
    else if(DM_STATE_ZOMBIE == theDownloadManager.state)
    {
        theDownloadManager.state = DM_STATE_IDLE;
        DownloadManager_CancelAllDownload();
    }

    EPGE_EXIT_DBG(("DownloadManager_HandleDSMCCTimeOut"));
    return OK;
}

STATUS DownloadManager_SalReplyHandler(SalReplyData* repData)
{
	ULONG fileHandle;
	SalTuneReplyData* tuneRepData;
	SalDSMCCFileListAcquireReplyData* dsmccfListRepData;
	SalFileAcquireReplyData* fileRepData;
	SalFileAcquireRequestData reqData;
	SalDSMCCFileListAcquireRequestData fListReqData;
	FFS_ERROR IOerror;
	UBYTE *fullFileName = NULL,*appID = NULL,*providerID = NULL;

	ULONG offset = 0;
	UBYTE* rootdirloc = NULL;
	ApplicationInfo* currentAppInfo = getCurrentAppInfo();
#ifdef FEATURE_CMAF
	char *delim = NULL;
#endif

	EPGE_ENTRY_DBG(("DownloadManager_SalReplyHandler"));

	switch(repData->type)
	{
		case REQUEST_SERVICE_TUNE:
			tuneRepData =(SalTuneReplyData*)repData;
			EPGE_DBG(("Tune status reply, status = %d theDownloadManager.state[%d]",tuneRepData->status, theDownloadManager.state));
			switch(theDownloadManager.state)
			{
				case DM_STATE_TUNING:
					if(tuneRepData->status == FALSE)
					{
					    if(theDownloadManager.transactionMode == TRUE)
					    {
							theDownloadManager.state = DM_STATE_IDLE;
					        DownloadManager_CancelAllDownload();
					    }
					    else
					    {
						    AbortCurrentDownload();
						}
						return OK;
					}
					else
					{
						fListReqData.client = CLIENT_DOWNLOADMANAGER;
						fListReqData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
						fListReqData.rootPath = currentAppInfo->signallingData.transportData.rootDir;
						SAL_RequestService((SalRequestData*)&fListReqData);
						theDownloadManager.state = DM_STATE_ACQUIRING_DSMCC_FILELIST;
					}
					break;
				case DM_STATE_ZOMBIE:
					EPGE_DBG(("Zombie state for DM, calcelling all downloads"));
					theDownloadManager.state = DM_STATE_IDLE;
					DownloadManager_CancelAllDownload();
					break;
				default:
					break;
			}
			break;

		case REQUEST_ACQUIRE_DSMCC_FILELIST:
			dsmccfListRepData =  (SalDSMCCFileListAcquireReplyData*)repData;
			EPGE_DBG(("File list acquire status reply, status = %d",dsmccfListRepData->status));
			/*The filelist must be freed either at the end of a successfull download or
			  * in zombi state where the call directly goes to cancle all downloads.*/
			theDownloadManager.fileListToSave = dsmccfListRepData->fileName;
			theDownloadManager.numFiles = dsmccfListRepData->numFileNames;
			theDownloadManager.currentFileIndex = 0;
			theDownloadManager.dsmccBase = dsmccfListRepData->dsmccBase;
			switch(theDownloadManager.state)
			{
				case DM_STATE_ACQUIRING_DSMCC_FILELIST:
					if(dsmccfListRepData->status == FALSE)
					{
						goto fileList_Abort_Download;
					}
					else
					{
						fullFileName = Datasource_Utility_createDirName(currentAppInfo,1);
						if(fullFileName == NULL)
						{
							EPGE_DBG(("file could not be formed... Aborting Download"));
							goto fileList_Abort_Download;
						}
						else
						{
							theDownloadManager.currentRootDir = fullFileName;
						}
						/*kept for backward compatibility.*/
						currentAppInfo->numFiles = 0;
						currentAppInfo->files = NULL;

						reqData.fileName = APIMalloc(strlen((const char *)theDownloadManager.fileListToSave[0])+1);
						strcpy((char *)reqData.fileName,(const char *)theDownloadManager.fileListToSave[0]);
						reqData.type = REQUEST_ACQUIRE_DSMCC_FILE;
						reqData.client = CLIENT_DOWNLOADMANAGER;
						SAL_RequestService((SalRequestData*)&reqData);
						theDownloadManager.state = DM_STATE_ACQUIRING_DSMCC_FILE;
						break;
					}
					fileList_Abort_Download:
						if(theDownloadManager.transactionMode == TRUE)
						{
							theDownloadManager.state = DM_STATE_IDLE;
					        DownloadManager_CancelAllDownload();
					    }
					    else
					    {
						    AbortCurrentDownload();
						}
						/*free the temp appID and ProvideID after use*/
						APPDOWNLOADMANAGER_FREE(appID);
						appID = NULL;
						APPDOWNLOADMANAGER_FREE(providerID);
						providerID = NULL;
						APPDOWNLOADMANAGER_FREE(fullFileName);
						fullFileName = NULL;
					break;
				case DM_STATE_ZOMBIE:
					EPGE_DBG(("Zombie state for DM, calcelling all downloads"));
					theDownloadManager.state = DM_STATE_IDLE;
					DownloadManager_CancelAllDownload();
					break;
				default:
					if(dsmccfListRepData->status == TRUE)
					{
						FreeCurrentFileList();
					}
					break;
			}
			break;

		case REQUEST_ACQUIRE_DSMCC_FILE:
			fileRepData = (SalFileAcquireReplyData*)repData;
			EPGE_DBG(("File acquire status reply for %s, status = %d, fileRepData->errorcode = %d",fileRepData->fileName,fileRepData->status, fileRepData->errorcode));
			switch(theDownloadManager.state)
			{
				case DM_STATE_ACQUIRING_DSMCC_FILE:
					if(repData->status == TRUE)
					{
						EPGE_DBG(("Successfully acquired file, filename = %s",fileRepData->fileName));
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
						if(theDownloadManager.appDownloadQueue->appDirectory[theDownloadManager.appDownloadQueue->currentIndex])
						{
							if(OK != deleteOldAppDirectory())
								goto abort_download;
						}
#endif
						fullFileName = APIMalloc(MAX_FILENAME);
						if(fullFileName == NULL)
						{
							EPGE_DBG(("Memory allocation failed for file name buffer... Aborting Download"));
							goto abort_download;
						}
						else
						{
							strncpy((char *)fullFileName,(const char *)theDownloadManager.currentRootDir,MAX_FILENAME);

							strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
							if(currentAppInfo->signallingData.transportData.rootDir)
							{
								strncat((char *)fullFileName,(const char *)currentAppInfo->signallingData.transportData.rootDir,MAX_FILENAME-strlen((const char *)fullFileName));
								strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
							}
							else
							{
								EPGE_DBG(("root directory not specified.... saving file in the parent directory"));
							}
							if(theDownloadManager.dsmccBase != NULL)
							{
								offset += strlen((const char *)theDownloadManager.dsmccBase);
							}
							if(currentAppInfo->signallingData.transportData.rootDir != NULL)
							{
								offset += strlen((const char *)currentAppInfo->signallingData.transportData.rootDir) + 1;
							}

							strncat((char *)fullFileName,(const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex] + offset,MAX_FILENAME-strlen((const char *)fullFileName));
    						if(currentAppInfo->type != APPTYPE_UNKNOWN &&
								strstr((const char *)fullFileName,(const char *)currentAppInfo->signallingData.transportData.startObject))
    						{
					    		EPGE_DBG(("Setting URL for application - %s",fullFileName));
								APPDOWNLOADMANAGER_FREE(currentAppInfo->signallingData.transportData.URI);
								currentAppInfo->signallingData.transportData.URI = NULL;
					    		CloneString((char **)&(currentAppInfo->signallingData.transportData.URI),(char *)fullFileName);
    						}

							EPGE_DBG(("File name to save - %s",fullFileName));

							/*theDownloadManager.appDownloadQueue->appInfo->files[theDownloadManager.currentFileIndex] = fullFileName;*/
							if(createDirecoryRecursively(fullFileName))
							{
								EPGE_DBG(("File name to save - %s",fullFileName));
								IOerror = APIFFS_Open((const UBYTE *)fullFileName,O_WRONLY,fileRepData->fileLength,TRUE,&fileHandle,0);
								EPGE_DBG(("APIFFS_Open returned %d",IOerror));
								if(IOerror != FFS_ERR_OK)
								{
									EPGE_DBG(("Failed to open file - %s, error code = %d",fullFileName,IOerror));
									goto abort_download;
								}
								else
								{
									IOerror = APIFFS_Write(fileHandle,0,fileRepData->fileData,fileRepData->fileLength,0);
									EPGE_DBG(("APIFFS_Write returned %d",IOerror));
									if(IOerror != FFS_ERR_OK)
									{
										EPGE_DBG(("Failed to write to file - %s, error code = %d",fullFileName,IOerror));
										APIFFS_Close(fileHandle);
										goto abort_download;
									}
									else
									{
										IOerror = APIFFS_Close(fileHandle);
										EPGE_DBG(("APIFFS_Close returned %d",IOerror));
										APPDOWNLOADMANAGER_FREE(fullFileName);
										fullFileName = NULL;
										#ifdef FEATURE_NGBH_SUPPORT
									    /*wx unzip zip file*/
   							            //strcpy((char *)unzip_filename, (const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex] + offset);
									    EPGE_DBG(("unzip unzip_filename %s",(const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex] + offset));
                                         IOerror = downloadunzip((const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex] + offset);
									    EPGE_DBG(("downloadunzip returned %d",IOerror));
										  #endif
										if(theDownloadManager.currentFileIndex < (theDownloadManager.numFiles - 1))
										{
											EPGE_DBG(("more file to download, continuing"));
											theDownloadManager.currentFileIndex++;
											reqData.fileName = APIMalloc(strlen((const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex])+1);
											strcpy((char *)reqData.fileName,(const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex]);
											reqData.type = REQUEST_ACQUIRE_DSMCC_FILE;
											reqData.client = CLIENT_DOWNLOADMANAGER;
											SAL_RequestService((SalRequestData*)&reqData);
											theDownloadManager.state = DM_STATE_ACQUIRING_DSMCC_FILE;
										}
										else
										{
											EPGE_DBG(("Finished current download..."));
									 		FinishedCurrentDownload();
										}
									}
								}
							}
							else
							{
								EPGE_DBG(("Failed to create directory structure... Aborting download"));
								goto abort_download;
							}
						}
					}
					else
					{
						EPGE_DBG(("Failed to acquire file, filename = %s, fileRepData->errorcode = %d",fileRepData->fileName, fileRepData->errorcode));
						ApplicationInfo* currentAppInfo = getCurrentAppInfo();
						currentAppInfo->errorcode = fileRepData->errorcode;
						
						goto abort_download;
					}
					break;

				abort_download:
				    if(theDownloadManager.transactionMode == TRUE)
				    {
						theDownloadManager.state = DM_STATE_IDLE;
				        DownloadManager_CancelAllDownload();
				    }
				    else
				    {
					    AbortCurrentDownload();
					}
					if(appID)
					{
						APPDOWNLOADMANAGER_FREE(appID);
						appID = NULL;
					}
					if(providerID)
					{
						APPDOWNLOADMANAGER_FREE(providerID);
						providerID = NULL;
					}
					APPDOWNLOADMANAGER_FREE(fullFileName);
					fullFileName = NULL;
					break;

				case DM_STATE_ZOMBIE:
					EPGE_DBG(("Zombie state for DM, calcelling all downloads"));
					theDownloadManager.state = DM_STATE_IDLE;
					DownloadManager_CancelAllDownload();
					break;
				default:
					break;
			}
			break;

#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
		case REQUEST_ACQUIRE_HTTP_FILE:
		{
			fileRepData = (SalFileAcquireReplyData*)repData;
			EPGE_DBG(("File acquire status reply for %s, status = %d",fileRepData->fileName,fileRepData->status));
			switch(theDownloadManager.state)
			{
				case DM_STATE_ACQUIRING_HTTP_FILE:
					if(repData->status == TRUE)
					{
						EPGE_DBG(("Successfully acquired file, filename = %s",fileRepData->fileName));
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
						if(theDownloadManager.appDownloadQueue->appDirectory[theDownloadManager.appDownloadQueue->currentIndex])
						{
							if(OK != deleteOldAppDirectory())
								goto abort_http_download;
						}
#endif
						fullFileName = APIMalloc(MAX_FILENAME);
						if(fullFileName == NULL)
						{
							EPGE_DBG(("Memory allocation failed for file name buffer... Aborting Download"));
							goto abort_http_download;
						}
						else
						{
							strncpy((char *)fullFileName,(const char *)theDownloadManager.currentRootDir,MAX_FILENAME);

							strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
							if(currentAppInfo->signallingData.transportData.rootDir)
							{
								strncat((char *)fullFileName,(const char *)currentAppInfo->signallingData.transportData.rootDir,MAX_FILENAME-strlen((const char *)fullFileName));
								strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
							}
							else
							{
								EPGE_DBG(("root directory not specified.... saving file in the parent directory"));
							}

							/* fullFileName - appstore/<providerid.appid.version>/<rootDir> */
#ifndef FEATURE_NGBH_SUPPORT
							if(currentAppInfo->signallingData.transportData.rootDir != NULL)
							{
								offset += strlen((const char *)currentAppInfo->signallingData.transportData.rootDir) + 1;

								rootdirloc = (UBYTE*)strstr((const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex],
							                    (const char *)currentAppInfo->signallingData.transportData.rootDir);

								if(rootdirloc != NULL)
								{
								    strncat((char *)fullFileName, (const char *)rootdirloc + offset, MAX_FILENAME-strlen((const char *)fullFileName));
								}
								else
								{
									EPGE_DBG(("Mismatch in rootDir names..... Aborting Download"));
									goto abort_http_download;
								}
							}
							else
							{
								rootdirloc = (UBYTE*)strstr((const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex], (const char*)"//");

								if(rootdirloc != NULL)
								{
									rootdirloc = (UBYTE*)strstr((const char *)rootdirloc+2, (const char*)"/");
									if(rootdirloc != NULL)
									{
										strncat((char *)fullFileName, (const char *)rootdirloc+1, MAX_FILENAME-strlen((const char *)fullFileName));
									}
									else
									{
										EPGE_DBG(("Invalid path. Aborting Download"));
										goto abort_http_download;
									}
								}
								else
								{
									EPGE_DBG(("Invalid path..... Aborting Download"));
									goto abort_http_download;
								}
							}
#else
								strcat((char *)fullFileName, currentAppInfo->transportDesc.httpTransport.URLExtn);
#endif
    							if(currentAppInfo->type != APPTYPE_UNKNOWN &&
								strstr((const char *)fullFileName,(const char *)currentAppInfo->signallingData.transportData.startObject))
    							{
					    			EPGE_DBG(("Setting URL for application - %s",fullFileName));
								APPDOWNLOADMANAGER_FREE(currentAppInfo->signallingData.transportData.URI);
								currentAppInfo->signallingData.transportData.URI = NULL;
					    			CloneString((char **)&(currentAppInfo->signallingData.transportData.URI),(char *)fullFileName);
    							}

								EPGE_DBG(("File name to save - %s",fullFileName));
#ifdef FEATURE_CMAF
								if((delim = rindex((char *)fullFileName, '.')))
								{
									if(!strcasecmp(delim, ".json"))
									{
										EPGE_DBG(("Its a JSON manifest (%s)..handle it \n", fullFileName));
										if( HTTPDataSource_handleManifestFile(fileRepData->fileData, currentAppInfo)!= OK)
										{
											goto abort_http_download;
										}

									}
								}
#endif

							/*theDownloadManager.appDownloadQueue->appInfo->files[theDownloadManager.currentFileIndex] = fullFileName;*/
							if(createDirecoryRecursively(fullFileName))
							{
								EPGE_DBG(("File name to save - %s",fullFileName));
								IOerror = APIFFS_Open((const UBYTE *)fullFileName,O_WRONLY,fileRepData->fileLength,TRUE,&fileHandle,0);
								EPGE_DBG(("APIFFS_Open returned %d",IOerror));
								if(IOerror != FFS_ERR_OK)
								{
									EPGE_DBG(("Failed to open file - %s, error code = %d",fullFileName,IOerror));
									goto abort_http_download;
								}
								else
								{
									IOerror = APIFFS_Write(fileHandle,0,fileRepData->fileData,fileRepData->fileLength,0);
									EPGE_DBG(("APIFFS_Write returned %d",IOerror));
									if(IOerror != FFS_ERR_OK)
									{
										EPGE_DBG(("Failed to write to file - %s, error code = %d",fullFileName,IOerror));
										APIFFS_Close(fileHandle);
										goto abort_http_download;
									}
									else
									{
										IOerror = APIFFS_Close(fileHandle);
										EPGE_DBG(("APIFFS_Close returned %d",IOerror));
										APPDOWNLOADMANAGER_FREE(fullFileName);
										fullFileName = NULL;

										#ifdef FEATURE_NGBH_SUPPORT
											/*wx unzip zip file*/
   							            //strcpy((char *)unzip_filename, currentAppInfo->transportDesc.httpTransport.URLExtn);
									    EPGE_DBG(("unzip unzip_filename %s",currentAppInfo->transportDesc.httpTransport.URLExtn));
	                                    IOerror = downloadunzip(currentAppInfo->transportDesc.httpTransport.URLExtn);
									    EPGE_DBG(("downloadunzip returned %d",IOerror));
										  #endif
										if(theDownloadManager.currentFileIndex < (theDownloadManager.numFiles - 1))
										{
											EPGE_DBG(("more file to download, continuing"));
											theDownloadManager.currentFileIndex++;
											reqData.fileName = APIMalloc(strlen((const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex])+1);
											strcpy((char *)reqData.fileName,(const char *)theDownloadManager.fileListToSave[theDownloadManager.currentFileIndex]);
											reqData.type = REQUEST_ACQUIRE_HTTP_FILE;
											reqData.client = CLIENT_DOWNLOADMANAGER;
											SAL_RequestService((SalRequestData*)&reqData);
											theDownloadManager.state = DM_STATE_ACQUIRING_HTTP_FILE;
										}
										else
										{
											EPGE_DBG(("Finished current download..."));
									 		FinishedCurrentDownload();
										}
									}
								}
							}
							else
							{
								EPGE_DBG(("Failed to create directory structure... Aborting download"));
								goto abort_http_download;
							}
						}
					}
					else
					{
						EPGE_DBG(("Failed to acquire file, filename = %s",fileRepData->fileName));
						goto abort_http_download;
					}
					break;

				abort_http_download:
				    if(theDownloadManager.transactionMode == TRUE)
				    {
						theDownloadManager.state = DM_STATE_IDLE;
				        DownloadManager_CancelAllDownload();
				    }
				    else
				    {
					    AbortCurrentDownload();
					}
					if(appID)
					{
						APPDOWNLOADMANAGER_FREE(appID);
						appID = NULL;
					}
					if(providerID)
					{
						APPDOWNLOADMANAGER_FREE(providerID);
						providerID = NULL;
					}
					APPDOWNLOADMANAGER_FREE(fullFileName);
					fullFileName = NULL;
					break;

				case DM_STATE_ZOMBIE:
					EPGE_DBG(("Zombie state for DM, calcelling all downloads"));
					theDownloadManager.state = DM_STATE_IDLE;
					DownloadManager_CancelAllDownload();
					break;
				default:
					break;
			}
			break;
		}
#endif
		default:
			break;
			/* Do nothing */
	}
	EPGE_EXIT_DBG(("DownloadManager_SalReplyHandler"));
	return OK;
}

STATUS DownloadManager_Download(ApplicationInfo* appInfo, ULONG requestID)
{
    STATUS status = OK;
#ifdef APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES
    ULONG total_consumed_size = 0;
#endif
    EPGE_ENTRY_DBG(("DownloadManager_Download"));
    if(theDownloadManager.transactionMode == TRUE)
    {
        EPGE_DBG(("Cannot download this app as already list download in progress..."));
        return DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS;
    }

#ifdef APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES
    LocalDataSource_Open();
    #ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
    LocalDataSource_GetTotalConsumedSize(&total_consumed_size, &appInfo,1);
    #else
    LocalDataSource_GetTotalConsumedSize(&total_consumed_size);
    #endif
    LocalDataSource_Close();
    if(total_consumed_size + appInfo->storageData.size + APPSTORE_DATA_BASE_FILE_SIZE_KBYTES > APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES)
    {
        EPGE_DBG(("Cannot download this app!!! consumed size [%ld], space required for new app [%ld]", total_consumed_size, appInfo->storageData.size));
        return DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED;
    }
#endif

	status = addToQueueAndStartFirstDownload(&appInfo,1,FALSE, requestID, 0,FALSE);
    EPGE_EXIT_DBG(("DownloadManager_Download"));
    return status;
}

static STATUS addToQueueAndStartFirstDownload(ApplicationInfo** appInfoList, ULONG numberOfApps, BOOLEAN transactionMode, ULONG requestID, ULONG appCertIndex, BOOLEAN isAppCertSizeExceeded)
{
	AppQueueNode *tempNode = NULL, *node = NULL;
	ApplicationInfo *clonedAppInfo = NULL, **appInfoListCpy = NULL;
	ULONG i = 0,j = 0;
	STATUS status = ERROR;
	ULONG numOfApps = 0;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	UBYTE **appDir = NULL;
#endif

	EPGE_ENTRY_DBG(("addToQueueAndStartFirstDownload"));
	if(isAppCertSizeExceeded)
	{
		numOfApps= numberOfApps - 1;
	}
	else
	{
		numOfApps = numberOfApps;
	}
	appInfoListCpy = APIMalloc(sizeof(ApplicationInfo*)*numOfApps);
	if(appInfoListCpy)
	{
		memset(appInfoListCpy, 0, sizeof(ApplicationInfo*)*numOfApps);
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
		appDir = APIMalloc(sizeof(UBYTE*)*numOfApps);
		if(appDir)
		{
			memset(appDir, 0, sizeof(UBYTE*)*numOfApps);
#endif
			for(i=0;i<(numberOfApps);i++)
			{
				if(i == appCertIndex)
				{
					if(isAppCertSizeExceeded)
					{
						f_CertAppSizeExceeded = TRUE;
						continue;
					}
				}
				AppInfo_Clone(appInfoList[i],&clonedAppInfo);
				clonedAppInfo->refCount = 1;
				appInfoListCpy[j] = clonedAppInfo;
				j++;
			}
			tempNode = APIMalloc(sizeof(AppQueueNode));
			if(tempNode)
			{
				status = DOWNLOAD_MANAGER_OK;
				memset(tempNode,0,sizeof(AppQueueNode));
				tempNode->appInfos= appInfoListCpy;
				tempNode->next = NULL;
				tempNode->transanctionMode = transactionMode;
				tempNode->numberOfAppInfos = numOfApps;
				tempNode->currentIndex = -1;
				tempNode->requestID = requestID;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
				tempNode->appDirectory= appDir;
#endif
				if(theDownloadManager.appDownloadQueue)
				{
					EPGE_DBG(("adding request to the end of Q..."));
					node = theDownloadManager.appDownloadQueue;
					while(node->next)
					{
						node = node->next;
					}
					node->next = tempNode;
				}
				else
				{
					theDownloadManager.state = DM_STATE_IDLE;
					theDownloadManager.appDownloadQueue = tempNode;
					EPGE_DBG(("starting first download request...."));
					startNextDownloadRequest();
				}
			}
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
		}
#endif
	}

	EPGE_EXIT_DBG(("addToQueueAndStartFirstDownload"));
return status;
}

STATUS DownloadManager_DownloadApps(ApplicationInfo **appInfoList, ULONG numberOfAppInfos, BOOLEAN transanctionMode)
{
	STATUS status = ERROR;
    BOOLEAN isAppCertSizeExceeded = FALSE;
    ULONG appCertIndex = 0;
#ifdef APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES
    ULONG size_required_for_list = 0;
    ULONG total_consumed_size = 0;
    ULONG appInfo_Index = 0;
    #ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	ULONG max_appstore_size = APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES;
    #else
	ULONG max_appstore_size = APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES/2;
    #endif

#endif
    EPGE_ENTRY_DBG(("DownloadManager_DownloadApps"));
    EPGE_DBG(("DownloadManager_DownloadApps start"));
    if(theDownloadManager.transactionMode == TRUE || theDownloadManager.appDownloadQueue != NULL)
    {
        EPGE_DBG(("Cannot download this list as Already some downloads in progress..."));
        return DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS;
    }
#ifdef APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES
    /*check size required in flash for all applications*/
    for(appInfo_Index = 0; appInfo_Index < numberOfAppInfos; appInfo_Index++)
    {
        if((appInfoList[appInfo_Index]->type == APPTYPE_CERT))
        {
            if(appInfoList[appInfo_Index]->storageData.size > APPCERT_DATA_SIZE_KBYTES)
            {
                isAppCertSizeExceeded = TRUE;
                appCertIndex = appInfo_Index;
                continue;
            }
        }
        size_required_for_list += appInfoList[appInfo_Index]->storageData.size;
    }

    /*there can be maximum two versions of application at a time in flash*/
    /*hence check for APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES/2 in transanction mode*/
    if(transanctionMode == TRUE)
    {
        if((size_required_for_list + APPSTORE_DATA_BASE_FILE_SIZE_KBYTES) > max_appstore_size)
        {
            EPGE_DBG(("cannot download this list as size required in flash by application list is more than configured value"));
            EPGE_DBG(("size required for requested Applications [%ld]KB, maximum size configured [%ld]KB", size_required_for_list, max_appstore_size));
            return DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED;
        }
    }
    LocalDataSource_Open();
    #ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
    LocalDataSource_GetTotalConsumedSize(&total_consumed_size, appInfoList, numberOfAppInfos);
    #else
    LocalDataSource_GetTotalConsumedSize(&total_consumed_size);
    #endif
    LocalDataSource_Close();
    if((total_consumed_size + size_required_for_list + APPSTORE_DATA_BASE_FILE_SIZE_KBYTES) > APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES)
    {
        EPGE_DBG(("Cannot download as no space to accomodate lsit!!! consumed size [%ld], space required for apps [%ld]", total_consumed_size, size_required_for_list));
        return DOWNLOAD_MANAGER_ERROR_MAX_SIZE_EXCEEDED;
    }
#endif

	status = addToQueueAndStartFirstDownload(appInfoList, numberOfAppInfos,transanctionMode, 0, appCertIndex,isAppCertSizeExceeded);
	EPGE_DBG(("DownloadManager_DownloadApps exit"));
	EPGE_EXIT_DBG(("DownloadManager_DownloadApps"));
	return status;
}

STATUS DownloadManager_CancelAllDownload()
{
	AppDownloadList* appdownloadlist = NULL;
	AppQueueNode *node = NULL, *tempNode = NULL;
	ULONG downloadStatus = 0;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	ULONG count = 0;
#endif
	EPGE_ENTRY_DBG(("DownloadManager_CancelAllDownload"));
	EPGE_DBG(("DownloadManager_CancelAllDownload : DownloadManager state %d ", theDownloadManager.state));
	if(theDownloadManager.state == DM_STATE_IDLE)
	{
		node = theDownloadManager.appDownloadQueue;
		if(node != NULL)
		{
			updateLDSForCanceldRequest();
			RollbackSavedFiles();
			FreeCurrentFileList();
			while(node)
			{
				downloadStatus = updateAppDownloadList(&appdownloadlist);
				f_CertAppSizeExceeded = FALSE;
			    	SAL_NotifyDownloadStatus(downloadStatus, appdownloadlist); /* send list of apps*/
				APPDOWNLOADMANAGER_FREE(node->appInfos);
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
				for(count = 0; count < node->numberOfAppInfos; count++)
				{
					APPDOWNLOADMANAGER_FREE(node->appDirectory[count]);
				}
				APPDOWNLOADMANAGER_FREE(node->appDirectory);
#endif

				tempNode = node;
				node = node->next;
				theDownloadManager.appDownloadQueue = node;
				APPDOWNLOADMANAGER_FREE(tempNode);
			}
		    	theDownloadManager.transactionMode = FALSE;
			APPDOWNLOADMANAGER_FREE(theDownloadManager.currentRootDir);
		}
		else
		{
			EPGE_DBG(("No Download in progress.. nothing to cancel"));
		}
	}
	else
	{
		theDownloadManager.state = DM_STATE_ZOMBIE;
	}

	EPGE_EXIT_DBG(("DownloadManager_CancelAllDownload"));
	return OK;
}


STATUS DownloadManager_shutdown(void)
{
	AppQueueNode* tempNode;
	AppQueueNode* node = NULL;
	ULONG count = 0;

	EPGE_ENTRY_DBG(("DownloadManager_shutdown"));
	EPGE_DBG(("DownloadManager_shutdown : DownloadManager state %d ", theDownloadManager.state));

	theDownloadManager.state = DM_STATE_IDLE;

	if((theDownloadManager.appDownloadQueue != NULL)&&(theDownloadManager.appDownloadQueue->appInfos != NULL))
	{
		RollbackSavedFiles();
		FreeCurrentFileList();
		theDownloadManager.transactionMode = FALSE;

		node = theDownloadManager.appDownloadQueue;
		theDownloadManager.appDownloadQueue = NULL;
		while(node)
		{
			tempNode = node;
			node = node->next;
			for(count=0; count < tempNode->numberOfAppInfos; count++)
			{
				AppInfo_Destroy(tempNode->appInfos[count]);
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
				APPDOWNLOADMANAGER_FREE(tempNode->appDirectory[count]);
#endif
			}
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
			APPDOWNLOADMANAGER_FREE(tempNode->appDirectory);
#endif

			APPDOWNLOADMANAGER_FREE(tempNode->appInfos);
			APPDOWNLOADMANAGER_FREE(tempNode);
		}

		DownloadManager_Clean();
	}
	else
	{
		EPGE_DBG(("No Download in progress.. "));
	}


	EPGE_EXIT_DBG(("DownloadManager_shutdown"));
	return OK;
}


STATUS DownloadManager_Clean()
{
	STATUS openStatus = OK, cleanStatus = OK, closeStatus = OK, status = OK;
	openStatus = LocalDataSource_Open();
	if(LOCAL_DATASOURCE_OK == openStatus || LOCAL_DATASOURCE_ALREADY_OPEN == openStatus  || LOCAL_DATASOURCE_NO_APP_IN_DATABASE == openStatus)
	{
		cleanStatus = LocalDataSource_Clean();
		closeStatus = LocalDataSource_Close();
		if(ERROR == cleanStatus || ERROR == closeStatus)
			status = ERROR;
	}
	else
	{
		status = ERROR;
	}
	return status;
}

STATUS DownloadManager_DeleteAll()
{
    STATUS status = OK;
    status = LocalDataSource_DeleteAll();
    return status;
}

STATUS DownloadManager_Delete(ApplicationInfo* appInfo)
{
	STATUS openStatus = OK, removeStatus = OK, closeStatus = OK, status = OK;

	if(appInfo != NULL)
	{
		openStatus = LocalDataSource_Open();
		if(LOCAL_DATASOURCE_OK == openStatus || LOCAL_DATASOURCE_ALREADY_OPEN == openStatus)
		{
			removeStatus = LocalDataSource_RemovebyID(appInfo->providerID, appInfo->appID, appInfo->version);
			closeStatus = LocalDataSource_Close();
			if(ERROR == removeStatus || ERROR == closeStatus)
			{
				EPGE_DBG(("DownloadManager_Delete -  ERROR: removeStatus = %d, closeStatus = %d", removeStatus, closeStatus));
				status = ERROR;
			}
			else
			{
				status = LocalDataSource_Delete(appInfo);
			}
		}
		else
		{
			EPGE_DBG(("DownloadManager_Delete -  ERROR: openStatus = %d", openStatus));

			closeStatus = LocalDataSource_Close();

			status = ERROR;
		}
	}
	else
	{
		EPGE_DBG(("DownloadManager_Delete -  invalid appinfo"));
		status = ERROR;
	}
	return status;
}

STATUS DownloadManager_GetLastDownloadTime(ULONG* lastDownloadTime)
{
	STATUS status = ERROR;
    LocalDataSource_Open();
    status = LocalDataSource_GetLastDownloadTime(lastDownloadTime);
    LocalDataSource_Close();
	return status;
}


/* This method is invoked by the app to register for application download notifications  */
STATUS DownloadManager_SetEventHandler(DOWLOADEVENTHANDLER eventhandler)
{
	f_downloadeventhandler_function = eventhandler;
	return OK;
}


/* This method is invoked by the app to register for application download notifications  */
STATUS DownloadManager_SetComponetHandler(DOWLOADEVENTHANDLER eventhandler)
{
	f_downloadeventhandler_component_function = eventhandler;
	return OK;
}

/* the registered app handler is invoked by this handler to notify applications download events */
STATUS AppDownloadStatusHandler(ULONG event, void* payload)
{
	ULONG idx = 0;
	AppDownloadList** appDownloadInfo = (AppDownloadList**) payload;

	if(f_downloadeventhandler_component_function != NULL)
	 {
			 f_downloadeventhandler_component_function(event, payload);
	 }

	if(f_downloadeventhandler_function != NULL)
	{
		f_downloadeventhandler_function(event, payload);
	}

	 for(idx = 0; idx < (*appDownloadInfo)->numApps; idx++)
	 {
	 	if((*appDownloadInfo)->appInfos[idx] != NULL)
	 	{
	 		AppInfo_Destroy((*appDownloadInfo)->appInfos[idx]);
	 	}
	 }

	APPDOWNLOADMANAGER_FREE((*appDownloadInfo)->appInfos);
	APPDOWNLOADMANAGER_FREE(*appDownloadInfo);


	return OK;
}


/* this method creates the AppDownloadList structure and updates it with
the app info from appDownloadQueue */
static ULONG updateAppDownloadList(AppDownloadList** appdownloadlist)
{
	ULONG num_of_apps = 0, count = 0;
	ULONG downloadStatus = 0;/*0-failed, 1-success, 2-partial*/

	AppQueueNode *currentNode = theDownloadManager.appDownloadQueue;

	EPGE_DBG(("updateAppDownloadList: num of apps - %d", currentNode->numberOfAppInfos));

	*appdownloadlist = APIMalloc(sizeof(AppDownloadList));

	if(*appdownloadlist != NULL)
	{
		(*appdownloadlist)->requestID = currentNode->requestID;
		(*appdownloadlist)->numApps = currentNode->numberOfAppInfos;
		(*appdownloadlist)->appInfos = APIMalloc((*appdownloadlist)->numApps * sizeof(ApplicationInfo*));
		EPGE_DBG(("updateAppDownloadList: appinfos ",(*appdownloadlist)->appInfos));

		if((*appdownloadlist)->appInfos != NULL)
		{
			for(count=0;count < currentNode->numberOfAppInfos;count++)
			{
				currentNode->appInfos[count]->refCount--;
				(*appdownloadlist)->appInfos[count] = currentNode->appInfos[count];
				EPGE_DBG(("updateAppDownloadList: downloadStatus %d, app id %d",currentNode->appInfos[count]->downLoadState,currentNode->appInfos[count]->appID));
				if(DOWNLOAD_FINISHED == currentNode->appInfos[count]->downLoadState)
				{
					num_of_apps++;
				}
			}
			EPGE_DBG(("updateAppDownloadList: numberOfAppInfos %d",currentNode->numberOfAppInfos));
			if(num_of_apps == currentNode->numberOfAppInfos)
			{
				if(f_CertAppSizeExceeded)
				{
					downloadStatus = 0;/*failed*/
				}
				else
				{
					downloadStatus = 1;/*success*/
				}
			}
			else if(FALSE ==  currentNode->transanctionMode && num_of_apps > 0)
			{
				downloadStatus = 2; /*partial*/
			}
		}
		else
		{
			EPGE_DBG(("appdownloadlist malloc failed!!!"));
		}

	}
	else
	{
		EPGE_DBG(("appInfos malloc failed!!!"));
	}
	EPGE_DBG(("updateAppDownloadList: downloadStatus %d",downloadStatus));

	return downloadStatus;
}

#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
/**
 * it's called after the first file is acquired.
 *
 */
static STATUS deleteOldAppDirectory()
{
	STATUS status = OK;
	FFS_ERROR ioError = FFS_ERR_OK;
	AppQueueNode *node = NULL;
	ULONG count = 0;

	node = theDownloadManager.appDownloadQueue;
	if(node->appDirectory[node->currentIndex])
	{
		EPGE_DBG(("deleteOldAppDirectory : transaction mode %d",theDownloadManager.transactionMode));
		status = LocalDataSource_Open();
		if(LOCAL_DATASOURCE_OK == status)
		{
			/**
			 * when 'transactionmode' is 'true' delete all old version app folders.
			 */
			if(TRUE == theDownloadManager.transactionMode)
			{
				for(count=0;count<node->numberOfAppInfos;count++)
				{
					if(node->appDirectory[count])
					{
						ioError = APIFFS_DeleteDirectory(node->appDirectory[count]);
						EPGE_DBG(("Deleting old version app %s, io status %d",node->appDirectory[count],ioError));
						APPDOWNLOADMANAGER_FREE(node->appDirectory[count]);
						if(FFS_ERR_OK == ioError)
						{
							LocalDataSource_MarkOldApplicationInvalid(node->appInfos[count]);
						}
						else
						{
							/*set status to error and continue deleting other app folders.*/
							status = ERROR;
						}
					}
				}
			}
			else
			{
				ioError = APIFFS_DeleteDirectory(node->appDirectory[node->currentIndex]);
				EPGE_DBG(("Deleting old version app %s, io status %d",node->appDirectory[node->currentIndex],ioError));
				APPDOWNLOADMANAGER_FREE(node->appDirectory[node->currentIndex]);
				if(FFS_ERR_OK == ioError)
				{
					EPGE_DBG(("updating LDS for appinfo"));
					LocalDataSource_MarkOldApplicationInvalid(node->appInfos[node->currentIndex]);
				}
				else
				{
					/*set status to error and continue deleting other app folders.*/
					status = ERROR;
				}
			}
			status = LocalDataSource_Close();
		}
		else
		{
			EPGE_DBG(("LDS open failed, aborting..."));
			LocalDataSource_Close();
			status = ERROR;
		}
	}
	return status;
}
#endif

static ApplicationInfo* getNextApp()
{
	ApplicationInfo* nextAppInfo = NULL;
	ULONG nextIndex = theDownloadManager.appDownloadQueue->currentIndex+1;

	if(nextIndex >=0 && nextIndex < theDownloadManager.appDownloadQueue->numberOfAppInfos)
	{
		theDownloadManager.appDownloadQueue->currentIndex++;
		nextAppInfo = getCurrentAppInfo();
		if(DOWNLOAD_FINISHED == nextAppInfo->downLoadState &&
			theDownloadManager.appDownloadQueue->currentIndex+1 < theDownloadManager.appDownloadQueue->numberOfAppInfos)
		{
			nextAppInfo = getNextApp();
		}
	}

	if(NULL != nextAppInfo && DOWNLOAD_FINISHED == nextAppInfo->downLoadState)
	{
		nextAppInfo = NULL;
	}
	EPGE_DBG(("getNextApp: nextAppInfo %x",nextAppInfo));
	return nextAppInfo;
}

static ApplicationInfo* getCurrentAppInfo()
{
	ULONG currentIndex = theDownloadManager.appDownloadQueue->currentIndex;
	ApplicationInfo *appInfo = NULL;

	if(currentIndex>=0 && currentIndex < theDownloadManager.appDownloadQueue->numberOfAppInfos)
	{
		appInfo = theDownloadManager.appDownloadQueue->appInfos[currentIndex];
	}

	EPGE_DBG(("getCurrentAppInfo appInfo %x",appInfo));
	return appInfo;
}

static void startNextDownloadRequest()
{
	AppQueueNode *currentNode = theDownloadManager.appDownloadQueue;
	EPGE_DBG(("startNextDownloadRequest currentNode %x, state %d",currentNode,theDownloadManager.state));

	/*if download state is idle, we are at first node in Q.*/
	if(DM_STATE_IDLE == theDownloadManager.state)
	{
		theDownloadManager.state = DM_STATE_TUNING; /*just to make sure that the next download starts.*/
	}
	else if(currentNode)
	{
		APPDOWNLOADMANAGER_FREE(currentNode->appInfos);
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
		APPDOWNLOADMANAGER_FREE(currentNode->appDirectory);
#endif
		theDownloadManager.appDownloadQueue = currentNode->next;

		APPDOWNLOADMANAGER_FREE(currentNode);

		currentNode = theDownloadManager.appDownloadQueue;

	}

	if(currentNode)
	{
		EPGE_DBG(("startNextDownloadRequest : starting next set of app downloads"));
		/*add app infos to LDS.*/
		if(ERROR == addCurrentRequestAppsToLDS())
		{
			currentNode->currentIndex = currentNode->numberOfAppInfos-1;/*Skip to end of current request because adding to LDS failed.*/
		}

		theDownloadManager.transactionMode = currentNode->transanctionMode;
		startNextAppDownload();
	}
	else
	{
		theDownloadManager.state = DM_STATE_IDLE;
		theDownloadManager.transactionMode= FALSE;
		EPGE_DBG(("startNextDownloadRequest: Reached end of Q."));
	}

}

static STATUS addCurrentRequestAppsToLDS()
{
	ApplicationInfo *aInfo = NULL, **appInfos = NULL;
	ULONG i = 0, numberOfApps = 0;
	STATUS status = OK, ldsStatus = LOCAL_DATASOURCE_OK;

#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	UBYTE **appDir = NULL;
#endif
	EPGE_ENTRY_DBG(("addCurrentRequestAppsToLDS"));

	numberOfApps = theDownloadManager.appDownloadQueue->numberOfAppInfos;
	appInfos = theDownloadManager.appDownloadQueue->appInfos;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	appDir = theDownloadManager.appDownloadQueue->appDirectory;
#endif

       ldsStatus = LocalDataSource_Open();
	if(LOCAL_DATASOURCE_OK == ldsStatus || LOCAL_DATASOURCE_NO_APP_IN_DATABASE == ldsStatus || LOCAL_DATASOURCE_ALREADY_OPEN == ldsStatus)
	{
		for(i=0;i<numberOfApps;i++)
		{
			LocalDataSource_FindbyID(appInfos[i]->providerID,appInfos[i]->appID,&aInfo);

			if(aInfo)
			{
				if(strcmp((const char *)appInfos[i]->version,(const char *)aInfo->version) != 0)
				{
					EPGE_DBG(("addCurrentRequestAppsToLDS: adding new version of application to LDS, %d.%d.%s",appInfos[i]->providerID,appInfos[i]->appID,appInfos[i]->version));
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
					appDir[i] = Datasource_Utility_createDirName(aInfo,(0==aInfo->numFiles));
					if(NULL == appDir[i])
					{
						EPGE_ERROR_DBG(("addCurrentRequestAppsToLDS: unable to create old ver app folder name, aborting download..."));
						goto add_to_lds_handle_error;
					}
					strncat((char *)(appDir[i]),(const char *)"/",MAX_FILENAME-strlen((const char *)(appDir[i])));
#endif
					if (ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
					{
						/* if this appinfo has an error registered, delete the previous entry from LDS & create a fresh one. 
						Only current session appinfo & errorcode needs to be stored.*/
						if(aInfo->errorcode != 0)
						{
							EPGE_DBG(("addCurrentRequestAppsToLDS: Old version app exists in LDS, but with Error Code != 0, delete old from lds "));
							LocalDataSource_deleteFromLDS(appInfos[i]);
					
							EPGE_DBG(("addCurrentRequestAppsToLDS: LocalDataSource_Add to LDS "));
							EPGE_DBG(("addCurrentRequestAppsToLDS: adding new version of application to LDS, %d.%d.%s",appInfos[i]->providerID,appInfos[i]->appID,appInfos[i]->version));
							
						}
					}

			        	appInfos[i]->downLoadState = DOWNLOAD_STARTED;
			        	if(ERROR == LocalDataSource_Add(appInfos[i]))
			        	{
						EPGE_ERROR_DBG(("addCurrentRequestAppsToLDS: unable to add app info to lds, aborting download..."));

						goto add_to_lds_handle_error;
			        	}
				}
				else
				{
					if (ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
					{
						if(aInfo->errorcode != 0)
						{
							EPGE_DBG(("addCurrentRequestAppsToLDS: same version app exists in LDS, but with Error Code != 0, delete old from lds "));
							LocalDataSource_deleteFromLDS(appInfos[i]);

							EPGE_DBG(("addCurrentRequestAppsToLDS: LocalDataSource_Add to LDS "));
							EPGE_DBG(("addCurrentRequestAppsToLDS: adding new version of application to LDS, %d.%d.%s",appInfos[i]->providerID,appInfos[i]->appID,appInfos[i]->version));

							appInfos[i]->downLoadState = DOWNLOAD_STARTED;
				        	if(ERROR == LocalDataSource_Add(appInfos[i]))
				        	{
								EPGE_ERROR_DBG(("addCurrentRequestAppsToLDS: unable to add app info to lds, aborting download..."));
								goto add_to_lds_handle_error;
				        	}				
						}
						else 
						{
							appInfos[i]->downLoadState = DOWNLOAD_FINISHED;
							EPGE_DBG(("addCurrentRequestAppsToLDS: same version app exists in LDS, changing download state to download finished. ErrCode [%d]", appInfos[i]->errorcode));
						}					
					}
					else 
					{
						appInfos[i]->downLoadState = DOWNLOAD_FINISHED;
						EPGE_DBG(("addCurrentRequestAppsToLDS: No Error App to be stored in LDS.Same version app exists in LDS, changing download state to download finished. ErrCode [%d]", appInfos[i]->errorcode));
					}
				}
			}
			else
			{
				EPGE_DBG(("addCurrentRequestAppsToLDS: adding application to LDS, %d.%d.%s",appInfos[i]->providerID,appInfos[i]->appID,appInfos[i]->version));
		        	appInfos[i]->downLoadState = DOWNLOAD_STARTED;
		        	if(ERROR == LocalDataSource_Add(appInfos[i]))
		        	{
						EPGE_ERROR_DBG(("addCurrentRequestAppsToLDS: unable to add app info to lds, aborting download..."));
						goto add_to_lds_handle_error;
		        	}
			}
		}

		ldsStatus = LocalDataSource_Close();

		/*if there was an error while writing to LDS, remove apps from queue.*/
		if(ERROR == ldsStatus)
		{
			goto add_to_lds_handle_error;
		}
	}
	else
	{
		EPGE_DBG(("addCurrentRequestAppsToLDS: application have not been added to LDS."));
		goto add_to_lds_handle_error;
	}

	EPGE_EXIT_DBG(("addCurrentRequestAppsToLDS"));
return status;

add_to_lds_handle_error:
	status = ERROR;
	LocalDataSource_Close();
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	for(i = 0; i < numberOfApps; i++)
	{
		APPDOWNLOADMANAGER_FREE(appDir[i]);
	}
#endif

	EPGE_EXIT_DBG(("addCurrentRequestAppsToLDS"));
	return status;

}

static void startNextAppDownload()
{
	AppDownloadList* appdownloadlist = NULL;
	ULONG downloadStatus = 0, count = 0;
	ApplicationInfo *nextAppInfo = NULL;

	APPDOWNLOADMANAGER_FREE(theDownloadManager.currentRootDir);

	nextAppInfo = getNextApp();
	if(nextAppInfo)
	{

		EPGE_DBG(("More to download, starting next download"));

		if(ERROR == DownloadApp(nextAppInfo))
		{
			EPGE_ERROR_DBG(("error while downloading app..."));
			if(FALSE == theDownloadManager.transactionMode)
			{
				AbortCurrentDownload();
			}
			else
			{
				 theDownloadManager.state = DM_STATE_IDLE;
			        DownloadManager_CancelAllDownload();
			}
		}
	}
	else
	{
		EPGE_DBG(("Nothing more to download in current request..."));
		if(LOCAL_DATASOURCE_OK == updateAppStatusInLDS())
		{
			downloadStatus = updateAppDownloadList(&appdownloadlist);
			f_CertAppSizeExceeded = FALSE;
			SAL_NotifyDownloadStatus(downloadStatus, appdownloadlist);
			startNextDownloadRequest();
		}
		else
		{/*if there is problem in LDS read/write, no point continuing with downloads (for both transaction mode true and false).*/
			for(count = 0; count < theDownloadManager.appDownloadQueue->numberOfAppInfos ; count++)
			{/*for both transactoion modes, failure status should be passed.*/
				theDownloadManager.appDownloadQueue->appInfos[count]->downLoadState = DOWNLOAD_STATUS_INVALID;
			}
			theDownloadManager.state = DM_STATE_IDLE;
			DownloadManager_CancelAllDownload();
		}
	}
}

#ifdef FEATURE_CMAF
static void readIconFile(UBYTE* fileName, UBYTE* iconFileName, void** iconData, ULONG* iconDataLength)
{
  	unzFile bundleFile;
	char zipFileName[MAX_FILENAME] = {'/','m','n','t','/','f','l','a','s','h','/','\0',};

  	unz_file_info fileInfo;
  	void * buffer = NULL;

	*iconDataLength = 0;
	strcat(zipFileName, (char *)fileName);
	memset(&fileInfo,0,sizeof(unz_file_info));

	EPGE_DBG(("readIconFile: actual file name [%s], attempting to open [%s]",fileName,zipFileName));
#ifdef FEATURE_OPEN_APP_SUPPORT
       bundleFile = unzOpen((const char*)zipFileName);
	if (bundleFile == NULL)
	{
		EPGE_ERROR_DBG(("failed to open file %s", fileName));
	}
	else if (unzGoToFirstFile(bundleFile) != UNZ_OK)
	{
		EPGE_ERROR_DBG(("Failed to go to first file in archive."));
	}
  	else if (unzLocateFile(bundleFile, (char *)iconFileName, 0) != UNZ_OK)
  	{
    		EPGE_ERROR_DBG(("Failed to locate icon file (%s) in zip file.", iconFileName));
  	}
  	else if (unzGetCurrentFileInfo(bundleFile, &fileInfo, NULL, 0U, NULL, 0U, NULL,0U) != UNZ_OK)
  	{
    		EPGE_ERROR_DBG(("Failed to locate icon file info in zip file."));
  	}
	else if(fileInfo.uncompressed_size == 0)
	{
    		EPGE_ERROR_DBG(("zero length file."));
	}
	else if(NULL == (buffer = APIMalloc(fileInfo.uncompressed_size+1U)))
	{
    		EPGE_ERROR_DBG(("memory allocation failed."));
	}
  	else
  	{
    		EPGE_DBG(("File Size = %d, iconBuffer=%p", fileInfo.uncompressed_size,buffer));
		*iconDataLength = fileInfo.uncompressed_size;
    		(void)memset(buffer, 0, (size_t)(fileInfo.uncompressed_size+1U));
    		if (unzOpenCurrentFile(bundleFile) != UNZ_OK)
    		{
      			EPGE_ERROR_DBG(("failed to open icon file %s in zip file ", iconFileName));
			APIFree(buffer);
			buffer = NULL;
			*iconDataLength = 0;
    		}
    		else if (unzReadCurrentFile(bundleFile, buffer, (unsigned)(fileInfo.uncompressed_size+1U)) != *iconDataLength)
    		{
      			EPGE_ERROR_DBG(("Failed to read icon file"));
			APPDOWNLOADMANAGER_FREE(buffer);
			*iconDataLength = 0;
    		}
      		else if(unzCloseCurrentFile(bundleFile) != UNZ_OK)
      		{
        		EPGE_DBG(("Failed to close icon file in zip file."));
			APPDOWNLOADMANAGER_FREE(buffer);
			*iconDataLength = 0;
      		}
		else if(unzClose(bundleFile) != UNZ_OK)
		{
        		EPGE_DBG(("Failed to close icon file in zip file."));
			APPDOWNLOADMANAGER_FREE(buffer);
			*iconDataLength = 0;
		}
    	}
#endif /* FEATURE_OPEN_APP_SUPPORT */
	*iconData = buffer;
}

static STATUS saveIconFile(ApplicationInfo* currentAppInfo, void* fileData, ULONG fileDataLength)
{/*valid params are passed to the function.*/
	UBYTE* fullFileName = NULL;
	STATUS status = ERROR;
	ULONG fileHandle = 0U;
	FFS_ERROR IOerror = FFS_ERR_OK;

	EPGE_DBG(("saving archive file, filename = %s",currentAppInfo->editorialData.IconInfos[0].location));

#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	if(theDownloadManager.appDownloadQueue->appDirectory[theDownloadManager.appDownloadQueue->currentIndex] != NULL
		&& OK != deleteOldAppDirectory())
	{
		EPGE_ERROR_DBG(("error in deleting old app directory."));
		return status;
	}
#endif
	fullFileName = APIMalloc(MAX_FILENAME);
	if(fullFileName == NULL)
	{
		EPGE_ERROR_DBG(("Memory allocation failed for file name buffer."));
	}
	else
	{
		memset(fullFileName,0,MAX_FILENAME);
		strncpy((char *)fullFileName,(const char *)theDownloadManager.currentRootDir,MAX_FILENAME);
		strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
		if(currentAppInfo->signallingData.transportData.rootDir)
		{
			strncat((char *)fullFileName,(const char *)currentAppInfo->signallingData.transportData.rootDir,
			MAX_FILENAME-strlen((const char *)fullFileName));
			strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
		}
		else
		{
			EPGE_DBG(("root directory not specified, saving file in the parent directory"));
		}
		strncat((char *)fullFileName,(const char *)currentAppInfo->editorialData.IconInfos[0].location,
			MAX_FILENAME-strlen((const char *)fullFileName));

		EPGE_DBG(("File name to save - %s",fullFileName));
		if(createDirecoryRecursively(fullFileName))
		{
			IOerror = APIFFS_Open((const UBYTE *)fullFileName,O_WRONLY,fileDataLength,TRUE,&fileHandle,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_ERROR_DBG(("File open failed with error code [%d]",IOerror));
			}
			else
			{
				IOerror = APIFFS_Write(fileHandle,0,fileData,fileDataLength,0);
				if(IOerror != FFS_ERR_OK)
				{
					EPGE_ERROR_DBG(("File write failed with error code [%d]",IOerror));
					APIFFS_Close(fileHandle);
				}
				else if(FFS_ERR_OK != (IOerror = APIFFS_Close(fileHandle)))
				{
					EPGE_DBG(("File close failed with error code [%d]",IOerror));
				}
				else
				{
					APPDOWNLOADMANAGER_FREE(currentAppInfo->editorialData.IconInfos[0].location);
					currentAppInfo->editorialData.IconInfos[0].location = fullFileName;

					status = OK;
					EPGE_DBG(("icon file saved at location, [%s]",currentAppInfo->editorialData.IconInfos[0].location));
				}
			}
		}
		else
		{
			EPGE_ERROR_DBG(("Failed to create directory structure, Aborting download"));
		}

		if(OK != status)
		{
			APPDOWNLOADMANAGER_FREE(fullFileName);
		}
	}
	return status;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS extractCRXArchive(ApplicationInfo* currentAppInfo)
{
    UBYTE sourcePathName[MAX_FILENAME] = {0};
    UBYTE fullFileName[MAX_FILENAME] = {0};
    UBYTE* destPathName = NULL;
    STATUS status = OK;
    FFS_ERROR IOerror = FFS_ERR_OK;

    sprintf((char *)fullFileName, "%s%s", APPSTORE_TEMP_FLASH_DIRECTORY, PACKAGED_APP_NAME);

    EPGE_DBG(("extractCRXArchive: Requested Application Path [%s] EPG Application Path[%s]",
        currentAppInfo->signallingData.transportData.appFileList.fileUrl[0], fullFileName));

    /* This Logic will change once menifest file start mentioning about default EPG Information */
    if(!strcmp(currentAppInfo->signallingData.transportData.appFileList.fileUrl[0], fullFileName))
    {
        destPathName = APIMalloc(MAX_FILENAME);
        if (destPathName == NULL)
        {
            EPGE_ERROR_DBG(("extractCRXArchive: Memory allocation failed for file name buffer."));
            status = ERROR;
        }
        else
        {
            memset(destPathName,0,MAX_FILENAME);
            strcpy((char *)destPathName, FLASH_PATH);
            strncat((char *)destPathName,(const char *)theDownloadManager.currentRootDir,MAX_FILENAME);
            strncat((char *)destPathName,(const char *)"/", 1);
            if (currentAppInfo->signallingData.transportData.rootDir)
            {
                strncat((char *)destPathName,(const char *)currentAppInfo->signallingData.transportData.rootDir,
                MAX_FILENAME-strlen((const char *)destPathName));
            }
            else
            {
                EPGE_DBG(("extractCRXArchive: root directory not specified, extract files into parent directory"));
            }

            EPGE_DBG(("extractCRXArchive: Path name to extract - %s",destPathName));

            sprintf((char *)sourcePathName, "%s%s", FLASH_PATH, APPSTORE_TEMP_FLASH_DIRECTORY);
            EPGE_DBG(("extractCRXArchive: Source Path name [%s] Application Name [%s]",sourcePathName, PACKAGED_APP_NAME));

            IOerror = unzip_directory_to((char *)sourcePathName, (char *)PACKAGED_APP_NAME, (char *)destPathName);
            if(IOerror != FFS_ERR_OK)
            {
                EPGE_ERROR_DBG(("extractCRXArchive: Failed to upzip to path - %s, error code = %d", destPathName, IOerror));
                status = ERROR;
            }
            APPDOWNLOADMANAGER_FREE(destPathName);
        }
    }
    else
    {
        EPGE_DBG(("Application Type is not EPG"));
    }
    return status;
}
#endif

static void installCRXArchive(ApplicationInfo* currentAppInfo)
{
	STATUS status = ERROR;
	void* iconData = NULL;
	ULONG iconDataLength = 0;
	FFS_ERROR ioStatus;

	EPGE_DBG(("installCRXArchive"));
	EPGE_DBG(("installCRXArchive icon location [%s], icon name [%s], icondata ptr [%p], "
				"icon data length ptr [%p]",currentAppInfo->signallingData.transportData.appFileList.fileUrl[0],
				currentAppInfo->editorialData.IconInfos[0].location,
				&iconData, &iconDataLength));
	/*read icon file into a buffer.*/
	readIconFile(currentAppInfo->signallingData.transportData.appFileList.fileUrl[0],
				currentAppInfo->editorialData.IconInfos[0].location,
				&iconData, &iconDataLength);
	EPGE_DBG(("iconDataLength [%d]",iconDataLength));

	if(iconData != NULL && iconDataLength > 0)
	{
		status = saveIconFile(currentAppInfo, iconData, iconDataLength);
#ifdef FEATURE_OPEN_APP_SUPPORT
		status = extractCRXArchive(currentAppInfo);
#endif
	}

	EPGE_DBG(("status [%d]",status));
	/*finish current download.*/
	if(OK == status)
	{
		EPGE_DBG(("deleting archive file."));
		ioStatus = APIFFS_Delete(currentAppInfo->signallingData.transportData.appFileList.fileUrl[0]);
		EPGE_DBG(("archive file delete status %d",ioStatus));
		EPGE_DBG(("finishing install."));
		FinishedCurrentDownload();
	}
	else if(theDownloadManager.transactionMode == TRUE)
	{
		EPGE_DBG(("cancelling downloads."));
		DownloadManager_CancelAllDownload();
	}
	else
	{
		EPGE_DBG(("aborting download."));
		AbortCurrentDownload();
	}

	APPDOWNLOADMANAGER_FREE(iconData);
}


STATUS DownloadManager_ParseEPGManifest(ApplicationInfo* app_info)
{
    struct stat fileStat;
    UBYTE manifest_file_name[MAX_FILENAME+1] = {0};
    int ioStatus = POSIX_ERROR;
    ULONG file_size = 0U;
    ULONG length = 0U;
    UBYTE *data = NULL;
    STATUS status = ERROR;
    int fd = POSIX_ERROR;

    EPGE_ENTRY_DBG(("DownloadManager_ParseEPGManifest"));

    if(NULL != app_info)
    {
        strncpy((char *)manifest_file_name, MANIFEST_FILE_PATH, MAX_FILENAME);
        manifest_file_name[MAX_FILENAME] = '\0';
        fd = open(manifest_file_name,O_RDONLY);
        if(POSIX_ERROR != fd)
        {
            ioStatus = fstat(fd, &fileStat);
            if(POSIX_ERROR != ioStatus)
            {
                length = fileStat.st_size;
                EPGE_DBG(("DownloadManager_ParseEPGManifest : fstat file size %u",length));
                data = APIMalloc(length+1);
                if(NULL == data)
                {
                    EPGE_DBG(("DownloadManager_ParseEPGManifest : APIMalloc failed for data."));
                }
                else
                {
                    memset(data,0,length+1);
                    file_size = read(fd, data, length);
                    EPGE_DBG(("DownloadManager_ParseEPGManifest : manifest.json actual length read [%u]",file_size));
                    if(length == file_size)
                    {
                        status = HTTPDataSource_handleManifestFile(data, app_info);
                        EPGE_DBG(("DownloadManager_ParseEPGManifest : HTTPDataSource_handleManifestFile status [%d]",status));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("DownloadManager_ParseEPGManifest : File Read inconsistency"));
                    }
                    APIFree(data);
                    data = NULL;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DownloadManager_ParseEPGManifest : failed to get file info"));
            }
            close(fd);
        }
        else
        {
            EPGE_ERROR_DBG(("DownloadManager_ParseEPGManifest : FAILED TO OPEN manifestFile,fd = %d",fd));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DownloadManager_ParseEPGManifest : appInfo param NULL"));
    }
    EPGE_EXIT_DBG(("DownloadManager_ParseEPGManifest : DownloadManager_ParseEPGManifest"));
    return status;
}


#endif /*FEATURE_CMAF*/


DownloadManagerState DownloadManager_getCurrentState()
{
    DownloadManagerState state = DM_STATE_IDLE;
    state = theDownloadManager.state;
    return state;
}



#ifdef ACM_CUNIT_TESTING

DOWLOADEVENTHANDLER Test_getDownloadEventHandler()
{
	return f_downloadeventhandler_function;
}

DownloadManager* Test_getDownloadManager()
{
	return &theDownloadManager;
}
#endif/*ACM_CUNIT_TESTING*/

#endif /*FEATURE_APPSTORE*/


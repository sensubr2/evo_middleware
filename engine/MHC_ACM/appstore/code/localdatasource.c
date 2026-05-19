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
*  Task/Module Name    :  Module to handle local data base realted operations for AppStore
*  File Name           :  localdatasource.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Module to handle local data base realted operations for AppStore
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "string.h"
#include "type.h"

#ifdef FEATURE_APPSTORE

#include <time.h>

#include "apitype.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "apiinit.h"

#include "api_cmm.h"
#include "api_ffs.h"
#include "apirtc.h"

#include "appinfo.h"
#include "datasource.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************************************************/
#define APPLOCALDATASRC_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

extern BOOLEAN deleteDirecoryRecursively(UBYTE *fullpath);

static LocalDataSource theLocalDataSource = {0};
static UBYTE isInitialised = 0;
typedef struct _dirNames
{
	UBYTE *name;
	struct _dirNames *next;
}DirNames;
static void parseLocalDataSourceVersion(UBYTE** activeFileBuffer, ULONG bufferSize);


static USHORT identifyAppStoreDirectories(DirNames *head)
{
	ULONG activeFilesNumber=0,i=0,addressTop = 0;
	FFS_ERROR ioError = FFS_ERR_OK;
	FFS_ACTIVE_FILES_INFO activeFilesInfo = {0,NULL};
	UBYTE *dirSepPtr = NULL, *currentFileName = NULL, *dirName = NULL, *tmpDirPtr = NULL;
	USHORT dirLen, numOfDirs = 0;
	DirNames *currentNode = NULL, *currentSearchNode = NULL;
	UBYTE addNode = 0;

	EPGE_ENTRY_DBG(("identifyAppStoreDirectories"));

	if(head)
	{
		ioError = APIFFS_GetNoOfActiveFileNames(NULL, &activeFilesNumber);

		EPGE_DBG(("identifyAppStoreDirectories iostatus %d, num of active files in FFS root %d",ioError,activeFilesNumber));

		if(ioError == FFS_ERR_OK && activeFilesNumber > 0)
		{/*got number of active files, now get the active files.*/
			activeFilesInfo.p_active_file_names = APIMalloc(activeFilesNumber * sizeof(FFS_ACTIVE_FILE_NAMES));
			if(activeFilesInfo.p_active_file_names == NULL)
			{
				EPGE_DBG(("iactiveFilesInfo.p_active_file_names address APIMalloc failed."));
			}
			else
			{
				memset(activeFilesInfo.p_active_file_names,0,activeFilesNumber * sizeof(FFS_ACTIVE_FILE_NAMES));
				activeFilesInfo.no_of_active_files = activeFilesNumber;
				ioError = APIFFS_GetAllActiveFileNames(NULL, &activeFilesInfo);
				EPGE_DBG(("APIFFS_GetAllActiveFileNames status %d",ioError));
				if(ioError == FFS_ERR_OK)/*got list of all active files from FFS root.*/
				{
					head->name = NULL;
					head->next =NULL;
					currentNode = head;
					EPGE_DBG(("checking file names to find appstore files:"));
					for(;i < activeFilesInfo.no_of_active_files; i++)
					{/*make a unique set of appstore directories*/
						currentFileName = (UBYTE*)&(activeFilesInfo.p_active_file_names[i].file_name);
						if(currentFileName == NULL)
						{
							EPGE_DBG(("got a NULL string from CORE at index [%d], skipping to next index",i));
							continue;
						}
						addressTop = (ULONG)currentFileName + strlen((const char*)currentFileName);
						EPGE_DBG(("[%s]",currentFileName));
						if(strstr((const char*)currentFileName,APPSTORE_FLASH_DIRECTORY) != NULL)
						{
							/*its an appstore dir*/
							dirSepPtr = (UBYTE*)strchr((const char*)currentFileName,'/');
							
							#ifdef APPSTORE_CONTENT_DIRECTORY
							if(dirSepPtr)
							{
								dirSepPtr = (UBYTE*)strchr((const char*)++dirSepPtr,'/');
							}
							else
							{
								EPGE_DBG(("ignoring 'appstor/' directory."));
								dirSepPtr = NULL;
							}
							#endif
								
							if(dirSepPtr && ((ULONG)(dirSepPtr+1) < addressTop))
							{
								dirSepPtr = (UBYTE*)strchr((const char*)++dirSepPtr,'/');
							}
							else
							{
								EPGE_DBG(("ignoring 'appstor/' directory."));
								dirSepPtr = NULL;
							}
							if(dirSepPtr)
							{
								dirLen = dirSepPtr - currentFileName;
								
								#ifdef APPSTORE_CONTENT_DIRECTORY
								dirLen-=1;
								#endif
								dirLen += 2*sizeof(UBYTE);
								dirName = APIMalloc(dirLen);
								if(dirName && currentNode)
								{
									memset(dirName,'\0', dirLen);
									strncpy((char*)dirName,(char*)currentFileName,dirLen-1);
									/*check if name already added.*/
									currentSearchNode = head;
									addNode = 1;
									while(currentSearchNode)
									{
										if(currentSearchNode->name && strcmp((const char*)currentSearchNode->name,(const char*)dirName) == 0)
										{
											EPGE_DBG(("%s exists",dirName));
											addNode = 0;
											break;
										}
										currentSearchNode = currentSearchNode->next;
									}
									if(addNode)
									{
										EPGE_DBG(("adding %s",dirName));
										currentNode->name = dirName;
										currentNode->next = APIMalloc(sizeof(DirNames));
										if(currentNode->next)
										{
											currentNode = currentNode->next;
											currentNode->name = NULL;
											currentNode->next = NULL;
										}
										numOfDirs++;
										continue;
									}
								}
								EPGE_DBG(("not adding dir [%s]. %d, %d",dirName,(dirName==NULL),(currentNode==NULL)));
								APPLOCALDATASRC_FREE(dirName);
								dirName = NULL;
							}

						}
						else
						{/*directory in FFS root, must have 3 dots if its an appstore directory 'orgid.appid.version'*/
							dirSepPtr = (UBYTE*)strchr((const char*)currentFileName,'/');
							
							#ifdef APPSTORE_CONTENT_DIRECTORY
							if(dirSepPtr && ((ULONG)(dirSepPtr+1) < addressTop))
							{
								dirSepPtr = (UBYTE*)strchr((const char*)++dirSepPtr,'/');
							}
							#endif
							
							if(dirSepPtr)
							{
								dirLen = dirSepPtr - currentFileName;
								dirLen+=2*sizeof(UBYTE);
								dirName = APIMalloc(dirLen);
								if(dirName && currentNode)
								{
									memset(dirName, '\0', dirLen);
									strncpy((char*)dirName,(const char*)currentFileName,dirLen-1);
									addressTop = (ULONG)dirName + dirLen-1;
									tmpDirPtr = (UBYTE*)strchr((const char*)dirName,'.');
									if(tmpDirPtr && ((ULONG)(dirSepPtr+1) < addressTop))
									{
										tmpDirPtr = (UBYTE*)strchr((const char*)++tmpDirPtr,'.');
										if(tmpDirPtr && ((ULONG)(dirSepPtr+1) < addressTop))
										{
											tmpDirPtr = (UBYTE*)strchr((const char*)++tmpDirPtr,'.');
											if(tmpDirPtr)
											{
												/*its an appstore dir, check if name already added.*/
												currentSearchNode = head;
												addNode = 1;
												while(currentSearchNode)
												{
													if(currentSearchNode->name && strcmp((const char*)currentSearchNode->name,(const char*)dirName) == 0)
													{
														addNode = 0;
														break;
													}
													currentSearchNode = currentSearchNode->next;
												}
												if(addNode)
												{
													currentNode->name = dirName;
													currentNode->next = APIMalloc(sizeof(DirNames));
													if(currentNode->next)
													{
														currentNode = currentNode->next;
														currentNode->name = NULL;
														currentNode->next = NULL;
													}
													numOfDirs++;
													EPGE_DBG(("adding %s",dirName));
													continue;
												}
											}
										}
									}

								}
								EPGE_DBG(("not adding dir. %d, %d",(dirName==NULL),(currentNode==NULL)));
								APPLOCALDATASRC_FREE(dirName);
								dirName = NULL;

							}
							else
							{
								EPGE_DBG(("not a directory."));
							}

						}
					}
				}
				/*free names array here.*/
				APPLOCALDATASRC_FREE(activeFilesInfo.p_active_file_names);
				activeFilesInfo.p_active_file_names=NULL;
			}
		}
	}
	else
	{
		EPGE_DBG(("head directory node not initialized, skipped creating dir list."));
	}
	EPGE_EXIT_DBG(("identifyAppStoreDirectories"));

	return numOfDirs;
}

/*
	parseLocalDataSourceVersion reads through the localdatasource file buffer
	as per the LDS format. It reads the number of records in LDS and skips each
	records as per its size and reaches the last two bytes where the LDS Version
	stored.
	LDS Format
	[ActiveFlag(1b), NoOfRecords(4b), sizeofRecord(2b)*NoOfRecords, RecordData(X), LastUpdatedTime(6b), VersionNo(2b) ]
*/
static void parseLocalDataSourceVersion(UBYTE** activeFileBuffer, ULONG bufferSize)
{
	ULONG fileOffset = 0, bytesToRead = 0, i = 0, numRecords = 0;
	USHORT* recordLengthTab = NULL;
	USHORT versionNo = 0;

	EPGE_ENTRY_DBG(("parseLocalDataSourceVersion"));
	bytesToRead = sizeof(ULONG);
	memcpy((UBYTE*)&numRecords, (*activeFileBuffer)+fileOffset, bytesToRead);
	fileOffset += sizeof(ULONG);

	EPGE_DBG(("parseLocalDataSourceVersion bufferSize[%d] found numRecords[%d]",
		bufferSize, numRecords));

	if(numRecords > 0)
	{
		recordLengthTab = APIMalloc(numRecords * sizeof(USHORT));
		if(recordLengthTab != NULL)
		{
			bytesToRead = numRecords * sizeof(USHORT);

			EPGE_DBG(("parseLocalDataSourceVersion fileOffset %d", fileOffset));
			memcpy((UBYTE*)(recordLengthTab),(*activeFileBuffer) + fileOffset, bytesToRead);

			fileOffset += numRecords * sizeof(USHORT);
			EPGE_DBG(("parseLocalDataSourceVersion fileOffset %d", fileOffset));

			for(i=0; i < numRecords; i++)
			{
				fileOffset += recordLengthTab[i];
				EPGE_DBG(("parseLocalDataSourceVersion %d fileOffset %d", i+1, fileOffset));
			}
			APPLOCALDATASRC_FREE(recordLengthTab);
		}
	}
	else
	{
		EPGE_DBG(("parseLocalDataSourceVersion ignores records as numRecords[%d]", numRecords));
	}

	fileOffset += sizeof(ULONG); /* for last updated time mutc */
	fileOffset += sizeof(USHORT); /* for last updated time mjd */

	EPGE_DBG(("parseLocalDataSourceVersion found version at fileOffset %d", fileOffset));

	bytesToRead = sizeof(USHORT);

	if((fileOffset + bytesToRead) <= bufferSize)
	{
		memcpy((UBYTE*)&versionNo, (*activeFileBuffer) + fileOffset, bytesToRead);
	}
	else
	{
		EPGE_DBG(("parseLocalDataSourceVersion could not find versionNo, bufferSize[%d] fileOffset[%d]",
			bufferSize, fileOffset));
	}

	theLocalDataSource.versionNo = versionNo;

	EPGE_EXIT_DBG(("parseLocalDataSourceVersion"));
}

STATUS LocalDataSource_Open()
{
	ULONG fileHandle1 = -1,fileHandle2 = -1,fileHandle = -1,numRecords,i,fileOffset = 0;
	UBYTE activeFlag1 = 0,activeFlag2 = 0,isStore1Created = 0,isStore2Created = 0,*data = NULL,activeFlag;
	USHORT* recordLengthTab = NULL;
	ULONG bytesToRead=0,fileSize=0;
	UBYTE* activeFileBuffer = NULL;
	ApplicationInfo* appInfo = NULL;
	STATUS status = LOCAL_DATASOURCE_OK;
	FFS_ERROR IOerror;
	ULONG numberOfInvalidApps = 0;


	EPGE_ENTRY_DBG(("LocalDataSource_Open"));
	if(isInitialised)
	{
		EPGE_DBG(("LDS already open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		isInitialised++;
		status = LOCAL_DATASOURCE_ALREADY_OPEN;
		return status;
	}

	theLocalDataSource.type = DATASOURCE_LOCAL;
	theLocalDataSource.isModified = FALSE;
	AppInfoList_Create(&(theLocalDataSource.list));
	EPGE_DBG(("LocalDataSource_Open : theLocalDataSource.numRecords = 0"));
	theLocalDataSource.numRecords = 0;
	theLocalDataSource.activeFlag = 0;
	theLocalDataSource.ndsTime.mjd = 0;
	theLocalDataSource.ndsTime.mutc = 0;
	theLocalDataSource.versionNo = 0;
	isInitialised++;

	IOerror = APIFFS_Open((const UBYTE *)"LocalDataSource1",O_RDONLY,0,FALSE,&fileHandle1,0);
	if(IOerror == FFS_ERR_FILE_NOT_FOUND)
	{
		isStore1Created = FALSE;
	}
	else if(IOerror == FFS_ERR_OK)
	{
		isStore1Created = TRUE;
		bytesToRead = sizeof(UBYTE);
		IOerror = APIFFS_Read(fileHandle1,0,&activeFlag1,&bytesToRead);
		if(IOerror != FFS_ERR_OK || bytesToRead != sizeof(UBYTE))
		{
			EPGE_DBG(("Failed to read from LDS1. Error code = %d",IOerror));
			if(IOerror == FFS_ERR_END_OF_FILE)
			{
				EPGE_DBG(("LDS1 is empty, assuming it to be inactive."));
				activeFlag1 = 0;
			}
			else
			{
				status = LOCAL_DATASOURCE_ERROR_READING_FILE;
				goto clean_up;
			}
		}
		if(activeFlag1== 0)
		{
			EPGE_DBG(("Deleting inactive LDS1.."));
			IOerror = APIFFS_Close(fileHandle1);
			fileHandle1 = -1;
			EPGE_DBG(("LDS1 close status %d",IOerror));
			IOerror = APIFFS_Delete((UBYTE*)"LocalDataSource1");
			EPGE_DBG(("LDS1 delete status %d",IOerror));
			isStore1Created = FALSE;
		}
		else
		{
			EPGE_DBG(("LDS1 found activeFlag as %d ",activeFlag1));
			theLocalDataSource.activeFlag = activeFlag1;
		}
	}
	else
	{
		EPGE_DBG(("Failed to open LocalDataSource1 file. Error code = %d",IOerror));
		status = LOCAL_DATASOURCE_ERROR_READING_FILE;
		goto clean_up;
	}

	IOerror = APIFFS_Open((const UBYTE *)"LocalDataSource2",O_RDONLY,0,FALSE,&fileHandle2,0);
	if(IOerror == FFS_ERR_FILE_NOT_FOUND)
	{
		isStore2Created = FALSE;
	}
	else if(IOerror == FFS_ERR_OK)
	{
		isStore2Created = TRUE;
		bytesToRead = sizeof(UBYTE);
		IOerror = APIFFS_Read(fileHandle2,0,&activeFlag2,&bytesToRead);
		if(IOerror != FFS_ERR_OK || bytesToRead != sizeof(UBYTE))
		{
			EPGE_DBG(("Failed to read from LocalDataSource2. Error code = %d",IOerror));
			if(IOerror == FFS_ERR_END_OF_FILE)
			{
				EPGE_DBG(("LocalDataSource2 is empty, assuming it to be inactive."));
				activeFlag2 = 0;
			}
			else
			{
				status = LOCAL_DATASOURCE_ERROR_READING_FILE;
				goto clean_up;
			}
		}
		if(activeFlag2== 0)
		{
			EPGE_DBG(("Deleting inactive LDS2.."));
			IOerror = APIFFS_Close(fileHandle2);
			EPGE_DBG(("LDS2 close status %d",IOerror));
			fileHandle2 = -1;
			IOerror = APIFFS_Delete((UBYTE*)"LocalDataSource2");
			EPGE_DBG(("LDS2 delete status %d",IOerror));
			isStore2Created = FALSE;
		}
		else
		{
			EPGE_DBG(("LDS2 found activeFlag as %d ",activeFlag2));
			theLocalDataSource.activeFlag = activeFlag2;
		}
	}
	else
	{
		EPGE_DBG(("Failed to open LocalDataSource2 file. Error code = %d",IOerror));
		status = LOCAL_DATASOURCE_ERROR_READING_FILE;
		goto clean_up;
	}

	if(isStore1Created == TRUE && isStore2Created == FALSE)
	{
		theLocalDataSource.activeFile = "LocalDataSource1";
		theLocalDataSource.standbyFile = "LocalDataSource2";
		fileHandle = fileHandle1;
		EPGE_DBG(("LDS1 is active."));
	}
	else if(isStore2Created == TRUE && isStore1Created == FALSE)
	{
		theLocalDataSource.activeFile = "LocalDataSource2";
		theLocalDataSource.standbyFile = "LocalDataSource1";
		fileHandle = fileHandle2;
		EPGE_DBG(("LDS2 is active."));
	}
	else
	{
		theLocalDataSource.activeFile = "LocalDataSource1";
		theLocalDataSource.standbyFile = "LocalDataSource2";

		EPGE_DBG(("Active file does not exist, creating LDS1"));
		theLocalDataSource.activeFlag = LOCAL_DATASOURCE_ACTIVEFLAG_CMAF;

		if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
		{
			theLocalDataSource.versionNo = LOCAL_DATASOURCE_VERSION_2_0;
		}
		else
		{
			theLocalDataSource.versionNo = LOCAL_DATASOURCE_VERSION_1_0;
		}

		fileSize = sizeof(UBYTE) + sizeof(ULONG);
		IOerror = APIFFS_Open((const UBYTE *)"LocalDataSource1",O_WRONLY,fileSize,TRUE,&fileHandle1,0);
		if(IOerror != FFS_ERR_OK)
		{
			EPGE_DBG(("Failed to create LocalDataSource1. Error code = %d",IOerror));
			status = LOCAL_DATASOURCE_ERROR_CREATING_FILE;
			goto clean_up;
		}
		activeFileBuffer = APIMalloc(fileSize);
		if(activeFileBuffer != NULL)
		{
			memset(activeFileBuffer, 0, fileSize);
			activeFlag = LOCAL_DATASOURCE_ACTIVEFLAG_CMAF;
	    		activeFileBuffer[0] = activeFlag;
			IOerror = APIFFS_Write(fileHandle1,0,activeFileBuffer,fileSize,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Failed to write to LocalDataSource1. Error code = %d",IOerror));
				status = LOCAL_DATASOURCE_ERROR_WRITING_FILE;
				goto clean_up;
			}
		}
		else
		{
			EPGE_DBG(("Failed to allocate memory  to init buffer"));
			status = LOCAL_DATABASE_GENERAL_ERROR;
			goto clean_up;
		}
		APPLOCALDATASRC_FREE(activeFileBuffer);
		activeFileBuffer = NULL;
		fileSize = 0;
		APIFFS_Close(fileHandle1);
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		status = LOCAL_DATASOURCE_NO_APP_IN_DATABASE;
		return status;
	}

	IOerror = APIFFS_GetFileSize(fileHandle,&fileSize);
	if(IOerror == FFS_ERR_OK && fileSize > 0)
	{
		EPGE_DBG(("activeFileBuffer : fileSize %d",fileSize));
		fileOffset = sizeof(UBYTE);
		fileSize -= fileOffset;
		activeFileBuffer = APIMalloc(fileSize);
		if(activeFileBuffer)
		{
			bytesToRead = fileSize;
			IOerror = APIFFS_Read(fileHandle,fileOffset,activeFileBuffer,&bytesToRead);
			if(IOerror != FFS_ERR_OK || bytesToRead < fileSize)
			{
				EPGE_DBG(("iostatus %d, bytesRead %d",IOerror,bytesToRead));
				status = LOCAL_DATASOURCE_ERROR_READING_FILE;
				goto clean_up;
			}
		}
		else
		{
			EPGE_DBG(("unable to allocate memory to activeFileBuffer, cleaning up."));
			status = LOCAL_DATABASE_GENERAL_ERROR;
			goto clean_up;
		}

		fileOffset = 0;

		if(theLocalDataSource.activeFlag > LOCAL_DATASOURCE_ACTIVEFLAG_LEGACY )
		{
			parseLocalDataSourceVersion(&activeFileBuffer, fileSize);
			EPGE_DBG(("LDS with activeFlag[%d] parsed versionNo[%d]",theLocalDataSource.activeFlag, theLocalDataSource.versionNo));
		}
		else
		{
			EPGE_DBG(("LDS  found with non cmaf data in old format"));
		}

		bytesToRead = sizeof(ULONG);
		memcpy((UBYTE*)&numRecords,activeFileBuffer+fileOffset,bytesToRead);
		theLocalDataSource.numRecords = numRecords;
		EPGE_DBG(("LocalDataSource_Open : theLocalDataSource.numRecords = numRecords;[%d]", theLocalDataSource.numRecords));

		if(!numRecords)
		{
			EPGE_DBG(("No records found in data base"));
			status = LOCAL_DATASOURCE_NO_APP_IN_DATABASE;
			goto clean_up;
		}

		fileOffset += sizeof(ULONG);
		recordLengthTab = APIMalloc(numRecords * sizeof(USHORT));
		if(!recordLengthTab)
		{
			EPGE_DBG(("Failed to allocate memory"));
			status = LOCAL_DATABASE_GENERAL_ERROR;
			goto clean_up;
		}

		bytesToRead = numRecords*sizeof(USHORT);
		EPGE_DBG(("localdatasource_open fileOffset %d",fileOffset));
		memcpy((UBYTE*)(recordLengthTab),activeFileBuffer+fileOffset,bytesToRead);

		fileOffset += numRecords*sizeof(USHORT);
		EPGE_DBG(("localdatasource_open fileOffset %d",fileOffset));

		for(i=0;i<numRecords;i++)
		{
			data = APIMalloc(sizeof(UBYTE)*recordLengthTab[i]);
			if(!data)
			{
				EPGE_DBG(("Failed to allocate memory at i = %d",i));
				status = LOCAL_DATABASE_GENERAL_ERROR;
				goto clean_up;
			}
			bytesToRead = recordLengthTab[i];
			EPGE_DBG(("localdatasource_open %d bytesToRead %d",i,bytesToRead));
			memcpy(data,activeFileBuffer+fileOffset,bytesToRead);

			AppInfo_DeSerialize(&appInfo,data,recordLengthTab[i]);
			AppInfoList_AddElement(theLocalDataSource.list,appInfo);
			if(appInfo->downLoadState != DOWNLOAD_FINISHED)
			{
			    numberOfInvalidApps++;
			}
			APPLOCALDATASRC_FREE(data);
			fileOffset += recordLengthTab[i];
			EPGE_DBG(("localdatasource_open %d fileOffset %d",i+1,fileOffset));
		}
		APPLOCALDATASRC_FREE(recordLengthTab);

		bytesToRead = sizeof(ULONG);
		memcpy((UBYTE*)&(theLocalDataSource.ndsTime.mutc),activeFileBuffer+fileOffset,bytesToRead);
		fileOffset += sizeof(ULONG);
		bytesToRead = sizeof(USHORT);
		EPGE_DBG(("localdatasource_open fileOffset %d",fileOffset));
		memcpy((UBYTE*)&(theLocalDataSource.ndsTime.mjd),activeFileBuffer+fileOffset,bytesToRead);
		fileOffset += sizeof(USHORT);

	}
	else
	{
		EPGE_DBG(("unable get active file info, fileHandle [%d], active file size [%d]",fileHandle,fileSize));
	}

	if(numRecords == numberOfInvalidApps)
	{
	    EPGE_DBG(("No Valid Applications found in data base"));
	    status = LOCAL_DATASOURCE_NO_APP_IN_DATABASE;
	}


clean_up:

	if(fileHandle1 != -1)
	{
		APIFFS_Close(fileHandle1);
	}

	if(fileHandle2 != -1)
	{
		APIFFS_Close(fileHandle2);
	}
    EPGE_DBG(("status [%d]", status));
	if((status != LOCAL_DATASOURCE_OK) && (status != LOCAL_DATASOURCE_NO_APP_IN_DATABASE))
	{
		EPGE_DBG(("Failed to open LDS"));
		isInitialised--;
	}
	APPLOCALDATASRC_FREE(activeFileBuffer);
	EPGE_EXIT_DBG(("LocalDataSource_Open"));
	return status;
}

STATUS LocalDataSource_UpdateDownloadTime()
{
	STATUS status = OK;
	NDS_TIME ndsTime = {0};
	if(TRUE == theLocalDataSource.isModified)
	{
		status = ERROR;
		status = APIGetUtcNdsCurrentTime(&ndsTime);
		if(status == OK)
		{
		    theLocalDataSource.ndsTime.mjd = ndsTime.mjd;
		    theLocalDataSource.ndsTime.mutc = ndsTime.mutc;
		}
	}
	return status;
}

STATUS LocalDataSource_Close()
{
	STATUS status = LOCAL_DATASOURCE_OK;
	EPGE_ENTRY_DBG(("LocalDataSource_Close"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		status = ERROR;
	}
	else
	{
		status = LocalDataSource_Save();
		AppInfoList_Destroy(&(theLocalDataSource.list));
		AppInfoList_Destroy(&(theLocalDataSource.filteredList));
		isInitialised--;

	    if(isInitialised == 0)
	    {
	    	theLocalDataSource.list = NULL;
		    theLocalDataSource.filteredList = NULL;
	    	EPGE_DBG(("LocalDataSource_Close : theLocalDataSource.numRecords = 0;"));
			theLocalDataSource.activeFlag = 0;
			theLocalDataSource.versionNo = 0;
	    	theLocalDataSource.numRecords = 0;
	    	theLocalDataSource.activeFile = NULL;
	    	theLocalDataSource.standbyFile = NULL;
	    	theLocalDataSource.catalog = NULL;
	    	theLocalDataSource.isModified = FALSE;
	    	theLocalDataSource.ndsTime.mjd = 0;
	    	theLocalDataSource.ndsTime.mutc = 0;
	    }
	}
	EPGE_EXIT_DBG(("LocalDataSource_Close"));
	return status;
}

STATUS LocalDataSource_Save()
{
	USHORT* recordLengthTab;
	ULONG i=0,length,numRecords,fileSize = 0,fileOffset = SEEK_SET;
	UBYTE *data = NULL;
	UBYTE activeFlag;
	UBYTE *data_ram = NULL;
	FFS_ERROR IOerror;
	STATUS status = LOCAL_DATASOURCE_OK;

	ULONG fileHandle,tempFileHandle;
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_Save"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return ERROR;
	}

	if(theLocalDataSource.isModified == FALSE)
	{
		EPGE_DBG(("LDS not modified... nothing to save"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return LOCAL_DATASOURCE_OK;
	}

	AppInfoList_GetSerializedListSize(theLocalDataSource.list,&length);
	fileSize += length;

	AppInfoList_GetNumElements(theLocalDataSource.list,&numRecords);
	theLocalDataSource.numRecords = numRecords;
	theLocalDataSource.activeFlag = LOCAL_DATASOURCE_ACTIVEFLAG_CMAF;
	
	if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
	{
		theLocalDataSource.versionNo = LOCAL_DATASOURCE_VERSION_2_0;
	}
	else
	{
		theLocalDataSource.versionNo = LOCAL_DATASOURCE_VERSION_1_0;
	}

	fileSize += sizeof(UBYTE) + sizeof(ULONG) + numRecords* sizeof(USHORT);
	fileSize += sizeof(USHORT) + sizeof(ULONG);/*Diagnostics Information - Last Updated Time*/
	fileSize += sizeof(USHORT); /* for versionNo*/

	data_ram = APIMalloc(fileSize);
	if(data_ram != NULL)
	{
		ULONG data_ram_index = 0;

		memset(data_ram, 0, fileSize);
		activeFlag = LOCAL_DATASOURCE_ACTIVEFLAG_CMAF;

		if(data_ram_index + sizeof(UBYTE) <= fileSize)
		{
			data_ram[data_ram_index] = activeFlag;
		}
		else
		{
			EPGE_DBG(("Some error in preparing file data"));
			status = ERROR;
			goto clean_up;
		}

		data_ram_index += sizeof(UBYTE);

		if(data_ram_index + sizeof(ULONG) <= fileSize)
		{
			memcpy(&(data_ram[data_ram_index]), &numRecords, sizeof(ULONG));
		}
		else
		{
			EPGE_DBG(("Some error in preparing file data"));
			status = ERROR;
			goto clean_up;
		}

		data_ram_index += sizeof(ULONG);

		if(!numRecords)
		{
			/* Do nothing */EPGE_DBG(("no records found"));
		}
		else
		{
			recordLengthTab = APIMalloc(numRecords * sizeof(USHORT));
			if(!recordLengthTab)
			{
				EPGE_DBG(("Failed to allocate memory"));
				status = ERROR;
				goto clean_up;
			}

			AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

			while(1)
			{
				AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
				if(!appInfo) break;
				recordLengthTab[i] = AppInfo_GetSerializedSize(appInfo);
				AppInfo_Destroy(appInfo);
				AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
				i++;
			}

			if( (data_ram_index + (numRecords*sizeof(USHORT)) ) <= fileSize)
			{
				memcpy(&(data_ram[data_ram_index]), (UBYTE*)(recordLengthTab), numRecords*sizeof(USHORT));
			}
			else
			{
				EPGE_DBG(("SOme error in preparing file data"));
				status = ERROR;
				goto clean_up;
			}

			data_ram_index += numRecords*sizeof(USHORT);

			APPLOCALDATASRC_FREE(recordLengthTab);

			AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

			while(1)
			{
				AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
				if(!appInfo) break;
				if (AppInfo_Serialize(appInfo,&data, &length) == OK)
				{
					AppInfo_Destroy(appInfo);
					if( (data_ram_index + length ) <= fileSize)
					{
						memcpy(&(data_ram[data_ram_index]), data, length);
					}
					else
					{
						EPGE_DBG(("SOme error in preparing file data"));
						status = ERROR;
						goto clean_up;
					}
				}
				else
				{
					EPGE_DBG(("Failed to serialize appinfo"));
					AppInfo_Destroy(appInfo);
					status = ERROR;
					goto clean_up;
				}

				data_ram_index += length;
				APPLOCALDATASRC_FREE(data);
				AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
			}
		}
		if( (data_ram_index + sizeof(ULONG) ) <= fileSize)
		{
			memcpy(&(data_ram[data_ram_index]), (UBYTE*)&(theLocalDataSource.ndsTime.mutc), sizeof(ULONG));
		}
		else
		{
			EPGE_DBG(("SOme error in preparing file data"));
			status = ERROR;
			goto clean_up;
		}

		data_ram_index += sizeof(ULONG);

		if( (data_ram_index + sizeof(USHORT) ) <= fileSize)
		{
			memcpy(&(data_ram[data_ram_index]), (UBYTE*)&theLocalDataSource.ndsTime.mjd, sizeof(USHORT));
		}
		else
		{
			EPGE_DBG(("SOme error in preparing file data"));
			status = ERROR;
			goto clean_up;
		}

		data_ram_index += sizeof(USHORT);


		if(data_ram_index + sizeof(USHORT) <= fileSize)
		{
			EPGE_DBG(("LDS save with versionNo[%d]",theLocalDataSource.versionNo));
			memcpy(&(data_ram[data_ram_index]), &(theLocalDataSource.versionNo), sizeof(USHORT));
		}
		else
		{
			EPGE_DBG(("Some error in preparing file data"));
			status = ERROR;
			goto clean_up;
		}

		data_ram_index += sizeof(USHORT);

    	/* Write into standby and Swap the active and standby files */
    	if(data_ram_index == fileSize)
    	{
	       /*if(theLocalDataSource.standbyFile == NULL)	theLocalDataSource.standbyFile = "LocalDataSource1";*/
	       IOerror = APIFFS_Delete((const UBYTE *)theLocalDataSource.standbyFile);
			if(IOerror != FFS_ERR_OK && IOerror != FFS_ERR_FILE_NOT_FOUND)
			{
				EPGE_DBG(("Failed to delete the standby file = %s. Error code = %d",theLocalDataSource.standbyFile,IOerror));
				status = ERROR;
				goto clean_up;
			}
			IOerror = APIFFS_Open((const UBYTE *)theLocalDataSource.standbyFile,O_WRONLY,fileSize,TRUE,&fileHandle,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Failed to open standby file = %s. Error code = %d",theLocalDataSource.standbyFile,IOerror));
				status = ERROR;
				goto clean_up;
			}
			IOerror = APIFFS_Open((const UBYTE *)theLocalDataSource.activeFile,O_RDWR,0,FALSE,&tempFileHandle,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Failed to open active file = %s. Error code = %d",theLocalDataSource.activeFile,IOerror));
				status = ERROR;
				goto clean_up;
			}
	    	activeFlag = 0;
	    	IOerror = APIFFS_Write(tempFileHandle,0,&activeFlag,sizeof(UBYTE),0);
	    	if(IOerror != FFS_ERR_OK)
	    	{
	    		EPGE_DBG(("Failed to write into active file. Error code = %d",IOerror));
	    		status = ERROR;
	    		goto clean_up;
	    	}

			IOerror = APIFFS_Write(fileHandle,fileOffset,data_ram,fileSize,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Failed to write into standby file = %s. Error code = %d",theLocalDataSource.standbyFile,IOerror));
				status = ERROR;
				goto clean_up;
			}
		}
		else
		{
    		EPGE_DBG(("Data prepared is not correct!!!!!"));
    		status = ERROR;
    		goto clean_up;
		}
    	/* Swap the files pointers */
    	data = (UBYTE *)theLocalDataSource.activeFile;
    	theLocalDataSource.activeFile = theLocalDataSource.standbyFile;
		theLocalDataSource.standbyFile = (char *)data;
		IOerror = APIFFS_Close(tempFileHandle);
		EPGE_DBG(("stand by file close status %d",IOerror));
		tempFileHandle = -1;
		IOerror = APIFFS_Delete((UBYTE*)theLocalDataSource.standbyFile);
    	EPGE_DBG(("stand by file delete status %d",IOerror));
	}
	else
	{
		EPGE_ERROR_DBG(("data allocation failed for preparing ram data!!!!!"));
		status = ERROR;
		goto clean_up;
	}

clean_up:
    if(data_ram != NULL)
    {
        APPLOCALDATASRC_FREE(data_ram);
    }

	theLocalDataSource.isModified = FALSE;

	if(fileHandle != -1)
	{
		APIFFS_Close(fileHandle);
	}

	if(tempFileHandle != -1)
	{
		APIFFS_Close(tempFileHandle);
	}
	EPGE_EXIT_DBG(("LocalDataSource_Save"));
	return status;
}


STATUS LocalDataSource_deleteFromLDS(ApplicationInfo* appInfo)	
{
	STATUS status = LOCAL_DATASOURCE_OK;
	EPGE_ENTRY_DBG(("LocalDataSource_deleteFromLDS"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		status = ERROR;
	}
	else if(appInfo != NULL)
	{
		EPGE_DBG(("LocalDataSource_deleteFromLDS : AppInfoList_DeleteCurrentElement"));
		AppInfoList_DeleteCurrentElement(theLocalDataSource.list);
		theLocalDataSource.isModified = TRUE;
	}
	EPGE_EXIT_DBG(("LocalDataSource_deleteFromLDS"));
	return status;


}

STATUS LocalDataSource_Add(ApplicationInfo* appInfo)
{
	STATUS status = LOCAL_DATASOURCE_OK;
	EPGE_ENTRY_DBG(("LocalDataSource_Add"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		status = ERROR;
	}
	else if(appInfo != NULL)
	{
		AppInfoList_AddElement(theLocalDataSource.list,appInfo);

		theLocalDataSource.numRecords++;
		EPGE_DBG(("LocalDataSource_Add : theLocalDataSource.numRecords++[%d]", theLocalDataSource.numRecords));
		theLocalDataSource.isModified = TRUE;
	}
	EPGE_EXIT_DBG(("LocalDataSource_Add"));
	return status;
}

STATUS LocalDataSource_FindbyID(ULONG providerID, ULONG appID, ApplicationInfo** aInfo)
{
	ApplicationInfo* appInfo = NULL;
	EPGE_DBG(("LocalDataSource_FindbyID start"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return ERROR;
	}

	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);

		if(!appInfo) break;

		if((appInfo->providerID == providerID) && (appInfo->appID == appID) /*&& (appInfo->downLoadState == DOWNLOAD_FINISHED)*/)
		{
		    EPGE_DBG(("LocalDataSource_FindbyID appInfo->downLoadState[%d]", appInfo->downLoadState));
			AppInfo_Destroy(appInfo);
			break;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	*aInfo = appInfo;
	EPGE_DBG(("LocalDataSource_FindbyID end"));
	return LOCAL_DATASOURCE_OK;
}

STATUS LocalDataSource_RemovebyID(ULONG providerID, ULONG appID, UBYTE *version)
{
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_RemovebyID"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_RemovebyID"));
		return ERROR;
	}

    EPGE_DBG(("LocalDataSource_RemovebyID : providerID[%d] appID[%d] version[%s]",providerID,appID,version));

	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		if(!appInfo) break;
		EPGE_DBG(("LocalDataSource_RemovebyID : appInfo->providerID[%d] appInfo->appID[%d] appInfo->version[%s]",appInfo->providerID,appInfo->appID,appInfo->version));
		if((appInfo->providerID == providerID && appInfo->appID == appID) && (strcmp((const char*)version, (const char*)appInfo->version) == 0))
		{
			AppInfoList_DeleteCurrentElement(theLocalDataSource.list);
			AppInfo_Destroy(appInfo);
			theLocalDataSource.numRecords--;
			EPGE_DBG(("LocalDataSource_RemovebyID : theLocalDataSource.numRecords--;[%d]", theLocalDataSource.numRecords));
			theLocalDataSource.isModified = TRUE;
			break;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_RemovebyID"));
	return LOCAL_DATASOURCE_OK;
}

STATUS LocalDataSource_Clean()
{
	ApplicationInfo* appInfo = NULL;
	FFS_ERROR IOerror;
	STATUS status = LOCAL_DATASOURCE_OK;
	UBYTE* directoryName = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_Clean"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Clean"));
		status = ERROR;
	}
	else
	{
		AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

		while(1)
		{
			AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
			if(!appInfo)
				break;
			EPGE_DBG(("LocalDataSource_Clean : appInfo->downLoadState[%d]",appInfo->downLoadState));
			if(appInfo->downLoadState != DOWNLOAD_FINISHED)
			{
				EPGE_DBG(("Deleting application with org_id = %d,app_id = %d,version = %s",appInfo->providerID,appInfo->appID,appInfo->version));
				directoryName = Datasource_Utility_createDirName(appInfo,(appInfo->numFiles==0));
				if(directoryName)
				{
					#ifndef APPSTORE_CONTENT_DIRECTORY
				    strncat((char *)directoryName,(const char *)"/",MAX_FILENAME-strlen((const char *)directoryName));
					#endif
					EPGE_DBG(("Deleting directory %s",directoryName));
					IOerror = APIFFS_DeleteDirectory(directoryName);
					APPLOCALDATASRC_FREE(directoryName);
					directoryName = NULL;
					/*when directory does not exist, CORE can either return FFS_ERR_FILE_NOT_FOUND (HDI)
					 * or FFS_ERR_DIR_PATH_NOT_FOUND (possibily in CDI). Once Core corrects it, this condition must be updated.*/
					if(FFS_ERR_OK == IOerror || FFS_ERR_DIR_PATH_NOT_FOUND== IOerror || FFS_ERR_FILE_NOT_FOUND == IOerror)
					{
						AppInfo_Destroy(appInfo);
						AppInfoList_DeleteCurrentElement(theLocalDataSource.list);
						theLocalDataSource.numRecords--;
						EPGE_DBG(("LocalDataSource_Clean : theLocalDataSource.numRecords[%d]", theLocalDataSource.numRecords));
						theLocalDataSource.isModified = TRUE;
						continue;
					}
					else
					{
						status = ERROR;
						EPGE_DBG(("directory delete failed, error code %d",IOerror));
					}
				}
				else
				{
					EPGE_DBG(("error in creation of directory name."));
					status = ERROR;
				}
			}
			AppInfo_Destroy(appInfo);
			AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
		}
	}
	EPGE_EXIT_DBG(("LocalDataSource_Clean"));
	return status;
}

STATUS LocalDataSource_DeleteOrphanFiles()
{
	ApplicationInfo* appInfo = NULL;
	FFS_ERROR IOerror;
	STATUS status = LOCAL_DATASOURCE_OK;
	UBYTE *directoryName = NULL;
	DirNames *appStoreDirsHead,*currentDir,*tmpDir;
	USHORT numOfDirs = 0;
	UBYTE deleteDirectory = 0;

	EPGE_ENTRY_DBG(("LocalDataSource_DeleteOrphanFiles"));
	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_DeleteOrphanFiles"));
		status = ERROR;
	}
	else
	{
		appStoreDirsHead = APIMalloc(sizeof(DirNames));
		numOfDirs = identifyAppStoreDirectories(appStoreDirsHead);
		currentDir = appStoreDirsHead;
		while(currentDir != NULL)
		{
			AppInfoList_CurrentPointerToHead(theLocalDataSource.list);
			if(currentDir->name)
			{
				deleteDirectory = 1;
				EPGE_DBG(("LocalDataSource_DeleteOrphanFiles : checking for [%s] in LDS",currentDir->name));
				while(1)
				{
					AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
					if(!appInfo)
						break;
					directoryName = Datasource_Utility_createDirName(appInfo,(appInfo->numFiles==0));
					
					#ifndef APPSTORE_CONTENT_DIRECTORY
					strncat((char *)directoryName,(const char *)"/",MAX_FILENAME-strlen((const char *)directoryName));
					#endif
					AppInfo_Destroy(appInfo);
					AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);


					if(directoryName && strcmp((const char*)directoryName, (const char*)currentDir->name)==0)
					{
						deleteDirectory = 0;
						EPGE_DBG(("LocalDataSource_DeleteOrphanFiles : found [%s] in LDS",currentDir->name));

						APPLOCALDATASRC_FREE(directoryName);
						directoryName = NULL;
						break;
					}
					APPLOCALDATASRC_FREE(directoryName);
					directoryName = NULL;

				}

				if(deleteDirectory)
				{
					EPGE_DBG(("LocalDataSource_DeleteOrphanFiles : [%s] not found in LDS, deleting it",currentDir->name));
					IOerror = APIFFS_DeleteDirectory(currentDir->name);
					if(FFS_ERR_OK != IOerror &&  FFS_ERR_FILE_NOT_FOUND != IOerror && FFS_ERR_DIR_PATH_NOT_FOUND != IOerror)
					{
						status = ERROR;
						EPGE_DBG(("LocalDataSource_DeleteOrphanFiles: could not delete orphan directory [%s] due to IO error code [%d]",currentDir->name,IOerror));
					}
				}
			}
			tmpDir = currentDir;
			currentDir = currentDir->next;
			APPLOCALDATASRC_FREE(tmpDir->name);
			tmpDir->name = NULL;
			tmpDir->next = NULL;
			APPLOCALDATASRC_FREE(tmpDir);
			tmpDir = NULL;

		}
	}
	EPGE_EXIT_DBG(("LocalDataSource_DeleteOrphanFiles"));
	return status;
}

STATUS LocalDataSource_DeleteAll()
{
    STATUS status = ERROR;
    FFS_ERROR IOerror;
    UBYTE *fullFileName = NULL;
    EPGE_ENTRY_DBG(("LocalDataSource_DeleteAll"));

    fullFileName = APIMalloc(MAX_FILENAME);
    strncpy((char *)fullFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#ifndef APPSTORE_CONTENT_DIRECTORY
	strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
#endif	
    strncat((char *)fullFileName,(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)fullFileName));
    IOerror = APIFFS_Delete(fullFileName);
    if(IOerror == FFS_ERR_OK)
    {
        strncpy((char *)fullFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
        IOerror = APIFFS_DeleteDirectory(fullFileName);
        if(IOerror != FFS_ERR_OK)
        {
            EPGE_DBG(("Error in deleting last saved pait directory!!! errorcode[%d]", IOerror));
        }
    }
    else
    {
        EPGE_DBG(("Error in deleting last saved pait copy!!! errorcode[%d]", IOerror));
    }
    APPLOCALDATASRC_FREE(fullFileName);
	IOerror = APIFFS_DeleteDirectory((UBYTE*)APPSTORE_FLASH_DIRECTORY);

	if(IOerror != FFS_ERR_OK && IOerror != FFS_ERR_DIR_PATH_NOT_FOUND)
	{
	        EPGE_DBG(("Error in deleting stored apps !!! errorcode[%d]", IOerror));
	}
#ifdef APPSTORE_CONTENT_DIRECTORY
	IOerror = APIFFS_DeleteDirectory((UBYTE*)SSL_CERT_STORAGE_PATH);

	if(IOerror != FFS_ERR_OK && IOerror != FFS_ERR_DIR_PATH_NOT_FOUND)
	{
	        EPGE_DBG(("Error in deleting stored apps !!! errorcode[%d]", IOerror));
	}
#endif
    IOerror = APIFFS_Delete((const UBYTE *)"LocalDataSource1");
	if(IOerror != FFS_ERR_OK)
	{
		EPGE_DBG(("Failed to delete the file [LocalDataSource1]. Error code = %d" ,IOerror));
	}

    IOerror = APIFFS_Delete((const UBYTE *)"LocalDataSource2");
	if(IOerror != FFS_ERR_OK)
	{
		EPGE_DBG(("Failed to delete the file [LocalDataSource2]. Error code = %d" ,IOerror));
	}
	else
	{
	    status = LOCAL_DATASOURCE_OK;
	}

    EPGE_EXIT_DBG(("LocalDataSource_DeleteAll"));
    return status;
}

STATUS LocalDataSource_Delete(ApplicationInfo* appInfo)
{
	STATUS status = ERROR;
	FFS_ERROR IOerror;
	UBYTE* rootdir = NULL;

	rootdir = Datasource_Utility_createDirName(appInfo,1);
	if(rootdir != NULL)
	{
		#ifndef APPSTORE_CONTENT_DIRECTORY
		strncat((char *)rootdir,(const char *)"/",MAX_FILENAME-strlen((const char *)rootdir));
		#endif
		IOerror = APIFFS_DeleteDirectory(rootdir);
		if(IOerror != FFS_ERR_OK)
		{
		    EPGE_DBG(("Error in deleting directory!!! errorcode[%d]", IOerror));
		}
		else
		{
			status = OK;
		}
		APPLOCALDATASRC_FREE(rootdir);
	}
	else
	{
		EPGE_DBG(("LocalDataSource_Delete - Invalid root dir"));
	}

	return status;
}

STATUS LocalDataSource_GetLastDownloadTime(ULONG* lastDownloadTime)
{
    STATUS status = ERROR;
    NDS_TIME nds_time = {0};
    EPGE_ENTRY_DBG(("LocalDataSource_GetLastDownloadTime"));

	nds_time.mjd = theLocalDataSource.ndsTime.mjd;
	nds_time.mutc = theLocalDataSource.ndsTime.mutc;
    if((nds_time.mjd != 0) && (nds_time.mutc != 0))
    {
	    status = APINdsTimeToAnsiTimeType(&nds_time, lastDownloadTime);
	}

	EPGE_EXIT_DBG(("LocalDataSource_GetLastDownloadTime"));
    return status;
}


STATUS LocalDataSource_UpdateDownLoadStatus(ULONG providerID, ULONG appID, UBYTE *version)
{
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_UpdateDownLoadStatus"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return ERROR;
	}


	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus appInfo [%x]", appInfo));
		if(!appInfo) break;
		if((appInfo->providerID == providerID && appInfo->appID == appID) && (strcmp((const char*)version, (const char*)appInfo->version) != 0))
		{
		    EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus : found entry"));
		    appInfo->downLoadState = DOWNLOAD_MARK_FOR_DELETE;
			theLocalDataSource.isModified = TRUE;
		}
		else if((appInfo->providerID == providerID && appInfo->appID == appID) && (strcmp((const char*)version, (const char*)appInfo->version) == 0))
		{
		    EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus : found entry"));
		    appInfo->downLoadState = DOWNLOAD_FINISHED;
			theLocalDataSource.isModified = TRUE;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_UpdateDownLoadStatus"));
	return LOCAL_DATASOURCE_OK;
}

STATUS LocalDataSource_MarkOldApplicationInvalid(ApplicationInfo* applicationInfo)
{
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_MarkOldApplicationInvalid"));

	if(!isInitialised || NULL == applicationInfo)
	{
		EPGE_DBG(("LDS not open or invalid application info"));
		EPGE_EXIT_DBG(("LocalDataSource_MarkOldApplicationInvalid"));
		return ERROR;
	}


	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		EPGE_DBG(("LocalDataSource_MarkOldApplicationInvalid appInfo [%x]", appInfo));
		if(appInfo == NULL)
		{
		    break;
		}
		else if(applicationInfo->providerID == appInfo->providerID && applicationInfo->appID == appInfo->appID
			     && (strcmp((const char*)applicationInfo->version, (const char*)appInfo->version) != 0))
		{
		       EPGE_DBG(("LocalDataSource_MarkOldApplicationInvalid : found entry"));
		       appInfo->downLoadState = DOWNLOAD_MARK_FOR_DELETE;
			theLocalDataSource.isModified = TRUE;
			AppInfo_Destroy(appInfo);
			break;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_MarkOldApplicationInvalid"));
	return LOCAL_DATASOURCE_OK;
}

#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
STATUS LocalDataSource_GetTotalConsumedSize(ULONG *totalSize, ApplicationInfo **appInfoList, ULONG numberOfAppInfos)
#else
STATUS LocalDataSource_GetTotalConsumedSize(ULONG *totalSize)
#endif
{
	ApplicationInfo* appInfo = NULL;
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
	ULONG appInfoIndex = 0;
	BOOLEAN foundAppInfo = FALSE;
#endif
	EPGE_ENTRY_DBG(("LocalDataSource_GetTotalConsumedSize"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return ERROR;
	}


	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		EPGE_DBG(("LocalDataSource_GetTotalConsumedSize appInfo [%x]", appInfo));
		if(appInfo == NULL)
		{
		    break;
		}
		else
		{
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
		    for(appInfoIndex = 0, foundAppInfo = FALSE; appInfoIndex < numberOfAppInfos; appInfoIndex++)
		    {
		        if(appInfoList[appInfoIndex]->providerID == appInfo->providerID && appInfoList[appInfoIndex]->appID == appInfo->appID)
		        {
		        	foundAppInfo = TRUE;
				break;
		        }
		    }
		    if(FALSE == foundAppInfo)
#endif
		    {
			EPGE_DBG(("LocalDataSource_GetTotalConsumedSize : found entry size = [%ld]", appInfo->storageData.size));
			*totalSize += appInfo->storageData.size;
		    }
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_GetTotalConsumedSize"));
	return LOCAL_DATASOURCE_OK;
}

STATUS LocalDataSource_UpdateFileNameForDownloadProgress(ULONG providerID, ULONG appID, UBYTE *version, UBYTE *fileName)
{
	ApplicationInfo* appInfo = NULL;
	ULONG i;
	EPGE_ENTRY_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress"));
		return ERROR;
	}


	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		if(!appInfo) break;
		EPGE_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress appInfo->downLoadState [%d]", appInfo->downLoadState));
		if((appInfo->providerID == providerID) &&
		    (appInfo->appID == appID) &&
		    (strcmp((const char*)version, (const char*)appInfo->version) == 0) &&
		    (appInfo->downLoadState == DOWNLOAD_STARTED))
		{
		    UBYTE **tempArray = NULL;
		    ULONG fileCounter = 0;
		    EPGE_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress : found entry"));
		    if(appInfo->numFiles != 0)
		    {
		        EPGE_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress : appInfo->numFiles[%d]", appInfo->numFiles));
		        tempArray = APIMalloc(appInfo->numFiles * sizeof(UBYTE *));
    		    for(fileCounter= 0; fileCounter < appInfo->numFiles; fileCounter++)
    		    {
    		        tempArray[fileCounter] = appInfo->files[fileCounter];
    		    }
    		    APPLOCALDATASRC_FREE(appInfo->files);
    		    appInfo->files = APIMalloc((appInfo->numFiles + 1) * sizeof(UBYTE *));
    		    for(fileCounter= 0; fileCounter < appInfo->numFiles; fileCounter++)
    		    {
    		        appInfo->files[fileCounter] = tempArray[fileCounter];
    		    }
    		    APPLOCALDATASRC_FREE(tempArray);
    		}
    		else
    		{
    		    EPGE_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress : appInfo->numFiles == 0"));
    		    appInfo->files = APIMalloc((appInfo->numFiles + 1) * sizeof(UBYTE *));
    		}
    		CloneString((char**)&(appInfo->files[appInfo->numFiles]), (char*)fileName);
		    appInfo->numFiles++;
		    for(i=0; i<appInfo->numFiles;i++)
		    {
		        EPGE_DBG(("Maza -> %s", appInfo->files[i]));
		    }
			theLocalDataSource.isModified = TRUE;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_UpdateFileNameForDownloadProgress"));
	return OK;
}

STATUS LocalDataSource_Read(AppCatalog* catalog,LONG startRecordIndex,ULONG numRecords, ULONG* numInvalidApps)
{
	ULONG i=0,elements = 0, length = 0, noOfInvaliApps = 0;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo** appInfos = NULL;
	STATUS status = LOCAL_DATASOURCE_OK;
	CatalogPageData pageData = {0};
	AppInfoList* appList =NULL;
	ListError filterStatus = LIST_EMPTY;
	EPGE_ENTRY_DBG(("LocalDataSource_Read"));
	EPGE_DBG(("startRecordIndex[%d] numRecords[%d] theLocalDataSource.numRecords[%d] noOfInvaliApps[%d]", startRecordIndex,numRecords,theLocalDataSource.numRecords,noOfInvaliApps));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		appInfos = NULL;
		length = 0;
		status = ERROR;
		goto send_notification;
	}

	if( (numRecords == 0) ||
	    (startRecordIndex < 0) || (startRecordIndex > theLocalDataSource.numRecords))
	{
		appInfos = NULL;
		length = 0;
		status = ERROR;
		goto send_notification;
	}

	if(catalog->appCatalogFilterParam.filterSet)
	{
		EPGE_DBG(("appCatalogFilter set - Search/Sort the appcatalog"));
		if(NULL == theLocalDataSource.filteredList)
		{
			AppInfoList_Create(&(theLocalDataSource.filteredList));
			EPGE_DBG(("briju: AppInfoList Created"));
			filterStatus = AppInfoList_FilterElements(DS_LOCAL, &catalog->appCatalogFilterParam);
			if((LIST_ERROR == filterStatus)||(LIST_NULL == filterStatus))
			{
				EPGE_DBG(("AppInfoList_FilterElements List ERROR/NULL. Using list instead of filteredList. ListError = %d", filterStatus));
				appList = theLocalDataSource.list;
			}
			else
			{
				EPGE_DBG(("briju: using filteredList"));
				appList = theLocalDataSource.filteredList;
			}
		}
		else
		{
			EPGE_DBG(("briju: using filteredList 2 "));
			appList = theLocalDataSource.filteredList;
		}
	}
	else
	{
		EPGE_DBG(("appCatalogFilter is not set"));
		appList = theLocalDataSource.list;
	}

	for(i=0;elements< numRecords && i<theLocalDataSource.numRecords;i++)
	{
		AppInfoList_GetElementAtIndex(appList,startRecordIndex+i+1,&appInfo);
		if(appInfo == NULL)
		{
		    break;
		}
		else
		{
		    if(appInfo->downLoadState == DOWNLOAD_FINISHED)
		    {
		        elements++;
				EPGE_DBG(("LocalDataSource_Read : errorcode: %d ", appInfo->errorcode));
		    }
		    else
		    {
		        EPGE_DBG(("Ignoring app in count as download status invalid"));
		        noOfInvaliApps++;
		    }
		}
	}
	EPGE_DBG(("elements [%d]", elements));

	if(elements == 0)
	{
		appInfos = NULL;
		length = 0;
		status = ERROR;
		goto send_notification;
	}

	appInfos = APIMalloc(sizeof(ApplicationInfo*)*(elements));

	if(appInfos == NULL)
	{
		status = ERROR;
		goto send_notification;
	}

	AppInfoList_SetCurrentPointerIndex(appList,startRecordIndex+1);

	for(i=0;i<elements;i++)
	{
		AppInfoList_GetCurrentElement(appList,&(appInfos[i]));
		if(appInfos[i]->downLoadState != DOWNLOAD_FINISHED)
		{
		    EPGE_DBG(("getting next app from the list as the app is marked invalid"));
		    i--;/*get the next app from the list if app is marked invalid*/
		}
		AppInfoList_IncrementCurrentPointer(appList);
	}

send_notification:

	pageData.catalog = catalog;
	pageData.appInfo = appInfos;
	pageData.length = elements;

	if(appInfos == NULL)
	{
		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_NOT_ACQUIRED,pageData);
	}
	else
	{
		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_ACQUIRED,pageData);
	}

	EPGE_DBG(("startRecordIndex[%d] numRecords[%d] theLocalDataSource.numRecords[%d] noOfInvaliApps[%d]", startRecordIndex,numRecords,theLocalDataSource.numRecords,noOfInvaliApps));

	if((startRecordIndex + numRecords) >= (theLocalDataSource.numRecords - noOfInvaliApps))
	{
	    AppCatalog_SendEvent(EV_APPCATALOG_PAGE_END,pageData);
	}
	EPGE_DBG(("Closing LocalDatasource !!!"));
	LocalDataSource_Close();
	*numInvalidApps = noOfInvaliApps;
	EPGE_EXIT_DBG(("LocalDataSource_Read"));
	return status;
}

AppInfoList** LocalDataSource_GetCache(void)
{
	return &theLocalDataSource.list;
}

AppInfoList** LocalDataSource_GetFilteredCache(void)
{
	return &theLocalDataSource.filteredList;
}

STATUS LocalDataSource_DestroyFilteredCache(LocalDataSource* source)
{
	EPGE_ENTRY_DBG(("LocalDataSource_DestroyFilteredCache"));
	AppInfoList_Destroy(&(theLocalDataSource.filteredList));
	EPGE_EXIT_DBG(("LocalDataSource_DestroyFilteredCache"));

	return OK;
}


#ifdef FEATURE_CMAF
STATUS LocalDataSource_MatchAndUpdateAppInfoDetails(LDS_matchAndUpdate fun, void *data )
{
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_MatchAndUpdateAppInfoDetails"));
	if(isInitialised)
	{
		AppInfoList_CurrentPointerToHead(theLocalDataSource.list);
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		while(appInfo)
		{
			EPGE_DBG(("LocalDataSource_MatchAndUpdateAppInfoDetails appInfo [%x] \n", appInfo));
			if(fun(appInfo, data))
			{
				AppInfo_Destroy(appInfo);
				EPGE_DBG(("LocalDataSource_MatchAndUpdateAppInfoDetails:Finished Updating LDS with values"));
				break;
			}
			AppInfo_Destroy(appInfo);
			AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
			AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		}
	}
	EPGE_EXIT_DBG(("LocalDataSource_MatchAndUpdateAppInfoDetails"));
	return LOCAL_DATASOURCE_OK;
}
#endif

STATUS LocalDataSource_UpdateAppInfoDetails(ULONG providerID, ULONG appID, UBYTE *version, UBYTE *uri, UBYTE *rootDirName, ULONG errorcode)
{
	ApplicationInfo* appInfo = NULL;

	EPGE_ENTRY_DBG(("LocalDataSource_UpdateDownLoadStatus"));

	if(!isInitialised)
	{
		EPGE_DBG(("LDS not open"));
		EPGE_EXIT_DBG(("LocalDataSource_Open"));
		return ERROR;
	}

	AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

	while(1)
	{
		AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
		EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus appInfo [%x]", appInfo));
		if(!appInfo) break;
		if((appInfo->providerID == providerID && appInfo->appID == appID) && (strcmp((const char*)version, (const char*)appInfo->version) != 0))
		{
		    EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus : found entry"));
		    appInfo->downLoadState = DOWNLOAD_MARK_FOR_DELETE;
			theLocalDataSource.isModified = TRUE;
			appInfo->errorcode = errorcode;
		}
		else if((appInfo->providerID == providerID && appInfo->appID == appID) && (strcmp((const char*)version, (const char*)appInfo->version) == 0)
			&& (DOWNLOAD_FINISHED != appInfo->downLoadState))
		{/*don't have to update the app info if its already in DOWNLOAD_FINISHED*/
			EPGE_DBG(("LocalDataSource_UpdateDownLoadStatus : found entry"));
			appInfo->downLoadState = DOWNLOAD_FINISHED;
			if(appInfo->signallingData.transportData.URI)
			{
				APPLOCALDATASRC_FREE(appInfo->signallingData.transportData.URI);
				appInfo->signallingData.transportData.URI = NULL;
			}
			CloneString((char **)&(appInfo->signallingData.transportData.URI),(char *)uri);
			if(appInfo->signallingData.transportData.rootDir)
			{
				APPLOCALDATASRC_FREE(appInfo->signallingData.transportData.rootDir);
				appInfo->signallingData.transportData.rootDir= NULL;
			}
			CloneString((char **)&(appInfo->signallingData.transportData.rootDir),(char *)rootDirName);

			theLocalDataSource.isModified = TRUE;
			appInfo->errorcode = errorcode;
		}
		AppInfo_Destroy(appInfo);
		AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
	}

	EPGE_EXIT_DBG(("LocalDataSource_UpdateDownLoadStatus"));
	return LOCAL_DATASOURCE_OK;
}

UBYTE* Datasource_Utility_itoa(ULONG num)
{
	ULONG no = num,i=0,j=0;
	UBYTE* str = NULL;

	while(no)
	{
		no = no/10;
		i++;
	}

	str = APIMalloc(i+1);
	if(str)
	{
		memset(str, 0, i+1);
		no = num;
		j=i;
		while(no)
		{
			str[--j] = '0' + no%10;
			no = no/10;
		}
		str[i] = 0;
	}
	return str;
}

UBYTE* Datasource_Utility_createDirName(ApplicationInfo* appInfo, UBYTE isNewDirPath)
{
	UBYTE *fullFileName = NULL, *appID = NULL, *providerID = NULL;
	EPGE_ENTRY_DBG(("Datasource_Utility_createDirName"));
	if(appInfo)
	{
		appID = Datasource_Utility_itoa(appInfo->appID);
		providerID = Datasource_Utility_itoa(appInfo->providerID);
		if((appID == NULL) || (providerID == NULL))
		{
			EPGE_DBG(("failed to fetch appID or Provider ID."));
		}
		else
		{
			fullFileName = APIMalloc(MAX_FILENAME);
			if(fullFileName == NULL)
			{
				EPGE_DBG(("Memory allocation failed for file name buffer."));
			}
			else
			{
				memset(fullFileName, 0, MAX_FILENAME);
				if(isNewDirPath)
				{
#ifdef APPSTORE_CONTENT_DIRECTORY
					if(appInfo->type == APPTYPE_CERT)
					{
						strncpy((char *)fullFileName,(const char *)SSL_CERT_STORAGE_PATH,MAX_FILENAME);
					}
					else
#endif
					{
						strncpy((char *)fullFileName,(const char *)APPSTORE_FLASH_DIRECTORY,MAX_FILENAME);
					}
					strncat((char *)fullFileName,(const char *)providerID,MAX_FILENAME-strlen((const char *)fullFileName));
				}
				else
				{
					strncpy((char *)fullFileName,(const char *)providerID,MAX_FILENAME);
				}
				strncat((char *)fullFileName,(const char *)".",MAX_FILENAME-strlen((const char *)fullFileName));
				strncat((char *)fullFileName,(const char *)appID,MAX_FILENAME-strlen((const char *)fullFileName));
      				strncat((char *)fullFileName,(const char *)".",MAX_FILENAME-strlen((const char *)fullFileName));
      				strncat((char *)fullFileName,(const char *)(appInfo->version),MAX_FILENAME-strlen((const char *)fullFileName));
			}
		}
		/*free the temp appID and ProvideID after use*/
		APPLOCALDATASRC_FREE(appID);
		appID = NULL;
		APPLOCALDATASRC_FREE(providerID);
		providerID = NULL;
	}
	EPGE_EXIT_DBG(("Datasource_Utility_createDirName"));
	return fullFileName;
}


STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps)
{
	ApplicationInfo *appInfo = NULL;
	ApplicationInfo *clonedAppInfo = NULL;
	ApplicationInfo **list = NULL;
	ULONG i = 0;
	STATUS stat = ERROR;
	STATUS er = ERROR;
	EPGE_ENTRY_DBG(("LocalDatasource_GetAppInfos-->Start\n"));
	er = LocalDataSource_Open();
	if((er == LOCAL_DATASOURCE_OK) || (er == LOCAL_DATASOURCE_NO_APP_IN_DATABASE))
	{
		if(theLocalDataSource.numRecords)
		{
			list = (ApplicationInfo **)APIMalloc(sizeof(ApplicationInfo *) * theLocalDataSource.numRecords); //to be freed by the caller
			if(list)
			{
				memset(list, 0 , sizeof(ApplicationInfo*) * theLocalDataSource.numRecords);
				AppInfoList_CurrentPointerToHead(theLocalDataSource.list);
				while(AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo) == OK && appInfo)
				{
					EPGE_DBG(("LocalDatasource_GetAppInfos: Getting application: %s\n",appInfo->editorialData.names[0].name));
					#ifdef FEATURE_CMAF
					/*appmgr default runtime values for this application.*/
					appInfo->appState = ApplicationStateStopped;
					appInfo->visibility = ApplicationVisibilityHidden;
					appInfo->focus = FALSE;
					#endif
					AppInfo_Clone(appInfo, &clonedAppInfo);
					list[i++] = clonedAppInfo;
					AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
					stat = OK;
				}
			}
		}
		LocalDataSource_Close();

	}
	*aInfolist = list;
	*napps = i;
	EPGE_EXIT_DBG(("LocalDatasource_GetAppInfos-->Ends\n"));
	return stat;
}

STATUS LocalDataSource_GetMetaData(UBYTE *activeFlag, USHORT *versionNo)
{
	STATUS stat = ERROR;

	EPGE_ENTRY_DBG(("LocalDataSource_GetMetaData"));
	if(!isInitialised)
	{
		EPGE_DBG(("LocalDataSource_GetMetaData: LDS not open error"));
	}
	else
	{
		if(activeFlag != NULL && versionNo != NULL)
		{
			*activeFlag = theLocalDataSource.activeFlag;
			*versionNo = theLocalDataSource.versionNo;
			stat = OK;

			EPGE_DBG(("LocalDataSource_GetMetaData: with activeFlag[%d] versionNo[%d]", *activeFlag, *versionNo));
		}
		else
		{
			EPGE_DBG(("LocalDataSource_GetMetaData: null param error activeFlag[%p] versionNo[%p]",activeFlag, versionNo));
		}
	}
	EPGE_EXIT_DBG(("LocalDataSource_GetMetaData-->Ends\n"));
	return stat;
}


#ifdef FEATURE_NGBH_SUPPORT
STATUS LocalDatasource_GetAppInfo(ULONG appID, ULONG providerID, ApplicationInfo **aInfo)
{
	ApplicationInfo *appInfo = NULL;
	ApplicationInfo *clonedAppInfo = NULL;
	STATUS stat = ERROR;

	if(LocalDataSource_Open() == LOCAL_DATASOURCE_OK)
	{
		LocalDataSource_FindbyID(providerID, appID, &appInfo);
		AppInfo_Clone(appInfo, &clonedAppInfo);
		EPGE_DBG(("LocalDatasource_GetAppInfo: appinfo found = %u cloned = %u \n"));
		LocalDataSource_Close();
	}
	if(clonedAppInfo)
	{
		stat = OK;
		*aInfo = clonedAppInfo;
	}
	return stat;
}


int LocalDataSource_FindbootupApp(ApplicationInfo aInfo[])
{
	ApplicationInfo* appInfo = NULL;
	int index_bootup=0;
	int test_index =0;
	EPGE_ENTRY_DBG(("wx test LocalDataSource_FindbootupApp entry"));
    AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

    AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
	while (appInfo)
     {
		EPGE_DBG(("wx appInfo->installDesc.powerOnRunType %d",appInfo->installDesc.powerOnRunType));
		EPGE_DBG(("wx aappInfo->installDesc.isMainApp %d\n",appInfo->installDesc.isMainApp));
		EPGE_DBG(("wx appInfo->signallingData.transportData.startObject %s\n",appInfo->signallingData.transportData.startObject));
       	if ((appInfo->installDesc.powerOnRunType !=0)&&(appInfo->installDesc.isMainApp ==0))
         {
           aInfo[index_bootup]=*appInfo;
           index_bootup++;
	       EPGE_DBG(("wx test LocalDataSource_FindbootupApp while loop"));
          }
    	AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
    	AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
     }

 	EPGE_EXIT_DBG(("wx test LocalDataSource_FindbootupApp exit"));
    return (index_bootup);
}
STATUS LocalDataSource_HTMLApp(ApplicationInfo **aInfo)
{
	ApplicationInfo* appInfo = NULL;
	int test_index =0;
	EPGE_ENTRY_DBG(("wx test LocalDataSource_HTMLApp entry"));
    AppInfoList_CurrentPointerToHead(theLocalDataSource.list);

    AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
    do
     {
	   if(!appInfo) break;

	   EPGE_DBG(("wx LocalDataSource_HTMLApp aappInfo->installDesc.isMainApp %d",appInfo->installDesc.isMainApp));
       if (appInfo->installDesc.isMainApp !=0)
         {
           *aInfo=appInfo;
	       EPGE_DBG(("wx test LocalDataSource_HTMLApp while loop"));
		   break;
          }
	   test_index++;
       AppInfoList_IncrementCurrentPointer(theLocalDataSource.list);
       AppInfoList_GetCurrentElement(theLocalDataSource.list,&appInfo);
     }
     while (appInfo);
 	EPGE_EXIT_DBG(("wx test LocalDataSource_FindbootupApp exit"));
    return (LOCAL_DATASOURCE_OK);
}


#endif
#ifdef ACM_CUNIT_TESTING

LocalDataSource* Test_getTheLocalDataSource()
{
	return &theLocalDataSource;
}

UBYTE* Test_getIsInitialised()
{
	return &isInitialised;
}

#endif

#endif /*FEATURE_APPSTORE*/

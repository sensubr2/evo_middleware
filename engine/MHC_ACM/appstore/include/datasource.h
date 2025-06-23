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
*  Task/Module Name	    :  Data Source management for AppStore
*  File Name		   	:  datasource.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Data Source management for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _APP_DATASOURCE_H_
#define _APP_DATASOURCE_H_

#ifdef FEATURE_APPSTORE

#define MAX_URLLENGTH 128
#define MAX_FILELENGTH 512

#define INVALID_EPGAPP_VALUE 0xFF

typedef enum{
	DATASOURCE_LOCAL,
	DATASOURCE_DSMCC,
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
	DATASOURCE_HTTP
#endif
}DataSourceType;

struct _appCatalog;

typedef struct _dataSource{
	DataSourceType type;
	struct _appCatalog* catalog;
}DataSource;

typedef enum{
	DSMCC_DS_STATE_IDLE,
	DSMCC_DS_STATE_TUNING,
	DSMCC_DS_STATE_ACQUIRING_FILE,
	DSMCC_DS_STATE_ZOMBIE
}DsmccDSState;

#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
typedef enum{
	HTTP_DS_STATE_IDLE,
	HTTP_DS_STATE_ACQUIRING_FILE,
	HTTP_DS_STATE_ZOMBIE
}HttpDSState;
#endif

typedef struct _dsmccDataSource{
	DataSourceType type;
	struct _appCatalog* catalog;		/* Back pointer to parent catalog */
	DsmccDSState state;
	UBYTE* version;
	UBYTE DVBURL[MAX_URLLENGTH];		/* The service which hosts the XML file */
	UBYTE startFile[MAX_FILELENGTH];			/* The XML file which contains PAIT */
	AppInfoList* cache;
	AppInfoList* filteredCache; /* for the filtered/sorted apps */
	ULONG numRecords;
}DSMCCDataSource;

#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
typedef struct _httpDataSource{
	DataSourceType type;
	struct _appCatalog* catalog;		/* Back pointer to parent catalog */
	HttpDSState state;
	UBYTE* version;
	UBYTE httpURL[MAX_URLLENGTH];		/* The service which hosts the XML file */
	UBYTE startFile[MAX_FILELENGTH];			/* The XML file which contains PAIT */
	AppInfoList* cache;
	AppInfoList* filteredCache; /* for the filtered/sorted apps */
	ULONG numRecords;
}HTTPDataSource;
#endif

typedef struct _localDataSource{
	DataSourceType type;
	struct _appCatalog* catalog;
	AppInfoList* list;
	AppInfoList* filteredList; /* for the filtered/sorted apps */
	UBYTE isModified;
	UBYTE activeFlag; /* 2 for new format with versionNo, legacy value is 1 */
	USHORT versionNo; /* LDS version */
	ULONG numRecords;
	/* Fields related to files */
	char* activeFile;
	char* standbyFile;
	NDS_TIME ndsTime;
}LocalDataSource;

typedef enum
{
    LOCAL_DATASOURCE_OK                         = 0,
    LOCAL_DATASOURCE_ERROR_READING_FILE         = 1,
    LOCAL_DATASOURCE_ERROR_WRITING_FILE         = 2,
    LOCAL_DATASOURCE_ERROR_CREATING_FILE        = 3,
    LOCAL_DATASOURCE_NO_APP_IN_DATABASE         = 4,
    LOCAL_DATASOURCE_ALREADY_OPEN               = 5,
    LOCAL_DATABASE_GENERAL_ERROR                = 6
} LOCAL_DATASOURCE_ERROR_CODES;

typedef enum{
	CHECKSTATUS_INVALID,
	CHECKSTATUS_NOT_EQUAL,
	CHECKSTATUS_EQUAL
}PaitVersionCheckStatus;

typedef enum _LOCAL_DATASOURCE_VERSIONS
{
    LOCAL_DATASOURCE_VERSION_1_0                = 1, /* Represents CMAF Manifest ver 2.0 */
	LOCAL_DATASOURCE_VERSION_2_0                = 2  /* Represents AppInfo with errorcode for diagnostics*/	
}LOCAL_DATASOURCE_VERSIONS;

typedef enum _LOCAL_DATASOURCE_ACTIVEFLAG
{
    LOCAL_DATASOURCE_ACTIVEFLAG_LEGACY          = 1,
    LOCAL_DATASOURCE_ACTIVEFLAG_CMAF            = 2
}LOCAL_DATASOURCE_ACTIVEFLAG;

STATUS DSMCCDataSource_Create(DSMCCDataSource** ds, UBYTE* uri);
STATUS DSMCCDataSource_Open(DSMCCDataSource* ds, ULONG numRecordsToReturn);
STATUS DSMCCDataSource_Destroy(DSMCCDataSource* ds);
STATUS DSMCCDataSource_Size(DSMCCDataSource* ds, ULONG* length);
STATUS DSMCCDataSource_Read(DSMCCDataSource* ds,LONG startRecordIndex, ULONG numRecords);
STATUS DSMCCDATASOurce_SetDelayeAcquisitionStatus(BOOLEAN status);
STATUS DSMCCDataSource_HandleDSMCCTimeOut(void);
STATUS DSMCCDATASOurce_GetDelayAcquisitionStatus(BOOLEAN *delayStatus);
STATUS DSMCCDATASOurce_shutdown(void);

AppInfoList** DSMCCDataSource_GetCache(void);
AppInfoList** DSMCCDataSource_GetFilteredCache(void);
STATUS DSMCCDataSource_DestroyFilteredCache(DSMCCDataSource* ds);
DsmccDSState DSMCCDataSource_getCurentState();


#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
STATUS HTTPDataSource_Create(HTTPDataSource** ds, UBYTE* uri);
STATUS HTTPDataSource_Open(HTTPDataSource* ds, ULONG numRecordsToReturn, ULONG requestID);
STATUS HTTPDataSource_Destroy(HTTPDataSource* ds);
STATUS HTTPDataSource_Read(HTTPDataSource* ds,LONG startRecordIndex, ULONG numRecords);
	#ifdef FEATURE_CMAF
	STATUS HTTPDataSource_handleManifestFile(UBYTE *fileData, ApplicationInfo* appInfo);
	#endif
STATUS HTTPDATASource_shutdown(void);
#endif


#ifdef FEATURE_CMAF
typedef LONG (*LDS_matchAndUpdate)(ApplicationInfo *appinfo, void *data);
STATUS LocalDataSource_MatchAndUpdateAppInfoDetails(LDS_matchAndUpdate fun, void *data );
#endif

STATUS LocalDataSource_Open(void);
STATUS LocalDataSource_Close(void);
STATUS LocalDataSource_Save(void);
STATUS LocalDataSource_Add(ApplicationInfo* appInfo);
STATUS LocalDataSource_deleteFromLDS(ApplicationInfo* appInfo);

int LocalDataSource_FindbootupApp(ApplicationInfo aInfo[]);
STATUS LocalDataSource_HTMLApp(ApplicationInfo **aInfo);
STATUS LocalDataSource_FindbyID(ULONG providerID, ULONG appID, ApplicationInfo** aInfo);
STATUS LocalDataSource_RemovebyID(ULONG providerID, ULONG appID, UBYTE *version);
STATUS LocalDataSource_Read(struct _appCatalog* catalog,LONG startRecordIndex,ULONG numRecords, ULONG* numInvalidApps);
STATUS LocalDataSource_UpdateDownLoadStatus(ULONG providerID, ULONG appID, UBYTE *version);
STATUS LocalDataSource_UpdateFileNameForDownloadProgress(ULONG providerID, ULONG appID, UBYTE *version, UBYTE *fileName);
STATUS LocalDataSource_Clean(void);
STATUS LocalDataSource_DeleteAll(void);
STATUS LocalDataSource_Delete(ApplicationInfo* appInfo);
STATUS LocalDataSource_MarkOldApplicationInvalid(ApplicationInfo* appInfo);
STATUS LocalDataSource_UpdateDownloadTime(void);
STATUS LocalDataSource_GetLastDownloadTime(ULONG* lastDownloadTime);
#ifdef APPSTORE_DELETE_APP_BEFORE_DOWNLOAD
STATUS LocalDataSource_GetTotalConsumedSize(ULONG *totalSize, ApplicationInfo **appInfoList, ULONG numberOfAppInfos);
#else
STATUS LocalDataSource_GetTotalConsumedSize(ULONG *totalSize);
#endif
STATUS LocalDataSource_UpdateAppInfoDetails(ULONG providerID, ULONG appID, UBYTE *version, UBYTE *uri, UBYTE *rootDirName, ULONG errorcode);
STATUS LocalDataSource_DeleteOrphanFiles(void);
UBYTE* Datasource_Utility_itoa(ULONG num);
UBYTE* Datasource_Utility_createDirName(ApplicationInfo* appInfo, UBYTE isNewDirPath);

AppInfoList** LocalDataSource_GetCache(void);
AppInfoList** LocalDataSource_GetFilteredCache(void);
STATUS LocalDataSource_DestroyFilteredCache(LocalDataSource* source);
STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps);
STATUS LocalDataSource_GetMetaData(UBYTE *activeFlag, USHORT *versionNo);





#endif /*FEATURE_APPSTORE*/
#endif


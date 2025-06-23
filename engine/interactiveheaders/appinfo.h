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
*  Task/Module Name	    :  Application Information management for AppStore
*  File Name		   	:  appinfo.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Application Information management for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _APP_INFO_H_
#define _APP_INFO_H_

#ifdef FEATURE_APPSTORE

#ifdef FEATURE_NGBH_SUPPORT
#define INVALID_APPID 0xFFFF
#define INVALID_ORGID 0x0
#endif

typedef struct __WebIntent_2_0
{
        UBYTE *action;
        ULONG n_mime_types;
        UBYTE **mime_types;
        UBYTE *href;
        UBYTE *regexp;
}WebIntent_2_0;

typedef struct __UserInterface_2_0
{
        UBYTE *id;
        UBYTE *icon;
        UBYTE *mime_type;
        UBYTE *launch_uri;
        ULONG n_intents;
        WebIntent_2_0 **intents;
}UserInterface_2_0;

typedef struct __Manifest_2_0
{
        UBYTE *package_id;
        UBYTE *package_version;
        UBYTE *package_icon;
        UBYTE *manifest_version;
        ULONG n_user_interfaces;
        UserInterface_2_0 **user_interfaces;
}Manifest_2_0;

/* Type Enumerations for PAIT descriptors */
typedef enum{
	APPTYPE_JAVA = 1,
	APPTYPE_HTML = 2,
	APPTYPE_UNKNOWN = 3,
#ifdef FEATURE_NGBH_SUPPORT
	DVB_J = 4,
	DVB_HTML,
	NGB_J_XLET,
	NGB_J_MIDLET,
	NGB_H,
#endif
#ifdef APPSTORE_CONTENT_DIRECTORY
	APPTYPE_CERT  = 9,
#endif
	APPTYPE_TALKING_OSD = 10
}AppType;

typedef enum{
	VISIBILITY_NONE=0,
	VISIBILITY_APP=1,
	VISIBILITY_USER=3
}AppVisibility;

typedef enum{
	CONTROL_AUTO_START=1,
	CONTROL_PRESENT=2
}AppControl;

typedef enum{
	PROTOCOL_HTTP,
	PROTOCOL_DSMCC
}TransportProtocol;

typedef enum{
	LOCATION_FLASH,
	LOCATION_HDD
}AppStorageLocation;

typedef enum{
	SEARCHBY_ALL = 0xFFFF,
	SEARCHBY_GENRE_DRAMA = 1,
	SEARCHBY_GENRE_GAME = 2,
	SEARCHBY_APPTYPE_HTML = 4,
	SEARCHBY_APPTYPE_JAVA = 8,
	SEARCHBY_APPTYPE_UNKNOWN = 16,
	SEARCHBY_VISIBILITY_NOTVISIBLE = 32,
	SEARCHBY_VISIBILITY_VISIBLETOAPPONLY = 64,
	SEARCHBY_VISIBILITY_VISIBLETOALL = 128
}AppCatalogSearchFilter;

typedef enum{
	SORTBY_DEFAULT,
	SORTBY_APPNAME,
	SORTBY_APPID_INCREMENTAL,
	SORTBY_APPID_DECREMENTAL,
	SORTBY_PRIORITY_INCREMENTAL,
	SORTBY_PRIORITY_DECREMENTAL
}AppCatalogSortType;

typedef enum{
	DS_LOCAL,
	DS_DSMCC,
	DS_HTTP
}AppDataSource;


typedef enum
{
      ApplicationVisibilityUNDEF     = 0,         /*!< @brief Application is destroyed */
      ApplicationVisibilityHidden    = 1,         /*!< @brief Application is hidden */
      ApplicationVisibilityShown     = 2,         /*!< @brief Application is shown */
      ApplicationVisibilityLastValue = 3
} ApplicationVisibility;

typedef enum
{
    ApplicationStateUNDEF     = 0,
    ApplicationStateStopped   = 1,              /*!< @brief Application is created,
                                                             this state can also be set when application
                                                             is going from stopping to stopped without destroying the application  */
    ApplicationStateLoading   = 2,              /*!< @brief Application is loading */
    ApplicationStateRunning   = 3,              /*!< @brief Application is running */
    ApplicationStateStopping  = 7,              /*!< @brief Application is closing down */
    ApplicationStateError     = 8,              /*!< @brief Application is in an error state */
    ApplicationStateLastValue = 10

} ApplicationState;


/* PAIT descriptor definitions */

#define MAX_EDITORIAL_DESC_ENTRIES 3
#define MAX_FILENAME		MAX_OBJ_NAME_LENGTH

#ifdef APPSTORE_CONTENT_DIRECTORY
#define PAIT_FLASH_DIRECTORY_NAME "store/PAIT/"
#define APPSTORE_FLASH_DIRECTORY "store/appstore/"
#define SSL_CERT_STORAGE_PATH "APPCERT/"
#else
#define PAIT_FLASH_DIRECTORY_NAME "PAIT"
#define APPSTORE_FLASH_DIRECTORY "appstore/"
#endif

#define PAIT_DEFAULT_PROFILE_ID 0xF2
#define PAIT_LINKAGE_TYPE 0xD0
#define ROOTDIR_OFFSET 14
#define APPSTORE_TEMP_FLASH_DIRECTORY "appstore/temp/"

#define TRANSPORT_PROTOCOL_ERROR_CODE 0x02
#define TRANSPORT_PROTOCOL_ERROR_STR "TRANSPORT PROTOCOL ERROR"

#define TRANSPORT_TUNING_ERROR_CODE 0x03
#define TRANSPORT_TUNING_ERROR_STR "TUNE FAILED"

typedef struct _appFileList{
	ULONG numFiles;
	UBYTE** fileUrl;
}AppFileList;

#ifdef FEATURE_NGBH_SUPPORT

#define NGBH_AUTODEPLOYER_DESC_TAG 0xB1
#define NGBH_OC_PROTOCOL   0x01
#define NGBH_HTTP_PROTOCOL 0x03


typedef struct __AppXMLFileLocator{
	UBYTE url[512];
	UBYTE versionMajor;
	UBYTE versionMinor;
} AppXMLFileLocator;


typedef struct __NGB_J_AppDescriptor
{
	UBYTE *param;
	UBYTE *basedir;
	UBYTE *classPathExtn;
	UBYTE *initialClass;
}NGB_J_AppDescriptor;

typedef struct __NGB_H_AppDescriptor
{
	UBYTE *param;
	UBYTE *physicalRoot;
	UBYTE *initialPath;
	UBYTE *boundaryExtn;
}NGB_H_AppDescriptor;


typedef union __ApplicationSpecificDescriptor
{
	NGB_J_AppDescriptor ngb_j_desc;
	NGB_H_AppDescriptor ngb_h_desc;
}ApplicationSpecificDescriptor;
#endif

typedef struct _appEditorialDesc{
	ULONG numNameInfos;
	ULONG numDescInfos;
	ULONG numIconInfos;
#ifdef FEATURE_NGBH_SUPPORT
	ULONG numProviders;
#endif
	struct _name{
		UBYTE*	name;
		UBYTE*	langCode;
	}names[MAX_EDITORIAL_DESC_ENTRIES];
	struct _description{
		UBYTE*	desc;
		UBYTE*	langCode;
	}descriptions[MAX_EDITORIAL_DESC_ENTRIES];
	struct _iconInfo{
		ULONG	height;
		ULONG	width;
		UBYTE*	location;
	}IconInfos[MAX_EDITORIAL_DESC_ENTRIES];
#ifdef FEATURE_NGBH_SUPPORT
	struct _provider{
		UBYTE*	provider;
		UBYTE*	langCode;
	} providers[MAX_EDITORIAL_DESC_ENTRIES];
#endif
}AppEditorialDesc;

typedef struct _appTransportDesc{
	TransportProtocol	protocol;
	UBYTE*			URI;
	UBYTE*			startObject;
	UBYTE*			rootDir;
	AppFileList     appFileList;
}AppTransportDesc;

typedef struct _appServiceSpecificDesc{
	UBYTE*		URI;
	ULONG		priority;
	UBYTE		servicebound;
	UBYTE		cohabitation;
	AppVisibility	visibility;
	AppControl	control;
	UBYTE*		param;
}AppServiceSpecificDesc;

typedef struct _appPrivateDataDesc{
	UBYTE *PrimaryKey;
	UBYTE numAttributes;
	UBYTE**	name;
	UBYTE**	value;
}AppPrivateDataDesc;

typedef struct _appSignallingDesc{
	UBYTE		priority;
	UBYTE		servicebound;
	UBYTE		cohabitation;
	AppVisibility	visibility;
	AppControl	control;
	AppTransportDesc			transportData;
	UBYTE*		defaultParam;
	ULONG					numServiceSpecificData;
	AppServiceSpecificDesc*	serviceSpecificData;	/* Array of service specific structs */
	ULONG					numPrivateData;
	AppPrivateDataDesc*		privateData;
}AppSignallingDesc;

typedef struct _appProfileDesc{
	UBYTE		isVodEnabled;
	UBYTE		isReturnPathCapable;
	UBYTE		isHDEnabled;
	UBYTE		colorDepth;
}AppProfileDesc;

typedef struct _appStorageDesc{
	UBYTE				isRequired;
 	AppStorageLocation	location;
	ULONG				size;
	UBYTE*				expiryDate;
}AppStorageDesc;

/* state enumerations for downLoad status */
typedef enum{
    DOWNLOAD_STATUS_INVALID=0,
	DOWNLOAD_STARTED=1,
	DOWNLOAD_FINISHED=2,
	DOWNLOAD_MARK_FOR_DELETE=3
}DownLoadStatus;

#ifdef FEATURE_NGBH_SUPPORT
typedef struct __HTTPTransportType
{
	ULONG count;
	UBYTE *URLBase;
	UBYTE *URLExtn;
}HTTPTransportType;

typedef struct __OCTransportType
{
	USHORT OrigNetId;
	USHORT TSId;
	USHORT ServiceId;
	UBYTE componentTag;
	UBYTE *domainName;
	UBYTE *serviceName;
}OCTransportType;

typedef union __TransportDescriptor
{
	HTTPTransportType httpTransport;
	OCTransportType ocTransport;

}TransportDescriptor;


typedef struct __ApplicationInstallDescriptor
{
	UBYTE isMainApp;
	UBYTE powerOnRunType;
	UBYTE autoRunOrder;
	UBYTE upgradeType;
	UBYTE downloadRunType;
	UBYTE publishTime;
	UBYTE runningType;
	UBYTE uiVisible;
}ApplicationInstallDescriptor;

typedef struct __ApplicationRangeDescriptor
{
	USHORT STBType;
	ULONG regionCodeStart;
	ULONG regionCodeEnd;
	ULONG smcIdStart;
	ULONG smcIdEnd;
}ApplicationRangeDescriptor;
#endif


typedef enum
{
	MANIFEST_DOWNLOADSTATE_DOWNLOADED = 1,
	MANIFEST_DOWNLOADSTATE_IN_QUEUE = 2
}MANIFEST_DOWNLOADSTATE;
typedef enum
{
	MANIFEST_TRANSPORT_PROTOCOL_CAROUSEL = 1,
	MANIFEST_TRANSPORT_PROTOCOL_IP = 2
}MANIFEST_TRANSPORT_PROTOCOL;
/* FEATURE_NGBH_SUPPORT is not used by anyone, need to cleanup */
typedef struct _applicationDesc{
	AppType	 			type;
	ULONG				appID;
	ULONG				providerID;
	UBYTE*				version;
	UBYTE*	 			genre;
	ULONG				errorcode;	
#ifdef FEATURE_NGBH_SUPPORT
	UBYTE				platform_version_major;
	UBYTE				platform_version_minor;
	UBYTE				platform_version_micro;
	ApplicationSpecificDescriptor appDescriptor;
#endif
	AppEditorialDesc		editorialData;
	AppSignallingDesc  	signallingData;
	AppStorageDesc		storageData;
	AppProfileDesc		profileData;
#ifdef FEATURE_NGBH_SUPPORT
	TransportDescriptor transportDesc;
	ApplicationInstallDescriptor installDesc;
	ApplicationRangeDescriptor rangeDesc;
#endif
	ULONG				refCount;
	UBYTE**				files;
	ULONG				numFiles;
	DownLoadStatus      downLoadState;
	void*				ipcClientHandle;
	BOOLEAN             externalEngine; /*will be true if engine used is from outside MW process*/
	LONG                gfx_clnt_hndl; /*needed for MPF support*/
	ApplicationState	  appState;
	ApplicationVisibility visibility;
	BOOLEAN               focus;
	USHORT               resolution;  /* system input resolution while launching the application */
	Manifest_2_0        *manifest;

}ApplicationDescriptor;

typedef ApplicationDescriptor ApplicationInfo;

typedef struct _appInfoNode{
	ApplicationInfo* appInfo;
	struct _appInfoNode* next;
	struct _appInfoNode* prev;
}AppInfoNode;

typedef struct _appInfoList{
	AppInfoNode* head;
	AppInfoNode* tail;
	AppInfoNode* current;
	ULONG		listSize;
}AppInfoList;

typedef struct _appDownloadList{
	USHORT numApps;
	ApplicationInfo** appInfos;
	ULONG requestID;/*request id is sent by client which needs to be sent back in download status notification.*/
}AppDownloadList;

typedef enum {
	LIST_OK,
	LIST_ERROR,
	LIST_EMPTY,
	LIST_NULL
}ListError;

typedef struct _appCatalogFilter{
	USHORT filterSet;
	USHORT searchFilter;
	USHORT sortType;
}appCatalogFilter;


typedef struct _errorCategory{
	ULONG errorCategoryCode;
	UBYTE* errorCategoryString;
}errorCategory;




USHORT AppInfo_GetSerializedSize(ApplicationInfo* appInfo);
STATUS AppInfo_Serialize(ApplicationInfo* appInfo, UBYTE** data, ULONG* length);
STATUS AppInfo_DeSerialize(ApplicationInfo** appInfo, UBYTE* data, ULONG lenghth);
STATUS AppInfo_Clone(ApplicationInfo* inAppInfo,ApplicationInfo** cloneAppInfo);
STATUS AppInfo_Destroy(ApplicationInfo* appInfo);

ListError AppInfoList_Create(AppInfoList** list);
ListError AppInfoList_Destroy(AppInfoList** list);

ListError AppInfoList_AddElement(AppInfoList* list,ApplicationInfo* appInfo);

ListError AppInfoList_CurrentPointerToHead(AppInfoList* list);
ListError AppInfoList_CurrentPointerToTail(AppInfoList* list);

ListError AppInfoList_IncrementCurrentPointer(AppInfoList* list);
ListError AppInfoList_DecrementCurrentPointer(AppInfoList* list);

ListError AppInfoList_GetCurrentElement(AppInfoList* list, ApplicationInfo** appInfo);
ListError AppInfoList_CloneCurrentElement(AppInfoList* list, ApplicationInfo** appInfo);

ListError AppInfoList_DeleteCurrentElement(AppInfoList* list);

ListError AppInfoList_FindElementbyID(AppInfoList* list, ULONG providerID, ULONG appID, ApplicationInfo** appInfo);
ListError AppInfoList_FindElementbyName(AppInfoList* list, UBYTE* name, ApplicationInfo** appInfo);

ListError AppInfoList_GetSerializedListSize(AppInfoList* list,ULONG* data);
ListError AppInfoList_GetNumElements(AppInfoList* list,ULONG* data);
ListError AppInfoList_GetElementAtIndex(AppInfoList* list,LONG indx, ApplicationInfo** appInfo);
ListError AppInfoList_SetCurrentPointerIndex(AppInfoList* list, ULONG indx);
ListError AppInfoList_FilterElements(AppDataSource dataSource, appCatalogFilter* appCatalogFilterParam);
void CloneString(char** dst,char* src);
ULONG AppInfo_Buffer_PutByte(UBYTE data, UBYTE* buffer);
ULONG AppInfo_Buffer_PutLong(ULONG data, UBYTE* buffer);
ULONG AppInfo_Buffer_PutString(UBYTE* str, UBYTE* buffer);
UBYTE AppInfo_Buffer_GetByte(UBYTE* data,UBYTE* buffer);
ULONG AppInfo_Buffer_GetLong(ULONG* data, UBYTE* buffer);
ULONG AppInfo_Buffer_GetString(UBYTE** inStr,UBYTE* buffer);
STATUS PAIT_getActiveEpgAppID(UBYTE* activeEpgId);

#endif /*FEATURE_APPSTORE*/
#endif


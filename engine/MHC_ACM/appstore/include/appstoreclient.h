#ifndef __APPSTORE_CLIENT_H__
#define __APPSTORE_CLIENT_H__

#ifdef FEATURE_NGBH_SUPPORT


#define NGB_APPFILTER_ORGID 	1
#define NGB_APPFILTER_APPTYPE	1 << 1
#define NGB_APPFILTER_LOCATOR 	1 << 2
#define NGB_APPFILTER_APPSTATE 	1 << 3

typedef struct __NGBApplicationFilter
{
	ULONG filterSet;
	ULONG orgID;
	AppType type;
	UBYTE* locator;
//	NGBApplicationStates appState;
}NGBApplicationFilter;



typedef STATUS ( * CatalogueEventHandler)(ULONG event, void *payload);
typedef STATUS ( * DownloadEventHandler)(ULONG event, void *payload);

STATUS APPMGR_CLIENT_Catalogue_download(AppCatalog** catalog, UBYTE * paitURL, UBYTE *version, appCatalogFilter*  filter);
STATUS APPMGR_CLIENT_Catalogue_Destroy(AppCatalog *appcat);
STATUS APPMGR_CLIENT_Catalogue_setEventHandler(CatalogueEventHandler fn);

STATUS APPMGR_CLIENT_DownloadManager_DeleteAll (void);
STATUS APPMGR_CLIENT_DownloadManager_Delete (ULONG appID, ULONG orgID);
STATUS APPMGR_CLIENT_DownloadManager_setEventHandler (DownloadEventHandler fn);
STATUS APPMGR_CLIENT_DownloadManager_cancelAllDownloads(void);
STATUS APPMGR_CLIENT_DownloadManager_DownloadApps(ApplicationInfo * * appinfos,  int  ninfos);


STATUS APPMGR_CLIENT_APPDB_GetAppInfo (ULONG appID, ULONG providerID, ApplicationInfo **appInfo);
STATUS APPMGR_CLIENT_APPDB_CurrentApplication (ApplicationInfo **appInfo);
STATUS APPMGR_CLIENT_AppDB_InstalledApplications(AppInfoList  **list);
STATUS APPMGR_CLIENT_APPDB_ShowApplication(ApplicationInfo *appInfo, UBYTE *extraInfo);
STATUS APPMGR_CLIENT_APPDB_Bootupprocess(void);
STATUS APPMGR_CLIENT_AppDB_GetFilteredList(NGBApplicationFilter *filter, AppInfoList  **list);

STATUS APPMGR_CLIENT_RegisterHotKey(ULONG  KeyEvent,  ULONG appID, ULONG orgID, UBYTE * extraparam );

STATUS APPSTORE_CLIENT_HandleCatalogueEvent(ULONG event_id, void *payload);
STATUS APPSTORE_CLIENT_HandleDownloadEvent(ULONG event_id, void *payload);


STATUS LocalDataSource_GetDownloadedApplications(AppInfoList **downloadlist);
STATUS LocalDatasource_GetAppInfo(ULONG appID, ULONG providerID, ApplicationInfo **aInfo);
STATUS LocalDataSource_getFilteredApps(NGBApplicationFilter *filter, AppInfoList **filterdlist);


#define APPCATALOG_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }

#define APPDSMCCDATASRC_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }

#define APPHTTPDATASRC_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }

#endif /*FEATURE_NGBH_SUPPORT*/
#endif






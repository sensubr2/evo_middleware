typedef struct _AppmgrStubFlags
{
STATUS AppCatalog_Open_api_status;
STATUS DownloadManager_Download_api_status;
STATUS AppCatalog_AddSource_status;
STATUS AppCatalog_Create_status;

STATUS APPMGR_Internal_notifyClient_status;
ULONG APPMGR_Internal_notifyClient_reqid;
ApplicationInfo APPMGR_Internal_notifyClient_appinfo;
STATUS DownloadManager_Delete_status;
STATUS APIDavinci_GetInputResolution_status;
ULONG APIDavinci_GetInputResolution_res;
}APPMGR_STUBFLAGS;

void updateAppmgrStubFlags(APPMGR_STUBFLAGS flags);
STATUS testAppCatalogCallbackListener(ULONG event, void* payload);
STATUS testAppDownloadCallbackListener(ULONG event, void* payload);


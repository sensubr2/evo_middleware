typedef struct _stubFlags
{
bool SYSTEMUTIL_HDL_IsValidHandle;
APPMGR_Param_Bag* SYSTEMUTIL_HDL_LockHandle_param;
bool SYSTEMUTIL_HDL_LockHandle_status;
bool SYSTEMUTIL_HDL_UnlockHandle;
bool SYSTEMSTRING_Destroy;
bool SYSTEMUTIL_HDL_Destroy;
uint32_t SYSTEMUTIL_HDL_Create;
bool APIMalloc;
int APIMalloc_failCount;
bool SYSTEMSTRING_IsClonable_status;
bool SYSTEMSTRING_IsClonable_value;
bool SYSTEMSTRING_Clone;
bool IPCClient_SendSyncMsg;
uint32_t IPCUtil_DeserializeUint32[51];
uint32_t IPCUtil_DeserializeUint32_index;
uint8_t* IPCUtil_DeSerializeString;
bool APPMGR_ListAddApplication;
uint32_t APPMGR_ListAddApplication_handle;
STATUS APPMGR_ListUpdateApplication_status;
STATUS APPMGR_ListFindApplication_status;
ApplicationInfo *APPMGR_ListFindApplication_appInfo;
uint32_t APPMGR_ListFindApplication_handle;
bool APPMGR_ListRemoveApplication;
bool APPMGR_ListGetApplication;
bool APPMGR_ListGetAppHandles;
ApplicationInfo* APPMGR_ListGetApplication_appinfo;
uint32_t APPMGR_ListGetAppHandles_handlesCount;
ULONG APPMGR_ListGetAppHandles_handlesArr[50];
bool APPMGR_ListGetAppHandles_malloc;
bool AppInfo_Destroy;
bool AppInfo_Clone;
SYSTEM_STATUS SYSTEMSTRING_Create_status;
int SYSTEMSTRING_Create_fail_count;
uint8_t* IPCUtil_SerializeData_value;
uint16_t IPCUtil_SerializeData_len;
uint8_t IPCUtil_SerializeUint8_value;
uint8_t IPCUtil_DeserializeUint8;
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate_status;
SYSTEM_STATUS SYSTEMUTIL_DLIST_Create_status;
SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove_status;
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy_status;
SYSTEM_STATUS SYSTEMUTIL_DLIST_Append_status;
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate_status;
APPMGR_Client_ApplicationInfo *SYSTEMUTIL_DLIST_Find_info;
APPMGR_Client_ApplicationInfo *SYSTEMUTIL_DLIST_NodeGet_info;
SYSTEM_STATUS IPCClient_SendMsg_status;
uint32_t IPCUtil_SerializeUint32_index;
SYSTEM_STATUS SYSTEMUTIL_DLIST_Count_status;
uint32_t SYSTEMUTIL_DLIST_Count_result;
uint32_t* SYSTEMUTIL_DLIST_First_node;
uint32_t* SYSTEMUTIL_DLIST_Next_node;
/*new*/
STATUS AppInfo_Serialize_status;
UBYTE* AppInfo_Serialize_data;
ULONG AppInfo_Serialize_length;
uint16_t IPCUtil_DeserializeUint16[2];
STATUS AppInfo_DeSerialize_status;
ApplicationInfo *AppInfo_DeSerialize_appinfo;
/*new*/
}StubFlags;

void updateSubFlags(StubFlags flags);
uint32_t getU32SearializedValue(int index);


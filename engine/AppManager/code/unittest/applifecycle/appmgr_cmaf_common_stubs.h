typedef struct _CMAF_COMMON_STUB_FLAGS
{
uint32_t SYSTEMSTRING_GetByteLength[2];
SYSTEM_STATUS SYSTEMSTRING_GetByteLength_status[2];
uint8_t* SYSTEMSTRING_GetBytes[2];
SYSTEM_STATUS SYSTEMSTRING_GetBytes_status[2];
uint32_t SYSTEMSTRING_GetBytes_length[2];
ApplicationInfo *APPMGR_Internal_getCachedAppInfo_appInfo;
}CMAF_COMMON_STUB_FLAGS;

void updateCmafCommonStubFlags(CMAF_COMMON_STUB_FLAGS flags);


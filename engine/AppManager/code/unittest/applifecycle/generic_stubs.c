
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include "CUnit.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"
#include "systemstring.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"

#include "api_ieng.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "downloadmanager.h"
#include "applist.h"
#include "applifecycle_rpc_client.h"
#include "appmgr_client_internal.h"
#include "generic_stubs.h"

static StubFlags internalStubFlags;
static uint32_t internal_uint32_SerializedArr[60] = {0};
uint32_t mockDlistNode;

static IPCUTIL_CLIENT_HANDLE client_handle = 0xFFFF;
static int f_systemString_create_fail_count = 0;
static int f_uint16_count = 0;

uint32_t getU32SearializedValue(int ind)
{
	uint32_t val = internal_uint32_SerializedArr[ind];

	if(ind)
		internal_uint32_SerializedArr[ind] = 0;
	else
		internal_uint32_SerializedArr[ind] = OK+1;

	printf("getU32SearializedValue at index[%d] = [%d]\n",ind,val);
	return val;
}

void updateSubFlags(StubFlags flags)
{
	internalStubFlags = flags;
	f_systemString_create_fail_count = 0;
	f_uint16_count = 0;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_IsValidHandle(SYSTEMUTIL_HDL_Handle_t handle, bool *isValid)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	printf("SYSTEMUTIL_HDL_IsValidHandle: stub : %d\n",internalStubFlags.SYSTEMUTIL_HDL_IsValidHandle);
	*isValid = internalStubFlags.SYSTEMUTIL_HDL_IsValidHandle;
	if(*isValid == true)
	{
		status = SYSTEMUTIL_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_LockHandle(SYSTEMUTIL_HDL_Handle_t handle, void ** param)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	
	APPMGR_Param_Bag** bag = (APPMGR_Param_Bag**)param;
	* bag = internalStubFlags.SYSTEMUTIL_HDL_LockHandle_param;
	if(internalStubFlags.SYSTEMUTIL_HDL_LockHandle_status)
	{
		status = SYSTEMUTIL_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_UnlockHandle(SYSTEMUTIL_HDL_Handle_t handle)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	if(internalStubFlags.SYSTEMUTIL_HDL_UnlockHandle == true)
	{
		status = SYSTEMUTIL_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	if(internalStubFlags.SYSTEMSTRING_Destroy)
	{
		status = SYSTEMSTRING_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_Destroy(SYSTEMUTIL_HDL_Handle_t handle)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	if(internalStubFlags.SYSTEMUTIL_HDL_Destroy)
	{
		status = SYSTEMUTIL_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMUTIL_HDL_Create(SYSTEMUTIL_HDL_ClientID_t  clientID, void *param, SYSTEMUTIL_HDL_Handle_t *handle)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
	*handle = internalStubFlags.SYSTEMUTIL_HDL_Create;
	if(*handle > 0U)
	{
		status = SYSTEMUTIL_STATUS_OK;
	}
	return status;
}

void* APIMalloc(size_t size)
{
	if(internalStubFlags.APIMalloc == true || internalStubFlags.APIMalloc_failCount>0)
	{
		internalStubFlags.APIMalloc_failCount--;
		return malloc(size);
	}
	else
	{
		return NULL;
	}
}

void APIFree(void *ptr)
{
	free(ptr);
}

SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle property, bool *isValid)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	*isValid = internalStubFlags.SYSTEMSTRING_IsClonable_value;
	if(internalStubFlags.SYSTEMSTRING_IsClonable_status)
	{
		status = SYSTEMSTRING_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle from,SYSTEMSTRING_Handle *to)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	if(internalStubFlags.SYSTEMSTRING_Clone)
	{
		*to= from;
		status = SYSTEMSTRING_STATUS_OK;
	}
	return status;
}


SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encoded_string,
                                  uint8_t byte_length,
                                  SYSTEMSTRING_Encoding encoding,
                                  SYSTEMLANG_ISO639 language,
                                  bool clonable,
                                  SYSTEMSTRING_Handle *handle)
{
	SYSTEM_STATUS status = internalStubFlags.SYSTEMSTRING_Create_status;
	f_systemString_create_fail_count++;
	if(internalStubFlags.SYSTEMSTRING_Create_fail_count > 0 && 
		f_systemString_create_fail_count > internalStubFlags.SYSTEMSTRING_Create_fail_count)
	{
		status = SYSTEMSTRING_STATUS_FAILED;
	}
    return status;
}

SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *message, uint32_t in_size, uint32_t out_size)
{
	message->msg_id = malloc(sizeof(uint32_t));
	return OK;
}

SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *message, uint32_t value)
{
	printf("stub: IPCUtil_SerializeUint32: index[%d], value[%d]\n",internalStubFlags.IPCUtil_SerializeUint32_index,value);
	internal_uint32_SerializedArr[internalStubFlags.IPCUtil_SerializeUint32_index++] = value;
	return OK;
}

SYSTEM_STATUS IPCUtil_SerializeString(IPCUtil_Message *message, uint8_t *value)
{
	return OK;
}

SYSTEM_STATUS IPCClient_SendSyncMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *ipc_msg)
{
	SYSTEM_STATUS status = ERROR;
	if(internalStubFlags.IPCClient_SendSyncMsg == true)
	{
		status = OK;
	}

	return status;
}

const uint8_t * IPCUtil_GetOutBuffer(IPCUtil_Message* message)
{
	uint8_t out;
	return &out;
}

const uint8_t * IPCUtil_DeserializeUint32(const uint8_t *ptr, uint32_t *value)
{
	*value = internalStubFlags.IPCUtil_DeserializeUint32[internalStubFlags.IPCUtil_DeserializeUint32_index++];
	printf("\nstub:IPCUtil_DeserializeUint32:*value [%d]@[%d]\n",*value,internalStubFlags.IPCUtil_DeserializeUint32_index-1);
	return ptr;
}

const uint8_t *IPCUtil_DeSerializeString(const uint8_t *ptr, uint8_t *value)
{
	if(internalStubFlags.IPCUtil_DeSerializeString)
	{
		strcpy(value,internalStubFlags.IPCUtil_DeSerializeString);
	}
	return ptr;
}

SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *message)
{
	return OK;
}

SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *message, uint8_t *value, uint16_t len)
{
	printf("\nstub:IPCUtil_SerializeData:passed: value [%s], len [%d]\n",value,len);
	printf("\nstub:IPCUtil_SerializeData:expected: value [%s], len [%d]\n",internalStubFlags.IPCUtil_SerializeData_value,internalStubFlags.IPCUtil_SerializeData_len);
	CU_ASSERT_NSTRING_EQUAL(value, internalStubFlags.IPCUtil_SerializeData_value, len);
	CU_ASSERT_EQUAL(len, internalStubFlags.IPCUtil_SerializeData_len);
	return OK;
}	

SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *message, uint8_t value)
{
	printf("stub:IIPCUtil_SerializeUint8: value [%d]\n",value);
	CU_ASSERT_EQUAL(value, internalStubFlags.IPCUtil_SerializeUint8_value);
	return OK;
}

const uint8_t * IPCUtil_DeserializeUint8(const uint8_t *ptr, uint8_t *value)
{
	SYSTEM_STATUS status = ERROR;
	if(internalStubFlags.IPCUtil_DeserializeUint8 > 0)
	{
		status = OK;
		*value = internalStubFlags.IPCUtil_DeserializeUint8;
	}

	return status;
}


IPCUTIL_CLIENT_HANDLE getClientHandle()
{
	return client_handle;
}

int Cunit_applifecycle_storage_init_suite( void )
{
	printf("Cunit_applifecycle_storage_init_suite\n");

	return 0;
}

int Cunit_applifecycle_storage_clean_suite( void )
{
	printf("Cunit_applifecycle_storage_clean_suite\n");
	return 0;
}

STATUS APPMGR_ListGetAppHandles( ULONG *count, ULONG **appHandles )
{
	STATUS status = ERROR;
	ULONG i=0;
	if(internalStubFlags.APPMGR_ListGetAppHandles)
	{
		status = OK;
		*count = internalStubFlags.APPMGR_ListGetAppHandles_handlesCount;
		if(internalStubFlags.APPMGR_ListGetAppHandles_malloc)
		{
	            	*appHandles = malloc( (*count) * sizeof( ULONG ) );
			for(i=0;i<*count;i++)
			{
				(*appHandles)[i] = internalStubFlags.APPMGR_ListGetAppHandles_handlesArr[i];
				printf("APPMGR_ListGetAppHandles (*appHandles)[%d] = %d\n",i,(*appHandles)[i]);
			}
		}
		else
		{
			*appHandles = NULL;
		}
	}
	return status;
}

STATUS APPMGR_ListGetApplication( ULONG appHandle, ApplicationInfo **appInfo )
{
	STATUS status = ERROR;
	if(internalStubFlags.APPMGR_ListGetApplication)
	{
		status = OK;
		*appInfo = internalStubFlags.APPMGR_ListGetApplication_appinfo;
	}
	return status;
}

STATUS APPMGR_ListRemoveApplication( ULONG appHandle )
{
	STATUS status = ERROR;
	if(internalStubFlags.APPMGR_ListRemoveApplication)
	{
		status = OK;
	}
	return status;
}

STATUS APPMGR_ListAddApplication( ApplicationInfo *appInfo, ULONG *appHandle )
{
	STATUS status = ERROR;
	if(internalStubFlags.APPMGR_ListAddApplication)
	{
		status = OK;
		*appHandle = internalStubFlags.APPMGR_ListAddApplication_handle;
	}
	return status;
}

STATUS APPMGR_ListUpdateApplication( ApplicationInfo *appInfo, ULONG appHandle)
{
	return internalStubFlags.APPMGR_ListUpdateApplication_status;
}

STATUS APPMGR_ListFindApplication( ApplicationInfo *appInfo, ULONG *appHandle, ApplicationInfo **listAppInfo)
{
	*appHandle = internalStubFlags.APPMGR_ListFindApplication_handle;
	*listAppInfo = internalStubFlags.APPMGR_ListFindApplication_appInfo;
	
	return internalStubFlags.APPMGR_ListFindApplication_status;
}

STATUS AppInfo_Destroy(ApplicationInfo* appInfo)
{
	STATUS status = ERROR;
	if(internalStubFlags.AppInfo_Destroy)
	{
		status = OK;
	}
	return status;
}

STATUS AppInfo_Clone(ApplicationInfo* inAppInfo,ApplicationInfo** cloneAppInfo)
{
	STATUS status = ERROR;
	if(internalStubFlags.AppInfo_Clone)
	{
		*cloneAppInfo = inAppInfo;
		status = OK;
	}
	return status;
}

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Find(SYSTEMUTIL_DLIST_List_t list,
                                                  const void *key,
                                                  SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t match)
{
	SYSTEMUTIL_DLIST_ListNode_t node = NULL;
	int32_t matchValue = -1;
	matchValue = match(internalStubFlags.SYSTEMUTIL_DLIST_Find_info, key);
      	printf("stub: inside : SYSTEMUTIL_DLIST_Find : matchValue : %d\n",matchValue);
        if (0 == matchValue)
        {
        	printf("SYSTEMUTIL_DLIST_Find: returning mock.\n");
        	node = (SYSTEMUTIL_DLIST_ListNode_t)&mockDlistNode;
        }

	return node;
}

void *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t node)
{
    return internalStubFlags.SYSTEMUTIL_DLIST_NodeGet_info;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(
                        SYSTEMUTIL_CTX_Context * context,
                        SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                        SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return internalStubFlags.SYSTEMUTIL_CTX_ContextCreate_status;	
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Create(SYSTEMUTIL_DLIST_List_t * list,
                                      SYSTEMUTIL_CTX_Context ctx,
                                      SYSTEMUTIL_DLIST_Count_t max_count)
{
	return internalStubFlags.SYSTEMUTIL_DLIST_Create_status;	
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove(SYSTEMUTIL_DLIST_List_t list,
                                      SYSTEMUTIL_DLIST_ListNode_t del_node)
{
	return internalStubFlags.SYSTEMUTIL_DLIST_Remove_status;	
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t node)
{
	return internalStubFlags.SYSTEMUTIL_DLIST_NodeDestroy_status;	
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Append(SYSTEMUTIL_DLIST_List_t list,
                                      SYSTEMUTIL_DLIST_ListNode_t node)
{
	return internalStubFlags.SYSTEMUTIL_DLIST_Append_status;	
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t *node,
                                          SYSTEMUTIL_CTX_Context  ctx,
                                          void *data)
{
	return internalStubFlags.SYSTEMUTIL_DLIST_NodeCreate_status;	
}

APPTAG AppMgrGetExternalEngineTAG()
{
	return NULL;
}

STATUS APISendMsgToClient(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
	return OK;
}

SYSTEM_STATUS IPCClient_SendMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *ipc_msg)
{
	return internalStubFlags.IPCClient_SendMsg_status;
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Count(SYSTEMUTIL_DLIST_List_t  list,
                                     SYSTEMUTIL_DLIST_Count_t *result)
{
	if(result)
	{
		*result = (SYSTEMUTIL_DLIST_Count_t)internalStubFlags.SYSTEMUTIL_DLIST_Count_result;
	}

	return internalStubFlags.SYSTEMUTIL_DLIST_Count_status;
}

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list)
{
	return (SYSTEMUTIL_DLIST_ListNode_t)internalStubFlags.SYSTEMUTIL_DLIST_First_node;
}

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Next(SYSTEMUTIL_DLIST_List_t list,
                                                  SYSTEMUTIL_DLIST_ListNode_t node)
{
	return (SYSTEMUTIL_DLIST_ListNode_t)internalStubFlags.SYSTEMUTIL_DLIST_Next_node;
}

/*new*/
STATUS AppInfo_Serialize(ApplicationInfo* appInfo, UBYTE** data, ULONG* length)
{
	if(data !=NULL && length != NULL && internalStubFlags.AppInfo_Serialize_data != NULL)
	{
		*data = internalStubFlags.AppInfo_Serialize_data;
		*length = internalStubFlags.AppInfo_Serialize_length;
	}
	return internalStubFlags.AppInfo_Serialize_status;
}

SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *message, uint16_t value)
{
	return SYSTEM_STATUS_OK;
}

const uint8_t * IPCUtil_DeserializeUint16(const uint8_t *ptr, uint16_t *value)
{
	if(f_uint16_count > 1)
		f_uint16_count = 0;
	
	*value = internalStubFlags.IPCUtil_DeserializeUint16[f_uint16_count];
	f_uint16_count++;
	return ptr;
}

const uint8_t *IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, uint16_t len)
{
	return ptr;
}

STATUS AppInfo_DeSerialize(ApplicationInfo** appInfo, UBYTE* buffer, ULONG length)
{
	if(appInfo){
		*appInfo = internalStubFlags.AppInfo_DeSerialize_appinfo;
	}
	return internalStubFlags.AppInfo_DeSerialize_status;
}



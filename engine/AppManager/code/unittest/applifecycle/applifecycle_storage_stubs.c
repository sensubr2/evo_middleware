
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
#include "applifecycle_storage_stubs.h"

static STORAGE_STUB_FLAGS internalStubFlags;

void updateStorageStubFlags(STORAGE_STUB_FLAGS flags)
{
	internalStubFlags = flags;

}

SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t *byte_length)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	if(internalStubFlags.SYSTEMSTRING_GetByteLength){
		*byte_length = internalStubFlags.SYSTEMSTRING_GetByteLength;
		status = SYSTEMSTRING_STATUS_OK;
	}
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,SYSTEMSTRING_Encoding encoding,uint32_t buffer_size,uint32_t *string_length,uint8_t *buffer)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	printf("SYSTEMSTRING_GetBytes, internalStubFlags.SYSTEMSTRING_GetBytes [%s]\n",internalStubFlags.SYSTEMSTRING_GetBytes);
	if(internalStubFlags.SYSTEMSTRING_GetBytes != NULL && buffer != NULL && string_length != NULL)
	{
		printf("copying strings.....");
		strcpy(buffer,internalStubFlags.SYSTEMSTRING_GetBytes);
		printf("SYSTEMSTRING_GetBytes, buffer [%s]\n",buffer);
		*string_length = strlen(internalStubFlags.SYSTEMSTRING_GetBytes);
		status = SYSTEMSTRING_STATUS_OK;
	}

	return status;
}

void APPMGR_ListSetLastErrorCode (STATUS status)
{
}

STATUS APPMGR_ListGetLastErrorCode()
{
	return OK;
}

void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
{
}


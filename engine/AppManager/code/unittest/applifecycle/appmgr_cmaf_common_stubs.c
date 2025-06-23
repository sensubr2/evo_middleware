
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
#include "appmgr_cmaf_common_stubs.h"

static CMAF_COMMON_STUB_FLAGS internalStubFlags;


void updateCmafCommonStubFlags(CMAF_COMMON_STUB_FLAGS flags)
{
	internalStubFlags = flags;

}

SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t *byte_length)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	ULONG index = 0;
	
	printf("mock SYSTEMSTRING_GetByteLength handle [%u]\n",handle);
	if(NULL != handle)
	{
		index = *((ULONG*)handle);
		printf("mock SYSTEMSTRING_GetByteLength index : [%u]\n",index);
		*byte_length = internalStubFlags.SYSTEMSTRING_GetByteLength[index];
		status = internalStubFlags.SYSTEMSTRING_GetByteLength_status[index];
	}
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,SYSTEMSTRING_Encoding encoding,uint32_t buffer_size,uint32_t *string_length,uint8_t *buffer)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	ULONG index = 0;

	printf("mock SYSTEMSTRING_GetBytes handle [%u]\n",handle);
	if(handle != NULL)
	{
		index = *((ULONG*)handle);
		printf("mock SYSTEMSTRING_GetBytes index : [%u]\n",index);
		printf("SYSTEMSTRING_GetBytes, internalStubFlags.SYSTEMSTRING_GetBytes [%s]\n",internalStubFlags.SYSTEMSTRING_GetBytes[index]);
		if(internalStubFlags.SYSTEMSTRING_GetBytes[index] != NULL && buffer != NULL)
		{
			printf("copying strings.....");
			strcpy(buffer,internalStubFlags.SYSTEMSTRING_GetBytes[index]);
			printf("SYSTEMSTRING_GetBytes, buffer [%s]\n",buffer);
		}

		if(string_length != NULL)
		{
			*string_length = internalStubFlags.SYSTEMSTRING_GetBytes_length[index];
		}

		status = internalStubFlags.SYSTEMSTRING_GetBytes_status[index];
	}
	return status;
}

ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)
{
	return internalStubFlags.APPMGR_Internal_getCachedAppInfo_appInfo;
}



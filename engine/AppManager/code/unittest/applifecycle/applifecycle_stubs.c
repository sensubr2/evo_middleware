
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include <stdarg.h>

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

#include "system_common.h"
#include "systemutil_common.h"
#include "cmcf_utility.h"
#include "systemutil_ctx.h"

#ifdef FEATURE_MULTI_PROC_SYSTEM
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#endif

#define EPGE_ERROR_DBG(x)    printf("\n APPMGR LIST STUB :: "); printf x; printf("\n")
#define EPGE_DBG(x)    printf("\n APPMGR LIST STUB :: "); printf x; printf("\n")


extern uint8_t generate_error;

static ULONG generateHandle(ULONG input, ULONG baseHash);


ULONG fApplicationTag = 0;
#ifdef FEATURE_MULTI_PROC_SYSTEM
typedef struct IPCUtil_Int_Message_t
{
    uint32_t    *msg_id;
    uint8_t     *in_buff;
    uint32_t    filled_byte;
    uint8_t     *out_buff;
    uint32_t    out_size;
    uint32_t    max_size;
} IPCUtil_Int_Message;
#endif

struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];

void APPMGRHideComplete(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{

}
void* APPMGR_Internal_GetClientTag(void)
{
    return &fApplicationTag;
}


STATUS APPMGRApplicationFinished (BOOLEAN exitAllInteractive)
{
    if( generate_error == 0 )
        return ERROR;
    return OK;
}

UBYTE *APPMGRStrDup (UBYTE *src)
{
    UBYTE *ret = NULL;

    if (src != NULL)
    {
        ret = malloc(strlen((char *)src)+1);
        if (ret != NULL)
        {
            strcpy ((char *)ret,(char *)src);
        }
    }
    
    return ret;
}


STATUS APPMGRMUTEX_Lock(void)
{
	
}
STATUS APPMGRMUTEX_UnLock(void)
{
}
STATUS APPMGRStopEngine(UBYTE *url)
{
    return OK;
}

STATUS AppMgr_TerminateDavinciClient ( LONG handle, BOOLEAN isAbort )
{
    return OK;
}

STATUS AppMgr_Internal_SetSystemInputResolution ( USHORT resolution )
{
    return OK;
}

STATUS AppMgr_Internal_GetSystemInputResolution ( USHORT *resolution )
{
    return OK;
}

SYSTEM_STATUS CMCF_UTILITY_CheckForNULLPointers(uint8_t parameter_count, ...)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void         *ptr = NULL;
    uint8_t       parameter_index;

    va_list arguments;
    va_start (arguments, parameter_count);

    for(parameter_index = 0U; parameter_index < parameter_count; parameter_index++)
    {
        ptr = va_arg(arguments, void *);
        if(ptr == NULL)
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }
    }

    va_end(arguments);

    return status;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        void* pmutex,
                        void* attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
    return SYSTEMUTIL_STATUS_OK;
}

/*essential*/
void* APIMalloc( size_t size)
{
	void *ptr = NULL;
    if(generate_error == 5)
        return NULL;
	
	ptr = malloc(size);
	return ptr;
}

void APIFree(void *ptr)
{
	free(ptr);
}

STATUS APPMGR_Internal_Push(APP_STACK_ENTRY *stack_entry)
{
    return OK;
}

USHORT APPMGR_Internal_GetAppStackDepth( void )
{
    return 2;
}

void APPMGR_Internal_Pop()
{
    
}

APP_STACK_ENTRY *APPMGR_Internal_Peek( void )
{
    APP_STACK_ENTRY *stackEntry = NULL;

    if(generate_error == 1 )
    return NULL;
    stackEntry = (APP_STACK_ENTRY *)malloc( sizeof( APP_STACK_ENTRY ) );
    stackEntry->appHandle = 3;
    
    return stackEntry;
}

STATUS APPMGRDetermineContentType (_in_ UBYTE *url,_in_ UBYTE *data,_out_ APPMGR_CONTENT_TYPE *contentType)
{
    if(generate_error == 6)
        return ERROR;
    if(generate_error == 4)
        *contentType = APPMGR_CONTENT_TYPE_HTML;
    return OK;
}


STATUS APPMGR_Internal_SetApplicationLaunchInfo(APPMGR_APPLICATION_LAUNCH_INFO *app_launch_info)
{
    return OK;
}

ULONG APPMGR_Internal_CLIENT_GetIPCClientHandle( void )
{
    return 0;
}


BOOLEAN APPMGRSpaceOnApplicationStack(void)
{
    if(generate_error == 3)
        return FALSE;

    return TRUE;
}

STATUS AppInfo_GenerateHandle(ApplicationInfo* appInfo, ULONG* handle)
{
	STATUS status = ERROR;

	if( NULL == appInfo || NULL == handle)
	{
		EPGE_ERROR_DBG(("Invalid param(s). [%x,%x]",appInfo,handle));
	}
	else
	{
		*handle = generateHandle(appInfo->appID, generateHandle(appInfo->providerID, 0U));
		status  = OK;
		EPGE_DBG(("app handle for [%x.%x] = [%x]",appInfo->providerID,appInfo->appID,*handle));
	}
	
	return status;
}

static ULONG generateHandle(ULONG input, ULONG baseHash)
{
	register UBYTE cVal = '0';
	register ULONG hash_value = baseHash;
	const ULONG BASE_VALUE = 16U;

	while(input) {
		cVal = (UBYTE)input%BASE_VALUE;
		if(cVal <= 9U){
			cVal+='0';
		}else{
			cVal = '`' + (cVal-9U);
		}

		input = input/BASE_VALUE;
		hash_value = hash_value * 31U + cVal;
	}

	return hash_value;
}

void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
{
    return;
}

STATUS APPMGR_Internal_AppGetRuntimeInfo(ULONG appHandle, APPMGR_ApplicationRuntimeInfo* appRuntimeInfo)
{
    return OK;
}


STATUS APPMGRPostSelfEvent(ULONG event, void *payload, USHORT payload_length)
{
    return OK;
}

#ifdef FEATURE_MULTI_PROC_SYSTEM

SYSTEM_STATUS IPCClient_SendMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *ipc_msg)
{
    if( generate_error == 0 )
    {
        return 0x30000;
    }
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *message, uint32_t in_size, uint32_t out_size)
{
    message->msg_id = (uint32_t *)malloc( sizeof( uint32_t) );
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *msg, uint32_t value)
{
    return SYSTEM_STATUS_OK;
}
SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *msg, uint16_t value)
{
    return SYSTEM_STATUS_OK;
}
SYSTEM_STATUS IPCUtil_SerializeString(IPCUtil_Message *msg, uint8_t *value)
{
    return SYSTEM_STATUS_OK;
}

STATUS APISendMsgToStartUpProc(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
	if(generate_error == 7 )
	    return FALSE;
    else if( *(msg->msg_id) == APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE)
    	return TRUE;
    else
        return OK;
}

const uint8_t *IPCUtil_GetOutBuffer(IPCUtil_Message* message)
{
	uint8_t out;
	return &out;
}

const uint8_t * IPCUtil_DeserializeUint32(const uint8_t *ptr, uint32_t *value)
{
	uint8_t out;
    if( generate_error == 1 )
    {
        *value = -1;
        
    }
    else
    {
        *value = 0;
    }
    
    //*value = 0;
	return &out;
}

STATUS APISendMsgToClient(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    if( generate_error == 0 )
    {
        return ERROR;
    }
    return OK;
}

const uint8_t * IPCUtil_DeserializeUint16(const uint8_t *ptr, uint16_t *value)
{
    if( generate_error == 1)
        *value = 2;
    else
        *value = 0;
    return (ptr + sizeof( uint16_t) );
}

SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *msg)
{
    return OK;
}
#endif /* FEATURE_MULTI_PROC_SYSTEM */
/*  EOF */

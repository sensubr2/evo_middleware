#include "stubs.h"
#include <inttypes.h>
#include <stddef.h>
#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>
#include <xegl.h>
#include "cmmapper.h"
#include "system_common.h"
#include <ucos.h> /*ULONG*/

#include "davinciapi.h"/*int32_t*/
#include "type.h"
#include "apitype.h" 
#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"
#include "system_common.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_msg_id.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_server_client_manager.h"
#include "davinciapi_type.h"

BOOLEAN succ_flag = 0; 

typedef unsigned int WINDOW_MANAGER_CLIENT_ID;

#define IPC_REQUEST             0x01
#define IPC_RESPONSE            0x02
#define IPC_NOTIFICATION        0x04

#define BYTE_SHIFT_FOR_CLIENT_VERSION       (sizeof(uint32_t))
#define BYTE_SHIFT_FOR_CONTEXT_ID           (BYTE_SHIFT_FOR_CLIENT_VERSION + sizeof(uint32_t))
#define BYTE_SHIFT_FOR_CALLER_THREAD_ID     (BYTE_SHIFT_FOR_CONTEXT_ID + sizeof(uint8_t))

#define MSG_ID_SIZE                     (sizeof(uint32_t))
#define MSG_CLIENT_VERSION_SIZE         (sizeof(uint32_t))
#define MSG_CONTEXT_SIZE                (sizeof(uint8_t))
#define MSG_CALLING_THREAD_SIZE         (sizeof(uint32_t))
#define EXTRA_MSG_SIZE                  (MSG_ID_SIZE + MSG_CLIENT_VERSION_SIZE+ MSG_CONTEXT_SIZE+MSG_CALLING_THREAD_SIZE)

typedef struct IPCUtil_Int_Message_t
{
    uint32_t    *msg_id;
    uint8_t     *in_buff;
    uint32_t    filled_byte;
    uint8_t     *out_buff;
    uint32_t    out_size;
    uint32_t    max_size;
} IPCUtil_Int_Message;

WINDOW_MANAGER_CLIENT_ID LGClientID;

const uint8_t *IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, uint16_t len)
{
    memcpy(value, ptr, len);
    return (ptr+len);
}

SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *message, uint32_t value)
{
	return 0;
}

int32_t IPCUtil_SerializeData(IPCUtil_Message *message, uint8_t *value, uint16_t len)
{
	if(*(message->msg_id) == GFX_IPC_MSG_ID_CREATE_PLANE)
	{
		GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *output = (GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *)value;
		if(output->status == 0)
			succ_flag = TRUE;
		else
			succ_flag = FALSE;
	}
	
	if(*(message->msg_id) == GFX_IPC_MSG_ID_DESTROY_PLANE)
	{
		GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN *output = (GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN *)value;
		if(output->status == 0)
			succ_flag = TRUE;
		else
			succ_flag = FALSE;
	}

	if(*(message->msg_id) == GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY)
	{
		GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN *output = (GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN *)value;
		if(output->status == 0)
			succ_flag = TRUE;
		else
			succ_flag = FALSE;
	}
	return 0;
}

SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *message, uint32_t in_size, uint32_t out_size)
{
    uint8_t *ptr;
    SYSTEM_STATUS status = 0;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    if (!msg)
    {
        status = 1;
        goto Exit;
    }

    memset((void *)msg, 0, sizeof(IPCUtil_Message));

    /* We need to allocate a few extra bytes of memory.
     * in_size          for input parameters
     * out_size         for output parameters
     * sizeof(uint32_t) for msg_id
     * sizeof(uint32_t) for client version
     * sizeof(uint8_t)  for sender's context
     */
    ptr = (uint8_t *)malloc(32 + in_size + out_size);
    if (ptr != NULL)
    {
        msg->msg_id = (uint32_t *)ptr;
        msg->max_size = in_size;
        if (in_size)
            msg->in_buff = (uint8_t *)(ptr + 32);

        msg->out_size = out_size;
        if (out_size)
            msg->out_buff = (uint8_t *)(ptr + 32 + in_size);
    }
    else
    {
        status = 1;
    }

    /* when allocated, the size always starts out at 0 */
    msg->filled_byte = 0u;

Exit:
    return status;
}
  
SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *message)
{
    SYSTEM_STATUS status = 0;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;

        if (!msg)
        return -1;

    if (msg->msg_id)
    {
        free(msg->msg_id);
    }
   return status;
}

int32_t serializeOutput(GfxIPCMessageID msgID, IPCUtil_Message *msg, void *outputStructure, int32_t outputSize)
{
	int32_t status;
	switch (msgID) 
	{
		case GFX_IPC_MSG_ID_CREATE_PLANE:
		{
			GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *output = (GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *)outputStructure;
			status = output->status;
			break;
		}
		case GFX_IPC_MSG_ID_DESTROY_PLANE:
		{
			GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN *output = (GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN *)outputStructure;
			status = output->status;
			break;
		}
		case GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY:
		{
			GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN *output = (GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN *)outputStructure;
			status = output->status;
			break;
		}

		default :
			break;
	}

    return status;
}

int32_t GFXIPCServer_allocate(int32_t clientID, int32_t size, uint32_t *regionIDoutput, DeviceInstance *deviceInstanceoutput)
{
return 0;
}

int32_t GFXIPCServer_free(int32_t clientID, uint32_t regionID)
{
return 0;
}
int32_t GFXIPCServer_createContext(int32_t clientID, ServerGraphicsContextParams *params, GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN *output)
{
	return 0;
}

int32_t GFXIPCServer_destroyContext(int32_t clientID, uint32_t regionID) 
{
	return 0;
}

int32_t GFXIPCServer_blit(int32_t clientID, BlitterOp *blitterOpArray, int32_t numops)
{
	return 0;
}

void daVinciHEAP_free(void *p)
{
    free (p);
}
void *daVinciHEAP_allocate(int size, int user)
{   
	long *mem;
    mem=(long*)malloc(size);
	return mem;
}

int32_t daVinci2D_OnscreenLock(uint16_t timeout)
{
	return ERR_DAVINCI_OK;
}
int32_t daVinci2D_OnscreenUnLock(void)
{
	return ERR_DAVINCI_OK;
}

void CDI_Update_DirtyRect(DavinciRect rect)
{

}

int32_t DavinciPlane_Create(DavinciPlaneParams *planeParams, void **planeID)
{
	return ERR_DAVINCI_OK;
}

int32_t DavinciPlane_Destroy(void *planeID)
{
	return ERR_DAVINCI_OK;
}

int32_t DavinciPlane_SetVisibility(void *planeID, BOOLEAN visibility)
{
	return ERR_DAVINCI_OK;
}

int32_t daVinciGLOB_Lock( WINDOW_MANAGER_CLIENT_ID id )
{
    return ERR_DAVINCI_OK;
}

int32_t daVinciGLOB_Unlock( void )
{
	return ERR_DAVINCI_OK;
}

STATUS APIClientSelfDestroy(IPC_CONNECTED_CLIENT *client)
{
	return 0;
}

STATUS APIRegisterInterfaceWithIPCServer(MW_INTERFACE_INFO *intf_info)
{
	return 0;
}

void * xeglGetProcAddress(const char * name)
{
	return NULL;
}

int32_t cdi_refreshLock(uint16_t timeout)
{
    return ERR_DAVINCI_OK;;
}

int32_t cdi_refreshUnLock( void)
{
   return ERR_DAVINCI_OK;;
}

void surface_setOnscreenDirtyStatus(BOOLEAN dirty)
{
}

STATUS createIPCConnectionForThisClient(int32_t key, GFXIPCServerConnectionNode *connection)
{
	  return ERR_DAVINCI_OK;
}
void destroyTLServer(GFXIPCServerConnectionNode *connection)
{
}

EGLDisplay eglGetDisplay(EGLNativeDisplayType display_id)
{
	return	EGL_DEFAULT_DISPLAY;
}

EGLBoolean eglInitialize(EGLDisplay dpy, EGLint *major, EGLint *minor)
{
	return 1;
}
EGLBoolean eglTerminate(EGLDisplay dpy)
{
	return 1;
}

EGLBoolean xeglInitialise(void)
{
	return 1;
}

void xeglTerminate(void)
{

}
EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx)
{
	return 1;
}

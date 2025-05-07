#include "stubs.h"
#include <inttypes.h>
#include <stddef.h>

#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>
#include <xegl.h>
#include "cmmapper.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_plane_xegl_stream.h" /* for function pointers */ 
#include "gfx_ipc_client.h"

ClientPlane *plane;

GFX_allocate pf_allocate(int32_t clientID)
{
	return malloc;
}

GFX_free pf_free(int32_t clientID)
{
	return free;
}

int32_t sendSyncMsgToServer(int32_t clientID, GfxIPCMessageID msgID, uint8_t *inputStructure, int32_t inputSize, uint8_t *outputStructure, int32_t outputSize)
{
	return 0;
}

GFXClient *getGFXClientNode(int clientID)
{
	static GFXClient client =  { 0 };
	if(clientID == 0)
		return NULL;
	else
	{
		client.pf_allocate = malloc;//pf_allocate;
		client.pf_free = free;//pf_free;
		return &client;
	}
}

int32_t GFXClient_authenticateClient(int32_t clientID)
{
	if(clientID == 0)
		return CLIENT_ERROR_BAD_PARAM;
	else
		return CLIENT_ERROR_OK;
}

int32_t GFXClient_AddToPlaneList(int32_t clientID, ClientPlane *newPlane)
{
	plane = newPlane; 
	return 0;
}

ClientPlane* GFXClient_detachFromPlaneList(int32_t clientID, void *planeHandle)
{
	//ClientPlane plane;

	if(clientID == 0)
		return NULL;
	else
	{
		plane->type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;
		return plane;
	}

}

int32_t planeCreate_XEGLStream(GFXPlaneParams *inputPlaneParams, GFXPlaneDescription *outputPlaneDescription, GFX_IPC_FN_TYPE_CREATE_PLANE *input, ClientPlane *plane)
{
	return CLIENT_ERROR_OK;
}

int32_t planeDestroy_XEGLStream(ClientPlane *plane)
{
	return CLIENT_ERROR_OK;
}
/* ******************************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_client_mgmt.h
*  Description     : Graphics client management functions Prototypes in multi-process environment. 
*  Assumption    :   
*  Author           : Janakiram
*  Module/Component: Graphics
*  Date            : 27-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_CLIENT_MGMT_H
#define GFX_IPC_CLIENT_MGMT_H


typedef struct
{
    BlitterOp blitterOp[MAX_SIZE_CLIENT_BLITTER_OP_LIST];
    int32_t numberOfOp;
}BlitterOpList;

typedef enum 

{
    GFX_REGION_TYPE_CONTIG_MEMOYRY = 1,
    GFX_REGION_TYPE_CONTEXT = 2
}GFX_REGION_TYPE;

/* clientContext shall be ignored if type is not CONTEXT */
typedef struct
{
    int32_t width, height;
    int32_t stride, bytesPerPixel; 
    CLIENT_PIXEL_FORMAT pixelFormat; 
}ClientGraphicsContext;

typedef struct CMRegion_
{
    GFX_REGION_TYPE type; 
    uint32_t regionID;
    DeviceInstance deviceInstance; 
    void *pointerStart;
    int32_t length; /* in bytes */
    void *pointerEnd; /* pointer to the last byte  - to quickly identify the region */
    int mapperFD;
    union
    {
        ClientGraphicsContext gc; 
    }data;
    struct CMRegion_ *next;
}ClientCMRegion;


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
typedef struct  _streamInfo__
{
    XEGLCrossProcessID xeglCrossProcessID;
    EGLSurface eglSurface;
    XEGLStream xeglStream;
    EGLDisplay eglDisplay;
    int32_t width_created, height_created; 
    int32_t width_requested, height_requested;
}ClientStreamInfo;

typedef struct ClientPlane__
{
    void *handle;
    GFX_PLANE_TYPE type; 
    union
    {
        ClientStreamInfo stream; 
    }u;
    struct ClientPlane__ *next;
}ClientPlane;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

typedef struct _ClientIPCConnection__
{
    IPCUTIL_CLIENT_HANDLE connectionHandle; 
    int32_t clientID; /* owner of this region */
    ClientCMRegion *region; /* List of regions owned by this client, including 2D GFX context */
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    ClientPlane *plane; /* List of all planes owned by this client - XEGLStreamPlanes for now */
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
    BlitterOpList clientBlitterOpList;
    GFX_allocate pf_allocate;
    GFX_free pf_free;
    uint32_t IPCTLClientHandle;
    uint8_t name[GFX_IPC_CONNECTION_NAME_SIZE];
	uint16_t maxBatchBlitSize;
    struct _ClientIPCConnection__ *next;
}GFXClient;

int32_t GFXClient_authenticateClient(int32_t clientID);
IPCUTIL_CLIENT_HANDLE GFXClient_getClientIPCConnectionHandle(int32_t clientID);
int32_t createGFXClientNode(IPCUTIL_CLIENT_HANDLE clientHandle, GraphicsClientParams *inputClientParams, int32_t clientID, uint32_t blitterClientHandle,uint8_t *name);
int32_t GFXClient_destroyGFXClientNode(GFXClient *connection);
GFXClient *getGFXClientNode(int clientID); /* TO BE USED ONLY BY DESTROY CLIENT API */

int32_t GFXClient_attachRegion(int32_t clientID, ClientCMRegion *newRegion);
ClientCMRegion * GFXClient_detachRegion(int32_t clientID, void *pointerStart);


BlitterOpList* getBlitterOpList(int32_t clientID);
int32_t addBlitterOp(int32_t clientID, BlitterOp *blitterOp);


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
int32_t GFXClient_AddToPlaneList(int32_t clientID, ClientPlane *newPlane);
ClientPlane* GFXClient_detachFromPlaneList(int32_t clientID, void *planeHandle);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


#endif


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
*  File Name       : gfx_ipc_types.h
*  Description     : GFX IPC Types used for serialization and Deserialization of Data to IPC.
*  Assumption    :   
*  Author           : Shailesh Alva 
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
/* This file to be included by  both CLIENT and SERVER */

/* Types for the following methods are available 

createClient()
destroyClient()
allocate()
free()
createContext()
destroyContext()
blit()

*/

/* Dependent headers - 
gfx_clientapi.h
*/
#ifndef GFX_IPC_TYPES_H
#define GFX_IPC_TYPES_H
    typedef struct 
    {
        int32_t clientHandle; /* Graphics client handle - same as clientID  */
        IPC_ComponentVersion instanceVersion; 
        IPCUTIL_CLIENT_HANDLE IPCClientHandle;
    }GFX_IPC_FN_TYPE_GET_CLIENTID;
    
    typedef struct 
    {
        int32_t status;
        int32_t clientID;
    }GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN;
    
    typedef struct
    {
        int32_t ipc_handle;
        int32_t clientID;
    }GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE;
    
    typedef struct
    {
        void *planeHandle;
        int32_t clientID;
    }GFX_IPC_FN_TYPE_CREATE_WINDOW;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN;

    typedef struct
    {
        int32_t clientID;
    }GFX_IPC_FN_TYPE_DESTROY_WINDOW;

    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN;

    typedef enum
    {
        WINDOW_VISIBILITY_HIDE = 0,
        WINDOW_VISIBILITY_SHOW = 1
    }WINDOW_VISIBILITY;
    
    typedef struct
    {
        WINDOW_VISIBILITY visibility;
        int32_t clientID;
    }GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY;
    
    typedef enum
    {
        GFX_IPC_KEY_EVENT_PRESS,
        GFX_IPC_KEY_EVENT_RELEASE,
        GFX_IPC_KEY_EVENT_REPEAT,
        GFX_IPC_KEY_EVENT_MAX
    }GFX_IPC_KEY_EVENT_TYPE;
    
    typedef enum
    {
        GFX_IPC_EVENT_FP_KEY,
        GFX_IPC_EVENT_IR_KEY,
        GFX_IPC_EVENT_MAX,
    }GFX_IPC_EVENT_TYPE;
    
    typedef struct
    {
        GFX_IPC_KEY_EVENT_TYPE type;
        uint32_t key_code;
    }GFX_IPC_KEY_EVENT;
    
    typedef struct
    {
        GFX_IPC_EVENT_TYPE type;
        union {
            GFX_IPC_KEY_EVENT key;
        }e;
    }GFX_IPC_WINDOW_EVENT;
    
    
    typedef struct
    {
        int32_t clientID;
        int32_t size;
    }GFX_IPC_FN_TYPE_ALLOCATE;
    
    typedef struct
    {
        int32_t status;
        uint32_t regionID;
        DeviceInstance cmdDeviceInstance; /* Defined by CDI */
    }GFX_IPC_FN_TYPE_ALLOCATE_RETURN;
    
    typedef struct 
    {
        int32_t clientID;
        uint32_t regionID;
    }GFX_IPC_FN_TYPE_FREE_CONTIG_MEM;
    
    typedef struct
    {
        int32_t status;
    
    }GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN;
    
    typedef struct 
    {
        int32_t clientID;
        GFXArea area;
        int32_t zOrder; /* Relative Z-order - Ignored for SCTV */
        CLIENT_PIXEL_FORMAT preferredPixelFormat; /* Bitmask of PIXEL_FORMATs */
    }GFX_IPC_FN_TYPE_CEATE_CONTEXT;

    typedef struct
    {
        int32_t clientID;
        int32_t skipxEGLStreamDeviceInit;
    }GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN;

    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN_RETURN;

    typedef struct
    {
        int32_t clientID;
        int32_t skipDeviceCloseType;  /* Refer GFX_CDI_DEVICES_SKIP_CLOSE_TYPE */
    }GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE;

    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE_RETURN;

    typedef struct 
    {
        int32_t status;
        int32_t width; 
        int32_t height;
        int32_t stride;
        CLIENT_PIXEL_FORMAT pixelFormat;
        int32_t bytesPerPixel; /* redundant memeber - conciouly used */
        uint32_t regionID;
        DeviceInstance deviceInstance; /* Defined by CDI */
        int32_t size;
    }GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_DESTROY_CONTEXT_RETURN;
    
    /*****************/
    typedef struct
    {
        int32_t clientID; 
    }GFX_IPC_FN_TYPE_REFRESH_LOCK;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_REFRESH_LOCK_RETURN;
    
    /**************************/
    typedef struct
    {
        int32_t clientID; 
    }GFX_IPC_FN_TYPE_FREEZE_OSD;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_FREEZE_OSD_RETURN;
    
    /*********************************/
    
    typedef struct
    {
        int32_t clientID;
        GFXArea updatedArea;
    }GFX_IPC_FN_TYPE_REFRESH_UNLOCK;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_REFRESH_UNLOCK_RETURN;
    
    /************************************/
    
    
    typedef struct
    {
        int32_t clientID;
        GFXArea updatedArea;
    }GFX_IPC_FN_TYPE_UNFREEZE_OSD;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_UNFREEZE_OSD_RETURN;
    
    typedef struct
    {
        int32_t clientID;
        int32_t numOps; /* Minimum of 1 */
    }GFX_IPC_FN_TYPE_BLIT;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_BLIT_RETURN; 
    
    typedef struct
    {
        int32_t clientID;
        GFXArea updatedArea;
    }GFX_IPC_FN_TYPE_INVALIDATE;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_INVALIDATE_RETURN;
    
    typedef struct
    {
        int32_t clientID;
        GFXArea outputVideoWindowArea;
    }GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_RETURN;
    
    typedef struct
    {
        int32_t clientID;
        uint8_t  isVideoPlaneEnabled;
    }GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS;
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_REFRESH_TRIGGER_RETURN;
    typedef struct
    {
        int32_t clientID;
    }GFX_IPC_FN_TYPE_REFRESH_TRIGGER;
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_HDOSD_FLIP_RETURN;
    typedef struct
    {
        int32_t clientID;
        uint8_t enable;
    }GFX_IPC_FN_TYPE_HDOSD_FLIP;
    #ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    typedef struct 
    {
        XEGLCrossProcessID xeglStreamCrossProcessID;
        GFXArea area;  
        GFXArea inputWindow, outputWindow; /* for future use */
        int32_t zOrder; 
        CLIENT_PIXEL_FORMAT preferredPixelFormat; /* Bitmask of PIXEL_FORMATs - for future use */
    }GFX_IPC_FN_TYPE_CREATE_PLANE_INPUT; 
    
    typedef struct
    {
        int32_t reserved; /* No specific stuff to be returned for now */ 
    }GFX_IPC_FN_TYPE_CREATE_PLANE_OUTPUT; 
    
    typedef struct 
    {
        int32_t clientID;
        GFX_PLANE_TYPE planeType; 
        union
        {
            GFX_IPC_FN_TYPE_CREATE_PLANE_INPUT xeglStream;
        }u;
    }GFX_IPC_FN_TYPE_CREATE_PLANE;
    
    typedef struct 
    {
        int32_t status;
        void *planeHandle;
        GFX_PLANE_TYPE planeType; 
        union
        {
            GFX_IPC_FN_TYPE_CREATE_PLANE_OUTPUT xeglPlaneParams;
        }u;
    }GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN;
    
    typedef struct
    {
        int32_t clientID;
        void *planeHandle; 
    }GFX_IPC_FN_TYPE_DESTROY_PLANE;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN;
    
    typedef enum
    {
        PLANE_VISIBILITY_HIDE = 0,
        PLANE_VISIBILITY_SHOW = 1
    }PLANE_VISIBILITY;
    
    typedef struct
    {
        int32_t clientID;
        void *planeHandle; 
        PLANE_VISIBILITY visibility; 
    }GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY;
    
    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN;
    #endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    typedef struct
    {
        int32_t clientID;
        int32_t resolution;
    }GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION;

    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN;

    typedef struct
    {
        int32_t clientID;
    }GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION;

    typedef struct
    {
        int32_t resolution;
    }GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN;
    typedef struct
    {
        int32_t clientID;
    }GFX_IPC_FN_TYPE_DESTROY_CLIENT;

    typedef struct
    {
        int32_t status;
    }GFX_IPC_FN_TYPE_DESTROY_CLIENT_RETURN;

#endif


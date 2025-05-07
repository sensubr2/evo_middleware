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
*  File Name       : gfx_clientapi.h
*  Description     : Graphics Services interface for clients in multi-process environment.
*  Assumption     :
*  Author           : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 26-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_CLIENTAPI_H_INCLUDED
#define GFX_CLIENTAPI_H_INCLUDED

#ifdef __cplusplus
    extern "C" {
#endif

/**************Enable this for Graphics Client Debug Prints **********************************************/

//#define GFX_CLIENT_DEBUG

/*********************************************/


/************* Return Types *********************/
typedef enum
{
    CLIENT_ERROR_OK = 0,
    CLIENT_ERROR_UNKNOWN,
    CLIENT_ERROR_BAD_PARAM,
    CLIENT_ERROR_NOT_CONNECTED,
    CLIENT_ERROR_TOO_MANY_CLIENTS,
    CLIENT_ERROR_ACCESS_VIOLATION,
    CLIENT_ERROR_DOES_NOT_EXIST,
    CLIENT_ERROR_OUT_OF_MEMORY,
    CLIENT_ERROR_UNIMPLEMENTED,
}CLIENT_STATUS;

typedef enum
{
    CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED = 2,
    CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT = 15
}CLIENT_PIXEL_FORMAT;

typedef struct
{
    int16_t x, y; /* position of top-left corner */
    uint16_t width, height;
}GFXArea;

typedef struct _GraphicsContext_
{
    int32_t clientID;
    void *frameBufferPointer;
    int32_t width, height, stride, bytesPerPixel;
    CLIENT_PIXEL_FORMAT pixelFormat;
}GraphicsContext;

typedef struct
{
    GFXArea area;
    int32_t zOrder; /* Relative Z-order - Ignored for SCTV */
    CLIENT_PIXEL_FORMAT preferredPixelFormat; /* Bitmask of PIXEL_FORMATs */
}GraphicsContextParams;

/** Data-types for Blitter Operations
* Below are the structures used for blitter operations like, fill, shade, copy and blend.
**/
typedef enum
{
     BLITTER_OP_TYPE_FILL = 1,
     BLITTER_OP_TYPE_SHADE = 2,
     BLITTER_OP_TYPE_COPY = 3,
     BLITTER_OP_TYPE_BLEND = 4,
 	 BLITTER_OP_TYPE_COLOUR_KEY = 5
} BLITTER_OP_TYPE;

typedef enum
{
    BLITTER_ALPHA_BLEND_RULE_SRC_OVER = 1,
    BLITTER_ALPHA_BLEND_RULE_SRC_IN = 2,
    BLITTER_ALPHA_BLEND_RULE_SRC_OUT =3,
    BLITTER_ALPHA_BLEND_RULE_DST_OVER =4,
    BLITTER_ALPHA_BLEND_RULE_DST_IN=5,
    BLITTER_ALPHA_BLEND_RULE_DST_OUT=6,
    BLITTER_ALPHA_BLEND_RULE_UNDEFINED
}BLITTER_OP_BLEND_RULES;


typedef enum
{
	BLITTER_COLOUR_KEYING_TYPE_SRC=1,
	BLITTER_COLOUR_KEYING_TYPE_DEST
}BLITTER_COLOUR_KEYING_TYPE;

typedef struct
{
    void *pointer;
    uint32_t reserved;   /* Application need not use this. This field is reserved for regionID */
	uint32_t reserved1;  /* Application need not use this. This field is reserved for offset */
    int32_t width, height; /* Dimension of the buffer */
    int32_t stride; /* consider alignment restictions (if any) */
    CLIENT_PIXEL_FORMAT pixelFormat;
} Buffer;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    uint32_t color_argb; /* will be converted to destination format */
} BlitterOpFill;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    uint32_t color_argb; /* will be converted to destination format */
    BLITTER_OP_BLEND_RULES blendingRule;
} BlitterOpShade;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    Buffer source;
    GFXArea sourceArea;
} BlitterOpCopy;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    Buffer source;
    GFXArea sourceArea;
    uint8_t globalAlpha;
	BLITTER_OP_BLEND_RULES blendingRule;
} BlitterOpBlend;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    Buffer source;
    GFXArea sourceArea;
    uint32_t colorKeyType;
    uint32_t color_argb;
    uint8_t globalAlpha;
} BlitterOpColourKey;

typedef struct
{
    BLITTER_OP_TYPE opType;
    union
    {
        BlitterOpFill  fill;
        BlitterOpShade  shade;
        BlitterOpCopy copy;
        BlitterOpBlend blend;
        BlitterOpColourKey colorKeying;
    }op;
}BlitterOp;

typedef enum
{
    SERVER_IPC_CONNECT = 0,
    CLIENT_IPC_CONNECT,
} IPC_CONNECT;

typedef void *(*GFX_allocate)(size_t size);
typedef void (*GFX_free)(void *ptr);

typedef struct
{
    int32_t handle;
    GFX_allocate pf_allocate;
    GFX_free pf_free;
}GraphicsClientParams;

typedef enum
{
    GFX_CLOSURE_TYPE_SUSPEND_MODE = 0x1,
    GFX_CLOSURE_TYPE_CRASH_MODE = 0x2
}GFX_CLOSURE_MODE;

typedef struct ClientClosureModeCrash_
{
    int32_t signal;
} ClientClosureModeCrash;

typedef struct ClientClosureMode_
{
    GFX_CLOSURE_MODE mode_type;
    union
    {
       ClientClosureModeCrash crash;
    }data;
} ClientClosureMode;

typedef enum _GFX_CDI_DEVICES_SKIP_CLOSE_TYPE_
{
    GFX_CDI_DEVICES_SKIP_CLOSE_NONE             = 0x0,
    GFX_CDI_DEVICES_SKIP_CLOSE_EGL              = 0x1,
    GFX_CDI_DEVICES_SKIP_CLOSE_BLENDER          = 0x2,
    GFX_CDI_DEVICES_SKIP_CLOSE_CONTIG_MEMORY    = 0x4
} GFX_CDI_DEVICES_SKIP_CLOSE_TYPE;

#define SERIALIZE_STATUS_CHECK(status)  do{ \
                                           if (status != SERIALIZE_OK)   \
                                           {  CLIENT_DBG(("Serialize Failure:status:%d, File:%s#%d\n", status, __FILE__, __LINE__));  \
                                              goto exit; \
                                           }\
                                          }while(0)
int32_t GFX_initialize(void);
int32_t GFX_createClient(GraphicsClientParams *inputClientParams, int32_t *clientID);
int32_t GFX_destroyClient(int32_t clientID, GFX_CLOSURE_MODE closureMode);
int32_t GFX_destroyClientEx(int32_t clientID);
int32_t GFX_createContext(int32_t clientID, GraphicsContextParams *inputContextParams, GraphicsContext *context);
int32_t GFX_destroyContext(int32_t clientID, void *frameBufferPointer);
int32_t GFX_allocateContiguousMemory(int32_t clientID, int32_t size, void **memoryPointer);
int32_t GFX_freeContiguousMemory(int32_t clientID, void *memoryPointer);
int32_t GFX_RefreshLock(int32_t clientID);
int32_t GFX_RefreshUnlock(int32_t clientID, GFXArea *updatedArea);
int32_t GFX_freezeOSD(int32_t clientID);
int32_t GFX_unfreezeOSD(int32_t clientID, GFXArea *updatedArea);
int32_t GFX_populateBlitterOp(int32_t clientID, BlitterOp *blitterOp);
int32_t GFX_blit(int32_t clientID);
int32_t GFX_invalidate(int32_t clientID, GFXArea *updatedArea);
int32_t GFX_updateOutputVideoWindow(int32_t clientID, GFXArea *outputVideoWindowArea);
int32_t GFX_updateVideoPlaneEnableStatus(int32_t clientID, uint8_t isVideoPlaneEnabled);
int32_t GFX_triggerRefresh(int32_t clientID);
int32_t GFX_getMaxBlitterOPList(int32_t clientID);
int32_t GFX_HDOSDFlip(int32_t clientID , uint8_t enable);
int32_t GFX_SetClientBatchBlitLimit(int32_t clientID, int32_t size);
int32_t GFX_GetInputResolution(int32_t clientID, int32_t *resolution);
int32_t GFX_SetInputResolution(int32_t clientID, int32_t resolution);
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
int32_t GFX_SuspendClient(int32_t clientID);
int32_t GFX_ResumeClient(int32_t clientID);
int32_t GFX_OpenGFXCDIDevices(int32_t clientID, int32_t skipxEGLStreamDeviceInit);
int32_t GFX_CloseGFXCDIDevices(int32_t clientID, GFX_CDI_DEVICES_SKIP_CLOSE_TYPE skipDeviceCloseType);
#endif/*GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED*/
int32_t GFX_CloseClientResourceOnExit(ClientClosureMode mode);
#ifdef __cplusplus
     }
#endif


#endif


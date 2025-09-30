
#include <set>
#include "gfx_clientapi.h"

/* This signature is provided by graphics
   and should not chnaged untill asked to
*/
#define EVO_GRAPHICS_CLIENT_MPF_ALLOCATED_MEM           (WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE)
#define EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID       (-1)
#define EVO_GRAPHICS_CLIENT_MPF_SUCCESS                 (0)
#define EVO_GRAPHICS_CLIENT_MPF_ERROR                   (-1)
#define EVO_GRAPHCIS_CLIENT_MPF_PIXMAP_PIXEL_FORMAT     (CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT)
#define EVO_GRAPHICS_WK_MAX_BATCH_BLIT_SIZE 4

#define WKGLUE_MAX(a,b) ((a) > (b) ? a : b)
#define WKGLUE_MIN(a,b) ((a) < (b) ? a : b)

typedef struct _EvoGraphicsClientMpfHandle {
    int32_t clientId;
    void*   memorySpace;
    void*   memoryChunk;
} EvoGraphicsClientMpfHandle;
static bool f_isPageLoading;
static bool f_isFreezeUsed;

static unsigned int f_listId = 1;
static EvoGraphicsClientMpfHandle f_mpfGraphicsClientHandle = {EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID, NULL, NULL};
static bool f_batchBlitEnabled = FALSE;
/* Only for Debug Purpose */
static unsigned int f_graphicsMemoryUsageCounter = 0;
static unsigned long f_graphicsMemoryUsageSize = 0;
static std::set<void *> f_pixmapsInBlitList;

static void uniteRect(EvoRect* dstRect, const EvoRect* srcRect);
static int addToBlitterOperationList(const BlitterOp* operationInfo);

void  WKGLUE_GetPlatformScreenResolution(unsigned int *width, unsigned int* height)
{
   STATUS status = ERROR;

   WK_ENTRY_DBG();

#ifdef FEATURE_OVERLAY_APP
    UBYTE *url = NULL;
    APPMGR_OVERLAY_PROPERTIES overlay_prop = {0};
    if (WKENGINIT_IsOverlayApp()) {
        status  = APPMGRGetOverlayApplicationProperties(&url, &overlay_prop);
        if (status == OK) {
            *width = overlay_prop.overlay_input_rect.width;
            *height = overlay_prop.overlay_input_rect.height;
            WK_DBG(("APPMGRGetOverlayApplicationProperties returned : w [%d], h [%d]", *width, *height));
        } else {
            WK_ERROR_DBG(("APPMGRGetOverlayApplicationProperties failed  [%d]", status));
        }
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        USHORT currentWidth = 0, currentHeight = 0;

        status = APPMGR_GetCurrentOSDWidth(&currentWidth);
        if (status != OK) {
            WK_ERROR_DBG(("APPMGR_GetCurrentOSDWidth failed  [%d]", status));
        }
        *width = currentWidth;
        status = APPMGR_GetCurrentOSDHeight(&currentHeight);
        if (status != OK) {
            WK_ERROR_DBG(("APPMGR_GetCurrentOSDHeight failed  [%d]", status));
        }
        *height = currentHeight;
        WK_DBG(("APPMGR_GetCurrentOSDWidth returned [%d], APPMGR_GetCurrentOSDHeight returned [%d]", *width, *height));
    }
    WK_DBG(("width [%d], height [%d]", *width,*height));
    WK_EXIT_DBG();

    return;
}

int  WKGLUE_GraphicsClientInitialize(void* param, unsigned char is_overlay)
{
    APPMGR_START_DATA* appMgrStartData = (APPMGR_START_DATA*) param;
    int status = CLIENT_ERROR_UNKNOWN;
    GraphicsClientParams clientParams;
    int returnStatus = -1;
    const char* batchBlitStatus;

    WK_ENTRY_DBG();

    if(f_mpfGraphicsClientHandle.clientId ==  EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {
        /* Fill out the params */
        if (appMgrStartData != NULL) {

            clientParams.handle = appMgrStartData->client_gfx_hndl;
            clientParams.pf_allocate = WKMEMORY_Malloc;
            clientParams.pf_free = WKMEMORY_Free;

            /* Initialize the GFX client */
            status = GFX_createClient(&clientParams, &f_mpfGraphicsClientHandle.clientId);
            if (status == CLIENT_ERROR_OK) {

                WK_DBG(("Allocated Pixmap Memory is [%d] Bytes", EVO_GRAPHICS_CLIENT_MPF_ALLOCATED_MEM));

                if (EVO_GRAPHICS_CLIENT_MPF_ALLOCATED_MEM > 0) {

                    /* IPC Client Initilized, Get Memory Chunk now */
                    status = GFX_allocateContiguousMemory(f_mpfGraphicsClientHandle.clientId,
                                 EVO_GRAPHICS_CLIENT_MPF_ALLOCATED_MEM, &f_mpfGraphicsClientHandle.memoryChunk);

                    if (status == CLIENT_ERROR_OK && f_mpfGraphicsClientHandle.memoryChunk != NULL) {

                        /* Obtained Memory Chunk, Initilized DLM */
                        f_mpfGraphicsClientHandle.memorySpace =
                            WKMEMORY_InitializePixmapMemoryPool(f_mpfGraphicsClientHandle.memoryChunk,
                            EVO_GRAPHICS_CLIENT_MPF_ALLOCATED_MEM);

                        if (f_mpfGraphicsClientHandle.memorySpace == NULL) {

                            WK_ERROR_DBG(("Failed to Create Memory Partition"));
                            /* Failed to create mem partition, Release Memory */
                            status = GFX_freeContiguousMemory(f_mpfGraphicsClientHandle.clientId,
                                     f_mpfGraphicsClientHandle.memoryChunk);

                            if (status != CLIENT_ERROR_OK){
                                WK_ERROR_DBG(("Failed to Free Contig Memory"));
                            }

                            f_mpfGraphicsClientHandle.memoryChunk = NULL;

                            status = GFX_destroyClient(f_mpfGraphicsClientHandle.clientId, GFX_CLOSURE_TYPE_SUSPEND_MODE);
                            if (status != CLIENT_ERROR_OK){
                                WK_ERROR_DBG(("Failed to Destroy Client"));
                            }

                            f_mpfGraphicsClientHandle.clientId = EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID;
                            status = CLIENT_ERROR_OUT_OF_MEMORY;
                        }
                        WK_DBG(("GFX Client Succesfully Initialized"));
                    }  else {
                        WK_ERROR_DBG(("Failed to Get Contig Memory"));
                        /* Destroy Client */
                        status = GFX_destroyClient(f_mpfGraphicsClientHandle.clientId, GFX_CLOSURE_TYPE_SUSPEND_MODE);
                        if (status != CLIENT_ERROR_OK){
                            WK_ERROR_DBG(("Failed to Destroy Client"));
                        }
                        f_mpfGraphicsClientHandle.clientId = EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID;
                    }
                } else {
                    WK_FATAL_DBG(("H/W acceleartion will not work  - Pixmap Memory Size is not configured"));
                }
            } else {
                WK_ERROR_DBG(("Failed to Initialize GFX IPC Client"));
            }
        } else {
            WK_ERROR_DBG(("AppMgrStart Data is NULL - Cannot initialize GFX client without handle"));
        }

        f_graphicsMemoryUsageCounter = 0;
        f_graphicsMemoryUsageSize = 0;
    } else {
        /* For MPF Graphics is initialized only once and Graphics memory pool will be active for WebKit process lifetime. */
        status = CLIENT_ERROR_OK;
    }
    if((status == CLIENT_ERROR_OK) && 
	(f_mpfGraphicsClientHandle.clientId !=  EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID)){
        int flipStatus = GFX_HDOSDFlip(f_mpfGraphicsClientHandle.clientId, TRUE);
        WK_DBG(("Graphics enabling HDOSDFlip status %d", flipStatus));
    }
#if defined(WEBKIT_BROWSER_ENABLE_BATCH_BLIT)
    f_batchBlitEnabled = WEBKIT_BROWSER_ENABLE_BATCH_BLIT == TRUE;
#endif
    /* FIXME: Once this file is converted to C++, read it from BrowserConfig.*/
    /* export QT_BATCH_BLIT=1; to enable/disable batch blit forcefully for developer testing. */
    batchBlitStatus = getenv("QT_BATCH_BLIT");
    if (batchBlitStatus) {
        f_batchBlitEnabled = batchBlitStatus[0] == '1';
    }
    if((f_mpfGraphicsClientHandle.clientId !=  EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) \
        && (f_batchBlitEnabled == TRUE) ) {
        /* Set the max Batch blit list size for WK */
        GFX_SetClientBatchBlitLimit(f_mpfGraphicsClientHandle.clientId, EVO_GRAPHICS_WK_MAX_BATCH_BLIT_SIZE);
    }

    WK_DBG(("Graphics Memory Usage Counter [%d] Graphics Memory Usage Size [%d] Bytes",
            f_graphicsMemoryUsageCounter, f_graphicsMemoryUsageSize));

    returnStatus = (status == CLIENT_ERROR_OK) ? EVO_GRAPHICS_CLIENT_MPF_SUCCESS : EVO_GRAPHICS_CLIENT_MPF_ERROR;
    WK_EXIT_DBG();
    return returnStatus;
}

int  WKGLUE_GraphicsClientTerminate(void* param, unsigned char is_overlay)
{
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;
    if (f_mpfGraphicsClientHandle.clientId !=  EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID){
        int flipStatus = GFX_HDOSDFlip(f_mpfGraphicsClientHandle.clientId, FALSE);
        WK_DBG(("Graphics disabling HDOSDFlip status %d", flipStatus));
#ifdef FEATURE_RELEASE_GRAPHICS_RESOURCES_ON_EXIT
        if (f_mpfGraphicsClientHandle.memorySpace != NULL) {
            int status = CLIENT_ERROR_UNKNOWN;
            WK_ERROR_DBG(("WKGLUE_GraphicsClientTerminate: terminate Memory Partition"));
            status = WKMEMORY_TerminatePixmapMemoryPool(f_mpfGraphicsClientHandle.memorySpace);
            if (status != CLIENT_ERROR_OK){
                WK_ERROR_DBG(("Failed to Free Pixmap Memory"));
            } else {
                f_mpfGraphicsClientHandle.memorySpace = NULL;
            }
            status = GFX_freeContiguousMemory(f_mpfGraphicsClientHandle.clientId,
                     f_mpfGraphicsClientHandle.memoryChunk);
            if (status != CLIENT_ERROR_OK){
                WK_ERROR_DBG(("Failed to Free Contig Memory"));
            } else {
                f_mpfGraphicsClientHandle.memoryChunk = NULL;
            }
            status = GFX_destroyClient(f_mpfGraphicsClientHandle.clientId, GFX_CLOSURE_TYPE_SUSPEND_MODE);
            if (status != CLIENT_ERROR_OK){
                WK_ERROR_DBG(("Failed to Destroy Client"));
            } else {
                f_mpfGraphicsClientHandle.clientId = EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID;
            }
            returnStatus = (status == CLIENT_ERROR_OK) ? EVO_GRAPHICS_CLIENT_MPF_SUCCESS : EVO_GRAPHICS_CLIENT_MPF_ERROR;
       }
#else
        returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
#endif
    }
    return returnStatus;
}

unsigned int  WKGLUE_GetPixmapMemoryUsageCounter(void)
{
    return f_graphicsMemoryUsageCounter;
}

unsigned long WKGLUE_GetPixmapMemoryUsageSize(void)
{
    return f_graphicsMemoryUsageSize;
}


/*** MPF Implementation of  GLUE API's ******/

/* Window Surface */
static int  WKGLUE_GetCompositionSurfaceSize(int *width, int *height)
{
    int returnValue = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;

    WK_ENTRY_DBG();
    if ((width == NULL) || (height == NULL)) {
        WK_ERROR_DBG(("NULL parameter"));
        returnValue = EVO_GRAPHICS_CLIENT_MPF_ERROR;
    } else {
        WKGLUE_GetPlatformScreenResolution((unsigned int*) width, (unsigned int*) height);
    }
    WK_DBG(("Screen Width [%d], Screen Height [%d]", *width, *height));
    WK_EXIT_DBG();
    return returnValue;
}

static unsigned int  WKGLUE_WindowSurfaceCreate(int x, int y, int width, int height,
    int zorder, int xres, int yres)
{
    EvoGraphicsClientContext* graphicsContext = NULL;
    GraphicsContext* surfaceContext = NULL;
    GraphicsContextParams inputContextParams;
    int status = CLIENT_ERROR_UNKNOWN;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceCreate: x [%d], y [%d], w [%d], h [%d]", x, y, width, height));

    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {

        graphicsContext = (EvoGraphicsClientContext*) WKMEMORY_Malloc(sizeof(EvoGraphicsClientContext));
        if (graphicsContext != NULL) {

            surfaceContext = (GraphicsContext*) WKMEMORY_Malloc(sizeof(GraphicsContext));
            if (surfaceContext != NULL) {
                memset(&inputContextParams, 0, sizeof(GraphicsContextParams));
                /* Set the Input Params */
                inputContextParams.area.x = x;
                inputContextParams.area.y = y;
                inputContextParams.area.width = width;
                inputContextParams.area.height = height;
                inputContextParams.zOrder = zorder;
                inputContextParams.preferredPixelFormat = CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
                status = GFX_createContext(f_mpfGraphicsClientHandle.clientId, &inputContextParams, surfaceContext);
                if (status != CLIENT_ERROR_OK) {

                    WK_ERROR_DBG(("GFX_createContext failed - status %d:File-%s:%d", status, __FILE__, __LINE__));
                    WKMEMORY_Free(surfaceContext);
                    WKMEMORY_Free(graphicsContext);
                    graphicsContext = NULL;
                    surfaceContext = NULL;
                } else {
                    graphicsContext->contextType = EvoGraphicsClientContextType_WindowSurface;
                    graphicsContext->contextHandle = (void*) surfaceContext;
                    graphicsContext->dataPtr = surfaceContext->frameBufferPointer;
                    graphicsContext->width = surfaceContext->width;
                    graphicsContext->height = surfaceContext->height;
                    graphicsContext->bytesPerLine = surfaceContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
                    graphicsContext->pixelDepth = EVO_GRAPHICS_CLIENT_PIXEL_DEPTH;
                    graphicsContext->pixelFormat = surfaceContext->pixelFormat;
                    memset(&graphicsContext->dirtyRect, 0x00, sizeof(EvoRect));
                    graphicsContext->lockCount = 0;
                    WK_DBG(("GFX_createContext succcess - graphicsContext [0x%x]", graphicsContext));
                    WK_DBG(("contextHandle [0x%x], dataPtr [0x%x], width [%d], height [%d], bytesPerLine [%d], pixelDepth [%d], pixelFormat [%d]",
                             graphicsContext->contextHandle, graphicsContext->dataPtr, graphicsContext->width,
                             graphicsContext->height, graphicsContext->bytesPerLine, graphicsContext->pixelDepth, graphicsContext->pixelFormat));
                }
            } else {
                WK_ERROR_DBG(("Surface Context Memory Allocation Failed"));
                WKMEMORY_Free(graphicsContext);
                graphicsContext = NULL;
            }
        } else {
            WK_ERROR_DBG(("Graphics Context Memory Allocation Failed"));
        }
    } else {
        WK_ERROR_DBG(("Graphics MPF Client not initialized"));
    }

    WK_DBG(("WKGLUE_WindowSurfaceCreate: graphicsContext [0x%x]", graphicsContext));
    WK_EXIT_DBG();
    return (unsigned int) graphicsContext;
}

static int  WKGLUE_WindowSurfaceDestroy(unsigned int userdata)
{
    int status = CLIENT_ERROR_UNKNOWN;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;
    GraphicsContext* surfaceContext = NULL;
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext *) userdata;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceDestroy: graphicsContext [0x%x]", graphicsContext));

    if (graphicsContext != NULL && f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {

        graphicsContext = (EvoGraphicsClientContext*) userdata;
        surfaceContext = (GraphicsContext*) graphicsContext->contextHandle;
        if (surfaceContext != NULL) {

            status = GFX_destroyContext(f_mpfGraphicsClientHandle.clientId, surfaceContext->frameBufferPointer);
            if (status != CLIENT_ERROR_OK) {
                 WK_ERROR_DBG(("GFX_destroyContext failed"));
            }
            WKMEMORY_Free(surfaceContext);
            surfaceContext = NULL;
        } else {
           WK_ERROR_DBG(("Context Handle is NULL"));
        }
        WKMEMORY_Free(graphicsContext);
        graphicsContext = NULL;
        returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
    } else {
        WK_ERROR_DBG(("Invalid Param or Client not initialized"));
    }
    WK_EXIT_DBG();
    return returnStatus;
}

static int  WKGLUE_WindowSurfaceGetInfo(unsigned int userdata, void **dataptr,
    unsigned int *bpl, short *x, short *y, unsigned short *width,
    unsigned short *height)
{
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext *) userdata;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceGetInfo: graphicsContext [0x%x]", graphicsContext));

    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
        graphicsContext != NULL) {
        if (graphicsContext->contextHandle != NULL) {
            *x = 0U;
            *y = 0U;
            *width = graphicsContext->width;
            *height = graphicsContext->height;
            *bpl = graphicsContext->bytesPerLine;
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
        } else {
            WK_ERROR_DBG(("Context Handle is NULL"));
        }
        *dataptr = (void*)userdata; // Pass always drawing canvas context here. Currently its same since we have Visible Screen canvas context only.
    } else {
        WK_ERROR_DBG(("Invalid Param or Client not initialized"));
    }
    WK_EXIT_DBG();

    return returnStatus;
}

static int  WKGLUE_WindowSurfaceSetBounds(unsigned int userdata, int x, int y,
    unsigned int aWidth, unsigned int aHeight)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_DBG(("WKGLUE_WindowSurfaceSetBounds: graphicsContext [0x%x]", (EvoGraphicsClientContext *) userdata));
    WK_DBG(("x [%d], y [%d], width [%d], height [%d]", x, y, aWidth, aHeight));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceInvalidate(unsigned int userdata, int x, int y,
    unsigned int width, unsigned int height)
{
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();
    if (userdata) {
        EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext *)userdata;
        EvoRect dirtyRect = {x, y, width, height};

        uniteRect(&graphicsContext->dirtyRect, &dirtyRect);
        returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
        WK_DBG(("WKGLUE_WindowSurfaceInvalidate: graphicsContext [%p] x [%d], y [%d], width [%u], height [%u]", graphicsContext, x, y, width, height));
    } else {
        WK_ERROR_DBG(("Invalid Param"));
    }

    WK_EXIT_DBG();
    return returnStatus;
}

static int  WKGLUE_WindowSurfaceLock(unsigned int scene_id)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext *) scene_id;
    int status = CLIENT_ERROR_UNKNOWN;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceLock: graphicsContext [0x%x]", graphicsContext));

    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
        graphicsContext != NULL && graphicsContext->contextHandle != NULL) {
        /* Lock only if the screen is not locked */
        if (graphicsContext->lockCount == 0) {
            if((!f_isPageLoading) && (!f_isFreezeUsed)) {
                status = GFX_RefreshLock(f_mpfGraphicsClientHandle.clientId);
            } else {
                status = GFX_freezeOSD(f_mpfGraphicsClientHandle.clientId);
                f_isFreezeUsed = true;
            }
            if (status == CLIENT_ERROR_OK) {
                returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            } else {
                WK_ERROR_DBG(("GFX_freezeOSD/GFX_RefreshLock failed f_isPageLoading = %d f_isFreezeUsed = %d", f_isPageLoading, f_isFreezeUsed));
            }
        } else {
            /* return success when avoiding recusrsive lock when surface is already locked
            */
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            WK_DBG(("WKGLUE_WindowSurfaceLock: Already Locked"));
        }
        graphicsContext->lockCount++;
    } else {
        WK_ERROR_DBG(("Invalid Param or Client not initialized"));
    }

    WK_EXIT_DBG();

    return returnStatus;
}

static int  WKGLUE_WindowSurfaceUnlock(unsigned int scene_id)
{

    int returnStatus =  EVO_GRAPHICS_CLIENT_MPF_SUCCESS;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceUnlock: graphicsContext [0x%x]", (EvoGraphicsClientContext *) scene_id));

    /* Dont Do anything in unlock, we will deal with it in invalidate */

    WK_EXIT_DBG();

    return returnStatus;
}

static int  WKGLUE_WindowSurfaceToFront(unsigned int userdata)
{
    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceToFront: graphicsContext [0x%x]", (EvoGraphicsClientContext *) userdata));
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceToBack(unsigned int userdata)
{
    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceToBack: graphicsContext [0x%x]", (EvoGraphicsClientContext *) userdata));
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceSetVisible(unsigned int userdata, bool visible)
{
    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_WindowSurfaceSetVisible: graphicsContext [0x%x]", (EvoGraphicsClientContext *) userdata));
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int WKGLUE_WindowSurfaceRequestBlend(unsigned int userdata)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext *) userdata;
    int status = CLIENT_ERROR_UNKNOWN;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();

    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
        graphicsContext != NULL && graphicsContext->contextHandle != NULL) {
        GFXArea updateArea = {graphicsContext->dirtyRect.x, graphicsContext->dirtyRect.y, graphicsContext->dirtyRect.width, graphicsContext->dirtyRect.height};

        WK_DBG(("WKGLUE_WindowSurfaceRequestBlend: graphicsContext [%p] x [%d], y [%d], width [%d], height [%d]", graphicsContext, updateArea.x, updateArea.y, updateArea.width, updateArea.height));
        /* If window is locked, call unlock with dirty rect */
        if (graphicsContext->lockCount > 0) {
            if(!f_isFreezeUsed) {
                status = GFX_RefreshUnlock(f_mpfGraphicsClientHandle.clientId, &updateArea);
            } else {
                status = GFX_unfreezeOSD(f_mpfGraphicsClientHandle.clientId, &updateArea);
                f_isFreezeUsed = false;
            }
            if (status == CLIENT_ERROR_OK) {
                graphicsContext->lockCount = 0;
                returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            } else {
                WK_ERROR_DBG(("GFX_unfreezeOSD/GFX_RefreshUnlock failed"));
            }
        } else {
            /* If window is not locked just update the dirty rect alone */
            status =  GFX_invalidate(f_mpfGraphicsClientHandle.clientId, &updateArea);
            if (status == CLIENT_ERROR_OK) {
                returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            } else {
                WK_ERROR_DBG(("GFX_invalidate failed"));
            }
        }
        /* clear dirty rect once done*/
        memset(&graphicsContext->dirtyRect, 0x00, sizeof(EvoRect));
    } else {
        WK_ERROR_DBG(("Invalid Param or Client not initialized"));
    }

    WK_EXIT_DBG();
    return returnStatus;
}

/* Pixmap */
static void*  WKGLUE_CreatePixmapMemory(unsigned int aWidth, unsigned int aHeight,
    unsigned int pixelFormat)
{
    EvoGraphicsClientContext* graphicsContext = NULL;
    void *pixmapBuffer = NULL;
    int pixmapBufferSize = 0;

    WK_ENTRY_DBG();

    WK_DBG(("WKGLUE_CreatePixmapMemory: width [%d], height [%d], pixelFormat [%d]", aWidth, aHeight, pixelFormat));

    if (aWidth > 0 &&  aHeight > 0) {
        pixmapBufferSize = aWidth * aHeight * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
            f_mpfGraphicsClientHandle.memorySpace != NULL) {

            //TODO: Use wrapper over mspace malloc
            pixmapBuffer = WKMEMORY_AllocatePixmapMemory(f_mpfGraphicsClientHandle.memorySpace, pixmapBufferSize);
            if (pixmapBuffer != NULL) {
                graphicsContext = (EvoGraphicsClientContext*) WKMEMORY_Malloc(sizeof(EvoGraphicsClientContext));
                if (graphicsContext != NULL) {
                    graphicsContext->contextType = EvoGraphicsClientContextType_PixmapBuffer;
                    graphicsContext->contextHandle = (void*) pixmapBuffer;
                    graphicsContext->dataPtr = (void*) pixmapBuffer;
                    graphicsContext->width = aWidth;
                    graphicsContext->height = aHeight;
                    graphicsContext->bytesPerLine = aWidth * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
                    graphicsContext->pixelDepth = EVO_GRAPHICS_CLIENT_PIXEL_DEPTH;
                    graphicsContext->pixelFormat = EVO_GRAPHCIS_CLIENT_MPF_PIXMAP_PIXEL_FORMAT;

                    WK_DBG(("WKMEMORY_AllocatePixmapMemory succcess - graphicsContext [0x%x]", graphicsContext));
                    WK_DBG(("contextHandle [0x%x], dataPtr [0x%x], width [%d], height [%d], bytesPerLine [%d], pixelDepth [%d]",
                             graphicsContext->contextHandle, graphicsContext->dataPtr, graphicsContext->width,
                             graphicsContext->height, graphicsContext->bytesPerLine, graphicsContext->pixelDepth));

                    /* Only for debug */
                    f_graphicsMemoryUsageCounter++;
                    f_graphicsMemoryUsageSize += graphicsContext->width *
                                                 graphicsContext->height *
                                                 EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;

                }
                else {
                    WK_ERROR_DBG(("Context Memory Allocation Failed"));
                    WKMEMORY_Free(pixmapBuffer);
                    pixmapBuffer = NULL;
                }
            } else {
                WK_ERROR_DBG(("Pixmap Memory Allocation Failed"));
            }
        } else {
            WK_ERROR_DBG(("Client Not Initialized or Memory Pool Not initialized"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Parameters"));
    }
    WK_DBG(("WKGLUE_CreatePixmapMemory: graphicsContext [0x%x]", graphicsContext));
    WK_EXIT_DBG();
    return (void*) graphicsContext;

}

static void  WKGLUE_DestroyPixmap(void *ptr)
{
    EvoGraphicsClientContext* graphicsContext = (EvoGraphicsClientContext*) ptr;
    void *pixmapBuffer = NULL;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_DestroyPixmap: graphicsContext [0x%x]", graphicsContext));

    if (graphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
        f_mpfGraphicsClientHandle.memorySpace != NULL) {

        /* Below blit flush is added to avoid accessing pixmap memory by blit
        after free */
        if (f_batchBlitEnabled && f_pixmapsInBlitList.count(graphicsContext->contextHandle)) {
            WKGLUE_BlitterFlushList(0);
        }

        /* Only for debug */
        f_graphicsMemoryUsageCounter--;
        f_graphicsMemoryUsageSize -= graphicsContext->width *
                                     graphicsContext->height *
                                     EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;

        pixmapBuffer = (void*) graphicsContext->contextHandle;
        WKMEMORY_FreePixmapMemory(f_mpfGraphicsClientHandle.memorySpace, pixmapBuffer);
        WKMEMORY_Free(graphicsContext);
        graphicsContext = NULL;
        pixmapBuffer = NULL;
        returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
    } else {
        WK_ERROR_DBG(("Invalid Param or Client not initialized or Memory Pool Not initialized"));
    }
    WK_EXIT_DBG();

    return;
}


/* Common for Pixmap and Window Surface */
static void*  WKGLUE_ContextGetDataPtr(void *ptr)
{
    EvoGraphicsClientContext* graphicsContext = (EvoGraphicsClientContext*) ptr;
    void *pixmapBuffer = NULL;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_ContextGetDataPtr: graphicsContext [0x%x]", graphicsContext));

    if (graphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {
        pixmapBuffer = graphicsContext->dataPtr;
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_DBG(("WKGLUE_ContextGetDataPtr: DataPtr [0x%x]", pixmapBuffer));
    WK_EXIT_DBG();

    return pixmapBuffer;
}

static unsigned int  WKGLUE_ContextGetBytesPerLine(void *ptr)
{
    EvoGraphicsClientContext* graphicsContext = (EvoGraphicsClientContext*) ptr;
    unsigned bytesPerLine = 0;

    WK_ENTRY_DBG();
    WK_DBG(("WKGLUE_ContextGetBytesPerLine: graphicsContext [0x%x]", graphicsContext));

    if (graphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {
        bytesPerLine = graphicsContext->bytesPerLine;
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_DBG(("WKGLUE_ContextGetBytesPerLine: bytesPerLine [%d]", bytesPerLine));
    WK_EXIT_DBG();

    return bytesPerLine;
}


/* Blitter */
static unsigned int  WKGLUE_BlitterCreateList(void)
{
    ULONG listId = f_listId++;
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_DBG(("WKGLUE_BlitterCreateList: listId [%d]", listId));
    WK_EXIT_DBG();
    return listId;
}

static void  WKGLUE_BlitterFlushList(unsigned int list_id)
{
    WK_ENTRY_DBG();

    if (f_batchBlitEnabled && f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {
        int status = GFX_blit(f_mpfGraphicsClientHandle.clientId);
        f_pixmapsInBlitList.clear();
        /* If the list is empty, Graphics will return CLIENT_ERROR_BAD_PARAM. We
         * can ignore this.
         */
        if (status != CLIENT_ERROR_OK && status != CLIENT_ERROR_BAD_PARAM) {
            WK_ERROR_DBG(("%d>GFX_blit for batch blit flush failed, status[%d]",__LINE__,status));
        }
    }

    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterDestroyList(unsigned int list_id)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_DBG(("WKGLUE_BlitterDestroyList: listId [%d]", list_id));
    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterFill(unsigned int list_id, void *sdata, int x, int y,
    int w, int h, unsigned int color_value)
{
    EvoGraphicsClientContext* graphicsContext = (EvoGraphicsClientContext*) sdata;
    int status = CLIENT_ERROR_UNKNOWN;
    Buffer dst;
    GFXArea dstArea;
    BlitterOp blitterOp;

    WK_ENTRY_DBG();

    if (graphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {

        WK_DBG(("Fill: Dst Context [0x%x], Data Pointer [0x%x]", graphicsContext, graphicsContext->dataPtr));
        WK_DBG(("Fill: Dst Area - x [%d] y [%d] w [%d] h [%d]", x, y, w, h));
        WK_DBG(("Fill: Color [0x%x], pixel format [%d]", color_value, graphicsContext->pixelFormat));

        blitterOp.opType = BLITTER_OP_TYPE_FILL;

        /* Destination Buffer */
        dst.pointer = graphicsContext->dataPtr;
        dst.width = graphicsContext->width;
        dst.height = graphicsContext->height;
        dst.stride = graphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format - To confirm  */
        dst.pixelFormat = graphicsContext->pixelFormat;
        blitterOp.op.fill.dest = dst;

        /* Destination Area */
        dstArea.x = x;
        dstArea.y = y;
        dstArea.width = w;
        dstArea.height = h;
        blitterOp.op.fill.destArea = dstArea;

        blitterOp.op.fill.color_argb = color_value;

        status  = addToBlitterOperationList(&blitterOp);
        if (status != CLIENT_ERROR_OK) {
            WK_ERROR_DBG(("addToBlitterOperationList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_EXIT_DBG();

    return;
}

static void  WKGLUE_BlitterShade(unsigned int list_id, void *sdata, int x, int y,
    int w, int h, unsigned int color_value)
{
    EvoGraphicsClientContext* graphicsContext = (EvoGraphicsClientContext*) sdata;
    int status = CLIENT_ERROR_UNKNOWN;
    Buffer dst;
    GFXArea dstArea;
    BlitterOp blitterOp;

    WK_ENTRY_DBG();

    if (graphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {

        WK_DBG(("Shade: Dst Context [0x%x], Data Pointer [0x%x]", graphicsContext, graphicsContext->dataPtr));
        WK_DBG(("Shade: Dst Area - x [%d] y [%d] w [%d] h [%d]", x, y, w, h));
        WK_DBG(("Shade: Color [0x%x], pixel format [%d]", color_value, graphicsContext->pixelFormat));

        blitterOp.opType = BLITTER_OP_TYPE_SHADE;

        /* Destination Buffer */
        dst.pointer = graphicsContext->dataPtr;
        dst.width = graphicsContext->width;
        dst.height = graphicsContext->height;
        dst.stride = graphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format - To confirm  */
        dst.pixelFormat = graphicsContext->pixelFormat;
        blitterOp.op.shade.dest = dst;

        /* Destination Area */
        dstArea.x = x;
        dstArea.y = y;
        dstArea.width = w;
        dstArea.height = h;
        blitterOp.op.shade.destArea = dstArea;

        blitterOp.op.shade.color_argb = color_value;
        blitterOp.op.shade.blendingRule = BLITTER_ALPHA_BLEND_RULE_SRC_OVER;

        status  = addToBlitterOperationList(&blitterOp);
        if (status != CLIENT_ERROR_OK) {
            WK_ERROR_DBG(("addToBlitterOperationList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_EXIT_DBG();

    return;

}

static void  WKGLUE_BlitterCopy(unsigned int list_id, void *src_sdata, int src_x,
    int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y,
    unsigned char opacity)
{

    EvoGraphicsClientContext* srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
    EvoGraphicsClientContext* dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
    int status = CLIENT_ERROR_UNKNOWN;
    Buffer dst;
    Buffer src;
    GFXArea dstArea;
    GFXArea srcArea;
    BlitterOp blitterOp;

    WK_ENTRY_DBG();

    if (srcGraphicsContext != NULL && dstGraphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {


        WK_DBG(("Copy: Src Context [0x%x], Src ptr [0x%x], pixelFormat [%d]", srcGraphicsContext, srcGraphicsContext->dataPtr, srcGraphicsContext->pixelFormat));
        WK_DBG(("Copy: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("Copy: Dst Context [0x%x], Dst ptr [0x%x], pixelFormat [%d]", dstGraphicsContext, dstGraphicsContext->dataPtr, dstGraphicsContext->pixelFormat));
        WK_DBG(("Copy: Dst Area - x [%d] y [%d]", dst_x, dst_y));
        WK_DBG(("Copy: Opacity [%d]", opacity));

        blitterOp.opType = BLITTER_OP_TYPE_COPY;

        /* Destination Buffer */
        dst.pointer = dstGraphicsContext->dataPtr;
        dst.width = dstGraphicsContext->width;
        dst.height = dstGraphicsContext->height;
        dst.stride = dstGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format - To confirm  */
        dst.pixelFormat = dstGraphicsContext->pixelFormat;
        blitterOp.op.copy.dest = dst;

        /* Destination Area */
        dstArea.x = dst_x;
        dstArea.y = dst_y;
        dstArea.width = src_w;
        dstArea.height = src_h;
        blitterOp.op.copy.destArea = dstArea;

        /* Source Buffer */
        src.pointer = srcGraphicsContext->dataPtr;
        src.width = srcGraphicsContext->width;
        src.height = srcGraphicsContext->height;
        src.stride = srcGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format ?? */
        src.pixelFormat = srcGraphicsContext->pixelFormat;
        blitterOp.op.copy.source = src;

        /* Source Area */
        srcArea.x = src_x;
        srcArea.y = src_y;
        srcArea.width = src_w;
        srcArea.height = src_h;
        blitterOp.op.copy.sourceArea = srcArea;

        status  = addToBlitterOperationList(&blitterOp);
        if (status != CLIENT_ERROR_OK) {
            WK_ERROR_DBG(("addToBlitterOperationList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_EXIT_DBG();

    return;


}

static void  WKGLUE_BlitterResize(unsigned int list_id, void *src_sdata, int src_x,
    int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y,
    int dst_w, int dst_h, unsigned char opacity)
{
    EvoGraphicsClientContext* srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
    EvoGraphicsClientContext* dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
    int status = CLIENT_ERROR_UNKNOWN;
    Buffer dst;
    Buffer src;
    GFXArea dstArea;
    GFXArea srcArea;
    BlitterOp blitterOp;

    WK_ENTRY_DBG();

    if (srcGraphicsContext != NULL && dstGraphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {


        WK_DBG(("Resize: Src Context [0x%x], Src ptr [0x%x], pixelFormat [%d]", srcGraphicsContext, srcGraphicsContext->dataPtr, srcGraphicsContext->pixelFormat));
        WK_DBG(("Resize: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("Resize: Dst Context [0x%x], Dst ptr [0x%x], pixelFormat [%d]", dstGraphicsContext, dstGraphicsContext->dataPtr, dstGraphicsContext->pixelFormat));
        WK_DBG(("Resize: Dst Area - x [%d] y [%d] w [%d] h [%d]", dst_x, dst_y, dst_w, dst_h));
        WK_DBG(("Resize: Opacity [%d]", opacity));

        blitterOp.opType = BLITTER_OP_TYPE_COPY;

        /* Destination Buffer */
        dst.pointer = dstGraphicsContext->dataPtr;
        dst.width = dstGraphicsContext->width;
        dst.height = dstGraphicsContext->height;
        dst.stride = dstGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format - To confirm  */
        dst.pixelFormat = dstGraphicsContext->pixelFormat;
        blitterOp.op.copy.dest = dst;

        /* Destination Area */
        dstArea.x = dst_x;
        dstArea.y = dst_y;
        dstArea.width = dst_w;
        dstArea.height = dst_h;
        blitterOp.op.copy.destArea = dstArea;

        /* Source Buffer */
        src.pointer = srcGraphicsContext->dataPtr;
        src.width = srcGraphicsContext->width;
        src.height = srcGraphicsContext->height;
        src.stride = srcGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format ?? */
        src.pixelFormat = srcGraphicsContext->pixelFormat;
        blitterOp.op.copy.source = src;

        /* Source Area */
        srcArea.x = src_x;
        srcArea.y = src_y;
        srcArea.width = src_w;
        srcArea.height = src_h;
        blitterOp.op.copy.sourceArea = srcArea;

        status  = addToBlitterOperationList(&blitterOp);
        if (status != CLIENT_ERROR_OK) {
            WK_ERROR_DBG(("addToBlitterOperationList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_EXIT_DBG();

    return;
}

static void  WKGLUE_BlitterResizeAndBlend(unsigned int list_id, void *src_sdata,
    int src_x, int src_y, int src_w, int src_h, void *dst_sdata, int dst_x,
    int dst_y, int dst_w, int dst_h, unsigned char opacity)
{
    EvoGraphicsClientContext* srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
    EvoGraphicsClientContext* dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
    int status = CLIENT_ERROR_UNKNOWN;
    Buffer dst;
    Buffer src;
    GFXArea dstArea;
    GFXArea srcArea;
    BlitterOp blitterOp;

    WK_ENTRY_DBG();

    if (srcGraphicsContext != NULL && dstGraphicsContext != NULL &&
        f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {


        WK_DBG(("ResizeBlend: Src Context [0x%x], Src ptr [0x%x], pixelFormat [%d]", srcGraphicsContext, srcGraphicsContext->dataPtr, srcGraphicsContext->pixelFormat));
        WK_DBG(("ResizeBlend: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("ResizeBlend: Dst Context [0x%x], Dst ptr [0x%x], pixelFormat [%d]", dstGraphicsContext, dstGraphicsContext->dataPtr, dstGraphicsContext->pixelFormat));
        WK_DBG(("ResizeBlend: Dst Area - x [%d] y [%d] w [%d] h [%d]", dst_x, dst_y, dst_w, dst_h));
        WK_DBG(("ResizeBlend: Opacity [%d]", opacity));

        blitterOp.opType = BLITTER_OP_TYPE_BLEND;

        /* Destination Buffer */
        dst.pointer = dstGraphicsContext->dataPtr;
        dst.width = dstGraphicsContext->width;
        dst.height = dstGraphicsContext->height;
        dst.stride = dstGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format - To confirm  */
        dst.pixelFormat = dstGraphicsContext->pixelFormat;
        blitterOp.op.blend.dest = dst;

        /* Destination Area */
        dstArea.x = dst_x;
        dstArea.y = dst_y;
        dstArea.width = dst_w;
        dstArea.height = dst_h;
        blitterOp.op.blend.destArea = dstArea;

        /* Source Buffer */
        src.pointer = srcGraphicsContext->dataPtr;
        src.width = srcGraphicsContext->width;
        src.height = srcGraphicsContext->height;
        src.stride = srcGraphicsContext->width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
        /* We will use a single pixel format ?? */
        src.pixelFormat = srcGraphicsContext->pixelFormat;
        blitterOp.op.blend.source = src;

        /* Source Area */
        srcArea.x = src_x;
        srcArea.y = src_y;
        srcArea.width = src_w;
        srcArea.height = src_h;
        blitterOp.op.blend.sourceArea = srcArea;

        blitterOp.op.blend.globalAlpha = opacity;

        status  = addToBlitterOperationList(&blitterOp);
        if (status != CLIENT_ERROR_OK) {
            WK_ERROR_DBG(("addToBlitterOperationList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL or Client not initialized"));
    }

    WK_EXIT_DBG();

    return;
}

static void uniteRect(EvoRect* dstRect, const EvoRect* srcRect)
{
    /*
        ==unitedRect==

        ==Uniting Regions==

        dstRect.x1 = min(dstRect.x1, srcRect.x1);
        dstRect.y1 = min(dstRect.y1, srcRect.y1);

        dstRect.x2 = max(dstRect.x2, srcRect.x2);
        dstRect.y2 = max(dstRect.y2, srcRect.y2);

        ==Convert Region to Rect==

        dstRect.x = dstRect.x1;
        dstRect.y = dstRect.y1;
        dstRect.width = dstRect.x2 - dstRect.x1 + 1;
        dstRect.height = dstRect.y2 - dstRect.y1 + 1;

        ==Convert Rect to Region==

        Do the opposite()
    */
    if (!dstRect->width || !dstRect->height) {
        /* Don't have dirty rectangle yet */
        *dstRect = *srcRect;
    } else if (srcRect->width && srcRect->height && memcmp(dstRect, srcRect, sizeof(EvoRect))) {
            int dstX2 = dstRect->x + dstRect->width - 1, dstY2 = dstRect->y + dstRect->height - 1;
            int srcX2 = srcRect->x + srcRect->width - 1, srcY2 = srcRect->y + srcRect->height - 1;
            int x1 = WKGLUE_MIN(dstRect->x, srcRect->x), y1 = WKGLUE_MIN(dstRect->y, srcRect->y);
            int x2 = WKGLUE_MAX(dstX2, srcX2), y2 = WKGLUE_MAX(dstY2, srcY2);

            dstRect->x = x1;
            dstRect->y = y1;

            dstRect->width = x2 - x1 + 1;
            dstRect->height = y2 - y1 + 1;
    }
}

static int addToBlitterOperationList(const BlitterOp* operationInfo)
{
    int status = GFX_populateBlitterOp(f_mpfGraphicsClientHandle.clientId, (BlitterOp*) operationInfo);
    if (f_batchBlitEnabled) {
        if (status == CLIENT_ERROR_OUT_OF_MEMORY) {
            /* Blitter list is full, flush it */
            status = GFX_blit(f_mpfGraphicsClientHandle.clientId);
            if (status != CLIENT_ERROR_OK) {
                WK_ERROR_DBG(("%d> GFX_blit failed, status[%d]", __LINE__, status));
            }
            f_pixmapsInBlitList.clear();
            /* Add the current opertion, because it was aborted without list space */
            status = GFX_populateBlitterOp(f_mpfGraphicsClientHandle.clientId, (BlitterOp*)operationInfo);

        }
        if (status == CLIENT_ERROR_OK) {
            switch (operationInfo->opType) {
                case BLITTER_OP_TYPE_FILL:
                    f_pixmapsInBlitList.insert(operationInfo->op.fill.dest.pointer);
                    break;
                case BLITTER_OP_TYPE_SHADE:
                    f_pixmapsInBlitList.insert(operationInfo->op.shade.dest.pointer);
                    break;
                case BLITTER_OP_TYPE_COPY:
                    f_pixmapsInBlitList.insert(operationInfo->op.copy.dest.pointer);
                    f_pixmapsInBlitList.insert(operationInfo->op.copy.source.pointer);
                    break;
                case BLITTER_OP_TYPE_BLEND:
                    f_pixmapsInBlitList.insert(operationInfo->op.blend.dest.pointer);
                    f_pixmapsInBlitList.insert(operationInfo->op.blend.source.pointer);
                    break;
                default:
                    break;
            }
        }
    } else {
        if (status == CLIENT_ERROR_OK) {
            /* Blit always after  GFX_populateBlitterOp*/
            status = GFX_blit(f_mpfGraphicsClientHandle.clientId);
            if (status != CLIENT_ERROR_OK) {
                WK_ERROR_DBG(("%d> GFX_blit failed, status[%d]", __LINE__, status));
            }
        }
    }
    return status;
}

void WKGLUE_SetPageLoadingStatus(bool page_loading)
{
    WK_ENTRY_DBG();
    f_isPageLoading = page_loading;
    WK_EXIT_DBG();
    return;
}
int WKGLUE_UpdateGfxLayerForOutputVideoWindow( WindowRect *outputVideoWindowArea)
{
    int status = CLIENT_ERROR_BAD_PARAM;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();
    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID &&
        outputVideoWindowArea != NULL) {
        GFXArea videoWindow ={0};
        videoWindow.x = outputVideoWindowArea->x;
        videoWindow.y = outputVideoWindowArea->y;
        videoWindow.width = outputVideoWindowArea->width;
        videoWindow.height = outputVideoWindowArea->height;
        WK_DBG(("WKGLUE_UpdateGfxLayerForOutputVideoWindow(): outputVideoWindowArea %d %d %d %d", outputVideoWindowArea->x,
        outputVideoWindowArea->y,
        outputVideoWindowArea->width,
        outputVideoWindowArea->height));
        status = GFX_updateOutputVideoWindow(f_mpfGraphicsClientHandle.clientId,  &videoWindow);
        if (status == CLIENT_ERROR_OK) {
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
        } else {
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            WK_DBG(("WKGLUE_UpdateGfxLayerForOutputVideoWindow(): failed"));
        }
    }else{
        WK_ERROR_DBG(("WKGLUE_UpdateGfxLayerForOutputVideoWindow():Invalid Param or Client not initialized"));
    }
    WK_EXIT_DBG();
    return returnStatus;
}
int WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus( bool state)
{
    int status = CLIENT_ERROR_UNKNOWN;
    int returnStatus = EVO_GRAPHICS_CLIENT_MPF_ERROR;

    WK_ENTRY_DBG();
    if (f_mpfGraphicsClientHandle.clientId != EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID) {
        WK_DBG(("WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus(): state %d", state));
        status = GFX_updateVideoPlaneEnableStatus(f_mpfGraphicsClientHandle.clientId, state);
        if (status == CLIENT_ERROR_OK) {
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
        } else {
            returnStatus = EVO_GRAPHICS_CLIENT_MPF_SUCCESS;
            WK_DBG(("WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus(): failed"));
        }
    } else {
        WK_ERROR_DBG(("WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus():Invalid Param or Client not initialized"));
    }
    WK_EXIT_DBG();
    return returnStatus;
}
// END OF FILE


static unsigned int f_list_id = 1;

/* Only for Debug Purpose */
static unsigned int f_graphicsMemoryUsageCounter = 0;
static unsigned long f_graphicsMemoryUsageSize = 0;


/* End of Globals */


/* Static Fucntions */

static int GetDv3BlitMode(UBYTE opacity, BOOLEAN hasAlpha)
{
    int dv3BlitMode = BLITMODE_ADJUST_ALPHA;
    if (opacity == 255) {
        if (hasAlpha) {
            dv3BlitMode = BLITMODE_TRANSPARENT_BLEND;
        } else {
            dv3BlitMode = BLITMODE_NO_TRANSPARENT;
        }
    }
    return dv3BlitMode;
}

/* End of Static Functions */


void  WKGLUE_GetPlatformScreenResolution(unsigned int *width, unsigned int* height)
{
   WK_ENTRY_DBG();
   
#ifdef FEATURE_OVERLAY_APP
    STATUS status = ERROR;
    UBYTE *url = NULL;
    APPMGR_OVERLAY_PROPERTIES overlay_prop = {0};
    if (WKENGINIT_IsOverlayApp()) {
        status  = APPMGRGetOverlayApplicationProperties(&url, &overlay_prop);
        if (status == OK) {
            *width = overlay_prop.overlay_input_rect.width;
            *height = overlay_prop.overlay_input_rect.height;
            WK_DBG(("APPMGRGetOverlayApplicationProperties returned : w [%d], h [%d]\n", *width, *height));
        } else {
            WK_ERROR_DBG(("APPMGRGetOverlayApplicationProperties failed  [%d]\n", status));
        }
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        *width = APIDavinci_GetCurrentOSDWidth();
        /* Leave the 4 pixel gap for DV3 */
        *height = (APIDavinci_GetCurrentOSDHeight() - 4);
        WK_DBG(("(APIDavinci_GetCurrentOSDWidth) is [%d], (APIDavinci_GetCurrentOSDHeight - 4) is [%d]\n", *width, *height));
    }
    WK_DBG(("width [%d], height [%d]\n", *width,*height));
    WK_EXIT_DBG();
    
    return;
}



int  WKGLUE_GraphicsClientInitialize(void* param, unsigned char is_overlay)
{
    STATUS status = ERROR;
    APPMGR_START_DATA *start = (APPMGR_START_DATA *) param;

    WK_ENTRY_DBG();

    APIClearArea(start->area_tag, 0);
    APIClearArea(start->offscreen_area_tag, 0);
    APIShowArea(start->area_tag, TRUE);
    if (is_overlay == FALSE) {
       status =  APIDavinci_StartEngine(start->area_tag, start->offscreen_area_tag);
       if(status != OK) {
           WK_ERROR_DBG(("APIDavinci_StartEngine failed [%d]", status));
       }

    }

    f_graphicsMemoryUsageCounter = 0;
    f_graphicsMemoryUsageSize = 0;

    WK_DBG(("Graphics Memory Usage Counter [%d] Graphics Memory Usage Size [%d] Bytes",
            f_graphicsMemoryUsageCounter, f_graphicsMemoryUsageSize));
    status = APIDavinci_HDOSDFlip(TRUE);
    WK_DBG(("Graphics enabling HDOSDFlip status %d", status));
    WK_DBG(("Glue Graphics Client Initialized"));
    WK_EXIT_DBG();

    return 0;
}

int  WKGLUE_GraphicsClientTerminate(void* param, unsigned char is_overlay)
{
    STATUS status   = ERROR;
    TAG    area_tag = NULL;

    WK_ENTRY_DBG();

    if (is_overlay == FALSE) {
       status =  APIDavinci_CloseDownEngine();
       if(status != OK) {
          WK_ERROR_DBG(("APIDavinci_CloseDownEngine failed [%d]", status));
       }
    }
    status = APIDavinci_HDOSDFlip(FALSE);
    WK_DBG(("Graphics disabling HDOSDFlip status %d", status));

    WK_DBG(("Graphics Memory Usage Counter [%d] Graphics Memory Usage Size [%d] Bytes",
            f_graphicsMemoryUsageCounter, f_graphicsMemoryUsageSize));


    f_graphicsMemoryUsageCounter = 0;
    f_graphicsMemoryUsageSize = 0;

    area_tag = WKENGINIT_GetGraphicsAreaTag();
    if (NULL != area_tag)
    {
        APIClearArea(area_tag, 0);
    }

    WK_DBG(("Glue Graphics Client Terminated"));
    WK_EXIT_DBG();

    return 0;
}

unsigned int  WKGLUE_GetPixmapMemoryUsageCounter(void)
{
    return f_graphicsMemoryUsageCounter;
}

unsigned long WKGLUE_GetPixmapMemoryUsageSize(void)
{
    return f_graphicsMemoryUsageSize;
}


/*** DV3 Implementation of  GLUE API's ******/

/* Window Surface */
static int  WKGLUE_GetCompositionSurfaceSize(int *width, int *height)
{
    int returnValue = 0;

    WK_ENTRY_DBG();
    if ((width == NULL) || (height == NULL)) {
        WK_ERROR_DBG(("NULL parameter"));
        returnValue = -1;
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
    EvoGraphicsClientContext *graphicsContext = NULL;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("x = %d, y = %d, width = %d, height = %d, zorder = %d, xres = %d, yres = %d", x, y, width, height, zorder, xres, yres));

    if ( x >= 0 && y >= 0 && width > 0 && height > 0) {
        graphicsContext = (EvoGraphicsClientContext*) WKMEMORY_Malloc(sizeof(EvoGraphicsClientContext));
        if (graphicsContext != NULL)
        {
            memset(graphicsContext, 0, sizeof(EvoGraphicsClientContext));
            status = APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN", x, y, width, height, &canvas);
            if (status != OK ) {
                WK_DBG(("APIDavinci_CreateCanvas failed - status %d:File-%s:%d\n", status, __FILE__, __LINE__));
                WKMEMORY_Free(graphicsContext);
                graphicsContext = NULL;
            } else {
                graphicsContext->contextType = EvoGraphicsClientContextType_WindowSurface;
                graphicsContext->contextHandle = canvas;
                graphicsContext->dataPtr = NULL;
                graphicsContext->width = width;
                graphicsContext->height = height;
                graphicsContext->bytesPerLine = width * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
                graphicsContext->pixelDepth = EVO_GRAPHICS_CLIENT_PIXEL_DEPTH;
                WK_DBG(("VISIBLE SCREEN created context [0x%x], canvas [0x%x], width [%d], height [%d]\n", graphicsContext, graphicsContext->contextHandle, width, height));
            }
        } else {
        	WK_ERROR_DBG(("Context Memory Allocation Failed"));
        }
    } else {
       	WK_ERROR_DBG(("Invalid Params"));
    }

    WK_EXIT_DBG();
    return (unsigned int) graphicsContext;
}

static int  WKGLUE_WindowSurfaceDestroy(unsigned int userdata)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext*) userdata;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (graphicsContext != NULL) {
        WK_DBG(("destroying VISIBLE SCREEN context [0x%x], canvas [0x%x]\n", graphicsContext, graphicsContext->contextHandle));
        canvas = graphicsContext->contextHandle;
        /* Check if the context is locked */
        if (graphicsContext->dataPtr != NULL) {
            status = APIDavinci_ReleaseSurfaceMemory(canvas);
            if (status != OK) {
                WK_ERROR_DBG(("APIDavinci_ReleaseSurfaceMemory failed"));
            }
        }
        status = APIDavinci_DestroyCanvas(&canvas);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_DestroyCanvas failed"));
        }
        WKMEMORY_Free(graphicsContext);
        graphicsContext = NULL;
        canvas = NULL;
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }

    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceGetInfo(unsigned int userdata, void **dataptr,
    unsigned int *bpl, short *x, short *y, unsigned short *width,
    unsigned short *height)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext*) userdata;
    int returnValue = -1;

    WK_ENTRY_DBG();
    WK_DBG(("userdata = 0x%x", userdata));

    if ((!userdata) || (!dataptr) || (!bpl) || (!x) || (!y) || (!width) || (!height)) {
        WK_ERROR_DBG(("Invalid parameter(s)"));
    } else {
        if (graphicsContext->contextHandle != NULL) {
            *x = 0U;
            *y = 0U;
            *width = graphicsContext->width;
            *height = graphicsContext->height;
            *bpl = graphicsContext->bytesPerLine;
            returnValue = 0;
        } else {
            WK_ERROR_DBG(("GFX Context is NULL"));
        }
        *dataptr = (void*)userdata; // Pass always drawing canvas context here. Currently its same since we have Visible Screen canvas context only.
    }

    WK_EXIT_DBG();
    return returnValue;
}

static int  WKGLUE_WindowSurfaceSetBounds(unsigned int userdata, int x, int y,
    unsigned int aWidth, unsigned int aHeight)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceInvalidate(unsigned int userdata, int x, int y,
    unsigned int width, unsigned int height)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceLock(unsigned int scene_id)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext*) scene_id;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;
    void *dataPtr = NULL;

    WK_ENTRY_DBG();

    WK_DBG(("Before: Data Ptr [0x%x]", graphicsContext->dataPtr));
    if (graphicsContext != NULL && graphicsContext->contextHandle != NULL) {
        /* Check if the context is locked */
        if (graphicsContext->dataPtr == NULL) {
            canvas = graphicsContext->contextHandle;
            status = APIDavinci_GetSurfaceMemory(canvas, (UBYTE**) &dataPtr);
            if (status != OK) {
                WK_ERROR_DBG(("APIDavinci_GetSurfaceMemory failed"));
            }
            graphicsContext->dataPtr = (void*) dataPtr;
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }
    WK_DBG(("After: Data Ptr [0x%x]", graphicsContext->dataPtr));

    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceUnlock(unsigned int scene_id)
{
    EvoGraphicsClientContext *graphicsContext = (EvoGraphicsClientContext*) scene_id;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (graphicsContext != NULL && graphicsContext->contextHandle != NULL) {
        /* Check if the context is locked */
        if (graphicsContext->dataPtr != NULL) {
            canvas = graphicsContext->contextHandle;
            status = APIDavinci_ReleaseSurfaceMemory(canvas);
            if (status != OK) {
                WK_ERROR_DBG(("APIDavinci_ReleaseSurfaceMemory failed"));
            }
            graphicsContext->dataPtr = NULL;
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }

    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceToFront(unsigned int userdata)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceToBack(unsigned int userdata)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceSetVisible(unsigned int userdata, bool visible)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}

static int  WKGLUE_WindowSurfaceRequestBlend(unsigned int userdata)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return 0;
}


/* Pixmap */
static void*  WKGLUE_CreatePixmapMemory(unsigned int aWidth, unsigned int aHeight,
    unsigned int pixelFormat)
{
    EvoGraphicsClientContext *graphicsContext = NULL;
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;

    WK_ENTRY_DBG();
    WK_DBG(("aWidth = %d, aHeight = %d", aWidth, aHeight));

    if ((aWidth > 0) && (aHeight > 0)) {
        graphicsContext = (EvoGraphicsClientContext*) WKMEMORY_Malloc(sizeof(EvoGraphicsClientContext));
        if (graphicsContext != NULL)
        {
            memset(graphicsContext, 0, sizeof(EvoGraphicsClientContext));
            status = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY", 0, 0, aWidth, aHeight, &canvas);
            if (status != OK ) {
                WK_DBG(("APIDavinci_CreateCanvas failed - status %d:File-%s:%d\n", status, __FILE__, __LINE__));
                WKMEMORY_Free(graphicsContext);
                graphicsContext = NULL;
            } else {
                graphicsContext->contextType = EvoGraphicsClientContextType_PixmapBuffer;
                graphicsContext->contextHandle = canvas;
                graphicsContext->dataPtr = NULL;
                graphicsContext->width = aWidth;
                graphicsContext->height = aHeight;
                graphicsContext->bytesPerLine = aWidth * EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;
                graphicsContext->pixelDepth = EVO_GRAPHICS_CLIENT_PIXEL_DEPTH;

                /* Only for debug */
                f_graphicsMemoryUsageCounter++;
                f_graphicsMemoryUsageSize += graphicsContext->width *
                                             graphicsContext->height *
                                             EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;

            }
        } else {
             WK_ERROR_DBG(("Context Memory Allocation Failed"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Parameters"));
    }

    WK_DBG(("ret = 0x%x", graphicsContext));
    WK_EXIT_DBG();
    return graphicsContext;
}

static void  WKGLUE_DestroyPixmap(void *ptr)
{
    EvoGraphicsClientContext *graphicsContext  = (EvoGraphicsClientContext*) ptr;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("ptr = 0x%x", ptr));

    if (graphicsContext != NULL) {

        /* Only for debug */
        f_graphicsMemoryUsageCounter--;
        f_graphicsMemoryUsageSize -= graphicsContext->width *
                                     graphicsContext->height *
                                     EVO_GRAPHICS_CLIENT_BYTES_PER_PIXEL;

        canvas = graphicsContext->contextHandle;
        /* Check if the context is locked */
        if (graphicsContext->dataPtr != NULL) {
            status = APIDavinci_ReleaseSurfaceMemory(canvas);
            if (status != OK) {
                WK_ERROR_DBG(("APIDavinci_ReleaseSurfaceMemory failed"));
            }
        }
        status = APIDavinci_DestroyCanvas(&canvas);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_DestroyCanvas failed"));
        }
        WKMEMORY_Free(graphicsContext);
        graphicsContext = NULL;
        canvas = NULL;
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }

    WK_EXIT_DBG();
}


/* Common for Pixmap and Window Surface */
static void*  WKGLUE_ContextGetDataPtr(void *ptr)
{
    EvoGraphicsClientContext *graphicsContext  = (EvoGraphicsClientContext*) ptr;
    void* dataPtr = NULL;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("ptr = 0x%x", ptr));

    if (graphicsContext != NULL) {
        /* Check if the context is locked */
        if (graphicsContext->dataPtr == NULL) {
            canvas = graphicsContext->contextHandle;
            status = APIDavinci_GetSurfaceMemory(canvas, (UBYTE**) &dataPtr);
            if (status == OK) {
                graphicsContext->dataPtr = (void*) dataPtr;
            }
            else {
                WK_ERROR_DBG(("APIDavinci_ReleaseSurfaceMemory failed"));
            }
        } else {
            dataPtr = (UBYTE*) graphicsContext->dataPtr;
        }
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }

    WK_DBG(("ret = 0x%x", dataPtr));
    WK_EXIT_DBG();
    return dataPtr;
}

static unsigned int  WKGLUE_ContextGetBytesPerLine(void *ptr)
{
    unsigned int bytesPerLine = 0;
    EvoGraphicsClientContext *graphicsContext  = (EvoGraphicsClientContext*) ptr;

    WK_ENTRY_DBG();
    WK_DBG(("ptr = 0x%x", ptr));

    if (graphicsContext != NULL && graphicsContext->contextHandle != NULL) {
        bytesPerLine = graphicsContext->bytesPerLine;
    } else {
        WK_ERROR_DBG(("GFX Context is NULL"));
    }

    WK_DBG(("ret = 0x%x", bytesPerLine));
    WK_EXIT_DBG();

    return bytesPerLine;
}


/* Blitter */
static unsigned int  WKGLUE_BlitterCreateList(void)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
    return f_list_id++;
}

static void  WKGLUE_BlitterFlushList(unsigned int list_id)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterDestroyList(unsigned int list_id)
{
    WK_ENTRY_DBG();
    WK_DBG(("Not Implemented"));
    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterFill(unsigned int list_id, void *sdata, int x, int y,
    int w, int h, unsigned int color_value)
{
    EvoGraphicsClientContext* graphicsContext = NULL;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (sdata != NULL) {
        graphicsContext = (EvoGraphicsClientContext *) sdata;
        canvas = graphicsContext->contextHandle;
        WK_DBG(("Fill: graphicsContext [0x%x]", graphicsContext));
        WK_DBG(("Fill: canvas [0x%x], color [0x%x]", canvas, color_value));
        WK_DBG(("Fill: Area - x [%d] y [%d] w [%d] h [%d]", x, y, w, h));
        status  = APIDavinci_SetBrushColorRGBA(canvas, color_value);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_SetBrushColorRGBA failed - status %d:File-%s:%d\n", status, __FILE__, __LINE__));
        }
        status  = APIDavinci_FillRect(canvas, x, y, w, h);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_FillRect has failed - status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("Invalid Param"));
    }

    WK_EXIT_DBG();

}

static void  WKGLUE_BlitterShade(unsigned int list_id, void *sdata, int x, int y,
    int w, int h, unsigned int color_value)
{
    EvoGraphicsClientContext* graphicsContext = NULL;
    DavinciCanvas *canvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();
    if (sdata != NULL) {
        graphicsContext = (EvoGraphicsClientContext *) sdata;
        canvas = graphicsContext->contextHandle;
        WK_DBG(("Shade: graphicsContext [0x%x]", graphicsContext));
        WK_DBG(("Shade: canvas [0x%x], color [0x%x]", canvas, color_value));
        WK_DBG(("Shade: Area - x [%d] y [%d] w [%d] h [%d]", x, y, w, h));
        status  = APIDavinci_SetBrushColorRGBA(canvas, color_value);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_SetBrushColorRGBA failed - status %d:File-%s:%d\n", status, __FILE__, __LINE__));
        }
        status  = APIDavinci_ShadeRect(canvas, x, y, w, h);
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_ShadeRect has failed - status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("Invalid Param"));
    }
    WK_EXIT_DBG();

}

static void  WKGLUE_BlitterCopy(unsigned int list_id, void *src_sdata, int src_x,
    int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y,
    unsigned char opacity)
{
    EvoGraphicsClientContext* srcGraphicsContext = NULL;
    EvoGraphicsClientContext* dstGraphicsContext = NULL;
    DavinciCanvas *srcCanvas = NULL;
    DavinciCanvas *dstCanvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (src_sdata != NULL && dst_sdata != NULL) {
        srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
        dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
        srcCanvas = srcGraphicsContext->contextHandle;
        dstCanvas = dstGraphicsContext->contextHandle;
        WK_DBG(("Copy: Src canvas [0x%x]", srcCanvas));
        WK_DBG(("Copy: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("Copy: Dst canvas [0x%x]", dstCanvas));
        WK_DBG(("Copy: Dst Area - x [%d] y [%d]", dst_x, dst_y));
        WK_DBG(("Copy: Opacity [%d]", opacity));
        status  = APIDavinci_Blit(dstCanvas, dst_x, dst_y, src_x + src_w, src_y + src_h,
                                  srcCanvas, src_x, src_y, src_x + src_w, src_y + src_h,
                                  opacity, GetDv3BlitMode(opacity, FALSE));
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_Blit has failed"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Params"));
    }

    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterResize(unsigned int list_id, void *src_sdata, int src_x,
    int src_y, int src_w, int src_h, void *dst_sdata, int dst_x, int dst_y,
    int dst_w, int dst_h, unsigned char opacity)
{
    EvoGraphicsClientContext* srcGraphicsContext = NULL;
    EvoGraphicsClientContext* dstGraphicsContext = NULL;
    DavinciCanvas *srcCanvas = NULL;
    DavinciCanvas *dstCanvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (src_sdata != NULL && dst_sdata != NULL) {
        srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
        dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
        srcCanvas = srcGraphicsContext->contextHandle;
        dstCanvas = dstGraphicsContext->contextHandle;
        WK_DBG(("Resize: Src canvas [0x%x]", srcCanvas));
        WK_DBG(("Resize: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("Resize: Dst canvas [0x%x]", dstCanvas));
        WK_DBG(("Resize: Dst Area - x [%d] y [%d] w [%d] h [%d]", dst_x, dst_y, dst_w, dst_h));
        WK_DBG(("Resize: Opacity [%d]", opacity));
        status  = APIDavinci_Blit(dstCanvas, dst_x, dst_y, dst_x + dst_w, dst_y + dst_h,
                                  srcCanvas, src_x, src_y, src_x + src_w, src_y + src_h,
                                  opacity, GetDv3BlitMode(opacity, FALSE));
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_Blit has failed"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Params"));
    }

    WK_EXIT_DBG();
}

static void  WKGLUE_BlitterResizeAndBlend(unsigned int list_id, void *src_sdata,
    int src_x, int src_y, int src_w, int src_h, void *dst_sdata, int dst_x,
    int dst_y, int dst_w, int dst_h, unsigned char opacity)
{
    EvoGraphicsClientContext* srcGraphicsContext = NULL;
    EvoGraphicsClientContext* dstGraphicsContext = NULL;
    DavinciCanvas *srcCanvas = NULL;
    DavinciCanvas *dstCanvas = NULL;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if (src_sdata != NULL && dst_sdata != NULL) {
        srcGraphicsContext = (EvoGraphicsClientContext*) src_sdata;
        dstGraphicsContext = (EvoGraphicsClientContext*) dst_sdata;
        srcCanvas = srcGraphicsContext->contextHandle;
        dstCanvas = dstGraphicsContext->contextHandle;
        WK_DBG(("ResizeBlend: Src canvas [0x%x]", srcCanvas));
        WK_DBG(("ResizeBlend: Src Area - x [%d] y [%d] w [%d] h [%d]", src_x, src_y, src_w, src_h));
        WK_DBG(("ResizeBlend: Dst canvas [0x%x]", dstCanvas));
        WK_DBG(("ResizeBlend: Dst Area - x [%d] y [%d] w [%d] h [%d]", dst_x, dst_y, dst_w, dst_h));
        WK_DBG(("ResizeBlend: Opacity [%d]", opacity));
        status  = APIDavinci_Blit(dstCanvas, dst_x, dst_y, dst_x + dst_w, dst_y + dst_h,
                                  srcCanvas, src_x, src_y, src_x + src_w, src_y + src_h,
                                  opacity, GetDv3BlitMode(opacity, TRUE));
        if (status != OK) {
            WK_ERROR_DBG(("APIDavinci_Blit has failed"));
        }
    } else {
          WK_ERROR_DBG(("Invalid Params"));
    }

    WK_EXIT_DBG();
}
int WKGLUE_UpdateGfxLayerForOutputVideoWindow( WindowRect *outputVideoWindowArea)
{
    /*in Single process, updating output video in Graphics is done by ENGAPISystemEnableIOVideoWindows(system.c)*/
    return OK;
}
int WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus( bool state)
{
    /*in Single process, updating output video plane status in Graphics is done by ENGAPISystemEnableVideoPlane(system.c)*/
    return OK;
}
/***** End of Glue API's ****/
/* END OF FILE */


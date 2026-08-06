#include "GraphicsCommonMock.h"

/*
 * C Wrapper Functions for Graphics API
 *
 * These functions delegate to the mock class instance
 * allowing the C API to be mocked for L2 component testing
 */

extern "C" {

/* Canvas operations */
STATUS APIDavinci_CreateCanvas(UBYTE *driverType, LONG x, LONG y, LONG width, LONG height, DavinciCanvas **returnResult)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_CreateCanvas(driverType, x, y, width, height, returnResult);
}

STATUS APIDavinci_DestroyCanvas(DavinciCanvas **canvas)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_DestroyCanvas(canvas);
}

STATUS APIDavinci_CreateCanvasFromImageData(UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_CreateCanvasFromImageData(driverName, imageData, imageDataLen, returnResult);
}

/* Rectangle drawing */
STATUS APIDavinci_FillRect(DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_FillRect(canvas, x, y, width, height);
}

STATUS APIDavinci_ClearRect(DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_ClearRect(canvas, x, y, width, height);
}

/* Text operations */
STATUS APIDavinci_DrawText(DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_DrawText(canvas, string, x, y);
}

/* Blitting operations */
STATUS APIDavinci_Blit_Ext(DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                           DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                           ULONG blitParam, ULONG blitMode, TAG *imageTAG)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_Blit_Ext(canvas, dx1, dy1, dx2, dy2, source, sx1, sy1, sx2, sy2, blitParam, blitMode, imageTAG);
}

/* Font operations */
STATUS APIDavinci_CreateFont(UBYTE *name, LONG size, DavinciFont **returnResult)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_CreateFont(name, size, returnResult);
}

STATUS APIDavinci_SetFont(DavinciCanvas *canvas, DavinciFont *font)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_SetFont(canvas, font);
}

STATUS APIDavinci_UnregisterFont(CORE_FONT *coreFont)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_UnregisterFont(coreFont);
}

STATUS APIDavinci_UpdateFontScriptList(FONT_NAME_LIST *fontNames)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_UpdateFontScriptList(fontNames);
}

/* Plane operations */
STATUS APIDavinci_CreatePlane(DavinciPlaneParams *planeParams, void **planeID)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_CreatePlane(planeParams, planeID);
}

STATUS APIDavinci_DestroyPlane(void *planeID)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_DestroyPlane(planeID);
}

STATUS APIDavinci_SetVisibility(void *planeID, BOOLEAN visibility)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_SetVisibility(planeID, visibility);
}

/* Screen dimension queries */
USHORT APIDavinci_GetCurrentOSDHeight()
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_GetCurrentOSDHeight();
}

USHORT APIDavinci_GetCurrentOSDWidth()
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_GetCurrentOSDWidth();
}

STATUS APIDavinci_GetColourDepth(COLOUR_DEPTH *colour_depth)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_GetColourDepth(colour_depth);
}

STATUS APIDavinci_GetRealCanvasDimensions(DavinciCanvas *canvas, LONG *width, LONG *height)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_GetRealCanvasDimensions(canvas, width, height);
}

STATUS APIDavinci_GetInputResolution(USHORT *resolution)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_GetInputResolution(resolution);
}

/* Color and brush operations */
STATUS APIDavinci_SetBrushColorRGBA(DavinciCanvas *canvas, ULONG rgba)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_SetBrushColorRGBA(canvas, rgba);
}

/* Screen locking operations */
STATUS APIDavinci_OnscreenLock(USHORT timeout)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_OnscreenLock(timeout);
}

STATUS APIDavinci_OnscreenUnlock()
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_OnscreenUnlock();
}

/* Cache operations */
STATUS APIDavinci_PurgeCanavsCache(ULONG cacheID[], ULONG listSize)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_PurgeCanavsCache(cacheID, listSize);
}

/* Output area configuration */
STATUS APIDavinci_SetSDOutputArea(USHORT x, USHORT y, USHORT width, USHORT height)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_SetSDOutputArea(x, y, width, height);
}

/* Resolution configuration */
STATUS APIDavinci_SetInputResolution(ULONG resolution)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_SetInputResolution(resolution);
}

/* Video plane notifications */
STATUS APIDavinci_NotifyVideoPlaneStatus(BOOLEAN enabled)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_NotifyVideoPlaneStatus(enabled);
}

STATUS APIDavinci_NotifyOutputVideoWindowParams(LONG x, LONG y, LONG width, LONG height)
{
    return GetInstance<GraphicsCommonMock>().APIDavinci_NotifyOutputVideoWindowParams(x, y, width, height);
}

/* Legacy Graphics operations */
TAG LGGetCanvas(TAG area_tag)
{
    return GetInstance<GraphicsCommonMock>().LGGetCanvas(area_tag);
}

/* Davinci Service cleanup operations */
STATUS DavinciService_cleanUpOnCrash(int32_t clientHandle, void *planeHandle)
{
    return GetInstance<GraphicsCommonMock>().DavinciService_cleanUpOnCrash(clientHandle, planeHandle);
}

/* HDI graphics surface API */
void HDSurface_attach(void)
{
    GetInstance<GraphicsCommonMock>().HDSurface_attach();
}

} /* extern "C" */

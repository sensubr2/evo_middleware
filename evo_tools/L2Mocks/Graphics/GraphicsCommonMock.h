#ifndef __GRAPHICS_COMMON_MOCK_H__
#define __GRAPHICS_COMMON_MOCK_H__

#include <cstdint>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "EvoMockBase.h"


/* Graphics API headers */
extern "C" {

#include "type.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciheap.h"
#include "davinci_canvascache.h"

}

/* apiscrmn.h (pulled in transitively above) does "#define FAIL 1", which
 * silently clobbers gtest's "#define FAIL() GTEST_FAIL()" macro (already
 * included above) since it is the later definition in this translation
 * unit. Restore gtest's FAIL() so the ASSERT and EXPECT machinery and any
 * direct FAIL() calls in test files including this mock header behave
 * as gtest expects. */

#ifdef FAIL
#undef FAIL
#endif
#define FAIL() GTEST_FAIL()

/*
 * GraphicsCommonMock class
 *
 * L2 Mock for Davinci Graphics API functions
 * Provides mock implementations for graphics rendering, canvas, plane, and font operations
 */
class GraphicsCommonMock : public EvoModuleMock
{
public:
    GraphicsCommonMock() = default;
    ~GraphicsCommonMock() = default;

    /* Canvas operations */
    MOCK_METHOD(STATUS, APIDavinci_CreateCanvas,
        (UBYTE *driverType, LONG x, LONG y, LONG width, LONG height, DavinciCanvas **returnResult), ());
    MOCK_METHOD(STATUS, APIDavinci_DestroyCanvas,
        (DavinciCanvas **canvas), ());
    MOCK_METHOD(STATUS, APIDavinci_CreateCanvasFromImageData,
        (UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult), ());

    /* Rectangle drawing */
    MOCK_METHOD(STATUS, APIDavinci_FillRect,
        (DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height), ());
    MOCK_METHOD(STATUS, APIDavinci_ClearRect,
        (DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height), ());

    /* Text operations */
    MOCK_METHOD(STATUS, APIDavinci_DrawText,
        (DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y), ());

    /* Blitting operations */
    MOCK_METHOD(STATUS, APIDavinci_Blit_Ext,
        (DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
         DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
         ULONG blitParam, ULONG blitMode, TAG *imageTAG), ());

    /* Font operations */
    MOCK_METHOD(STATUS, APIDavinci_CreateFont,
        (UBYTE *name, LONG size, DavinciFont **returnResult), ());
    MOCK_METHOD(STATUS, APIDavinci_SetFont,
        (DavinciCanvas *canvas, DavinciFont *font), ());
    MOCK_METHOD(STATUS, APIDavinci_UnregisterFont,
        (CORE_FONT *coreFont), ());
    MOCK_METHOD(STATUS, APIDavinci_UpdateFontScriptList,
        (FONT_NAME_LIST *fontNames), ());

    /* Plane operations */
    MOCK_METHOD(STATUS, APIDavinci_CreatePlane,
        (DavinciPlaneParams *planeParams, void **planeID), ());
    MOCK_METHOD(STATUS, APIDavinci_DestroyPlane,
        (void *planeID), ());
    MOCK_METHOD(STATUS, APIDavinci_SetVisibility,
        (void *planeID, BOOLEAN visibility), ());

    /* Screen dimension queries */
    MOCK_METHOD(USHORT, APIDavinci_GetCurrentOSDHeight, (), ());
    MOCK_METHOD(USHORT, APIDavinci_GetCurrentOSDWidth, (), ());
    MOCK_METHOD(STATUS, APIDavinci_GetColourDepth,
        (COLOUR_DEPTH *colour_depth), ());
    MOCK_METHOD(STATUS, APIDavinci_GetRealCanvasDimensions,
        (DavinciCanvas *canvas, LONG *width, LONG *height), ());
    MOCK_METHOD(STATUS, APIDavinci_GetInputResolution,
        (USHORT *resolution), ());

    /* Color and brush operations */
    MOCK_METHOD(STATUS, APIDavinci_SetBrushColorRGBA,
        (DavinciCanvas *canvas, ULONG rgba), ());

    /* Screen locking operations */
    MOCK_METHOD(STATUS, APIDavinci_OnscreenLock,
        (USHORT timeout), ());
    MOCK_METHOD(STATUS, APIDavinci_OnscreenUnlock, (), ());

    /* Cache operations */
    MOCK_METHOD(STATUS, APIDavinci_PurgeCanavsCache,
        (ULONG cacheID[], ULONG listSize), ());

    /* Output area configuration */
    MOCK_METHOD(STATUS, APIDavinci_SetSDOutputArea,
        (USHORT x, USHORT y, USHORT width, USHORT height), ());

    /* Resolution configuration */
    MOCK_METHOD(STATUS, APIDavinci_SetInputResolution,
        (ULONG resolution), ());

    /* Video plane notifications */
    MOCK_METHOD(STATUS, APIDavinci_NotifyVideoPlaneStatus,
        (BOOLEAN enabled), ());
    MOCK_METHOD(STATUS, APIDavinci_NotifyOutputVideoWindowParams,
        (LONG x, LONG y, LONG width, LONG height), ());
    
    /* Legacy Graphics operations */
    MOCK_METHOD(TAG, LGGetCanvas, (TAG area_tag), ());
    
    /* Davinci Service cleanup operations */
    MOCK_METHOD(STATUS, DavinciService_cleanUpOnCrash, (int32_t clientHandle, void *planeHandle), ());

    /* HDI graphics surface API */
    MOCK_METHOD(void, HDSurface_attach, (), ());
};

#endif /* __GRAPHICS_COMMON_MOCK_H__ */

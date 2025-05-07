/*****************************************************************************
 *
 *  openvgdc.c - Implements OpenVG device context
 *
 *  Copyright (C) 2009, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsconfig.h"

#ifdef TS_ENABLE_OPENVG

#include "openvgdc.h"
#include "tsitype.h"    /* include iType headers. Note that this implementation is iType specific. */
#include "tsrender.h"
#include "tsmem.h"
#include "tsglypos.h"   /* for TsGlyphID_NOP */


/* Private typedefs and defines */

/* A structure to wrap information about an OpenVG path or image object */
typedef struct OpenVGImageInfo_
{
    TsGlyphImage img;
    int vgHandle;       /* opaque handle to the object returned by the OpenVG library */
    TsBool isVGPath;    /* true if the object is a VGPath, false if it is a VGImage */
} OpenVGImageInfo;


/* A structure that wraps information about a VGFont and its contents */
typedef struct VGFontContainer_
{
    VGFont vgFont;                      /* opaque handle to the OpenVG library object */
    TsDynamicArray /* <> */ gids;       /* list of gids that are in the VGFont */
    TsFontStyle *fontStyle;             /* the fontstyle with which the glyphs in the VGFont are created */
    TsGlyphLayer layer;                 /* the layer that the glyphs in the VGfont are created for (needed (only?) since offsets may be different for text/edge layers)*/
} VGFontContainer;

#define MAX_EXPECTED_RUN_LENGTH 128


/*
 * Helper function to convert error code to a string
 */
TsChar*
VGErrorCodeToString(VGErrorCode err)
{
    switch (err)
    {
    case VG_NO_ERROR:                       return("VG_NO_ERROR");
    case VG_BAD_HANDLE_ERROR:               return("VG_BAD_HANDLE_ERROR");
    case VG_ILLEGAL_ARGUMENT_ERROR:         return("VG_ILLEGAL_ARGUMENT_ERROR");
    case VG_OUT_OF_MEMORY_ERROR:            return("VG_OUT_OF_MEMORY_ERROR");
    case VG_PATH_CAPABILITY_ERROR:          return("VG_PATH_CAPABILITY_ERROR");
    case VG_UNSUPPORTED_IMAGE_FORMAT_ERROR: return("VG_UNSUPPORTED_IMAGE_FORMAT_ERROR");
    case VG_UNSUPPORTED_PATH_FORMAT_ERROR:  return("VG_UNSUPPORTED_PATH_FORMAT_ERROR");
    case VG_IMAGE_IN_USE_ERROR:             return("VG_IMAGE_IN_USE_ERROR");
    case VG_NO_CONTEXT_ERROR:               return("VG_NO_CONTEXT_ERROR");
    default:                                return("unknown");
    }
}


#define VERIFY_CONTEXT  if (EGL_NO_CONTEXT == eglGetCurrentContext()) return TS_ERR_IMAGE_TYPE_NOT_SUPPORTED;

/*
 * Function to create a VGPath or VGImage object.
 *
 * The iType FS_VGGLYPH ptr should have been placed at img->bits prior to calling this function.
 *
 * The created VG object is placed at vgInfo->vgHandle
 */
static TsResult
createVGObject(TsFontStyle *style, OpenVGImageInfo *vgInfo)
{
    TsResult result;
    VGErrorCode vgResult;
    FS_VGGLYPH *vgglyph;

    vgglyph = (FS_VGGLYPH *)vgInfo->img.bits; /*lint !e826 */

    result = TS_OK;

    switch (vgglyph->type)
    {
    case FS_VGPATHSCALED:
    case FS_VGPATHUNSCALED:
        {
            VGPath vgPath;
            FS_VGPATHDATA *fsVgPathData;

            vgPath = VG_INVALID_HANDLE;

            fsVgPathData = (FS_VGPATHDATA *)vgglyph->vgdata; /*lint !e826 */

            if (fsVgPathData->numSegments != 0)
            {
                VGfloat scale;

                scale = 1.0f;

                if (vgglyph->type == FS_VGPATHUNSCALED)
                {
                    TsFontParam fontParam;

                    TsFontStyle_getFontParams(style, &fontParam);
                    scale = fsVgPathData->scale * (VGfloat)(fontParam.size / 65536.0);
                }

                vgPath = vgCreatePath(VG_PATH_FORMAT_STANDARD, VG_PATH_DATATYPE_F, scale, 0.0f,
                                    fsVgPathData->numSegments, fsVgPathData->numCoord,
                                    (unsigned int)VG_PATH_CAPABILITY_ALL);
                vgResult = vgGetError();
                if ((vgPath == VG_INVALID_HANDLE) || (VG_NO_ERROR != vgResult))
                {
                    TS_PRINTF(("vgCreatePath failed in createVGObject(). Error code %d\n", vgResult));
                    return TS_ERR_DC;
                }

                /* transfer path data to new VGPath */
                vgAppendPathData(vgPath, fsVgPathData->numSegments, fsVgPathData->pathSegments, fsVgPathData->pathData);
                vgResult = vgGetError();
                if (VG_NO_ERROR != vgResult)
                {
                    TS_PRINTF(("vgAppendData failed in createVGObject(). Error code %d\n", vgResult));
                    vgDestroyPath(vgPath);
                    return TS_ERR_DC;
                }
            }
            else
            {
                /* space character */
            }

            /* assign output */
            vgInfo->vgHandle = vgPath;
            vgInfo->isVGPath = TRUE;
        }
        break;
    case FS_VGBITMAP:
    case FS_VGGRAYMAP:
        {
            VGImage vgImage;
            VGImageFormat dataFormat;
            FS_VGIMAGEDATA *fsImgData;

            vgImage = VG_INVALID_HANDLE;

            fsImgData = (FS_VGIMAGEDATA *)vgglyph->vgdata; /*lint !e826 */

            if (fsImgData->stride != 0)
            {
                dataFormat = (vgglyph->type == FS_VGBITMAP) ? VG_BW_1 : VG_A_8;

                /* create image */
                vgImage = vgCreateImage(dataFormat, fsImgData->width, fsImgData->height, VG_IMAGE_QUALITY_NONANTIALIASED);
                vgResult = vgGetError();
                if ((vgImage == VG_INVALID_HANDLE) || (VG_NO_ERROR != vgResult))
                {
                    TS_PRINTF(("vgCreateImage failed in createVGObject(). Error code %d\n", vgResult));
                    return TS_ERR_DC;
                }

                /* transfer image data to new VGImage */
                vgImageSubData(vgImage, fsImgData->pixels, fsImgData->stride, dataFormat,
                                0, 0, fsImgData->width, fsImgData->height);
                vgResult = vgGetError();
                if (VG_NO_ERROR != vgResult)
                {
                    TS_PRINTF(("vgImageSubData failed in createVGObject(). Error code %d\n", vgResult));
                    vgDestroyImage(vgImage);
                    return TS_ERR_DC;
                }
            }
            else
            {
                /* space character */
            }

            /* assign output */
            vgInfo->img.xOffset = vgInfo->img.xOffset + (TsInt16)TsFixed_round(vgglyph->lo_x);
            vgInfo->img.yOffset = vgInfo->img.yOffset + (TsInt16)TsFixed_round(vgglyph->lo_y);
            vgInfo->vgHandle = vgImage;
            vgInfo->isVGPath = FALSE;
        }
        break;
    default:
        result = TS_ERR_IMAGE_TYPE_NOT_SUPPORTED;
        break;
    }

    return result;
}


static void
destroyVGObject(OpenVGImageInfo *vgInfo)
{
    if (vgInfo->vgHandle == VG_INVALID_HANDLE)
        return;

    if (vgInfo->isVGPath)
        vgDestroyPath(vgInfo->vgHandle);
    else
        vgDestroyImage(vgInfo->vgHandle);

    vgInfo->vgHandle = VG_INVALID_HANDLE;
}


static void
TsVGFontContainerDone(void *v)
{
    VGFontContainer* vgfc;

    vgfc = (VGFontContainer *) v;

    vgDestroyFont(vgfc->vgFont);

    TsDynamicArray_done(&vgfc->gids);

    TsFontStyle_releaseHandle(vgfc->fontStyle);
}



static VGFontContainer *
getVGFont(OpenvgDC *vgDC, TsFontStyle *style, TsGlyphLayer layer)
{
    TsLength l;
    TsInt32 i;
    VGFontContainer *vgfc;
    VGFontContainer newVgfc;
    TsResult result;

    /* look through the list of VGFont container objects, and see if there is one
       that matches the requested settings. Currently the hash items are the
       fontstyle and the layer. */

    l = TsDynamicArray_length(&vgDC->vgFontArray);

    for (i = 0; i < l; i++)
    {
        vgfc = TsDynamicArray_element(&vgDC->vgFontArray, i);
        if (vgfc == NULL) /* error */
            return (NULL);

        if ((vgfc->fontStyle == style) && (vgfc->layer == layer))
            return vgfc; /* found a match */
    }

    /* we didn't find one, so create one */

    newVgfc.fontStyle = TsFontStyle_copyHandle(style);
    newVgfc.layer = layer;

    result = TsDynamicArray_initex(&newVgfc.gids, vgDC->base.memMgr,
                                   sizeof(TsUInt32), NULL, NULL, TsInt32_compare, NULL);

    if (result == TS_OK)
        result = TsDynamicArray_setGrowthElemCount(&newVgfc.gids, 32);

    if (result != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsDynamicArray_setGrowthElemCount always returns TS_OK. */
        /* Code left as is in case that changes later.             */
        TsDynamicArray_done(&newVgfc.gids); 
        return (NULL);
    }

    newVgfc.vgFont = vgCreateFont(1024/* size hint */);
    if ((newVgfc.vgFont == VG_INVALID_HANDLE) || (VG_NO_ERROR != vgGetError()))
    {
        TsDynamicArray_done(&newVgfc.gids);
        return (NULL);
    }

    if (-1 == TsDynamicArray_append(&vgDC->vgFontArray, &newVgfc))
    {
        TsDynamicArray_done(&newVgfc.gids);
        return (NULL);
    }

    i = TsDynamicArray_length(&vgDC->vgFontArray) - 1;

    return (TsDynamicArray_element(&vgDC->vgFontArray, i));
}


static TsResult
insertVgObjectIntoVgFont(VGFontContainer *vgFontWrapper, OpenVGImageInfo *vgImageInfo, TsUInt16 glyphID)
{
    TsResult result;
    VGErrorCode vgResult;
    VGfloat glyphOrigin[2], escapement[2];

    result = TS_OK;

    glyphOrigin[0] = -(VGfloat)vgImageInfo->img.xOffset;
    glyphOrigin[1] = -(VGfloat)vgImageInfo->img.yOffset;
    escapement[0] = 0.0;
    escapement[1] = 0.0;

    /* add the GID to the list */
    if (-1 == TsDynamicArray_insert(&vgFontWrapper->gids, &glyphID))
    {
        /* IDEA -- add messaging to this object so we can broadcast that more memory is needed */
        return (TS_ERR_REALLOC_FAIL);
    }

    /* put the vg object into the VGFont */
    if (vgImageInfo->isVGPath)
    {
        vgSetGlyphToPath(vgFontWrapper->vgFont, glyphID, vgImageInfo->vgHandle,
                         (VGboolean)(vgImageInfo->img.type == TS_IMAGE_VGPATHSCALED ? TRUE : FALSE),
                         glyphOrigin, escapement);
        CHECK_VG_RESULT(vgSetGlyphToPath);
    }
    else
    {
        vgSetGlyphToImage(vgFontWrapper->vgFont, glyphID, vgImageInfo->vgHandle,
                          glyphOrigin, escapement);
        CHECK_VG_RESULT(vgSetGlyphToImage);
    }

    if (vgResult == VG_OUT_OF_MEMORY_ERROR)
    {
        result = TS_ERR_REALLOC_FAIL;
    }

    if (result != TS_OK)
        TsDynamicArray_removeLast(&vgFontWrapper->gids);

    return result;
}


static void deallocateScratchSpace(OpenvgDC *vgDC)
{
    TsMemMgr *m;

    m = vgDC->base.memMgr;

    TsMemMgr_free(m, vgDC->glyphIndices);
    TsMemMgr_free(m, vgDC->Xadjustments);
    TsMemMgr_free(m, vgDC->Yadjustments);

    vgDC->glyphIndices = NULL;
    vgDC->Xadjustments = NULL;
    vgDC->Yadjustments = NULL;

    vgDC->scratchSize = 0;
}

static TsResult
allocateScratchSpace(OpenvgDC *vgDC, TsInt32 arraySize)
{
    TsMemMgr *m;

    m = vgDC->base.memMgr;

    deallocateScratchSpace(vgDC);

    vgDC->glyphIndices = TsMemMgr_calloc(m, arraySize, sizeof(VGuint));
    vgDC->Xadjustments = TsMemMgr_calloc(m, arraySize, sizeof(VGfloat));
    vgDC->Yadjustments = TsMemMgr_calloc(m, arraySize, sizeof(VGfloat));

    if ((vgDC->glyphIndices == NULL) || (vgDC->Xadjustments == NULL) || (vgDC->Yadjustments == NULL))
    {
        deallocateScratchSpace(vgDC);

        return (TS_ERR_MALLOC_FAIL);
    }

    vgDC->scratchSize = arraySize;

    return (TS_OK);
}


static TsResult
drawRunOfVgGlyphs(OpenvgDC *vgDC, VGFontContainer *vgFontWrapper, TsDisplayListEntry *entry,
                  TsInt32 numGlyphs, TsColor color, TsInt32 x, TsInt32 y)
{
    TsResult result;
    VGErrorCode vgResult;
    TsInt32 i;
    VGMatrixMode currentMode;
    VGImageMode currentImgMode;
    VGPaint glyphPaint;
    TsDisplayListEntry *nextDrawnGlyph;
    VGfloat firstGlyphOrigin[2];
    VGfloat glyphColor[4];
    VGfloat origMatrix[9];
    TsPoint previousPosition, nextPosition;

    result = TS_OK;

    VERIFY_CONTEXT;

    /* get current settings */
    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    currentImgMode = (VGImageMode)vgGeti(VG_IMAGE_MODE);
    vgGetMatrix(origMatrix);

    /* set settings */
    vgSeti(VG_IMAGE_MODE, VG_DRAW_IMAGE_STENCIL);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_GLYPH_USER_TO_SURFACE);
    vgLoadMatrix(origMatrix);

    /* skip past any no ops and reduce the number of glyphs by the number of no-ops */
    i = 0;
    while ((entry->glyphID == TsGlyphID_NOP) && (i < numGlyphs))
    {
        i++;
        entry++;
    };

    if (i == numGlyphs)
        return TS_OK; /* nothing to draw on this line */

    numGlyphs -= i;

    /* set the glyph origin to the location of the first non-no op glyph */
    firstGlyphOrigin[0] = (VGfloat)(x+TsFixed_round(entry->glyphX));
    firstGlyphOrigin[1] = (VGfloat)(-y-TsFixed_round(entry->glyphY));
    vgSetfv(VG_GLYPH_ORIGIN, 2, firstGlyphOrigin);
    CHECK_VG_RESULT(vgSetfv);

    /* set the color */
    TSCOLOR2VGCOLOR(color, glyphColor);
    glyphPaint = vgCreatePaint();
    vgSetParameterfv(glyphPaint, VG_PAINT_COLOR, 4, glyphColor);
    vgSetPaint(glyphPaint, VG_FILL_PATH);
    CHECK_VG_RESULT(vgSetPaint);

    vgMultMatrix(vgDC->transformMatrix);
    CHECK_VG_RESULT(vgMultMatrix);

    /* create the list of GIDs and the offsets */
    if (numGlyphs > vgDC->scratchSize)
    {
        result = allocateScratchSpace(vgDC, numGlyphs);
        TS_CHECK_RESULT(result);
    }

    previousPosition.x = (TsInt32)firstGlyphOrigin[0];
    previousPosition.y = -(TsInt32)firstGlyphOrigin[1];
    nextDrawnGlyph = entry+1;

    for (i = 0; i < numGlyphs; i++, nextDrawnGlyph++)
    {
        /* skip any no ops */
        while (nextDrawnGlyph->glyphID == TsGlyphID_NOP)
        {
            nextDrawnGlyph++;
            numGlyphs--;
        }

        nextPosition.x = x + TsFixed_round(nextDrawnGlyph->glyphX);
        nextPosition.y = y + TsFixed_round(nextDrawnGlyph->glyphY);

        vgDC->glyphIndices[i] = (VGuint)entry->glyphID;
        vgDC->Xadjustments[i] = (VGfloat)(nextPosition.x - previousPosition.x);
        vgDC->Yadjustments[i] = -(VGfloat)(nextPosition.y - previousPosition.y);

        previousPosition = nextPosition;
        entry = nextDrawnGlyph;
    }

    if (i > 0)
    {
        vgDrawGlyphs(vgFontWrapper->vgFont, i, vgDC->glyphIndices, vgDC->Xadjustments,
                     vgDC->Yadjustments, VG_FILL_PATH, VG_TRUE);
        CHECK_VG_RESULT(vgDrawGlyphs);
    }

    vgDestroyPaint(glyphPaint);

    /* restore original values */
    vgSeti(VG_MATRIX_MODE, currentMode);
    vgLoadMatrix(origMatrix);
    vgSeti(VG_IMAGE_MODE, currentImgMode);

    return result;
}



/***** Implement virtual functions *****/

static TsResult
OpenvgDC_getPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor *color)
{
    VGErrorCode vgResult;
    TsResult result;
    VGMatrixMode currentMode;
    VGfloat m[9];

    if((dc == NULL) || (color == NULL))
        return TS_ERR_DC;

    VERIFY_CONTEXT;

    result = TS_OK;

    /* get the current mode */
    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_IMAGE_USER_TO_SURFACE);

    vgGetMatrix(m);

    /* Get the pixel in aRBG form, so it is the same as a TsColor */
    vgReadPixels(color, 4, VG_sARGB_8888, x, (VGint)m[7]-y, 1, 1);
    CHECK_VG_RESULT(vgReadPixels);

    vgSeti(VG_MATRIX_MODE, currentMode);

    return result;
}

static TsResult
OpenvgDC_setPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor color)
{
    VGErrorCode vgResult;
    TsResult result;
    VGMatrixMode currentMode;
    VGfloat m[9];

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    VERIFY_CONTEXT;

    result = TS_OK;

    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_IMAGE_USER_TO_SURFACE);

    vgGetMatrix(m);

    vgWritePixels(&color, 4, VG_sARGB_8888, x, (VGint)m[7]-y, 1, 1);
    CHECK_VG_RESULT(vgWritePixels);

    vgSeti(VG_MATRIX_MODE, currentMode);

    return result;
}

static TsResult
OpenvgDC_getDeviceClip(TsDC *dc, TsRect *clipRect, TsBool *haveClip)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(clipRect);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(haveClip);

    *haveClip = FALSE;

    return TS_OK;
}

static TsResult
OpenvgDC_setDeviceClip(TsDC *dc, TS_CONST TsRect *clipRect)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(clipRect);

    /* IDEA -- set the scissor rect to the passed in clipRect? */

    return TS_ERR_FUNCTION_NOT_SUPPORTED;
}

static TsResult
OpenvgDC_fillRect(TsDC *dc, TS_CONST TsRect *rect, TsColor color)
{
    TsResult result;
    VGErrorCode vgResult;
    VGPath rectPath;
    VGubyte rectCmds[] = {VG_MOVE_TO_ABS, VG_LINE_TO_ABS, VG_LINE_TO_ABS, VG_LINE_TO_ABS, VG_CLOSE_PATH};
    VGfloat rectCoords[8];
    VGfloat rectColor[4];
    VGPaint rectPaint;
    VGMatrixMode currentMode;
    OpenvgDC *vgDC;
    VGfloat origMatrix[9];

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(rect);

    VERIFY_CONTEXT;

    vgDC = (OpenvgDC *)dc; /*lint !e826 */
    result = TS_OK;

    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_PATH_USER_TO_SURFACE);

    vgGetMatrix(origMatrix);

    vgMultMatrix(vgDC->transformMatrix);
    CHECK_VG_RESULT(vgMultMatrix);

    rectPath = vgCreatePath(VG_PATH_FORMAT_STANDARD, VG_PATH_DATATYPE_F, (VGfloat)1.0, (VGfloat)0.0,
                            0, 4, VG_PATH_CAPABILITY_APPEND_TO);
    CHECK_VG_RESULT(vgCreatePath);
    if (rectPath == VG_INVALID_HANDLE)
        return TS_ERR_DC;

    rectCoords[0] = (VGfloat)rect->x1;
    rectCoords[1] = (VGfloat)-rect->y1;
    rectCoords[2] = (VGfloat)rect->x2;
    rectCoords[3] = (VGfloat)-rect->y1;
    rectCoords[4] = (VGfloat)rect->x2;
    rectCoords[5] = (VGfloat)-rect->y2;
    rectCoords[6] = (VGfloat)rect->x1;
    rectCoords[7] = (VGfloat)-rect->y2;

    vgAppendPathData(rectPath, 4, rectCmds, rectCoords);
    CHECK_VG_RESULT(vgAppendPathData);

    /* set the color */
    TSCOLOR2VGCOLOR(color, rectColor);
    rectPaint = vgCreatePaint();
    vgSetParameterfv(rectPaint, VG_PAINT_COLOR, 4, rectColor);
    vgSetPaint(rectPaint, VG_FILL_PATH);
    CHECK_VG_RESULT(vgSetPaint);

    /* render the rectangle */
    vgDrawPath(rectPath, VG_FILL_PATH);
    CHECK_VG_RESULT(vgDrawPath);

    vgDestroyPaint(rectPaint);
    vgDestroyPath(rectPath);

    vgLoadMatrix(origMatrix);
    vgSeti(VG_MATRIX_MODE, currentMode);

    return result;
}

static TsResult
OpenvgDC_highlightRect(TsDC *dc, TS_CONST TsRect *rect)
{
    TsResult result;
    VGErrorCode vgResult;
    VGImage rectImg, destImg;
    TsInt32 width, height;
    VGMatrixMode currentMode;
    VGImageMode currentImgMode;
    VGfloat origMatrix[9], m[9];
    VGfloat inversionMatrix[20];
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(rect);

    VERIFY_CONTEXT;

    result = TS_OK;
    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    inversionMatrix[0] = -1.0; inversionMatrix[4] =  0.0;  inversionMatrix[8]  =  0.0;  inversionMatrix[12] =  0.0; inversionMatrix[16] = 1.0;
    inversionMatrix[1] =  0.0; inversionMatrix[5] = -1.0;  inversionMatrix[9]  =  0.0;  inversionMatrix[13] =  0.0; inversionMatrix[17] = 1.0;
    inversionMatrix[2] =  0.0; inversionMatrix[6] =  0.0;  inversionMatrix[10] = -1.0;  inversionMatrix[14] =  0.0; inversionMatrix[18] = 1.0;
    inversionMatrix[3] =  0.0; inversionMatrix[7] =  0.0;  inversionMatrix[11] =  0.0;  inversionMatrix[15] =  1.0; inversionMatrix[19] = 0.0;

    width = rect->x2 - rect->x1;
    height = rect->y2 - rect->y1;

    rectImg = vgCreateImage(VG_sRGBA_8888, width, height, VG_IMAGE_QUALITY_BETTER);
    CHECK_VG_RESULT(vgCreateImage);
    if (VG_INVALID_HANDLE == rectImg)
        return TS_ERR_DC;

    destImg = vgCreateImage(VG_sRGBA_8888, width, height, VG_IMAGE_QUALITY_BETTER);
    CHECK_VG_RESULT(vgCreateImage);
    if (VG_INVALID_HANDLE == destImg)
        return TS_ERR_DC;


    /* TODO -- transform the highlight rect by the transformMatrix then get the pixels
       accordingly. Right now the pixels are retrieved from the un-transformed location
       so the resulting contents of the highlight rect will be wrong except for the
       identity transform */


    /* save the current modes / matrix and set values needed in this function */
    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_IMAGE_USER_TO_SURFACE);

    currentImgMode = (VGImageMode)vgGeti(VG_IMAGE_MODE);
    vgSeti(VG_IMAGE_MODE, VG_DRAW_IMAGE_NORMAL);

    vgGetMatrix(m);
    vgGetMatrix(origMatrix);

    vgGetPixels(rectImg, 0, 0, rect->x1, (VGint)(m[7]-rect->y2), width, height);
    CHECK_VG_RESULT(vgGetPixels);

    vgColorMatrix(destImg, rectImg, inversionMatrix);
    CHECK_VG_RESULT(vgColorMatrix);

    vgMultMatrix(vgDC->transformMatrix);
    CHECK_VG_RESULT(vgMultMatrix);

    vgTranslate((VGfloat)rect->x1, (VGfloat)-rect->y2);
    CHECK_VG_RESULT(vgTranslate);

    vgDrawImage(destImg);
    CHECK_VG_RESULT(vgDrawImage);

    vgDestroyImage(destImg);
    vgDestroyImage(rectImg);

    /* restore original matrix and modes */
    vgLoadMatrix(origMatrix);
    vgSeti(VG_IMAGE_MODE, currentImgMode);
    vgSeti(VG_MATRIX_MODE, currentMode);

    return result;
}

static TsResult
OpenvgDC_drawLine(TsDC *dc, TsInt32 x1, TsInt32 y1, TsInt32 x2, TsInt32 y2, TS_CONST TsPen *pen)
{
    TsResult result;
    VGErrorCode vgResult;
    VGPath linePath;
    VGubyte lineCmds[] = {VG_MOVE_TO_ABS, VG_LINE_TO_ABS, VG_CLOSE_PATH};
    VGfloat lineCoords[4];
    VGfloat lineColor[4];
    VGPaint linePaint;
    VGMatrixMode currentMode;
    OpenvgDC *vgDC;
    VGfloat origMatrix[9];

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(pen);

    VERIFY_CONTEXT;

    result = TS_OK;
    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    vgSeti(VG_MATRIX_MODE, VG_MATRIX_PATH_USER_TO_SURFACE);

    vgGetMatrix(origMatrix);

    linePath = vgCreatePath(VG_PATH_FORMAT_STANDARD, VG_PATH_DATATYPE_F, (VGfloat)1.0, (VGfloat)0.0,
                            0, 1, VG_PATH_CAPABILITY_APPEND_TO);
    CHECK_VG_RESULT(vgCreatePath);
    if (linePath == VG_INVALID_HANDLE)
        return TS_ERR_DC;

    lineCoords[0] = (VGfloat)x1;
    lineCoords[1] = (VGfloat)-y1;
    lineCoords[2] = (VGfloat)x2;
    lineCoords[3] = (VGfloat)-y2;

    vgAppendPathData(linePath, 2, lineCmds, lineCoords);
    CHECK_VG_RESULT(vgAppendPathData);

    vgMultMatrix(vgDC->transformMatrix);
    CHECK_VG_RESULT(vgMultMatrix);

    /* set the color */
    vgSetf(VG_STROKE_LINE_WIDTH, (VGfloat)pen->thickness);
    TSCOLOR2VGCOLOR(pen->color, lineColor);
    linePaint = vgCreatePaint();
    vgSetParameterfv(linePaint, VG_PAINT_COLOR, 4, lineColor);
    vgSetPaint(linePaint, VG_STROKE_PATH);      /* note: the line did not show up when VG_FILL_PATH was used */
    CHECK_VG_RESULT(vgSetPaint);

    /* render the line */
    vgDrawPath(linePath, VG_STROKE_PATH);
    CHECK_VG_RESULT(vgDrawPath);

    vgDestroyPaint(linePaint);
    vgDestroyPath(linePath);

    vgLoadMatrix(origMatrix);
    vgSeti(VG_MATRIX_MODE, currentMode);

    return result;
}

static TsResult
OpenvgDC_drawImage(TsDC *dc, TsImageType type, TS_CONST void *img, TsInt32 x, TsInt32 y)
{
    TsResult result;
    VGErrorCode vgResult;
    OpenVGImageInfo *image;
    VGMatrixMode currentMode;
    VGImageMode currentImgMode;
    VGfloat origMatrix[9];
    VGfloat glyphColor[4];
    VGPaint glyphPaint;
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(img);

    VERIFY_CONTEXT;

    /* filter out invalid image types */
    switch (type)
    {
    case TS_IMAGE_VGPATHSCALED:
    case TS_IMAGE_VGBITMAP:
    case TS_IMAGE_VGGRAYMAP:
    case TS_IMAGE_VGPATHUNSCALED:
        break;
    default:
        return TS_ERR_IMAGE_TYPE_NOT_SUPPORTED;
    }

    image = (OpenVGImageInfo *)img;

    if (image->vgHandle == VG_INVALID_HANDLE) /* This is OK, space or other non-printing character */
        return TS_OK;

    result = TS_OK;
    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    /* get current settings */
    currentMode = (VGMatrixMode)vgGeti(VG_MATRIX_MODE);
    currentImgMode = (VGImageMode)vgGeti(VG_IMAGE_MODE);

    /* set the color */
    TSCOLOR2VGCOLOR(image->img.color, glyphColor);
    glyphPaint = vgCreatePaint();
    vgSetParameterfv(glyphPaint, VG_PAINT_COLOR, 4, glyphColor);
    vgSetPaint(glyphPaint, VG_FILL_PATH);
    CHECK_VG_RESULT(vgSetPaint);

    if ((type == TS_IMAGE_VGPATHSCALED) || (type == TS_IMAGE_VGPATHUNSCALED))
    {
        VGPath *pPath;

        pPath = (VGPath *)&image->vgHandle;

        vgSeti(VG_MATRIX_MODE, VG_MATRIX_PATH_USER_TO_SURFACE);
        CHECK_VG_RESULT(vgSeti);

        vgGetMatrix(origMatrix);

        vgMultMatrix(vgDC->transformMatrix);
        CHECK_VG_RESULT(vgMultMatrix);

        /* translate the current matrix to where the glyph is to be rendered */
        vgTranslate((VGfloat)x, (VGfloat)-y);
        CHECK_VG_RESULT(vgTranslate);

        /* render it */
        vgDrawPath(*pPath, VG_FILL_PATH);
        CHECK_VG_RESULT(vgDrawPath);

        vgLoadMatrix(origMatrix);
    }
    else if ((type == TS_IMAGE_VGBITMAP) || (type == TS_IMAGE_VGGRAYMAP))
    {
        VGImage *pImage;

        pImage = (VGImage *)&image->vgHandle;

        vgSeti(VG_MATRIX_MODE, VG_MATRIX_IMAGE_USER_TO_SURFACE);
        CHECK_VG_RESULT(vgSeti);

        vgGetMatrix(origMatrix);

        vgMultMatrix(vgDC->transformMatrix);
        CHECK_VG_RESULT(vgMultMatrix);

        /* translate the current matrix to where the glyph is to be rendered */
        vgTranslate((VGfloat)x, (VGfloat)-y);
        CHECK_VG_RESULT(vgTranslate);

        vgSeti(VG_IMAGE_MODE, VG_DRAW_IMAGE_STENCIL);

        /* render it */
        vgDrawImage(*pImage);
        CHECK_VG_RESULT(vgDrawImage);

        vgLoadMatrix(origMatrix);
    }

    vgDestroyPaint(glyphPaint);

    /* restore original values */
    vgSeti(VG_MATRIX_MODE, currentMode);
    vgSeti(VG_IMAGE_MODE, currentImgMode);

    return result;
}


static TsResult
OpenvgDC_drawGlyphs(TsDC *dc, TsDisplayListEntry *entry, TsInt32 numGlyphs,
                    TsFontStyle *style, TsGlyphLayer layer, TsColor color,
                    TsInt32 x, TsInt32 y, TS_CONST TsRect *clipRect)
{
    TsInt32 i;
    TsInt32 glyphX, glyphY;
    TsResult result;
    TsGlyph *glyph;
    TsRect boundingBox;
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(entry);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);

    VERIFY_CONTEXT;

    result = TS_OK;

    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    /* Set the type of glyph to get */
    layer |= vgDC->vgGlyphType;

    /* If clipRect is NULL then clipping rectangle not defined or it exceeds the bounding box
     * of the whole line so there is no need to do checking
     */
    if (clipRect != NULL)
    {
        /* use the 'max' bounding box, which is the same for all glyphs for each fontstyle */
        TsFontStyle_getBoundingBox(style, &boundingBox);
    }
    else
    {
        /* need to initialize boundingBox to avoid compiler complaints */
        boundingBox.x1 = boundingBox.x2 = boundingBox.y1 = boundingBox.y2 = 0;
    }

    if (vgDC->useVGFont)
    {
        VGFontContainer *currentVGFont;
        TsDisplayListEntry *currEntry;
        OpenVGImageInfo vgImageInfo;

        /* get the VGFont wrapper that corresponds to the passed in params, if one
           doesn't exist it is created. */
        currentVGFont = getVGFont(vgDC, style, layer);
        if (currentVGFont == NULL)
            return TS_ERR;

#if 0
        TS_PRINTF(("Glyphs in run: %ld\t linepos %ld,%ld\t first glyph %ld, %ld\n", numGlyphs,x,y, entry->glyphX, entry->glyphY));
#endif

        for (i = 0, currEntry = entry; i < numGlyphs; i++, currEntry++)
        {
            if (currEntry->glyphID == TsGlyphID_NOP)
                continue;

            if (-1 == TsDynamicArray_findIndex(&currentVGFont->gids, &currEntry->glyphID))
            {
                /* not in there, add it */

                glyph = TsFontStyle_getGlyphLayers(style, currEntry->glyphID, layer);
                if (glyph == NULL)
                    return TS_ERR;

                /* init */
                vgImageInfo.vgHandle = VG_INVALID_HANDLE;
                vgImageInfo.isVGPath = FALSE;

                /* get image info (this zeros the img structure then fills in (only)
                the type and the offset and the bits member is used to hold a
                pointer to the iType vg glyph structure) */
                result = TsGlyph_getImage(glyph, layer, &vgImageInfo.img);
                if (result == TS_OK)
                {
                    result = createVGObject(style, &vgImageInfo);
                    if (result == TS_OK)
                    {
                        result = insertVgObjectIntoVgFont(currentVGFont, &vgImageInfo, currEntry->glyphID);

                        destroyVGObject(&vgImageInfo);
                    }
                }

                TsFontStyle_releaseGlyph(style, glyph);

                if (result != TS_OK)
                    return result;
            }
        }

        /* all needed glyphs are now in the vgfont */

        /* draw the glyphs */
        result = drawRunOfVgGlyphs(vgDC, currentVGFont, entry, numGlyphs, color, x, y);

    }
    else
    {
        for (i=0; i<numGlyphs; i++, entry++)
        {
            glyphX = x + TsFixed_round(entry->glyphX);
            glyphY = y + TsFixed_round(entry->glyphY);

            if (entry->glyphID == TsGlyphID_NOP)
                continue;

            /* If no intersection of boundingBox with clipRect then don't bother getting/drawing glyph */
            if (clipRect != NULL)
            {
                /* This determines if there is an intersection - faster than calling TsRect_intersect */
                if ((MAX(boundingBox.x1 + glyphX, clipRect->x1) > MIN(boundingBox.x2 + glyphX, clipRect->x2)) ||
                    (MAX(boundingBox.y1 + glyphY, clipRect->y1) > MIN(boundingBox.y2 + glyphY, clipRect->y2)))
                    continue;
            }

            /**** If you have an external glyph cache then try to get the glyph from cache here ****/
            /**** If the DC is applying its own transform - it could be done just before drawing image ****/

            /* If glyph isn't cached then get the glyph from font services - only get one layer at a time */

            glyph = TsFontStyle_getGlyphLayers(style, entry->glyphID, layer);
            if (glyph != NULL)
            {
                OpenVGImageInfo vgImageInfo;

                /* init */
                vgImageInfo.vgHandle = VG_INVALID_HANDLE;
                vgImageInfo.isVGPath = FALSE;

                /* get image info (this zeros the img structure then fills in (only)
                   the type and the offset and the bits member is used to hold a
                   pointer to the iType vg glyph structure) */
                result = TsGlyph_getImage(glyph, layer, &vgImageInfo.img);
                if (result == TS_OK)
                {
                    vgImageInfo.img.color = color;

                    result = createVGObject(style, &vgImageInfo);

                    if (result == TS_OK)
                    {
                        (void)TsDC_drawImage(dc, vgImageInfo.img.type, &vgImageInfo,
                                            glyphX + vgImageInfo.img.xOffset,
                                            glyphY - vgImageInfo.img.yOffset);

                        destroyVGObject(&vgImageInfo);
                    }
                }

                TsFontStyle_releaseGlyph(style, glyph);
            }
        }
    }

    return result;
}

static TsResult
OpenvgDC_setTransform(TsDC *dc, TsMatrix33 *m)
{
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(m);

    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    vgDC->transformMatrix[0] = TsFixed_toVGfloat(m->a00);
    vgDC->transformMatrix[1] = TsFixed_toVGfloat(m->a10);
    vgDC->transformMatrix[2] = TsFixed_toVGfloat(m->a20);
    vgDC->transformMatrix[3] = TsFixed_toVGfloat(m->a01);
    vgDC->transformMatrix[4] = TsFixed_toVGfloat(m->a11);
    vgDC->transformMatrix[5] = TsFixed_toVGfloat(m->a21);
    vgDC->transformMatrix[6] = TsFixed_toVGfloat(m->a02);
    vgDC->transformMatrix[7] = TsFixed_toVGfloat(m->a12);
    vgDC->transformMatrix[8] = TsFixed_toVGfloat(m->a22);

    return TS_OK;
}


static TS_CONST TsDC_Funcs Openvg_TsDC_func =
{
    OpenvgDC_getPixel,
    OpenvgDC_setPixel,
    OpenvgDC_getDeviceClip,
    OpenvgDC_setDeviceClip,
    OpenvgDC_fillRect,
    OpenvgDC_highlightRect,
    OpenvgDC_drawLine,
    OpenvgDC_drawImage,
    (TsResult (*)(TsDC *, TS_CONST TsDisplayListEntry *, TsInt32 , TsFontStyle *, TsGlyphLayer , TsColor , TsInt32 , TsInt32 , TS_CONST TsRect *))OpenvgDC_drawGlyphs,
    OpenvgDC_setTransform
};


TsDC *
OpenvgDC_new(TsMemMgr *memMgr, void *data)
{
    OpenvgDC *vgDC;

    TS_SET_MEMSTR(memMgr, "OpenvgDC_new");

    vgDC = TsMemMgr_calloc(memMgr, 1, sizeof(OpenvgDC));

    TS_CLEAR_MEMSTR(memMgr);

    if (vgDC != NULL)
    {
        TsResult result;

        vgDC->useVGFont = TRUE;
        vgDC->data = data;
        vgDC->transformMatrix[0] = 1.0;
        vgDC->transformMatrix[4] = 1.0;
        vgDC->transformMatrix[8] = 1.0;
        vgDC->vgGlyphType = TS_GLYPH_VGPATH_SCALED; /* default is scaled path */

        result = TsDynamicArray_initex(&vgDC->vgFontArray, memMgr,
                                        sizeof(VGFontContainer),
                                        NULL, NULL, NULL,
                                        TsVGFontContainerDone);

        if (result == TS_OK)
            result = TsDynamicArray_setGrowthElemCount(&vgDC->vgFontArray, 1);

        if (result == TS_OK)
            result = TsDC_init(&vgDC->base, &Openvg_TsDC_func, TsMemMgr_copyHandle(memMgr));

        if (result == TS_OK)
            result = allocateScratchSpace(vgDC, MAX_EXPECTED_RUN_LENGTH);


        if (result != TS_OK)
        {
            OpenvgDC_delete(&vgDC->base);
            vgDC = NULL;
        }
    }

    return (TsDC *)(vgDC);
}


void
OpenvgDC_delete(TsDC *dc)
{
    OpenvgDC *vgDC;
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(dc);

    vgDC = (OpenvgDC *)dc; /*lint !e826 suppress 'Suspicious pointer-to-pointer
                                    conversion (area too small)' message. We are casting
                                    the passed in pointer back to the object malloced
                                    in OpenvgDC_new */
    memMgr = vgDC->base.memMgr;

    deallocateScratchSpace(vgDC);

    TS_STORE_MEMSTR(memMgr);
    TS_SET_MEMSTR(memMgr, "OpenvgDC_delete (vgFontContainer array)");
    TsDynamicArray_done(&vgDC->vgFontArray);

    (void)TsDC_done(&vgDC->base);

    TS_SET_MEMSTR(memMgr, "OpenvgDC_delete");
    TsMemMgr_free(memMgr, vgDC);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}


TsResult
OpenvgDC_setGlyphType(TsDC *dc, TsGlyphLayer vgGlyphType)
{
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    /* currently the type must be one of the valid vg glyph types, i.e. OR'ing them
       together is not supported */
    if (!((vgGlyphType == TS_GLYPH_VGPATH_SCALED) || (vgGlyphType == TS_GLYPH_VGPATH_UNSCALED)
        ||(vgGlyphType == TS_GLYPH_VGBITMAP) || (vgGlyphType == TS_GLYPH_VGGRAYMAP)))
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    vgDC->vgGlyphType = vgGlyphType;

    return TS_OK;
}


void
OpenvgDC_useVGFont(TsDC *dc, TsBool useVgFont)
{
    OpenvgDC *vgDC;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(dc);

    vgDC = (OpenvgDC *)dc; /*lint !e826 */

    vgDC->useVGFont = useVgFont;
}


#else

/* Suppress the 'translation unit is empty' and unused header warnings */
const int tsopenvg_stub = ITYPE_HEAP_SIZE;

#endif /* TS_ENABLE_OPENVG */

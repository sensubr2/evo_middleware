/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  SUBTITLE.
*  File Name           :  stcbwrp.c
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file contains Callback Function Pointers for
*                         all graphics interface functionality and wrapper
*                         functions for DV2 & DV3 interface, to improve the
*                         code readablity/modularity.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 14:51:24  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#ifdef GRAPHICS_DV3_USED
#include "apigui32.h"
#endif /* GRAPHICS_DV3_USED */
#include "apixdbg.h"

/* Intermodule includes */
#include "coregui.h"
#include "core_cfg.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "scrnman.h"
#include "sttimers.h"
#include "stdraw.h"
#include "stcbwrp.h"

SUB_CB_ACTIONS sub_cb_actions = {
    SubCbActionCreateDV2,
    SubCbActionDrawRowDV2,
    SubCbActionDisplayDV2,
    SubCbActionMoveDV2,
    SubCbActionRemoveDV2,
    SubCbActionClearDV2,
    SubCbActionGetBPPDV2,
    SubCbActionCalcDelayDV2,
    SubCbActionDisplayDV2,
    SubCbActionCompDisplayDummyDV2,
    SubCbActionCompResetDummyDV2,
    SubCbActionFillColourDummyDV2,
    SubCbActionDrawTextTrueColorDummyDV2,
    SubCbActionMoveAreaInWindowDummyDV2,
    SubCbActionGetFontHeightDummyDV2,
    SubCbActionGetStringWidthDummyDV2,
    SubCbActionShowWindowDummyDV2,
    SubCbActionHideWindowDummyDV2,
    SubCbActionSetZOrderDummyDV2,
    SubCbActionFillRectDummyDV2
};

#define UNUSED_PARAMETER(_X_)                      (_X_ = _X_)

/*
 * This varriable is added to differentiate whether the system is running with
 * latest graphics (which supports native rendering ) or with old graphics
 * (which supports only iApp rendering). Because, in graphics which supports
 * Native Rendering, the resize will be done by graphics and CORE has to avoid
 * resize operation. In case of old grpahics the scenario is vice versa.
 */
static BOOLEAN f_sub_native_render = FALSE;


/******************************************************************************
 *
 *  Function Name : SubCbActionCompDisplayDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer, to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionCompDisplayDummyDVX (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionResetDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionResetDummyDVX (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawTextTrueColorDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDrawTextTrueColorDummyDVX(
            TAG go_tag,
            USHORT x,
            USHORT y,
            USHORT width,
            USHORT height,
            const UBYTE *string,
            const void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetFontHeightDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetFontHeightDummyDVX(
            USHORT *height,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetStringWidthDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetStringWidthDummyDVX(
            USHORT *width,
            UBYTE *string,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionShowWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionShowWindowDummyDVX(TAG go_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionHideWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionHideWindowDummyDVX(TAG go_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionSetZOrderDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionSetZOrderDummyDVX(TAG go_tag,UBYTE zOrder)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveAreaInWindowDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionMoveAreaInWindowDummyDVX(
            TAG go_tag,
            USHORT source_x,
            USHORT source_y,
            USHORT source_w,
            USHORT source_h,
            USHORT dest_x,
            USHORT dest_y,
            ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColorDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionFillRectDummyDVX(
                TAG go_tag,
                USHORT x,
                USHORT y,
                USHORT w,
                USHORT h,
                ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDummyDVX
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDummyDVX(
            TAG area_tag,
            USHORT *tag_index)
{
    return (FEATURE_NOT_SUPPORTED);
}
 /******************************************************************************
 *
 *  Function Name : SubCbActionReadDimensionFromImageHeaderDummyDVX
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiReadDimensionFromImageHeader()
 *                      to assign to funcPtr.
 *                  Reads image header and gets image dimension.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *                : aWidth - width of image.
 *                : aHeight - height of image.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV3 Graphics when No Native Rendering support.
 *
 *****************************************************************************/
STATUS SubCbActionReadDimensionFromImageHeaderDummyDVX(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight)
{
    return (FEATURE_NOT_SUPPORTED);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawImageDummyDVX
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
*                   pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiDrawGraphicObjectImage()
 *                      to assign to funcPtr.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV3 Graphics when No Native Rendering support.
 *
 *****************************************************************************/
STATUS SubCbActionDrawImageDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE* imageData,
                        ULONG imageDataSize)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRePositionDummyDVX
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                  pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiRePositionGraphicObject()
 *                      to assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - new horizontal position of the region.
 *                : y - new vertical position of the region.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV3 Graphics when No Native Rendering support.
 *
 *****************************************************************************/
STATUS SubCbActionRePositionDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetDisplayStateDummyDVX
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                  pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to APIDavinci_GetCurrentSubtitleDisplayState()
 *                      to assign to funcPtr.
 *  Parameters    :display_state[out_param];
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV3 Graphics when No Native Rendering support.
 *
 *****************************************************************************/
STATUS SubCbActionGetDisplayStateDummyDVX(
                int32_t * display_state)
{
    return (FEATURE_NOT_SUPPORTED);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionCompDisplayDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer, to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionCompDisplayDummyDV2 (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompResetDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer, to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/
STATUS SubCbActionCompResetDummyDV2 (void)
{
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColourDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer, to avoid crashing during concurrent accesss.
 *  Parameters    : None.
 *  Returns       : OK always.
 *
 *****************************************************************************/

STATUS SubCbActionFillColourDummyDV2(TAG go_tag, ULONG colourInARGB)
{
    go_tag = go_tag;
    colourInARGB = colourInARGB;
    return ( OK );
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawTextTrueColorDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDrawTextTrueColorDummyDV2(
            TAG go_tag,
            USHORT x,
            USHORT y,
            USHORT width,
            USHORT height,
            const UBYTE *string,
            const void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetFontHeightDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetFontHeightDummyDV2(
            USHORT *height,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetStringWidthDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionGetStringWidthDummyDV2(
            USHORT *width,
            UBYTE *string,
            void *font_format)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionShowWindowDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionShowWindowDummyDV2(TAG go_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionHideWindowDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionHideWindowDummyDV2(TAG go_tag)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionSetZOrderDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionSetZOrderDummyDV2(TAG go_tag,UBYTE zOrder)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveAreaInWindowDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionMoveAreaInWindowDummyDV2(
            TAG go_tag,
            USHORT source_x,
            USHORT source_y,
            USHORT source_w,
            USHORT source_h,
            USHORT dest_x,
            USHORT dest_y,
            ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColorDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionFillRectDummyDV2(
                TAG go_tag,
                USHORT x,
                USHORT y,
                USHORT w,
                USHORT h,
                ULONG fill_color)
{
    return (FEATURE_NOT_SUPPORTED);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDummyDV2
 *  Description   : Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *  Parameters    :.
 *  Returns       : FEATURE_NOT_SUPPORTED always.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDummyDV2(
            TAG area_tag,
            USHORT *tag_index)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionReadDimensionFromImageHeaderDV2
 *  Description   : it is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiReadDimensionFromImageHeader()
 *                      to assign to funcPtr.
 *                  Reads image header and gets image dimension.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *                : aWidth - width of image.
 *                : aHeight - height of image.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV2 Graphics.
 *
 *****************************************************************************/
STATUS SubCbActionReadDimensionFromImageHeaderDummyDV2(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight)
{
    return (FEATURE_NOT_SUPPORTED);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawImageDummyDV2
 *  Description   : it is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                   pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiDrawGraphicObjectImage()
 *                      to assign to funcPtr.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV2 Graphics.
 *
 *****************************************************************************/
STATUS SubCbActionDrawImageDummyDV2(
                            TAG go_tag,
                            USHORT x,
                            USHORT y,
                            UBYTE* imageData,
                            ULONG imageDataSize)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRePositionDummyDV2
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                  pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to GuiRePositionGraphicObject()
 *                      to assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - new horizontal position of the region.
 *                : y - new vertical position of the region.
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV2 Graphics.
 *
 *****************************************************************************/
STATUS SubCbActionRePositionDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y)
{
    return (FEATURE_NOT_SUPPORTED);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetDisplayStateDummyDV2
 *  Description   : It is dummy Wrapper and a Stub function instead of NULL assignment to function
 *                  pointer,to avoid crashing during concurrent accesss.
 *                  FYI: Only in Dv3 Graphics and native rendering is supported,
 *                      then it is a wrapper to APIDavinci_GetCurrentSubtitleDisplayState()
 *                      to assign to funcPtr.
 *  Parameters    :display_state[out_param];
 *  Returns       : always returns FEATURE_NOT_SUPPORTED for DV2 Graphics.
 *
 *****************************************************************************/
STATUS SubCbActionGetDisplayStateDummyDV2(
                int32_t * display_state)
{
    return (FEATURE_NOT_SUPPORTED);
}
/* DV2 & DV3 functionalities */
/******************************************************************************
 *
 *  Function Name : SubCbActionCreateDVX
 *  Description   : Wrapper to GuiCreateGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : osdarea - carries area & color related information in case
 *                  of legacy graphics interface.
 *                : go_tag - handle used for all further processing related
 *                  to this object.
 *                : num_colours - number of colors inside the platte.
 *                : go_type - Type of subtitle object.
 *                : subtitle_object - carries area & color related information
 *                  in case of new graphics interface.
 *  Returns       : OK if create was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCreateDVX(
            const OSDAREA *osdarea,
            TAG *go_tag,
            USHORT num_colours,
            GRAPHIC_OBJ_TYPE go_type,
            const GraphicObjectV2 *subtitle_object)
{
    STATUS status = NOT_OK;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                         "SubCbActionCreateDVX", "Called"));
    /*
     * This logic was suggested by architect to make the compatibility
     * between old and new graphics
     */
    status = GuiCreateGraphicObjectEx(subtitle_object, go_tag);

    if (status == FEATURE_NOT_IMPLEMENTED)
    {
        status = GuiCreateGraphicObject(osdarea, go_tag, num_colours, go_type);
    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCreateDVX", "status[%d]", status));

    return (status);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawImageDVX
 *  Description   : Wrapper to GuiDrawGraphicObjectImage() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *  Returns       : OK if create was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawImageDVX(
                    TAG go_tag,
                    USHORT x,
                    USHORT y,
                    UBYTE* imageData,
                    ULONG imageDataSize)
{
    STATUS status = NOT_OK;
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
            "SubCbActionDrawImageDVX", "Called"));
    status = GuiDrawGraphicObjectImage(go_tag, x, y, imageData, imageDataSize);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
             "SubCbActionDrawImageDVX", "status[%d]", status));
    return (status);
    }
/******************************************************************************
 *
 *  Function Name : SubCbActionReadDimensionFromImageHeaderDVX
 *  Description   : Wrapper to GuiReadDimensionFromImageHeader() to
 *                  assign to funcPtr.
 *                  Read image header and get image dimension.
 *  Parameters    : go_tag - handle used for all further processing related
 *                  to this object.
 *                : imageData - subtitle encoded image data in bute array.
 *                : imageDataSize - length of the byte array.
 *                : aWidth - width of image.
 *                : aHeight - height of image.
 *  Returns       : OK if create was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionReadDimensionFromImageHeaderDVX(
                    UBYTE* imageData,
                    ULONG imageDataSize,
                    USHORT *aWidth,
                    USHORT *aHeight)
{
    STATUS status = NOT_OK;
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionReadDimensionFromImageHeaderDVX", "Called"));
    status = GuiReadDimensionFromImageData(imageData, imageDataSize, aWidth, aHeight);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionReadDimensionFromImageHeaderDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawRowDVX
 *  Description   : Wrapper to GuiDrawGraphicObjectRow() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - horizontal position of the object in region.
 *                : y - vertical position of the object in region.
 *                : indata - pointer to object data content.
 *                : width - length of the data content.
 *                : align_buffer - Unused boolean just for prototype
 *                  compatibility.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawRowDVX(
            TAG go_tag,
            USHORT x,
            USHORT y,
            UBYTE *indata,
            USHORT width,
            BOOLEAN align_buffer)
{
    STATUS status = NOT_OK;

    UNUSED_PARAMETER(align_buffer);
    status = GuiDrawGraphicObjectRow(go_tag, x, y, indata, width);
    /*DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDrawRowDVX", "status[%d]", status));*/
    return (status);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionDrawTextTrueColorDVX
 *  Description   : Wrapper to GuiDrawTextTrueColor() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - horizontal position of the text in the Graphic object.
 *                : y - vertical position of the text in the Graphic object.
 *                : width - width of the text .
 *                : height - height of the text
 *                : string - text string
 *                : font_format - pointer to the font format.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawTextTrueColorDVX(
            TAG go_tag,
            USHORT x,
            USHORT y,
            USHORT width,
            USHORT height,
            const UBYTE *string,
            const void *font_format)
{
    STATUS status = NOT_OK;

#ifdef GRAPHICS_DV3_USED
    status = GuiDrawTextTrueColor(go_tag, x, y, width, height,string,(FONT_FORMAT_TRUECOLOUR *)font_format);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDrawTextTrueColorDVX", "status[%d]", status));
#endif
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetFontHeightDVX
 *  Description   : Wrapper to GraphicObject_GetFontHeight() to
 *                  assign to funcPtr.
 *  Parameters    : height - actual height of the font for a point size.[out]
 *                : font_format - pointer to the font format, containing the point size.
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetFontHeightDVX(
            USHORT *height,
            void *font_format)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiGetFontHeight((FONT_FORMAT_TRUECOLOUR *)font_format, height);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetFontHeightDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetStringWidthDVX
 *  Description   : Wrapper to GraphicObject_GetStringWidth() to
 *                  assign to funcPtr.
 *  Parameters    : width - actual width of the string [out]
 *                      : string - text string [in]
 *                      : font_format - pointer to the font format.
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetStringWidthDVX(
            USHORT *width,
            UBYTE *string,
            void *font_format)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiGetStringWidth((FONT_FORMAT_TRUECOLOUR *)font_format, string, width);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetStringWidthDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionShowWindowDVX
 *  Description   : Wrapper to GuiDisplayGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if Display successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionShowWindowDVX(TAG go_tag)
{
    STATUS status = NOT_OK;

    status = GuiDisplayGraphicObject(go_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionShowWindowDVX", "status[%d]", status));

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionHideWindowDVX
 *  Description   : Wrapper to GraphicObject_HideObject() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if Hide successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionHideWindowDVX(TAG go_tag)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiHideGraphicObject(go_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionHideWindowDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionSetZOrderDVX
 *  Description   : Wrapper to GraphicObject_SetZOrder() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                      : zOrder - priority of the window to be set.[in]
 *  Returns       : OK if successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionSetZOrderDVX(TAG go_tag,UBYTE zOrder)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiSetGraphicObjectZOrder(go_tag, zOrder);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionSetZOrderDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRePositionDVX
 *  Description   : Wrapper to GuiRePositionGraphicObject() to reposition the region
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - new horizontal position of the region.
 *                : y - new vertical position of the region.
 *  Returns       : OK if RePositioning successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionRePositionDVX(
            TAG go_tag,
            USHORT x,
            USHORT y)
{
    STATUS status = NOT_OK;

    status = GuiRePositionGraphicObject(go_tag, x, y);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionRePositionDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetDisplayStateDVX
 *  Description   : Wrapper to APIDavinci_GetCurrentSubtitleDisplayState() to 
 *                  assign to funcPtr.
 *  Parameters    : display_state[OUT_param]
 *  Returns       : OK
 *****************************************************************************/
STATUS SubCbActionGetDisplayStateDVX(
                int32_t * display_state)
{
    STATUS status = OK;

    if(NULL != display_state)
    {
        *display_state = APIDavinci_GetCurrentSubtitleDisplayState();
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetDisplayState", "display_state[%d]", *display_state));
    }
    return (status);
}
/******************************************************************************
 *
 *  Function Name : SubCbActionMoveAreaInWindowDVX
 *  Description   : Wrapper to GraphicObject_MoveBlockWithInObjectAndFillColor() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : source_x - source x position from which the area to be moved in Graphic Object.
 *                : source_y - source y position  from which the area to be moved in Graphic Object.
 *                : source_w - Width of the area to be moved in Graphic Object.
 *                : source_h - Height of the area to be moved in Graphic Object.
 *                : dest_x - destination x position to which the area to be moved in Graphic Object.
 *                : dest_y - destination y position to which the area to be moved in Graphic Object.
 *                : fill_color - After moving the area, the color by which the remaining area to be filled with.
 *  Returns       : OK if Drawing successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionMoveAreaInWindowDVX(
            TAG go_tag,
            USHORT source_x,
            USHORT source_y,
            USHORT source_w,
            USHORT source_h,
            USHORT dest_x,
            USHORT dest_y,
            ULONG fill_color)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiMoveBlockWithInGraphicObjectAndFillColor(go_tag,
                                                            source_x,
                                                            source_y,
                                                            source_w,
                                                            source_h,
                                                            dest_x,
                                                            dest_y,
                                                            fill_color);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionMoveAreaInWindowDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDVX
 *  Description   : Wrapper to GuiDisplayGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : tag_index - Unused pointer just for prototype compatibility
 *  Returns       : OK if displayed successfully, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDVX(
            TAG area_tag,
            USHORT *tag_index)
{
    STATUS status = NOT_OK;
    UNUSED_PARAMETER(tag_index);

    status = GuiDisplayGraphicObject(area_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDisplayDVX", "status[%d]", status));
    return (status);

}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveDVX
 *  Description   :
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : i_HNDRG - Unused region handle just for prototype
 *                  compatibility.
 *                : pg_region - Unused pointer just for prototype compatibility
 *  Returns       : returns NULL_AREA_TAG always.
 *
 *****************************************************************************/
TAG SubCbActionMoveDVX(
            TAG area_tag,
            HNDRG i_HNDRG,
            PG_REGION *pg_region)
{
    /*TODO: Implement the moving of region once it is supported by Graphics*/
    return ((TAG)NULL_AREA_TAG);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRemoveDVX
 *  Description   : Wrapper to GuiRemoveGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if remove was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionRemoveDVX(TAG area_tag)
{
    STATUS status = NOT_OK;

    status = GuiRemoveGraphicObject(area_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionRemoveDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionClearDVX
 *  Description   : Wrapper to GuiClearGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : bg_colour - value for the backround colour.
 *  Returns       : OK if clear was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionClearDVX(
                TAG go_tag,
                UBYTE bg_colour)
{
    STATUS status = NOT_OK;

    status = GuiClearGraphicObject(go_tag, bg_colour);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionClearDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColorDVX
 *  Description   : Wrapper to GraphicObject_FillRectInObject() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - x position from which the fill to be performed in Graphic Object.
 *                : y - y position  from which the fill to be performed in Graphic Object.
 *                : w - Width of the area to be filled with color in Graphic Object.
 *                : h - Height of the area to be filled with color in Graphic Object.
 *                : fill_color - the color by which the area to be filled with.
 *  Returns       : OK if clear was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionFillRectDVX(
                TAG go_tag,
                USHORT x,
                USHORT y,
                USHORT w,
                USHORT h,
                ULONG fill_color)
{
    STATUS status = NOT_OK;

#ifdef CDI
    status = GuiFillRectInGraphicObject(go_tag, x, y, w, h, fill_color);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionFillColorDVX", "status[%d]", status));
#endif /* CDI */

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetBPPDVX
 *  Description   : Wrapper to GuiGetGraphicObjectBPP() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : bits_per_pixel - pointer to carry bits per pixel information
 *  Returns       : OK if Get BPP successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetBPPDVX(
                TAG go_tag,
                BPP *bits_per_pixel)
{
    STATUS status = NOT_OK;

    if(NULL != bits_per_pixel)
    {
    status = GuiGetGraphicObjectBPP(go_tag, bits_per_pixel);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetBPPDVX", "status[%d]", status));
    }
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCalcDelayDVX
 *  Description   : Wrapper to add correction offset to subtitle PTS value.
 *  Parameters    : signed_diff - pointer to hold the calculated value.
 *  Returns       : NOT_OK if signed_diff ptr == NULL, otherwise returns OK.
 *
 *****************************************************************************/
STATUS SubCbActionCalcDelayDVX(long *signed_diff)
{
    STATUS status = NOT_OK;

    if(NULL != signed_diff)
    {
       /*
        * Dont reduce this offset value to 4 from 10. If this offset is 10
        * then subtitle page missing is happening with TC-HD subtitle stream.
        */
        (*signed_diff) -= EXTENDED_OFFSET;
        status = OK;
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "SubCbActionCalcDelayDVX", "status[%d]", status));

    }
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompPopulateDVX
 *  Description   : Wrapper to GuiPopulateCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : tag_index - pointer to keep track of number objects
 *                  populated in one go.
 *  Returns       : OK if populate was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompPopulateDVX(
                TAG area_tag,
                USHORT *tag_index)
{
    USHORT composite_go_index = 0;
    STATUS status = NOT_OK;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompPopulateDVX", "Called"));
    if(NULL != tag_index)
    {
        composite_go_index = (*tag_index);
        status = GuiPopulateCompositeGraphicObject(area_tag, composite_go_index);
        (*tag_index)++;
    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompPopulateDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompDisplayDVX
 *  Description   : Wrapper to GuiDisplayCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : None.
 *  Returns       : OK if composite display was successful,
 *                  otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompDisplayDVX(void)
{
    STATUS status = NOT_OK;

    status = GuiDisplayCompositeGraphicObject();
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompDisplayDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCompResetDVX
 *  Description   : Wrapper to GuiResetCompositeGraphicObject() to
 *                  assign to funcPtr.
 *  Parameters    : None.
 *  Returns       : OK if composite reset was successful,
 *                  otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCompResetDVX(void)
{
    STATUS status = NOT_OK;

    status = GuiResetCompositeGraphicObject();
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCompResetDVX", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionFillColourDummyDV2
 *  Description   : This function will be called to fill background colour.
 *
 *  Parameters    : go_tag
 *                  colourInARGB
 *  Returns       :
 *
 *****************************************************************************/

STATUS SubCbActionFillColourDVX(TAG go_tag, ULONG colourInARGB)
{
    return ( GuiClearGraphicObjectTrueColor(go_tag, colourInARGB ) );
}

/* DV2 Native Rendering functionalities */
/******************************************************************************
 *
 *  Function Name : SubCbActionCreateDV2
 *  Description   : Wrapper to RequestOSDArea() to assign
 *                  to funcPtr.
 *  Parameters    : osdarea - carries area & color related information.
 *                : go_tag - handle used for all further processing related
 *                  to this object.
 *                : num_colours - Unused varriable just for prototype
 *                  compatibility.
 *                : go_type - Unused varriable just for prototype
 *                  compatibility.
 *                : subtitle_object - Unused pointer just for prototype
 *                  compatibility.
 *  Returns       : OK if create was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCreateDV2(
                const OSDAREA *osdarea,
                TAG *go_tag,
                USHORT num_colours,
                GRAPHIC_OBJ_TYPE go_type,
                const GraphicObjectV2 *subtitle_object)
{
    STATUS status = NOT_OK;

    UNUSED_PARAMETER(num_colours);
    UNUSED_PARAMETER(go_type);
    UNUSED_PARAMETER(subtitle_object);

    status = RequestOSDArea (osdarea, go_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionCreateDV2", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawRowDV2
 *  Description   : Wrapper to GuiDrawRow() & AlignDrawBuffer() to
 *                  assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : x - horizontal position of the object in region.
 *                : y - vertical position of the object in region.
 *                : indata - pointer to object data content.
 *                : width - length of the data content.
 *                : align_buffer - Boolean to indicate is align buffer
 *                  required before drawing.
 *  Returns       : OK if drawing was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawRowDV2(
                 TAG go_tag,
                 USHORT x,
                 USHORT y,
                 UBYTE *indata,
                 USHORT width,
                 BOOLEAN align_buffer)
{
    STATUS status = NOT_OK;
    BPP bits_per_pixel;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDrawRowDV2", "Called"));
    if (align_buffer == TRUE)
    {
        GetAreaBitsPerPixel(go_tag, &bits_per_pixel);

        if(bits_per_pixel != BPP8)
        {
            AlignDrawBuffer(bits_per_pixel, x, width);
        }
    }

    status = GuiDrawRow(go_tag, x, y, indata, width);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDrawRowDV2", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDisplayDV2
 *  Description   : Wrapper to ShowArea() to assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject()
 *                : tag_index - Unused pointer just for prototype compatibility
 *  Returns       : OK if display was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDisplayDV2(
                TAG area_tag,
                USHORT *tag_index)
{
    STATUS status = NOT_OK;

    UNUSED_PARAMETER(tag_index);
    status = ShowArea(area_tag, TRUE);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionDisplayDV2", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveDV2
 *  Description   : Wrapper to ShowArea(),  RGGetHeader(), &
 *                  ConfirmRegionPosition() to assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject().
 *                : i_HNDRG - handle for the region.
 *                : pg_region - data pointer holding all region related
 *                  information of a page.
 *  Returns       : area_tag - handle obtained as input.
 *
 *****************************************************************************/
TAG SubCbActionMoveDV2(
                TAG area_tag,
                HNDRG i_HNDRG,
                PG_REGION *pg_region)
{
    STATUS status = NOT_OK;
    RG_HEADER rg_header;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionMoveDV2", "Called"));
    if (area_tag != (TAG) NULL_AREA_TAG)
    {
        status = ShowArea(area_tag, FALSE);
        status = RGGetHeader(i_HNDRG,&rg_header);

        /* check if the region has moved, and if so, then move it */
        ConfirmRegionPosition(pg_region,&rg_header);
    }
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionMoveDV2", "status[%d]", status));
    return (area_tag);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRemoveDV2
 *  Description   : Wrapper to ShowArea() & FreeOSDArea() to
 *                  assign to funcPtr.
 *  Parameters    : area_tag - handle obtained during GuiCreateGraphicObject().
 *  Returns       : OK if removed successfully, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionRemoveDV2(TAG area_tag)
{
    STATUS status = NOT_OK;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionRemoveDV2", "Called"));
    status = ShowArea(area_tag, FALSE);
    status = FreeOSDArea(area_tag);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionRemoveDV2", "status[%d]", status));

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionClearDV2
 *  Description   : Wrapper to APIClearArea() to assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : bg_colour - value for the backround colour.
 *  Returns       : OK if clear was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionClearDV2(
            TAG go_tag,
            UBYTE bg_colour)
{
    STATUS status = NOT_OK;

    status = APIClearArea(go_tag, bg_colour);
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionClearDV2", "status[%d]", status));
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetBPPDV2
 *  Description   : Wrapper to GetAreaBitsPerPixel() to assign to funcPtr.
 *  Parameters    : go_tag - handle obtained during GuiCreateGraphicObject().
 *                : bits_per_pixel - pointer to carry bits per pixel information
 *  Returns       : OK if Get BPP was successful, otherwise returns NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetBPPDV2(
                TAG go_tag,
                BPP *bits_per_pixel)
{
    STATUS status = NOT_OK;

    if(NULL != bits_per_pixel)
    {
        status = GetAreaBitsPerPixel(go_tag, bits_per_pixel);
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SubCbActionGetBPPDV2", "status[%d]", status));
    }
    return (status);
}

/******************************************************************************
 *
 *  Function Name : SubCbActionCalcDelayDV2
 *  Description   : Wrapper to add correction offset to subtitle PTS value.
 *  Parameters    : signed_diff - pointer to hold the calculated value.
 *  Returns       : NOT_OK if signed_diff ptr == NULL, otherwise returns OK.
 *
 *****************************************************************************/
STATUS SubCbActionCalcDelayDV2(long *signed_diff)
{
    STATUS status = NOT_OK;

    if(NULL != signed_diff)
    {
        (*signed_diff) -= SUB_DISPLAY_OFFSET;
        status = OK;
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "SubCbActionCalcDelayDV2", "status[%d]", status));

    }
    return (status);
}

/*ULive01471585 - Putting stubs for all subtitle DV2 calls for when DV3 graphics is used.
				  Subtitle graphics calls will be switched to this when EPG is brought up*/
/* DV2 functionalities */
/******************************************************************************
 *
 *  Function Name : SubCbActionCreateDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionCreateDummyDV2(
                        const OSDAREA *osdarea,
                        TAG *go_tag,
                        USHORT num_colours,
                        GRAPHIC_OBJ_TYPE go_type,
                        const GraphicObjectV2 *subtitle_object)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionDrawRowDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionDrawRowDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE *indata,
                        USHORT width,
                        BOOLEAN align_buffer)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionMoveDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NULL_AREA_TAG.
 *
 *****************************************************************************/
TAG SubCbActionMoveDummyDV2(
                        TAG area_tag,
                        HNDRG i_HNDRG,
                        PG_REGION *pg_region)
{
	return (TAG)NULL_AREA_TAG;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionRemoveDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionRemoveDummyDV2(TAG area_tag)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionClearDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionClearDummyDV2(
                        TAG go_tag,
                        UBYTE bg_colour)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : SubCbActionGetBPPDummyDV2
 *  Description   : Stub
 *  Parameters    : None used
 *  Returns       : NOT_OK.
 *
 *****************************************************************************/
STATUS SubCbActionGetBPPDummyDV2(
                        TAG go_tag,
                        BPP *bits_per_pixel)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : SetSubtitleActionCallback
 *  Description   : Assigns appropriate interface API to generic function
 *                  pointer mechanism depending on the status of enable_ias,
 *                  iapp_running &  enable_multigo.
 *
 *  Parameters    : None.
 *  Returns       : None.
 *
 *****************************************************************************/
void SetSubtitleActionCallback(void)
{
    ULONG enable_ias = IsInteractiveSubtitleEnabled();
    BOOLEAN iapp_running = IsInteractiveAppRunning();
    BOOLEAN enable_multigo = IsMultiple_GO_ForSubtitlesEnabled();

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SetSubtitleActionCallback", "Called"));

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
        "SetSubtitleActionCallback", "enable_interactive_apps_subtitles[%d]", \
        enable_ias));
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
        "SetSubtitleActionCallback", "interactiveapp_running[%d]", \
        iapp_running));
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
        "SetSubtitleActionCallback", "enable_multiple_go_for_subtitles[%d]", \
        enable_multigo));

    if((GetNativeRenderSupport() == TRUE) && (iapp_running == TRUE) && enable_ias)
    {
        /*
         * Case: Latest CORE with Latest Graphics in DV3-HD asset in CDI platform
         * Native Rendering of subtitle
         */
        sub_cb_actions.SubCbActionCreate = SubCbActionCreateDVX;
        sub_cb_actions.SubCbActionDrawRow = SubCbActionDrawRowDVX;
        sub_cb_actions.SubCbActionDisplay = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionMove = SubCbActionMoveDVX;
        sub_cb_actions.SubCbActionRemove = SubCbActionRemoveDVX;
        sub_cb_actions.SubCbActionClear = SubCbActionClearDVX;
        sub_cb_actions.SubCbActionGetBPP = SubCbActionGetBPPDVX;
        sub_cb_actions.SubCbActionCalcDelay = SubCbActionCalcDelayDVX;
        sub_cb_actions.SubCbActionCompPopulate = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionFillColour = SubCbActionFillColourDVX;
        sub_cb_actions.SubCbActionDrawTextTrueColor = SubCbActionDrawTextTrueColorDVX;
        sub_cb_actions.SubCbActionMoveAreaInWindow = SubCbActionMoveAreaInWindowDVX;
        sub_cb_actions.SubCbActionGetFontHeight = SubCbActionGetFontHeightDVX;
        sub_cb_actions.SubCbActionGetStringWidth = SubCbActionGetStringWidthDVX;
        sub_cb_actions.SubCbActionShowWindow = SubCbActionShowWindowDVX;
        sub_cb_actions.SubCbActionHideWindow = SubCbActionHideWindowDVX;
        sub_cb_actions.SubCbActionSetZOrder = SubCbActionSetZOrderDVX;
        sub_cb_actions.SubCbActionFillRect = SubCbActionFillRectDVX;
        sub_cb_actions.SubCbActionDrawImage = SubCbActionDrawImageDVX;
        sub_cb_actions.SubCbActionReadDimensionFromImageHeader = SubCbActionReadDimensionFromImageHeaderDVX;
        sub_cb_actions.SubCbActionRePosition = SubCbActionRePositionDVX;
        sub_cb_actions.SubCbActionGetDisplayState = SubCbActionGetDisplayStateDVX;
        /*
         * In Native rendering supported graphics, all deprecated API's
         * (composite object related) were Removed. So,
         * Assigned Stub instead of NULL, to avoid crashing
         */
        sub_cb_actions.SubCbActionCompDisplay = SubCbActionCompDisplayDummyDVX;
        sub_cb_actions.SubCbActionCompReset = SubCbActionResetDummyDVX;

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "SetSubtitleActionCallback",\
                            "DV3-Native Rendering Interface Associated"));

    }
    else if ((GetNativeRenderSupport() == FALSE) && (iapp_running == TRUE) && enable_ias)
    {
        /*
        * Case : Latest CORE with Old Graphics (No Native Rendering support),
        *        Latest CORE with Latest Graphics (SD Asset Projects only)
        *        DV2 iApp rendering case also.
        * iApp manages subtitle display. So, continue the flow as it is
        * Which we had before refactoring.
        */
        sub_cb_actions.SubCbActionCreate = SubCbActionCreateDVX;
        sub_cb_actions.SubCbActionDrawRow = SubCbActionDrawRowDVX;
        sub_cb_actions.SubCbActionDisplay = SubCbActionDisplayDVX;
        sub_cb_actions.SubCbActionMove = SubCbActionMoveDVX;
        sub_cb_actions.SubCbActionRemove = SubCbActionRemoveDVX;
        sub_cb_actions.SubCbActionClear = SubCbActionClearDVX;
        sub_cb_actions.SubCbActionGetBPP = SubCbActionGetBPPDVX;
        sub_cb_actions.SubCbActionCalcDelay = SubCbActionCalcDelayDVX;
        sub_cb_actions.SubCbActionFillColour = SubCbActionFillColourDVX;
        sub_cb_actions.SubCbActionDrawTextTrueColor = SubCbActionDrawTextTrueColorDummyDVX;
        sub_cb_actions.SubCbActionMoveAreaInWindow = SubCbActionMoveAreaInWindowDummyDVX;
        sub_cb_actions.SubCbActionGetFontHeight = SubCbActionGetFontHeightDummyDVX;
        sub_cb_actions.SubCbActionGetStringWidth = SubCbActionGetStringWidthDummyDVX;
        sub_cb_actions.SubCbActionShowWindow = SubCbActionShowWindowDummyDVX;
        sub_cb_actions.SubCbActionHideWindow = SubCbActionHideWindowDummyDVX;
        sub_cb_actions.SubCbActionSetZOrder = SubCbActionSetZOrderDummyDVX;
        sub_cb_actions.SubCbActionFillRect = SubCbActionFillRectDummyDVX;
        sub_cb_actions.SubCbActionDrawImage = SubCbActionDrawImageDummyDVX;
        sub_cb_actions.SubCbActionReadDimensionFromImageHeader = SubCbActionReadDimensionFromImageHeaderDummyDVX;
        sub_cb_actions.SubCbActionRePosition = SubCbActionRePositionDummyDVX;
        sub_cb_actions.SubCbActionGetDisplayState = SubCbActionGetDisplayStateDummyDVX;

        if (enable_multigo == TRUE)
        {
            sub_cb_actions.SubCbActionCompPopulate = SubCbActionCompPopulateDVX;
            sub_cb_actions.SubCbActionCompDisplay = SubCbActionCompDisplayDVX;
            sub_cb_actions.SubCbActionCompReset = SubCbActionCompResetDVX;
        }
        else
        {
            /* core_config_params.enable_multiple_go_for_subtitles == FALSE */
            sub_cb_actions.SubCbActionCompPopulate = SubCbActionDisplayDVX;
            /* Assigned Stub instead of NULL, to avoid crashing */
            sub_cb_actions.SubCbActionCompDisplay = SubCbActionCompDisplayDummyDVX;
            sub_cb_actions.SubCbActionCompReset = SubCbActionResetDummyDVX;
        }
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
            "SetSubtitleActionCallback", "iAPP Interface Associated"));

    }
    else
    {
        /*
        * Case: Latest CORE with DV2 Graphics Native Rendering
        * The control will come here for other cases also (mentioned above)
        * but it will have stubed definition.
        */
        /* CAUTION: Need to verify the behavior in DV2 iApp & Native Rendering */
#ifndef GRAPHICS_DV3_USED
        sub_cb_actions.SubCbActionCreate = SubCbActionCreateDV2;
        sub_cb_actions.SubCbActionDrawRow = SubCbActionDrawRowDV2;
        sub_cb_actions.SubCbActionDisplay = SubCbActionDisplayDV2;
        sub_cb_actions.SubCbActionMove = SubCbActionMoveDV2;
        sub_cb_actions.SubCbActionRemove = SubCbActionRemoveDV2;
        sub_cb_actions.SubCbActionClear = SubCbActionClearDV2;
        sub_cb_actions.SubCbActionGetBPP = SubCbActionGetBPPDV2;
        sub_cb_actions.SubCbActionCalcDelay = SubCbActionCalcDelayDV2;
        sub_cb_actions.SubCbActionCompPopulate = SubCbActionDisplayDV2;
#else
        sub_cb_actions.SubCbActionCreate = SubCbActionCreateDummyDV2;
        sub_cb_actions.SubCbActionDrawRow = SubCbActionDrawRowDummyDV2;
        sub_cb_actions.SubCbActionDisplay = SubCbActionDisplayDummyDV2;
        sub_cb_actions.SubCbActionMove = SubCbActionMoveDummyDV2;
        sub_cb_actions.SubCbActionRemove = SubCbActionRemoveDummyDV2;
        sub_cb_actions.SubCbActionClear = SubCbActionClearDummyDV2;
        sub_cb_actions.SubCbActionGetBPP = SubCbActionGetBPPDummyDV2;
        sub_cb_actions.SubCbActionCalcDelay = SubCbActionCalcDelayDV2;
        sub_cb_actions.SubCbActionCompPopulate = SubCbActionDisplayDummyDV2;
#endif
        /* Assigned Stub instead of NULL, to avoid crashing */
        sub_cb_actions.SubCbActionCompDisplay = SubCbActionCompDisplayDummyDV2;
        sub_cb_actions.SubCbActionCompReset = SubCbActionCompResetDummyDV2;
        sub_cb_actions.SubCbActionFillColour = SubCbActionFillColourDummyDV2;
        sub_cb_actions.SubCbActionDrawTextTrueColor = SubCbActionDrawTextTrueColorDummyDV2;
        sub_cb_actions.SubCbActionMoveAreaInWindow = SubCbActionMoveAreaInWindowDummyDV2;
        sub_cb_actions.SubCbActionGetFontHeight = SubCbActionGetFontHeightDummyDV2;
        sub_cb_actions.SubCbActionGetStringWidth = SubCbActionGetStringWidthDummyDV2;
        sub_cb_actions.SubCbActionShowWindow = SubCbActionShowWindowDummyDV2;
        sub_cb_actions.SubCbActionHideWindow = SubCbActionHideWindowDummyDV2;
        sub_cb_actions.SubCbActionSetZOrder = SubCbActionSetZOrderDummyDV2;
        sub_cb_actions.SubCbActionFillRect = SubCbActionFillRectDummyDV2;
        sub_cb_actions.SubCbActionDrawImage = SubCbActionDrawImageDummyDV2;
        sub_cb_actions.SubCbActionReadDimensionFromImageHeader = SubCbActionReadDimensionFromImageHeaderDummyDV2;
        sub_cb_actions.SubCbActionRePosition = SubCbActionRePositionDummyDV2;
        sub_cb_actions.SubCbActionGetDisplayState = SubCbActionGetDisplayStateDummyDV2;

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "SetSubtitleActionCallback", \
                    "DV2-Native Rendering Interface Associated"));
    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "SetSubtitleActionCallback", "status[%d]", OK));

}

/******************************************************************************
 *
 *  Function Name : SetNativeRenderSupport
 *  Description   : Sets the Native render support status of Graphics.
 *
 *  Parameters    : status - Set TRUE to f_is_native_render if the graphics
 *                  supports Native rendering, Otherwise FALSE.
 *  Returns       : None.
 *
 *****************************************************************************/
void SetNativeRenderSupport(void)
{
    if(GuiIsNativeRenderSupported() == OK)
    {
        f_sub_native_render = TRUE;
    }
    else
    {
        f_sub_native_render = FALSE;
    }
}

/******************************************************************************
 *
 *  Function Name : GetNativeRenderSupport
 *  Description   : Returns Native render support status of Graphics
 *  Parameters    : None.
 *  Returns       : TRUE if the graphics supports Native rendering.
 *                  Otherwise FALSE.
 *
 *****************************************************************************/
BOOLEAN GetNativeRenderSupport(void)
{
    return (f_sub_native_render);
}


/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"
#include "davinciapi_type.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davincidebug.h"
#include "cdi_covertFP_interface.h"

typedef struct tag_CovertFPGraphicAttributes
{
    void *covertFPplaneID;
    DavinciCanvas *covertFPCanvas;
}CovertFPGraphicAttributes;

extern WINDOW_MANAGER_CLIENT_ID LGClientID;
static CovertFPGraphicAttributes covertFPGraphicData = {NULL,NULL};

STATUS GuiCovertFPGetOSDInputDimension (USHORT *width, USHORT *height)
{
    STATUS rc = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_FP, "ENTER GuiCovertFPGetOSDInputDimension"));
    if(( width == NULL) || (height == NULL))
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        *width = daVinci3_GetCurrentOSDWidth();
        *height = daVinci3_GetCurrentOSDHeight();
        DBG((CVR_FRQ, MOD_FP, "GuiCovertFPGetOSDInputDimension width=%d height=%d", *width , *height));
    }
    DBG((CVR_API, MOD_FP, "EXIT GuiCovertFPGetOSDInputDimension rc=%d", rc));
    return rc;
}

STATUS GuiCovertFPCreateObject (CovertFPObject *covertFPData, uint32_t *objectID)
{
    STATUS errorCode = ERR_DAVINCI_FAILED;
    DavinciPlaneParams planeParams = {0};

    DBG((CVR_API,MOD_FP,"GuiCovertFPCreateObject: Enter"));
    if((covertFPData == NULL) || (objectID == NULL))
    {
        DBG((CVR_ERR,MOD_FP,"GuiCovertFPCreateObject: Invalid Input Params"));
        return errorCode;
    }
    if((covertFPGraphicData.covertFPCanvas != NULL) || ( covertFPGraphicData.covertFPplaneID != NULL))
    {
        DBG((CVR_ERR,MOD_FP,"GuiCovertFPCreateObject: FP object already exists"));
        errorCode = ERR_DAVINCI_ILLEGAL_STATE;
        return errorCode;
    }

    DBG((CVR_FRQ,MOD_FP,"GuiCovertFPCreateObject: Enter -width=%d height=%d", covertFPData->dimension.width, covertFPData->dimension.height));
    DBG((CVR_FRQ,MOD_FP,"GuiCovertFPCreateObject: Input - x=%d y=%d", covertFPData->inputWindow.x, covertFPData->inputWindow.y));
    DBG((CVR_FRQ,MOD_FP,"GuiCovertFPCreateObject: Input - width=%d height=%d", covertFPData->inputWindow.width, covertFPData->inputWindow.height));
    DBG((CVR_FRQ,MOD_FP,"GuiCovertFPCreateObject: Output - x=%d y=%d", covertFPData->outputWindow.x, covertFPData->outputWindow.y));
    DBG((CVR_FRQ,MOD_FP,"GuiCovertFPCreateObject: Output - width=%d height=%d ", covertFPData->outputWindow.width, covertFPData->outputWindow.height));

    planeParams.name = (UBYTE *)"NativeCovertFP";
    planeParams.visible = FALSE;
    planeParams.zOrder = 1;
    planeParams.type = PLANE_TYPE_SURFACE;
    planeParams.size.width = covertFPData->dimension.width;
    planeParams.size.height = covertFPData->dimension.height;

    planeParams.inputWindow.x = covertFPData->inputWindow.x;
    planeParams.inputWindow.y = covertFPData->inputWindow.y;
    planeParams.inputWindow.width = covertFPData->inputWindow.width;
    planeParams.inputWindow.height = covertFPData->inputWindow.height;

    planeParams.outputWindow.x = covertFPData->outputWindow.x;
    planeParams.outputWindow.y = covertFPData->outputWindow.y;
    planeParams.outputWindow.width = covertFPData->outputWindow.width;
    planeParams.outputWindow.height = covertFPData->outputWindow.height;

    planeParams.appID = (void *)DAVINCI_APP_ID_COVERT_FP;
    planeParams.globalAlpha = 255;
    errorCode = daVinci3_CreatePlane(LGClientID, &planeParams, &(covertFPGraphicData.covertFPplaneID));
    if ( errorCode == ERR_DAVINCI_OK)
    {
        errorCode = daVinci3_CreateCanvas(LGClientID, (char*)planeParams.name,0,0,covertFPData->dimension.width, covertFPData->dimension.height, &(covertFPGraphicData.covertFPCanvas));
        if ( errorCode != ERR_DAVINCI_OK)
        {
            daVinci3_DestroyPlane(LGClientID, covertFPGraphicData.covertFPplaneID);
            DBG((CVR_ERR, MOD_FP,"GuiCovertFPCreateObject CreateCanvas failed errorCode = %d",errorCode));
            covertFPGraphicData.covertFPCanvas = NULL;
            covertFPGraphicData.covertFPplaneID = NULL;
        }
        else
        {
            *objectID = covertFPGraphicData.covertFPCanvas;
        }
    }
    else
    {
        DBG((CVR_ERR,MOD_FP,"daVinci3_CreatePlane failed - errorCode=%d", errorCode));
    }
    DBG((CVR_API,MOD_FP,"GuiCovertFPCreateObject: Exit - errorCode:%d *objectID=%p", errorCode,*objectID));
    return errorCode;
}

STATUS GuiCovertFPSetVisibilty (uint32_t objectID, BOOLEAN visibility)
{
    STATUS errorCode = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API,MOD_FP,"GuiCovertFPSetVisibilty: Enter -objectID=%d visibility=%d", objectID , visibility));
    if( objectID == covertFPGraphicData.covertFPCanvas)
    {
        errorCode = daVinci3_SetVisibility(LGClientID, covertFPGraphicData.covertFPplaneID, visibility);
    }
    DBG((CVR_API,MOD_FP,"GuiCovertFPSetVisibilty: Exit - errorCode:%d", errorCode));
    return errorCode;
}

STATUS GuiCovertFPDestroyObject (uint32_t objectID)
{
    STATUS errorCode = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API,MOD_FP,"GuiCovertFPSetVisibilty: Enter -objectID=%d", objectID));
    if(objectID == covertFPGraphicData.covertFPCanvas)
    {
        errorCode = daVinci3_DestroyCanvas(LGClientID, &covertFPGraphicData.covertFPCanvas);
        if( errorCode != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR,MOD_FP,"GuiCovertFPDestroyObject: canvas destroy failed"));
        }
        errorCode = daVinci3_DestroyPlane(LGClientID, covertFPGraphicData.covertFPplaneID);
        covertFPGraphicData.covertFPCanvas = NULL;
        covertFPGraphicData.covertFPplaneID = NULL;
    }
    DBG((CVR_API,MOD_FP,"GuiCovertFPDestroyObject: Exit - errorCode:%d", errorCode));
    return errorCode;
}

STATUS GuiCovertFPCopyData (uint32_t objectID , DavinciBlitParam *src)
{
    STATUS errorCode = ERR_DAVINCI_BADPARAM;
    DavinciBlitParam dst;

    DBG((CVR_API,MOD_FP,"GuiCovertFPCopyData: Enter -objectID=%d", objectID));
    if((objectID == covertFPGraphicData.covertFPCanvas) && (src != NULL))
    {
        memset(&dst,0,sizeof(DavinciBlitParam));
        dst.x = 0;
        dst.y = 0;
        dst.width = src->width;
        dst.height = src->height;
        dst.buffer_type = DAVINCI_BUFFER_TYPE_CANVAS;
        dst.memory_buffer.canvas = covertFPGraphicData.covertFPCanvas;
        dst.blitMode = BLITMODE_NO_TRANSPARENT;
        dst.blitParam = 0;
        errorCode = daVinci3_CopyPixels(LGClientID, src, &dst);
    }
    DBG((CVR_API,MOD_FP,"GuiCovertFPCopyData: Exit - errorCode:%d", errorCode));
    return errorCode;
}


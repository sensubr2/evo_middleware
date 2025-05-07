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
*  File Name       : gfx_ipc_server_blitter.c
*  Description     : Graphics blit service to clients in Multiprocess environment.
*                               
*  Assumption    :   
*  Author          : Toshiba R
*  Module/Component: Graphics
*  Date            : 22-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <blitter.h>
#include <graphics.h>
#include "cdi.h"
#include "system_common.h"
#include "coretask.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "gfx_clientapi.h"
#include "gfx_ipc_server_blitter.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "cdi_blitter.h"
#include "ipc_tl_server.h"
#include "gfx_ipc_msg_id.h"
#include "davinci2d.h"
  
typedef union
{
    BlitterFillAreaOperation fillAreaOp;
    BlitterResizeAreaOperation copyAreaOp;
    BlitterShadeAreaOperation shadeAreaOp;
    BlitterResizeAndBlendAreaOperation blendAreaOp;
}GFX_BlitterOperationParameters;


static int32_t getPointerFromOffset(int32_t clientID, int32_t destRegionID, uint32_t offset, void **pointer /*output*/);
static void assignFillParams(BlitterOperation * cdiOp,BlitterOpFill * inputFillOp);
static void assignShadeParams(BlitterOperation * cdiOp,BlitterOpShade * inputShadeOp);
static void assignCopyParams(BlitterOperation * cdiOp,BlitterOpCopy * inputCopyOp);
static void assignBlendParams(BlitterOperation * cdiOp,BlitterOpBlend * inputBlendOp);
static BOOLEAN boundCheck(Buffer buffer, GFXArea opArea, int32_t clientID);
static ServerCMRegion *getRegion(int32_t clientID, int32_t regionID);

static ServerCMRegion *getRegion(int32_t clientID, int32_t regionID)
{
    GFXIPCServerConnectionNode *connection = NULL;
    ServerCMRegion *serverRegion = NULL;
    DBG((CVR_FRQ, MOD_SRV, "getRegion Entry regionID = %d\n",regionID ));
    connection = GFXIPCServer_getClientNode(clientID);
    if (connection == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "getRegion:Connection does not exist"));
        goto exit;
    }
    if (connection->regions == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "getRegion:regions do not exist"));
        goto exit;
    }
    serverRegion = connection->regions;
    while(serverRegion != NULL)
    {
        if (serverRegion->regionID == regionID)
        {
            DBG((CVR_FRQ, MOD_SRV, "getRegion: Match successfull"));
            goto exit; 
        }
        serverRegion = serverRegion->next;
    } 
    DBG((CVR_FRQ, MOD_SRV, "getRegion:regions match failed\n"));
    exit:
    DBG((CVR_FRQ, MOD_SRV, "getRegion: Exit Region is %p\n", serverRegion));
    return serverRegion; 
}

static BOOLEAN boundCheck(Buffer buffer, GFXArea opArea, int32_t clientID)
{
    BOOLEAN result = FALSE;
    int32_t status = CLIENT_ERROR_OK; 
    ServerCMRegion *region = NULL;
    void *bufferEndPointer = NULL;
    uint32_t osdFormat = 0;
    int32_t bytesPerPixel = 0;  

    daVinci2D_GetOSDFormat(&osdFormat);
    bytesPerPixel = daVinci2D_GetBytesPerPixel(osdFormat);

    status = getPointerFromOffset(clientID, buffer.reserved, buffer.reserved1, &buffer.pointer);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR,MOD_SRV, "boundCheck:getPointerFromOffset Failed %d", status));
        goto exit;
    }
    region = getRegion(clientID, buffer.reserved);
    if (region == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "boundCheck:getRegion Failed"));
        goto exit;
    }

    bufferEndPointer = ((uint8_t *)(buffer.pointer)) + (buffer.width * buffer.height * bytesPerPixel - 1);  /* -1 is added to bring back the pointer to last byte of buffer,otherwise it will be pointing to next byte out of buffer */

    /* check - Buffer within Region */
    result = ((region->pointerStart <= (uint8_t *)buffer.pointer) && (buffer.pointer <= region->pointerEnd) 
     && (region->pointerStart <= (uint8_t *)bufferEndPointer) && (bufferEndPointer <= region->pointerEnd))? TRUE : FALSE;
    if (result == FALSE)    
    {
        DBG((CVR_ERR, MOD_SRV, "boundCheck:Buffer is noth within the region"));
        DBG((CVR_ERR, MOD_SRV, "boundCheck:CONTEXT REGION :start - %X End %X width %d height %d", region->pointerStart ,region->pointerEnd, region->data.gc.area.width, region->data.gc.area.height));
        DBG((CVR_ERR, MOD_SRV, "boundCheck:Buffer          start - %X End %X width %d height %d", buffer.pointer, bufferEndPointer, buffer.width, buffer.height));
        goto exit;
    }

    /* check - OpArea within Buffer */
    result = ((opArea.x >= 0) && (opArea.x <= buffer.width) && (opArea.y >= 0) && (opArea.y <= buffer.height)
        && ((opArea.x + opArea.width) <= buffer.width) && ((opArea.y + opArea.height) <= buffer.height)) ? TRUE : FALSE;
    if (result == FALSE)
    {   
        DBG((CVR_ERR, MOD_SRV, "boundCheck:OPArea is not within the buffer"));
        DBG((CVR_ERR, MOD_SRV, "boundCheck: buffer :width height-[%d %d] opArea : x y width height-[%d %d %d %d]", buffer.width, buffer.height,opArea.x, opArea.y, opArea.width, opArea.height));
    }
 
    exit:
    DBG((CVR_FRQ, MOD_SRV, "boundCheck:result is %d", result));    
    return result;
}
int32_t GFXIPCServer_blit(int32_t clientID, BlitterOp *blitterOpArray, int32_t numops)
{
    int32_t status = CLIENT_ERROR_OK;
    int32_t i = 0;
    BlitterOperationList executeParams = {NULL};
    BlitterOperation *cdiOp = NULL;
    GFX_BlitterOperationParameters *cdiParams = NULL;
    BOOLEAN isWithInbounds = FALSE;
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit Entry - number [%d] clientid = %d \n", numops,clientID));
    if (numops == 0)
    {
        DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit :Nothing to be done\n"));
        goto exit;
    }
    if (blitterOpArray == NULL)
    {
        DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit:Failed \n"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    status = server_authorizeClient(clientID);
    if (status != 0)
        goto exit;
    
    cdiParams = daVinciHEAP_allocate(numops*sizeof(*cdiParams), DAVINCI_HEAP_USER_IPC);
    cdiOp = daVinciHEAP_allocate(numops*sizeof(*cdiOp), DAVINCI_HEAP_USER_IPC);

    if (cdiParams == NULL || cdiOp == NULL)
    {
        DBG((CVR_FRQ, MOD_SRV, " Allocation problems\n"));
        goto exit_free;
    }

    memset(cdiParams, 0 , numops*sizeof(*cdiParams));
    memset(cdiOp, 0 , numops*sizeof(*cdiOp));
    
    // TODO: Handle outof memory errors
    executeParams.operationListLength = numops;
    executeParams.operationList = cdiOp;
 
    DBG((CVR_FRQ, MOD_SRV, "Parameter check complete\n"));

    DBG((CVR_FRQ, MOD_SRV, "GFX_BlitterOperationParameters cdiParams [0x%x]\n", cdiParams));
    DBG((CVR_FRQ, MOD_SRV, "BlitterOperation cdiOp [0x%x]\n", cdiOp));
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit: num ops [%d]\n", numops));
    for (i = 0; i < numops; i++)
    {
        cdiOp[i].parameters = &cdiParams[i];
        DBG((CVR_FRQ, MOD_SRV, "cdiOp.parameters [0x%x]\n", cdiOp[i].parameters));
        DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit: operation type [%d]\n", blitterOpArray[i].opType));
        switch(blitterOpArray[i].opType)
        {
            case BLITTER_OP_TYPE_FILL:
            if (boundCheck(blitterOpArray[i].op.fill.dest , blitterOpArray[i].op.fill.destArea, clientID) != TRUE)
            {   
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit: BLITTER_OP_TYPE_FILL: BoundCheck Failed for %d operation", i));
                continue;
            }    
            status = getPointerFromOffset(clientID, blitterOpArray[i].op.fill.dest.reserved, blitterOpArray[i].op.fill.dest.reserved1, &blitterOpArray[i].op.fill.dest.pointer);
            if (status != CLIENT_ERROR_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit : getPointerFromOffset Failed %d", status));
                continue;
            }
            assignFillParams(&cdiOp[i], &blitterOpArray[i].op.fill);
            break;
            
            case BLITTER_OP_TYPE_SHADE:
            if (boundCheck(blitterOpArray[i].op.shade.dest, blitterOpArray[i].op.shade.destArea, clientID) != TRUE)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit: BLITTER_OP_TYPE_SHADE: BoundCheck Failed for %d operation", i));
                continue;
            }
            status = getPointerFromOffset(clientID, blitterOpArray[i].op.shade.dest.reserved, blitterOpArray[i].op.shade.dest.reserved1, &blitterOpArray[i].op.shade.dest.pointer);
            if (status != CLIENT_ERROR_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit : getPointerFromOffset Failed %d", status));
                continue;
            }
            assignShadeParams(&cdiOp[i], &blitterOpArray[i].op.shade);
            break;
            
            case BLITTER_OP_TYPE_COPY:
            isWithInbounds = boundCheck(blitterOpArray[i].op.copy.source, blitterOpArray[i].op.copy.sourceArea, clientID);
            isWithInbounds &= boundCheck(blitterOpArray[i].op.copy.dest , blitterOpArray[i].op.copy.destArea, clientID);
            if (isWithInbounds == FALSE)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit: BLITTER_OP_TYPE_COPY: BoundCheck Failed for %d operation", i));
                continue;
            }
            status = getPointerFromOffset(clientID, blitterOpArray[i].op.copy.source.reserved, blitterOpArray[i].op.copy.source.reserved1, &blitterOpArray[i].op.copy.source.pointer);
            status |= getPointerFromOffset(clientID, blitterOpArray[i].op.copy.dest.reserved, blitterOpArray[i].op.copy.dest.reserved1, &blitterOpArray[i].op.copy.dest.pointer);
            if (status != CLIENT_ERROR_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit : getPointerFromOffset Failed %d", status));
                continue;
            }
            assignCopyParams(&cdiOp[i], &blitterOpArray[i].op.copy);
            break;
            
            case BLITTER_OP_TYPE_BLEND:
            isWithInbounds = boundCheck(blitterOpArray[i].op.blend.source, blitterOpArray[i].op.blend.sourceArea, clientID);
            isWithInbounds &= boundCheck(blitterOpArray[i].op.blend.dest, blitterOpArray[i].op.blend.destArea, clientID);
            if (isWithInbounds == FALSE)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit: BLITTER_OP_TYPE_BLEND: BoundCheck Failed for %d operation", i));
                continue;
            }
            status = getPointerFromOffset(clientID, blitterOpArray[i].op.blend.source.reserved, blitterOpArray[i].op.blend.source.reserved1, &blitterOpArray[i].op.blend.source.pointer);
            status |= getPointerFromOffset(clientID, blitterOpArray[i].op.blend.dest.reserved, blitterOpArray[i].op.blend.dest.reserved1, &blitterOpArray[i].op.blend.dest.pointer);
            if (status != CLIENT_ERROR_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit : getPointerFromOffset Failed %d", status));
                continue;
            }
            assignBlendParams(&cdiOp[i], &blitterOpArray[i].op.blend);
            break;
            default:
                DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit: Invalid Operation [%d]\n", blitterOpArray[i].opType));
                break;
        }
    }

    DBG((CVR_FRQ, MOD_SRV, "Blitter_blast - opSize - %d, ptr:%p\n", executeParams.operationListLength, executeParams.operationList));
    
    status = Blitter_blast(&executeParams);
        
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_blit:blitter_executeOperationList Failed %d", status));
        status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_blit:blitter_executeOperationList status %d\n", status));
    }
	
    /* TODO: Free the allocated buffers */
    exit_free:
    if (cdiParams != NULL)
    daVinciHEAP_free(cdiParams);
    if (cdiOp != NULL)
    daVinciHEAP_free(cdiOp);
    exit:
    DBG((CVR_API, MOD_SRV, "GFXIPCServer_blit:Exit status is %d", status));
    return status;
}


static int32_t getPointerFromOffset(int32_t clientID, int32_t destRegionID, uint32_t offset, void **pointer /*output*/)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXIPCServerConnectionNode *connection = NULL;
    ServerCMRegion *serverRegion = NULL;
    DBG((CVR_FRQ, MOD_SRV, "getPointerFromOffset Entry destRegionID = %d\n",destRegionID ));
    connection = GFXIPCServer_getClientNode(clientID);
    if (connection == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "Connection does not exist"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    if (connection->regions == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "regions do not exist"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    serverRegion = connection->regions;
    while(serverRegion != NULL)
    {
        if (serverRegion->regionID == destRegionID)
        {
            *pointer = serverRegion->pointerStart + offset;           
            DBG((CVR_FRQ, MOD_SRV, " getPointerFromOffset:  offset = %d, CMM pointer = %p\n",offset,*pointer ));
            goto exit; 
        }
        serverRegion = serverRegion->next;
    } 
    DBG((CVR_FRQ, MOD_SRV, "regions match failed\n"));
    status = CLIENT_ERROR_UNKNOWN;

    exit:
    DBG((CVR_FRQ, MOD_SRV, "getPointerFromOffset Exit status is %d\n",status));
    return status;
}


#define ASSIGN_FILL_SHADE_COMMON_PARAMS \
cdiFillOp->dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;   \
cdiFillOp->dst.buffer.bitmap.pixelFormat = getDALPixelFormat(fillOp->dest.pixelFormat);   \
cdiFillOp->dst.buffer.bitmap.clutPixelFormat = 0;   \
cdiFillOp->dst.buffer.bitmap.clut = 0;   \
cdiFillOp->dst.buffer.bitmap.data = (uint8_t*)fillOp->dest.pointer;   \
cdiFillOp->dst.buffer.bitmap.numBytesPerLine = fillOp->dest.stride;   \
DBG((CVR_FRQ, MOD_SRV, "1 cdiFillOp->dst.buffer.bitmap.numBytesPerLine [%d], fillOp->dest.stride [%d]\n", cdiFillOp->dst.buffer.bitmap.numBytesPerLine, fillOp->dest.stride)); \
cdiFillOp->dst.buffer.bitmap.dimension.width = fillOp->dest.width;   \
cdiFillOp->dst.buffer.bitmap.dimension.height = fillOp->dest.height;   \
cdiFillOp->area.position.x = fillOp->destArea.x;   \
cdiFillOp->area.position.y = fillOp->destArea.y;   \
cdiFillOp->area.dimension.width = fillOp->destArea.width;   \
cdiFillOp->area.dimension.height = fillOp->destArea.height;   \
cdiFillOp->solidColourPixel = fillOp->color_argb;    /* TODO: Convert it to Premult */

static void assignFillParams(BlitterOperation *cdiOp, BlitterOpFill *fillOp)
{
    BlitterFillAreaOperation *cdiFillOp = NULL; 

    DBG((CVR_FRQ, MOD_SRV, ">>assignFillParams fill: %p, %p - color:0x%X, OP:0x%x\n", cdiOp, fillOp, fillOp->color_argb, cdiOp->operation));
    
    DBG((CVR_FRQ, MOD_SRV, "cdiOp [0x%x], cdiOp->parameters [0x%x]\n", cdiOp, cdiOp->parameters));
    cdiOp->operation = BLITTER_OPERATION_FILL_AREA;
    cdiFillOp = cdiOp->parameters;
 
    ASSIGN_FILL_SHADE_COMMON_PARAMS;

    DBG((CVR_FRQ, MOD_SRV, "<<assignFillParams\n"));
}

#define ASSIGN_ALPHA_BLENDING_RULE(cdiBlendRule, inputBlendRule) \
switch(inputBlendRule)\
{\
    case BLITTER_ALPHA_BLEND_RULE_SRC_OVER:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_SRC_OVER;\
        break;\
    }\
    case BLITTER_ALPHA_BLEND_RULE_SRC_IN:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_SRC_IN;\
        break;\
    }\
    case BLITTER_ALPHA_BLEND_RULE_SRC_OUT:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_SRC_OUT;\
        break;\
    }\
    case BLITTER_ALPHA_BLEND_RULE_DST_OVER:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_DST_OVER;\
        break;\
    }\
    case BLITTER_ALPHA_BLEND_RULE_DST_IN:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_DST_IN;\
        break;\
    }\
    case BLITTER_ALPHA_BLEND_RULE_DST_OUT:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_DST_OUT;\
        break;\
    }\
    default:\
    {\
        cdiBlendRule = BLITTER_ALPHA_BLEND_SRC_OVER;\
        break;\
    }\
}
static void assignShadeParams(BlitterOperation *cdiOp, BlitterOpShade *fillOp)
{
    BlitterShadeAreaOperation *cdiFillOp = NULL; 

    DBG((CVR_FRQ, MOD_SRV, ">>assignShadeParams: %p, %p - color:0x%X, OP:0x%x\n", cdiOp, fillOp, fillOp->color_argb, cdiOp->operation));
    cdiOp->operation = BLITTER_OPERATION_SHADE_AREA;
    cdiFillOp = cdiOp->parameters;
    ASSIGN_FILL_SHADE_COMMON_PARAMS;
    
    ASSIGN_ALPHA_BLENDING_RULE(cdiFillOp->blendingRule,fillOp->blendingRule);
    
    DBG((CVR_FRQ, MOD_SRV, "<<assignShadeParams\n"));
}

/* EDIT THIS MACRO CAREFULLY - No comments, no spaces after back-slash */
#define ASSIGN_BLIT_COMMON_PARAMS  \
    cdiBlitOp->dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;   \
    cdiBlitOp->dst.buffer.bitmap.pixelFormat = getDALPixelFormat(inputOp->dest.pixelFormat);   \
    cdiBlitOp->dst.buffer.bitmap.clutPixelFormat = 0;   \
    cdiBlitOp->dst.buffer.bitmap.clut = 0;   \
    cdiBlitOp->dst.buffer.bitmap.data = (uint8_t*)inputOp->dest.pointer;   \
    cdiBlitOp->dst.buffer.bitmap.numBytesPerLine = inputOp->dest.stride;   \
    cdiBlitOp->dst.buffer.bitmap.dimension.width = inputOp->dest.width;   \
    cdiBlitOp->dst.buffer.bitmap.dimension.height = inputOp->dest.height;   \
    cdiBlitOp->dstArea.position.x = inputOp->destArea.x;   \
    cdiBlitOp->dstArea.position.y = inputOp->destArea.y;   \
    cdiBlitOp->dstArea.dimension.width = inputOp->destArea.width;   \
    cdiBlitOp->dstArea.dimension.height = inputOp->destArea.height;   \
    cdiBlitOp->src.type = BLITTER_BUFFER_TYPE_EX_BITMAP;   \
    cdiBlitOp->src.buffer.bitmap.pixelFormat = getDALPixelFormat(inputOp->source.pixelFormat);   \
    cdiBlitOp->src.buffer.bitmap.clutPixelFormat = 0;   \
    cdiBlitOp->src.buffer.bitmap.clut = 0;   \
    cdiBlitOp->src.buffer.bitmap.data = (uint8_t*)inputOp->source.pointer;   \
    cdiBlitOp->src.buffer.bitmap.numBytesPerLine = inputOp->source.stride;   \
    cdiBlitOp->src.buffer.bitmap.dimension.width = inputOp->source.width;   \
    cdiBlitOp->src.buffer.bitmap.dimension.height = inputOp->source.height;   \
    cdiBlitOp->srcArea.position.x = inputOp->sourceArea.x;   \
    cdiBlitOp->srcArea.position.y = inputOp->sourceArea.y;   \
    cdiBlitOp->srcArea.dimension.width = inputOp->sourceArea.width;   \
    cdiBlitOp->srcArea.dimension.height = inputOp->sourceArea.height;   


static void assignCopyParams(BlitterOperation *cdiOp, BlitterOpCopy* inputOp)
{
    BlitterResizeAreaOperation* cdiBlitOp = NULL; 

    DBG((CVR_FRQ, MOD_SRV, ">>assignCopyParams: %p, %p - OP:0x%x\n", cdiOp, inputOp, cdiOp->operation));

    
    cdiOp->operation = BLITTER_OPERATION_RESIZE_AREA;
    cdiBlitOp = cdiOp->parameters;
    ASSIGN_BLIT_COMMON_PARAMS;
    cdiBlitOp->globalBlendingFactor = 255; /* Global blending not required */
    
    DBG((CVR_FRQ, MOD_SRV, "<<assignCopyParams\n"));
}

static void assignBlendParams(BlitterOperation *cdiOp, BlitterOpBlend* inputOp)
{
    BlitterResizeAndBlendAreaOperation *cdiBlitOp = NULL; 

    DBG((CVR_FRQ, MOD_SRV, ">>assignBlendParams: %p, %p  OP:0x%x\n", cdiOp, inputOp, cdiOp->operation));

    
    cdiOp->operation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
    cdiBlitOp = cdiOp->parameters;
    ASSIGN_BLIT_COMMON_PARAMS;
#ifdef GRAPHICS_CLIENT_DEFINED_BLENDING_RULE
    ASSIGN_ALPHA_BLENDING_RULE(cdiBlitOp->blendingRule,inputOp->blendingRule);
#else
    cdiBlitOp->blendingRule = BLITTER_ALPHA_BLEND_SRC_OVER;
#endif
    cdiBlitOp->globalBlendingFactor = inputOp->globalAlpha;
    
    DBG((CVR_FRQ, MOD_SRV, "<<assignBlendParams\n"));
}


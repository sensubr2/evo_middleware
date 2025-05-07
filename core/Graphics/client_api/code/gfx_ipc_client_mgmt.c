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
*  File Name       : gfx_ipc_client_mgmt.c
*  Description     : Graphics client management functions in multi-process environment.
*  Assumption    :
*  Author           : Janakiram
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
#include <stdio.h>
#include <stddef.h>
#include <common.h>
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include <xegl.h>
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include <inttypes.h>
#include <stddef.h>
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_client_mgmt.h"

static GFXClient *f_clients = NULL;

static int32_t convertPointersToRegionOffsets(BlitterOp *blitterOp, GFXClient *clientIPCConnection);

/* Get the real pointer  - to be used only by destroy client API  */
GFXClient *getGFXClientNode(int32_t clientID)
{
    GFXClient *candidate = NULL;
    candidate = f_clients;

    while (candidate != NULL)
    {
        if (candidate->clientID == clientID)
        {
            return candidate;
        }
         candidate = candidate->next;
    }

    return NULL;
}

/* Get the real pointer  - to be used only by destroy client API  */
GFXClient *getCurrentGFXClientNode()
{
    CLIENT_DBG(("Client[0x%X]\n", f_clients));

    return f_clients;
}

/* Get the real pointer  - to be used only by destroy client API  */
IPCUTIL_CLIENT_HANDLE GFXClient_getClientIPCConnectionHandle(int32_t clientID)
{
    GFXClient *candidate = NULL;
    candidate = f_clients;

    while (candidate != NULL)
    {
        if (candidate->clientID == clientID)
        {
            return candidate->connectionHandle;
        }
        candidate = candidate->next;
    }
    CLIENT_DBG(("Client with clientId %d not found\n", clientID));
    return 0;
}

int32_t GFXClient_authenticateClient(int32_t clientID)
{
    return CLIENT_ERROR_OK; /* TODO: Low-priority  */
}


int32_t GFXClient_attachRegion(int32_t clientID, ClientCMRegion *newRegion)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *connection = NULL;
    if (newRegion == NULL)
    {
       return CLIENT_ERROR_BAD_PARAM;
    }


    connection = getGFXClientNode(clientID);

    newRegion->next = connection->region;
    connection->region = newRegion;

    return status;
}

ClientCMRegion * GFXClient_detachRegion(int32_t clientID, void *pointerStart)
{
    ClientCMRegion *candidate = NULL, *previous = NULL;
    GFXClient *connection = NULL;

    connection = getGFXClientNode(clientID);

    if (connection == NULL)
    {
       return NULL;
    }


   if (connection->region == NULL)
       return NULL;

   if (connection->region->pointerStart == pointerStart)
   {
       candidate = connection->region;
       connection->region = candidate->next;
       return candidate; /* SUCCESS */
   }

   previous = connection->region; /* first one is not the candidate */

   while (previous->next && previous->next->pointerStart != pointerStart)
   {
       previous = previous->next;
   }

   if (previous->next == NULL)
       return NULL;

   if (previous->next->pointerStart == pointerStart)
   {
       candidate = previous->next;
       previous->next  = previous->next->next;
       return candidate;  /* SUCCESS */
   }

   return NULL;

}

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
int32_t GFXClient_AddToPlaneList(int32_t clientID, ClientPlane *newPlane)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *connection = NULL;

    CLIENT_DBG((">> GFXClient_attachPlanefor:: Attaching a new plane[%p] for client Id[%d] in the list", newPlane, clientID));

    if (newPlane == NULL)
    {
        CLIENT_DBG(("GFXClient_attachPlane - CLIENT_ERROR_BAD_PARAM"));
        return CLIENT_ERROR_BAD_PARAM;
    }

    connection = getGFXClientNode(clientID);
    if (connection == NULL)
    {
        CLIENT_DBG(("GFXClient_attachPlane - connection is NULL for clientID %d ",clientID));
        return CLIENT_ERROR_BAD_PARAM;
    }

    newPlane->next = connection->plane;
    connection->plane= newPlane;

    CLIENT_DBG(("<< GFXClient_attachPlane: status:%d", status));
    return status;
}


ClientPlane* GFXClient_detachFromPlaneList(int32_t clientID, void *planeHandle)
{
    ClientPlane *candidate = NULL, *previous = NULL;
    GFXClient *connection = NULL;

    CLIENT_DBG((">> GFXClient_detachPlane:: Detaching a plane[%p] for client Id[%d] from the list", planeHandle, clientID));

    connection = getGFXClientNode(clientID);
    if (connection == NULL)
    {
        CLIENT_DBG(("GFXClient_detachFromPlaneList - connection is NULL for clientID %d ",clientID));
        goto error;
    }

    if (connection->plane == NULL)
    {
        CLIENT_DBG(("GFXClient_detachFromPlaneList - connection->plane is NULL for clientID %d ", clientID));
        goto error;
    }

    if (connection->plane->handle == planeHandle) /* first one is the one */
    {
        candidate = connection->plane;
        connection->plane = candidate->next;
        return candidate; /* SUCCESS - Now detached - caller should free this memory */
    }

    previous = connection->plane; /* first one is not the candidate */

    while (previous->next && previous->next->handle != planeHandle) /* find the one */
    {
        previous = previous->next;
    }

    if (previous->next == NULL)
    {
        goto error;
    }

    if (previous->next->handle == planeHandle)
    {
        candidate = previous->next;
        previous->next  = previous->next->next;
        return candidate;  /* SUCCESS - Now detached - caller should free this memory */
    }

    error:
    CLIENT_DBG(("GFXClient_detachFromPlaneList: ERROR: Plane:%p could not be detached\n", planeHandle));
    return NULL;

}
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

/* Returns CLIENT_ERROR_OK if limit has not reached, else return CLIENT_ERROR_TOO_MANY_CLIENTS */
static int32_t tooManyConnections(void)
{

    int count = 0;

    GFXClient *connection = f_clients;

    while (connection)
    {
        count ++;
        if (count == GFX_CLIENTS_MAX)
        {
            return CLIENT_ERROR_TOO_MANY_CLIENTS;
        }
        connection = connection->next;
    }
    return CLIENT_ERROR_OK;
}

/* To Do: Change it to list to add multiple clients*/
int32_t createGFXClientNode(IPCUTIL_CLIENT_HANDLE clientHandle, GraphicsClientParams *inputClientParams, int32_t clientID, uint32_t blitterClientHandle, uint8_t  *name)
{
    int32_t status = CLIENT_ERROR_OK;

    GFXClient *newClient = NULL;

    if (tooManyConnections() != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("createGFXClientNode::ERROR, Only single client supported now \n"));
        return CLIENT_ERROR_TOO_MANY_CLIENTS;
    }

    newClient = inputClientParams->pf_allocate(sizeof(GFXClient));

    if (newClient == NULL)
    {
        return CLIENT_ERROR_OUT_OF_MEMORY;
    }

    newClient->connectionHandle = clientHandle;
    newClient->clientID = clientID;
    newClient->region = NULL;
    newClient->clientBlitterOpList.numberOfOp = 0;
    newClient->pf_allocate = inputClientParams->pf_allocate;
    newClient->pf_free = inputClientParams->pf_free;
    newClient->next = f_clients;
    newClient->IPCTLClientHandle = blitterClientHandle;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
    strcpy((char *)&newClient->name[0], (const char*)name);     /*connection for IPCTL*/
#else
    strcpy(&newClient->name[0], name);     /*connection for IPCTL*/
#endif
    /* Assign the default batch blit size, each client can define there own batch blit size */
    newClient->maxBatchBlitSize = MAX_SIZE_CLIENT_BLITTER_OP_LIST;

    f_clients = newClient; /* Insert in the beginning */

    return status;
}


/* Detach Connection from list
    Freeing up the resources is the RESPONSIBILITY OF THE CALLER
*/
static GFXClient *detachGFXClientNode(int32_t clientID)
{
    GFXClient *previous = NULL, *candidate = NULL;

    if (f_clients == NULL)
        return NULL;

    if (f_clients->clientID == clientID)
    {
        candidate = f_clients;
        f_clients = f_clients->next;
        return candidate; /* SUCCESS */
    }

    previous = f_clients; /* first one is not the candidate */


    while (previous->next && previous->next->clientID != clientID)
    {
        previous = previous->next;
    }

    if (previous->next == NULL)
        return NULL;

    if (previous->next->clientID == clientID)
    {
        candidate = previous->next;
        previous->next  = previous->next->next;
        return candidate;  /* SUCCESS */
    }
    return NULL;
}


int32_t GFXClient_destroyGFXClientNode(GFXClient *connection)
{
    connection = detachGFXClientNode(connection->clientID);
    connection->pf_free(connection);
    return CLIENT_ERROR_OK;
}

int32_t addBlitterOp(int32_t clientID, BlitterOp *blitterOp) /* TODO: Use linked list for scalability of blitOp */
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *connection = NULL;
    if (blitterOp == NULL)
    {
       return CLIENT_ERROR_BAD_PARAM;
    }

    connection = getGFXClientNode(clientID);

    if (connection == NULL)
        return CLIENT_ERROR_DOES_NOT_EXIST;
    if (connection->clientBlitterOpList.numberOfOp >= connection->maxBatchBlitSize)
    {
        CLIENT_DBG(("Can not add new operation, connection->maxBatchBlitSize (%d) limit exceeded\n", connection->maxBatchBlitSize));
        return CLIENT_ERROR_OUT_OF_MEMORY;
    }

    status = convertPointersToRegionOffsets(blitterOp, connection);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("convertPointersToRegionOffsets: failed due to invalid arguments\n"));
        goto exit;
    }
    connection->clientBlitterOpList.blitterOp[connection->clientBlitterOpList.numberOfOp] = *blitterOp; /* TODO: Long-term - use linked list of operations */
    connection->clientBlitterOpList.numberOfOp++;
    exit:
    CLIENT_DBG(("addBlitterOp:status - %d\n", status));
    return status;
}

BlitterOpList* getBlitterOpList(int32_t clientID) /* TODO: Use linked list for scalability of blitOp */
{
    GFXClient *connection = NULL;

    connection = getGFXClientNode(clientID);

    if (connection == NULL)
        return NULL;

    return &(connection->clientBlitterOpList);
}


/* TODO: Security implementation - take third parameter, say "buffer_length" and ensure that "pointer + buffer_length" is within the region limits */
static int32_t findAndConvertToRegionOffset(Buffer *buffer, ClientCMRegion *clientRegion)
{
    void* bufferEndPointer = NULL;
    int32_t bytesPerPixel = 4;

    while (clientRegion != NULL)
    {
        bufferEndPointer = (uint8_t *)buffer->pointer + (buffer->width * buffer->height * bytesPerPixel - 1);   /* -1 is added to bring back the pointer to last byte of buffer,otherwise it will be pointing to next byte out of buffer */

        /*  Bound check  */
        if ((clientRegion->pointerStart <= buffer->pointer) && (buffer->pointer <= clientRegion->pointerEnd)
            && ((clientRegion->pointerStart <= bufferEndPointer) && (bufferEndPointer <= clientRegion->pointerEnd))
            )
        {   /*offset*/
            buffer->reserved1 = (uint8_t *)buffer->pointer - (uint8_t *)clientRegion->pointerStart;
            buffer->reserved = clientRegion->regionID;

            CLIENT_DBG(("Converted RegionID: %d, Offset: %p\n", buffer->reserved, buffer->pointer));
            return CLIENT_ERROR_OK;
        }
        clientRegion = clientRegion->next;
    }
    CLIENT_DBG(("findAndConvertToRegionOffset :buffer pointer out of bounds of client\n"));
    CLIENT_DBG(("findAndConvertToRegionOffset: CONTEXT REGION: start - %p End %p width %d height %d\n", clientRegion->pointerStart ,clientRegion->pointerEnd, clientRegion->data.gc.width, clientRegion->data.gc.height));
    CLIENT_DBG(("findAndConvertToRegionOffset: Buffer          start - %p End %p width %d height %d\n", buffer->pointer, bufferEndPointer, buffer->width, buffer->height));
    return CLIENT_ERROR_DOES_NOT_EXIST;
}

static int32_t convertPointersToRegionOffsets(BlitterOp *blitterOp, GFXClient *clientIPCConnection)
{
    int32_t status = CLIENT_ERROR_OK;
    BlitterOpFill *fillOp = NULL;
    BlitterOpShade *shadeOp = NULL;
    BlitterOpCopy *copyOp = NULL;
    BlitterOpBlend *blendOp = NULL;
    ClientCMRegion *clientRegionList = clientIPCConnection->region;

    switch (blitterOp->opType)
    {
        case BLITTER_OP_TYPE_FILL:
            fillOp = (BlitterOpFill *)(&blitterOp->op.fill);
            status = findAndConvertToRegionOffset(&fillOp->dest, clientRegionList);
        break;

        case BLITTER_OP_TYPE_COPY:
            copyOp = (BlitterOpCopy *)(&blitterOp->op.copy);
            status = findAndConvertToRegionOffset(&copyOp->source, clientRegionList);
            status |= findAndConvertToRegionOffset(&copyOp->dest, clientRegionList);
        break;

        case BLITTER_OP_TYPE_SHADE:
            shadeOp = (BlitterOpShade *)(&blitterOp->op.shade);
            status = findAndConvertToRegionOffset(&shadeOp->dest, clientRegionList);
        break;

        case BLITTER_OP_TYPE_BLEND:
            blendOp = (BlitterOpBlend *)(&blitterOp->op.blend);
            status = findAndConvertToRegionOffset(&blendOp->source, clientRegionList);
            status |= findAndConvertToRegionOffset(&blendOp->dest, clientRegionList);
        break;

        default:
            status = CLIENT_ERROR_BAD_PARAM;
            CLIENT_DBG(("convertPointersToRegionOffsets: Invalid Operation type = %d  \n", blitterOp->opType));
    }
    return status;
}



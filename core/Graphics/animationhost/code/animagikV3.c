/*****************************************************************************
*  Copyright (c) 1995 - 2012  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Animagik
*  Task/Module Name    :    Graphics
*  File Name           :    animagikv3.c
*  Author              :    Uvaraja Pandian
*  Creation Date       :    2 2012
*
*  Description         :    Interface for the animagik version v3
*                      :
*
******************************************************************************/

#include "type.h"
#include "ucos.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciheap.h"
#include "axtype.h"
#include "axaniminterface.h"
#include "ax3dtype.hpp"
#include "axhostinterface.h"
#include "dal_animagik.h"
#include "dal_init.h"
#include "davincianimagik.h"
#include "davinciglob.h"
#include "dv3animhost.h"

static DavinciAnimHandle f_animClient = NULL;
AX_IMAGE_STRUCT davinciAnimagik_ConvertCanvasToAnimImage(DavinciCanvas *canvas, DavinciRect *rect);


ULONG allocCnt = 0;
ULONG deAllocCnt = 0;
ULONG allocSize = 0;

static AX_ERROR_CODE createDefaultAnimationClient(DavinciAnimHandle *client)
{
    AX_ERROR_CODE errorCode = AX_OK;
    cdi_refreshLock(0);
    errorCode = AXHost_CreateAnimationClient((AX_CLIENT_HANDLE *)client);
    cdi_refreshUnLock();
    return errorCode;
}

static AX_ERROR_CODE destroyDefaultAnimationClient(DavinciAnimHandle *client)
{
    AX_ERROR_CODE errorCode = AX_OK;
    AX_CLIENT_HANDLE animClnt = NULL; 

    cdi_refreshLock(0);
    if(client != NULL)
    {
        animClnt = (AX_CLIENT_HANDLE)*client;
        DBG((CVR_MJR, MOD_DV3, "destroyDefaultAnimationClient - animClnt:0x%0X", animClnt));   
        errorCode = AXHost_DestroyAnimationClient(animClnt);
        *client = NULL;  
    }
    cdi_refreshUnLock();    
    return errorCode;
}

AX_IMAGE_STRUCT davinciAnimagik_ConvertCanvasToAnimImage(DavinciCanvas *canvas, DavinciRect *rect)
{
    AX_IMAGE_STRUCT imageInfo = { 0 };
    LONG width = 0, height = 0;

    APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);

    imageInfo.bitmapWidth = (AX_INT16)width;
    imageInfo.bitmapHeight = (AX_INT16)height;
    imageInfo.bitmap = canvas;
    imageInfo.inputRect.x = rect->x;
    imageInfo.inputRect.y = rect->y;
    imageInfo.inputRect.width = rect->width;
    imageInfo.inputRect.height = rect->height;
    imageInfo.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    imageInfo.imageHandle = (AX_IMAGE_HANDLE)canvas;

    return imageInfo;
}

AX_IMAGE_STRUCT davinciAnimagik_ConvertPlaneToAnimImage(void *planeID)
{
    AX_IMAGE_STRUCT planeStruct = { 0 };
    void *onScreenPlaneID = NULL;

    if(planeID == NULL)
    {
        APIDavinci_GetOnScreenPlaneID(&onScreenPlaneID);

        if(onScreenPlaneID == NULL)
        {
            planeStruct.imageHandle = 0;
        }
        else
        {
            DavinciPlaneParams outPlaneParams = { 0 };
            
            APIDavinci_GetPlaneParameters(onScreenPlaneID, &outPlaneParams);

            /*TODO:: Handle for the separate animation plane*/
            planeStruct.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
            planeStruct.bitmapWidth = (AX_INT16) outPlaneParams.size.width;
            planeStruct.bitmapHeight = (AX_INT16) outPlaneParams.size.height;
            planeStruct.inputRect.x = outPlaneParams.inputWindow.x;
            planeStruct.inputRect.y = outPlaneParams.inputWindow.y;
            planeStruct.inputRect.width = outPlaneParams.inputWindow.width;
            planeStruct.inputRect.height = outPlaneParams.inputWindow.height;
            planeStruct.paletteData = NULL;
            planeStruct.userData = (void *)onScreenPlaneID;
            planeStruct.bitmap = NULL;
            planeStruct.imageHandle = (AX_IMAGE_HANDLE)onScreenPlaneID;
        }
    }
    else
    {
        DavinciPlaneParams outPlaneParams = { 0 };
        
        APIDavinci_GetPlaneParameters(planeID, &outPlaneParams);

        /*TODO:: Handle for the separate animation plane*/
        planeStruct.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        planeStruct.bitmapWidth = (AX_INT16) outPlaneParams.size.width;
        planeStruct.bitmapHeight = (AX_INT16) outPlaneParams.size.height;
        planeStruct.inputRect.x = outPlaneParams.inputWindow.x;
        planeStruct.inputRect.y = outPlaneParams.inputWindow.y;
        planeStruct.inputRect.width = outPlaneParams.inputWindow.width;
        planeStruct.inputRect.height = outPlaneParams.inputWindow.height;
        planeStruct.paletteData = NULL;
        planeStruct.userData = (void *)planeID;
        planeStruct.bitmap = NULL;
        planeStruct.imageHandle = (AX_IMAGE_HANDLE)planeID;
    }

    return planeStruct;
}


/****************************************************************
 *  Function Name : daVinciAnimagik_AnimMalloc
 *  Description   : API to allocate memory for a given size.
 *  Returns       : address of memory on success or returns NULL
 ****************************************************************/

static void* daVinciAnimagik_AnimMalloc( ULONG size)
{
    allocCnt++;
    allocSize += size;

    return (daVinciHEAP_allocate((int) size, DAVINCI_HEAP_USER_ANIMAGIK));
}

/****************************************************************
 *  Function Name : daVinciAnimagik_AnimFree
 *  Description   : API to allocate free memory for a given pointer.
 ****************************************************************/
static void daVinciAnimagik_AnimFree( void* ptr)
{
    deAllocCnt++;
    daVinciHEAP_free(ptr);
}

/********************************************************************************************************************************
 *                                                                                                                                      *
 *  Function Name : daVinciAnimagik_LockObject                                                                                            *
 *                                                                                                                                  *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The API provides mutually exclusive access to the caller.                                                   *
 *                                                                                                                                *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
static AX_ERROR_CODE daVinciAnimagik_LockObject(void)
{
    cdi_refreshLock(0);
    return AX_OK;
}

/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinciAnimagik_UnLockObject                                                                                         *
 *                                                                                                                                  *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The API releases mutually exclusive access from caller.                                                                 *
 *                                                                                                                                *
 *  Returns       : NIL                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
static void daVinciAnimagik_UnLockObject (void)
{
    cdi_refreshUnLock();
}

/******************************************************************************
*
*  Function Name : daVinciAnimagik_GetAnimClient
*
*  Description   : API to get default default animation client.
*
*  Returns       : Returns animation client handle
*
*******************************************************************************/
DavinciAnimHandle daVinciAnimagik_GetAnimClient(void)
{
    return f_animClient;
}

static AX_ERROR_CODE davinciAnimagik_GetDestinationProperties (AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    if(outParams != NULL)
    {
        errorCode = DAL_GetAnimDestinationPlaneProp(destPlaneObj, outParams);
    }   

    return errorCode;
}


int32_t davinciAnimagik_InitAnimEngine(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                                        AX_UINT32 maxNoOfClient,
                                        AX_BOOL isSharedSurface,
                                        AX_BOOL isClearAniBufRequired)
{
    AXHost_InitAnimEngine((AX_FUNPTR_RENDER_IMAGE_LIST )pfRenderImageList,
                                    (AX_FUNPTR_MALLOC)daVinciAnimagik_AnimMalloc,
                                    (AX_FUNPTR_FREE)daVinciAnimagik_AnimFree,
                                    (AX_FUNPTR_ANIMATION_LOCK)daVinciAnimagik_LockObject,
                                    (AX_FUNPTR_ANIMATION_UNLOCK)daVinciAnimagik_UnLockObject,
                                    maxNoOfClient,
                                    isSharedSurface,
                                    isClearAniBufRequired,
                                    davinciAnimagik_GetDestinationProperties);
                                    
    AXOSHost_setOSFunctionality((AX_FUNPTR_GET_CURRENT_OS_TIME) OSTimeGetInMilliSecs);

    return ERR_DAVINCI_OK;
}

/****************************************************************
 *  Function Name : daVinciAnimagik_CreateDefaultClient
 *  Description   : API to create a default client.
 *  Returns       : status
 ****************************************************************/
int32_t daVinciAnimagik_CreateDefaultClient(void)
{
    /*  Creating a default client, since Evolution has no requirement to create more than one client
    */
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t status = ERR_DAVINCI_OK;

    if (f_animClient == NULL)
    {
        ax_err = createDefaultAnimationClient(&f_animClient);
    }
    else
    {
        DBG((CVR_MJR, MOD_DV3, "daVinciAnimagik_CreateDefaultClient not creating animClnt:0x%0X", f_animClient));
    }

    if (ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }
    else
    {
        status = DAL_createDefaultAnimDst();

        if(status == ERR_DAVINCI_OK)
        {
            AX_IMAGE_STRUCT animDestination = DAL_getDefaultAnimDst();

            AXHost_SetDefaultAnimDestination(animDestination);
        }
        else
        {
            /*Failure scenario*/
            destroyDefaultAnimationClient(&f_animClient);
        }
    }

    return status;
}
/****************************************************************
 *  Function Name : daVinciAnimagik_DestroyDefaultClient
 *  Description   : API to destroy all animation objects in a default client.
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
 ****************************************************************/
int32_t daVinciAnimagik_DestroyDefaultClient(void)
{
    int32_t status = ERR_DAVINCI_OK;
    AX_ERROR_CODE ax_err = AX_ERROR;
    AX_IMAGE_STRUCT animDestination = { 0 };

    destroyDefaultAnimationClient(&f_animClient);
    f_animClient = NULL;

    /*Destroy the animation destination in case of HDI platform*/
    ax_err = DAL_destroyDefaultAnimDst();

    /*Update the animagik about the animation destination*/
    AXHost_SetDefaultAnimDestination(animDestination);

    if(ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }

    return status;
}

int32_t daVinciAnimagik_SetAnimDestination(AX_IMAGE_STRUCT animBuf)
{
    AXHost_SetDefaultAnimDestination(animBuf);

    return ERR_DAVINCI_OK;
}

int32_t daVinci3_GetAnimClient(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimHandle * clientHandle)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "daVinciAnimagik_GetAnimClient"));
    status = daVinciGLOB_Lock( clientID );

    if ((status == ERR_DAVINCI_OK) && (clientHandle != NULL))
    {
        *clientHandle = daVinciAnimagik_GetAnimClient();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinciAnimagik_GetAnimClient - status:0x%0X", status));

    return status;
}






/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  animagik
 *  Task/Module Name    :  animagik
 *  Description         :  Implementation for host interaction
 *  File Name           :  axhostinterface.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "axinterpolator.hpp"
#include "axanimatorstate.hpp"
#include "dynamicarray.hpp"
#include "axclient.hpp"
#include "axabstractanimation.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimator.hpp"
#include "axrenderlist.hpp"
#include "axhostinterface.h"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

AX_ERROR_CODE AXHost_RenderImageList(_in_ AX_BLIT_STRUCT *axBlitStructArray, _in_ AX_UINT8 numOfOps)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    errorCode = AXSys::pfRenderImageList(axBlitStructArray, numOfOps);

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXHost_InitAnimEngine(_in_ AX_FUNPTR_RENDER_IMAGE_LIST  pfRenderImageList,
                                        _in_ AX_FUNPTR_MALLOC pfMalloc,
                                        _in_ AX_FUNPTR_FREE pfFree,
                                        _in_ AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                                        _in_ AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                                        _in_ AX_UINT32 maxNoOfClients,
                                        _in_ AX_BOOL isSharedSurface,
                                        _in_ AX_BOOL isClearBufReqd,
                                        _in_ AX_FUNPTR_GET_DESTINATION_PARAMS pfGetDestinationProp)
{
    AXSys *sys = AXSys::getInstance();

    DBG((CVR_API, MOD_IF, " Enter\n"));

    sys->setInitParam(pfRenderImageList, NULL, pfMalloc,
                            pfFree, pfExclusiveLock, pfExclusiveUnLock, maxNoOfClients,
                            isSharedSurface, isClearBufReqd, pfGetDestinationProp);
    DBG((CVR_MJR, MOD_IF, " pfRenderImageList[%p] pfMalloc[%p] pfFree[%p] pfExclusiveLock[%p] pfExclusiveUnLock[%p]\n", 
                                    pfRenderImageList, pfMalloc, pfFree, 
                                    pfExclusiveLock, pfExclusiveUnLock));

    DBG((CVR_MJR, MOD_IF, " maxNoOfClients[%d] isSharedSurface[%d] isClearBufReqd[%d] pfGetDestinationProp[%p]\n", 
                                    maxNoOfClients, isSharedSurface, isClearBufReqd, 
                                    pfGetDestinationProp));
                                    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXOSHost_setOSFunctionality(_in_ AX_FUNPTR_GET_CURRENT_OS_TIME pfOSTime)
{
    AXSys *sys = AXSys::getInstance();
    DBG((CVR_API, MOD_IF, " Enter\n"));
    sys->setOSFunctionality(pfOSTime);
    
    DBG((CVR_MJR, MOD_IF, " pfOSTime[%p] \n", pfOSTime));
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return AX_OK;
}


AX_ERROR_CODE AXHost_AdvanceRefreshCycle(_in_ AX_CLIENT_HANDLE client)
{
    AXRenderView* render = NULL;
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(client == NULL)
    {
        DBG((CVR_ERR, MOD_IF, " Anim Client is NULL \n"));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }

    render = ((AXClient *)client)->getRenderView();
    if(render == NULL)
    {
        DBG((CVR_ERR, MOD_IF, " Anim Render is NULL \n"));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }

    AXSys::pfExclusiveLock();
    DBG((CVR_FRQ, MOD_IF, " Animation Dirty Reset\n"));
    ((AXClient*)client)->resetAnimDirty();
    
    DBG((CVR_FRQ, MOD_IF, " Compute Advance refresh cycle\n"));
    errorCode = render->computeRenderList();

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode; 
}

AX_ERROR_CODE AXHost_RenderAnimationObjects(_in_ AX_CLIENT_HANDLE client, _in_ AX_IMAGE_HANDLE planeToRender)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(client == NULL || planeToRender == 0)
    {
        DBG((CVR_ERR, MOD_IF, " Anim Client[%p] or  Plane[0x%x] is invalid \n", client, planeToRender));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }

    AXSys::pfExclusiveLock();

    DBG((CVR_FRQ, MOD_IF, " Render Animation List\n"));

    DBG((CVR_FRQ, MOD_IF, " Render PlaneHandle[%p]\n", planeToRender));

    errorCode = ((AXClient *)client)->getRenderView()->displayRenderList(planeToRender);

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_IF, " Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXHost_ClearAnimPlane(_in_ AX_CLIENT_HANDLE client)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(client == NULL)
    {
        DBG((CVR_ERR, MOD_IF, " Anim Client is NULL \n"));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }
    AXSys::pfExclusiveLock();
    
    errorCode = ((AXClient*)client)->getRenderView()->clearPlane();

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_IF, " Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXHost_GetDirtyRect(_in_ AX_CLIENT_HANDLE client, _out_ AX_RECT *rect)
{
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((client == NULL) || (rect == NULL))
    {
        DBG((CVR_ERR, MOD_IF, " Anim Client[%p] rect[%p] is Invalid\n", client, rect));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }

    AXSys::pfExclusiveLock();
    
    AXRect dirtyRect = ((AXClient *)client)->getCurrentDirtyRect();

    rect->x = dirtyRect.x;
    rect->y = dirtyRect.y;
    rect->width = dirtyRect.width;
    rect->height = dirtyRect.height;

    DBG((CVR_FRQ, MOD_IF, " Dirty Rect [%d %d %d %d]\n",
                        rect->x, rect->y, rect->width, rect->height));

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXHost_IsActiveAnimationsAvailable(_in_ AX_CLIENT_HANDLE client, _out_ AX_BOOL *availableStatus)
{
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(client == NULL)
    {
        DBG((CVR_ERR, MOD_IF, " Anim Client is NULL \n"));
        DBG((CVR_API, MOD_IF, " Exit\n"));
        return AX_BAD_PARAM;
    }
    *availableStatus = ((AXClient *)client)->hasActiveAnimation();

    DBG((CVR_FRQ, MOD_IF, " ActiveAnimation [%d]\n", *availableStatus));
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return AX_OK;
}

AX_ERROR_CODE AXHost_SetDefaultAnimDestination(_in_ AX_IMAGE_STRUCT animDestination)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    errorCode =  AXSys::setAnimDestination(AXImage(animDestination));

    DBG((CVR_FRQ, MOD_IF, " Dest ImageHandle [%p]\n", animDestination.imageHandle));

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    return errorCode;
}

AX_ERROR_CODE AX_SetAnimCallback(_in_ AX_STATUS_CALLBACK pfAnimationStatusUpdate)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_MJR, MOD_IF, " pfAnimationStatusUpdate [%p]\n", pfAnimationStatusUpdate));

    errorCode = AXSys::setAnimStatusCallback(pfAnimationStatusUpdate);

    return errorCode; 
}

AX_ERROR_CODE AXHost_ShutdownAnimEngine(void)
{
    AXSys *sys = AXSys::getInstance();
    DBG((CVR_API, MOD_IF, " Enter\n"));
    sys->~AXSys();
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return AX_OK;
}


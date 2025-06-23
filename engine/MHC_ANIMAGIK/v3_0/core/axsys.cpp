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
 *  Description         :  Class represents the initialisation of animagik
 *  File Name           :  axinit.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "axhost.hpp"
#include "axsharedsurf.hpp"
#include "axnonsharedsurf.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

AX_FUNPTR_RENDER_IMAGE_LIST AXSys::pfRenderImageList;
AX_FUNPTR_MALLOC AXSys::pfMalloc;
AX_FUNPTR_FREE AXSys::pfFree;
AX_FUNPTR_ANIMATION_LOCK AXSys::pfExclusiveLock;
AX_FUNPTR_ANIMATION_UNLOCK AXSys::pfExclusiveUnLock;
AX_STATUS_CALLBACK AXSys::pfAnimationStatusUpdate;
AX_FUNPTR_GET_CURRENT_OS_TIME AXSys::pfOSTime;
AX_FUNPTR_GET_DESTINATION_PARAMS AXSys::pfGetDestOutRect;

AXSys AXSys::animInit;

AXSys::AXSys()
{
    /*Object has to created internally*/
}

AX_ERROR_CODE AXSys::setAnimDestination(AXImage destination)
{
    animInit.defaultDestination = destination;

    return AX_OK;
}

AXImage AXSys::getAnimDestination()
{
    return animInit.defaultDestination;
}


AX_ERROR_CODE AXSys::setInitParam(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                            AX_STATUS_CALLBACK pfAnimationStatusUpdate,
                            AX_FUNPTR_MALLOC pfMalloc,
                            AX_FUNPTR_FREE pfFree,
                            AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                            AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                            AX_UINT32 maxNoOfClients,
                            AX_BOOL isSharedSurfaceModel,
                            AX_BOOL isClearBufRequired)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;

    if((pfRenderImageList != NULL) && (pfMalloc != NULL)
            && (pfFree != NULL) && (pfExclusiveLock != NULL)
            && (pfExclusiveUnLock != NULL) && (maxNoOfClients > 0) && (render == NULL))
    {
        this->pfRenderImageList = pfRenderImageList;
        this->pfMalloc = pfMalloc;
        this->pfFree = pfFree;
        this->pfExclusiveLock = pfExclusiveLock;
        this->pfExclusiveUnLock = pfExclusiveUnLock;
        this->isSharedSurfaceModel = isSharedSurfaceModel;
        this->pfAnimationStatusUpdate = pfAnimationStatusUpdate;

        if(isSharedSurfaceModel)
        {
            render = new AXSharedSurfHost();
        }
        else
        {
            render = new AXNonSharedSurfHost();
        }

        this->maxNoOfClients = maxNoOfClients;

        this->isClearBufReqd = isClearBufRequired;

        this->clientList = (AXClient**)pfMalloc(sizeof(AXClient*) * maxNoOfClients);

        if(this->clientList != NULL)
        {
            for(AX_UINT32 cnt = 0; cnt < maxNoOfClients; cnt++)
            {
                this->clientList[cnt] = NULL;
            }        
            errorCode = AX_OK;
        }        
        else
        {
            if(render != NULL)
            {
                delete render;
            }
        }
    }

    return errorCode;
}

AX_ERROR_CODE AXSys::setInitParam(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                            AX_STATUS_CALLBACK pfAnimationStatusUpdate,
                            AX_FUNPTR_MALLOC pfMalloc,
                            AX_FUNPTR_FREE pfFree,
                            AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                            AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                            AX_UINT32 maxNoOfClients,
                            AX_BOOL isSharedSurfaceModel,
                            AX_BOOL isClearBufRequired,
                            AX_FUNPTR_GET_DESTINATION_PARAMS pfGetDestOutRect)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    
    errorCode = setInitParam(pfRenderImageList, pfAnimationStatusUpdate, pfMalloc, 
                                pfFree, pfExclusiveLock, pfExclusiveUnLock, maxNoOfClients,
                                isSharedSurfaceModel, isClearBufRequired);

    if(errorCode == AX_OK)                                
    {
        this->pfGetDestOutRect = pfGetDestOutRect;
    }
    return errorCode;
}

AXSys * AXSys::getInstance()
{
    AXLogger::init();

    return &animInit;
}


AXHost* AXSys::getHostRender()
{
    return render;
}

AX_UINT32 AXSys::getMaxNoOfClientSupported()
{
    return maxNoOfClients;
}

AX_BOOL AXSys::isClearAnimBufRequired()
{
    return isClearBufReqd;
}

AX_ERROR_CODE AXSys::setAnimStatusCallback(AX_STATUS_CALLBACK pfAnimationStatusUpdate)
{
    AXSys::pfAnimationStatusUpdate = pfAnimationStatusUpdate;

    return AX_OK;
}

AX_CLIENT_HANDLE AXSys::createClient()
{
    AX_UINT32 loopCount = 0;
    AXClient * clientContext = NULL;

    while (loopCount < animInit.maxNoOfClients)
    {
        if(animInit.clientList[loopCount] == NULL)
        {
            clientContext = new AXClient();

            clientContext->axSys = &animInit;

            animInit.clientList[loopCount] = clientContext;
            break;
        }
        loopCount++;
    }

    return (AX_CLIENT_HANDLE)clientContext;
}

void AXSys::destroyClient(AX_CLIENT_HANDLE clientHndl)
{
    AX_UINT32 loopCount = 0;
	AXClient * clientContext = (AXClient * )clientHndl;

    if(animInit.clientList != NULL)
    {
        while (loopCount < animInit.maxNoOfClients)
        {
            if(animInit.clientList[loopCount] == clientContext)
            {
	            clientContext->axSys = NULL;
	            delete clientContext;
	            clientContext = NULL;
                animInit.clientList[loopCount] = NULL;
                break;
            }
            loopCount++;
        }
    }
}

AX_ERROR_CODE AXSys::setOSFunctionality(AX_FUNPTR_GET_CURRENT_OS_TIME pfOSTime)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;

    if(pfOSTime != NULL)
    {
        animInit.pfOSTime = pfOSTime;
        errorCode = AX_OK;
    }

    return errorCode;
}

AXSys::~AXSys()
{
	if(render != NULL)
	{
		delete render;
		render = NULL;
	}
    
	if(clientList != NULL)
	{
		pfFree(clientList);
		clientList = NULL;	
	}
}


/* ****************************************************************************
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
*  Description	       :  client related implementation
*  File Name           :  AXClient.cpp
*  Author              :  Uvaraja Pandian
*
******************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axclient.hpp"
#include "dynamicarray.hpp"
#include "axabstractanimation.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axrenderlist.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

AXClient::AXClient()
{
    renderView = new AXRenderView(this);
    isActiveAnimAvailable = AX_FALSE;
}

AXRenderView* AXClient::getRenderView()
{
    return renderView;
}

AXRect AXClient::getCurrentDirtyRect()
{
    return currentDirtyRect;
}

AXRect AXClient::getPrevDirtyRect()
{
    return prevDirtyRect;
}

void AXClient::setCurrentDirtyRect(AXRect dirtyRect)
{
    currentDirtyRect = dirtyRect;
}

void AXClient::setPrevDirtyRect(AXRect dirtyRect)
{
    prevDirtyRect = dirtyRect;
}

AX_BOOL AXClient::hasActiveAnimation()
{
    return isActiveAnimAvailable;
}

void AXClient::setAnimDirty()
{
    isActiveAnimAvailable = AX_TRUE;
}

void AXClient::resetAnimDirty()
{
    isActiveAnimAvailable = AX_FALSE;
}

AXClient::~AXClient()
{
    delete renderView;
    renderView = NULL;
}


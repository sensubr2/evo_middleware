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
#include "axinterpolator.hpp"
#include "aximage.hpp"
#include "axanimatorstate.hpp"
#include "axclient.hpp"
#include "axaniminterface.h"
#include "ax3dtype.hpp"
#include "nativeanimobject.hpp"
#include "axabstractanimation.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axbasicanimation.hpp"
#include "ax3dbasicanim.hpp"
#include "axanimator.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "ax3dsys.hpp"
#include "ax3dhostinterface.h"
#include "ax3daniminterface.h"
#include "axlogger.hpp"

AX_ERROR_CODE AXHost_Init3DAnimationEngine(_in_ AX_3D_INIT_PARAM initParam)
{
    DBG((CVR_API, MOD_IF, " Enter\n"));

    DBG((CVR_MJR, MOD_IF, " pfConfigure[%p] pfActivate[%p] pfStart[%p] pfStop[%p] pfHide[%p] pfShow[%p] pfDestroy[%p] pfStatusCallback[%p]\n", 
                                                    initParam.pfConfigure, 
                                                    initParam.pfActivate,
                                                    initParam.pfStart, 
                                                    initParam.pfStop, 
                                                    initParam.pfHide, 
                                                    initParam.pfShow, 
                                                    initParam.pfDestroy));

    AX3DSys::pfConfigure3DAnimation = initParam.pfConfigure;
    AX3DSys::pfActivate3DAnimation = initParam.pfActivate;
    AX3DSys::pfStart3DAnimation = initParam.pfStart;
    AX3DSys::pfStop3DAnimation = initParam.pfStop;
    AX3DSys::pfHide3DAnimation = initParam.pfHide;
    AX3DSys::pfShow3DAnimation = initParam.pfShow;
    AX3DSys::pfDestroy3DAnimation = initParam.pfDestroy;

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return AX_OK;
}

void AXHost_Notify3DAnimationStatus(_in_ AX_3D_BASIC_ANIMATION threeDAnimObj, _in_ AX_ANIM_STATE axState)
{
    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if(threeDAnimObj)
    {
        DBG((CVR_MJR, MOD_IF, " threeDAnimObj[%p] axState[%d]\n", threeDAnimObj, axState));
        ((AX3DBasicAnimation*)threeDAnimObj)->callbackFromHost(axState);
    }
    else
    {
        DBG((CVR_ERR, MOD_IF, " Input Error\n"));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
}


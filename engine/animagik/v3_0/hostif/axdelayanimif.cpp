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
#include "axabstractanimation.hpp"
#include "axdelayedanimation.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

AX_ERROR_CODE AX_CreateDelayedAnimation(_out_ AX_DELAYED_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        *animObj = static_cast<AX_DELAYED_ANIMATION>(new AXDelayedAnimation());
        if(*animObj != NULL)
        {
            errorCode = AX_OK;
            DBG((CVR_MJR, MOD_IF, " DelayedAnimation [0X%X] Tag[%d]\n",
                        *animObj, 
                        reinterpret_cast<AXDelayedAnimation *>(*animObj)->getUserTag()));
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Object Creation Failed\n"));
        }

    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_ConfigureDelayedAnimation(_in_ AX_DELAYED_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToConfig, _in_ AX_INT32 delayInMS)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToConfig != NULL))
    {
        errorCode = reinterpret_cast<AXDelayedAnimation *>(animObj)->configure(reinterpret_cast<AXAbstractAnimation*>(animToConfig), delayInMS);

        DBG((CVR_MJR, MOD_IF, "Configure [0X%X] Duration[%d] errorCode[%d]\n", animToConfig, delayInMS, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));


    return errorCode;
}

AX_ERROR_CODE AX_SetStartDelay(_in_ AX_DELAYED_ANIMATION animObj, _in_ AX_INT32 delayInMS)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        errorCode = reinterpret_cast<AXDelayedAnimation *>(animObj)->setStartDelay(delayInMS);

        DBG((CVR_MJR, MOD_IF, "animObj[0X%X] Duration[%d] errorCode[%d]\n", animObj, delayInMS, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}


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
#include "axabstractanimation.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

/*Abstract Animation*/
AX_ERROR_CODE AX_GetAnimState(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_ANIM_STATE *state)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if((animObj != NULL) && (state != NULL))
    {
        *state = reinterpret_cast<AXAbstractAnimation *>(animObj)->getState();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] state[%d]\n", animObj, *state));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_GetAnimZIndex(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_INT32 *zIndex)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (zIndex != NULL))
    {
        *zIndex = reinterpret_cast<AXAbstractAnimation *>(animObj)->getZIndex();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] ZIndex[%d]\n", animObj, *zIndex));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_SetAnimZIndex(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_INT32 zIndex)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->setZIndex(zIndex);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] ZIndex[%d]\n", animObj, zIndex));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_SetAnimTag(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_INT32 tag)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->setUserTag(tag);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] tag[%d]\n", animObj, tag));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_GetAnimTag(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ AX_INT32 *tag)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (tag != NULL))
    {
        *tag = reinterpret_cast<AXAbstractAnimation *>(animObj)->getUserTag();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] tag[%d]\n", animObj, *tag));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_SetAnimUserData(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ void* userData)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (userData != NULL))
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->setUserData(userData);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] userData[0x%p]\n", animObj, userData));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_GetAnimUserData(_in_ AX_ABSTRACT_ANIMATION animObj, _out_ void** userData)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (userData != NULL))
    {
        *userData = reinterpret_cast<AXAbstractAnimation *>(animObj)->getUserData();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] userData[0x%p]\n", animObj, *userData));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_SendAnimToBack(_in_ AX_ABSTRACT_ANIMATION animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->sendToBack();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] \n", animObj));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_BringAnimToFront(_in_ AX_ABSTRACT_ANIMATION animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->bringToFront();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] \n", animObj));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_SetAnimClipArea(_in_ AX_ABSTRACT_ANIMATION animObj,_in_ AX_RECT rect)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXRect clipRect(rect);
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->setClipArea(&clipRect);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] ClipRect[%d %d %d %d]\n", animObj, clipRect.x,
                                    clipRect.y, clipRect.width, clipRect.height));

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_GetAnimClipArea(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_RECT *rect)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXRect clipRect;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (rect != NULL))
    {
        clipRect = reinterpret_cast<AXAbstractAnimation *>(animObj)->getClipArea();

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] ClipRect[%d %d %d %d]\n", animObj, clipRect.x,
                                    clipRect.y, clipRect.width, clipRect.height));

        rect->x = clipRect.x;
        rect->y = clipRect.y;
        rect->width = clipRect.width;
        rect->height = clipRect.height;

        errorCode = AX_OK;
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

AX_ERROR_CODE AX_DisposeAnimObj(_in_ AX_ABSTRACT_ANIMATION animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        errorCode = reinterpret_cast<AXAbstractAnimation *>(animObj)->dispose();
        if(errorCode == AX_OK)
        {
            delete reinterpret_cast<AXAbstractAnimation *>(animObj);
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

#ifdef ENABLE_UNIT_TEST_CASE
AX_ERROR_CODE AX_SetAnimState(_in_ AX_ABSTRACT_ANIMATION animObj, _in_ AX_ANIM_STATE animState)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if(animObj != NULL)
    {
        reinterpret_cast<AXAbstractAnimation *>(animObj)->setState(animState);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] state[%d]\n", animObj, animState));

        errorCode = AX_OK;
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
#endif /* ENABLE_UNIT_TEST_CASE */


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
#include "dynamicarray.hpp"
#include "axabstractanimation.hpp"
#include "axparallelanimation.hpp"
#include "axsequentialanimation.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

AX_ERROR_CODE AX_CreateSequentialAnimation(_out_ AX_SEQUENTIAL_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if(animObj != NULL)
    {
        *animObj = static_cast<AX_SEQUENTIAL_ANIMATION>(new AXSequentialAnimation());

        if(*animObj != NULL)
        {
            errorCode = AX_OK;
            DBG((CVR_MJR, MOD_IF, " SequentialAnimation[0X%X] Tag[%d]\n",
                                            *animObj, 
                                            reinterpret_cast<AXSequentialAnimation *>(*animObj)->getUserTag()));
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

AX_ERROR_CODE AX_AddToSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToAdd)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToAdd != NULL))
    {
        errorCode = reinterpret_cast<AXSequentialAnimation *>(animObj)->add(reinterpret_cast<AXAbstractAnimation*> (animToAdd));

        DBG((CVR_MJR, MOD_IF, " animObj[0x%X] animToAdd[0X%X] errorCode[%d]\n", animObj, animToAdd, errorCode));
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

AX_ERROR_CODE AX_AddWithZIndexToSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToAdd, _in_ AX_INT32 zIndex)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToAdd != NULL))
    {
        errorCode = reinterpret_cast<AXSequentialAnimation *>(animObj)->add(reinterpret_cast<AXAbstractAnimation*> (animToAdd), zIndex);

        DBG((CVR_MJR, MOD_IF, " animObj[0x%X] animToAdd[0X%X] zIndex[%d]\n", animObj, animToAdd, zIndex));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX_RemoveFromSequentialAnimation(_in_ AX_SEQUENTIAL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToRemove)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) &&(animToRemove != NULL))
    {
        errorCode = reinterpret_cast<AXSequentialAnimation *>(animObj)->remove(reinterpret_cast<AXAbstractAnimation*> (animToRemove));

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] animToRemove[0X%X] errorCode[%d]\n", animObj, animToRemove, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}

/*Parallel Animation*/
AX_ERROR_CODE AX_CreateParallelAnimation(_out_ AX_PARALLEL_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        *animObj = static_cast<AX_PARALLEL_ANIMATION>(new AXParallelAnimation());

        if(*animObj != NULL)
        {
            errorCode = AX_OK;
            DBG((CVR_MJR, MOD_IF, " ParalellAnimation[0X%X] Tag[%d]\n",
                                    *animObj, 
                                    reinterpret_cast<AXParallelAnimation *>(*animObj)->getUserTag()));
            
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
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX_AddToParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj, _in_ AX_ABSTRACT_ANIMATION animToAdd)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToAdd != NULL))
    {
        errorCode = reinterpret_cast<AXParallelAnimation *>(animObj)->add(reinterpret_cast<AXAbstractAnimation*> (animToAdd));

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] animToAdd[0X%X] errorCode[%d]\n", animObj, animToAdd, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX_AddWithZIndexToParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj,_in_  AX_ABSTRACT_ANIMATION animToAdd,_in_ AX_INT32 zIndex)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToAdd != NULL))
    {
        errorCode = reinterpret_cast<AXParallelAnimation *>(animObj)->add(reinterpret_cast<AXAbstractAnimation*> (animToAdd), zIndex);

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] animToAdd[0X%X] zIndex[%d] errorCode[%d]\n", animObj, animToAdd, zIndex, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}


AX_ERROR_CODE AX_RemoveFromParallelAnimation(_in_ AX_PARALLEL_ANIMATION animObj,_in_ AX_ABSTRACT_ANIMATION animToRemove)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (animToRemove != NULL))
    {
        errorCode = reinterpret_cast<AXParallelAnimation *>(animObj)->remove(reinterpret_cast<AXAbstractAnimation*> (animToRemove));

        DBG((CVR_MJR, MOD_IF, "animObj[0x%X] animToRemove[0X%X] errorCode[%d]\n", animObj, animToRemove, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error \n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;
}


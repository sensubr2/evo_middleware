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
#include "axabstractanimation.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimator.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

AX_ERROR_CODE AX_CreateAnimator(_out_ AX_ANIMATOR *animator, _in_ AX_CLIENT_HANDLE client, _in_ AX_ABSTRACT_ANIMATION animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX_BOOL isAnimatorInstanceAssociated = AX_FALSE;
    AXAbstractAnimation *absAnimObj = reinterpret_cast<AXAbstractAnimation *>(animObj);
    AXClient * clientObj = reinterpret_cast<AXClient *>(client);

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animator != NULL) && (animObj != NULL) && (client != NULL))
    {
        isAnimatorInstanceAssociated = absAnimObj->isAnimatorInstanceAlreadyAssosiated();

        if((isAnimatorInstanceAssociated != AX_TRUE) && (absAnimObj->parentAnimObj == NULL))
        {
            *animator  = (void*)new AXAnimator(clientObj, absAnimObj);//static_cast<AX_ANIMATOR>(new AXAnimator(reinterpret_cast<AXClient *>(client), absAnimObj));

            if(*animator != NULL)
            {
                errorCode = AX_OK;
            }
            else
            {
                DBG((CVR_ERR, MOD_IF, " Alloc Failed \n"));
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_IF, " isAnimatorInstanceAssociated[%d] ParentAnimObj[%p] \n", 
                                                    isAnimatorInstanceAssociated, 
                                                    absAnimObj->parentAnimObj));
        }

        DBG((CVR_MJR, MOD_IF, " Animator[0X%X] Client[0x%x] AnimObj[0x%x]\n", 
                                                *animator, client, animObj));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " animator[%p] animObj[%p] client[%p]\n", 
                                                animator, animObj, client));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_StartAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->start();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_StopAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->stop();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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


AX_ERROR_CODE AX_HideAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->hide();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_ShowAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->show();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_PauseAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->pause();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_ResumeAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->resume();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_DestroyAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->destroy();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_DestroyAnimationInAnimator(_in_ AX_ANIMATOR animator, _in_ AX_ABSTRACT_ANIMATION objToDel)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->terminateAnimation(reinterpret_cast<AXAbstractAnimation *>(objToDel));

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_DisplayInitialFrame(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->displayIntialFrame();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_GetConfigAnimation(_in_ AX_ANIMATOR animator, _out_ AX_ABSTRACT_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animator != NULL) && (animObj != NULL))
    {
        *animObj = reinterpret_cast<AXAnimator *>(animator)->getAnimationObj();
        errorCode = AX_OK;
        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d] *animObj[%p]\n", animator, errorCode, *animObj));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Error animator[%p] animObj[%p]\n", animator, animObj));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_RestartAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->restart();

        DBG((CVR_MJR, MOD_IF, "animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_ReverseAnimator(_in_ AX_ANIMATOR animator)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->reverse();

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] errorCode[%d]\n", animator, errorCode));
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

AX_ERROR_CODE AX_DoTansitionEffect(_in_ AX_ANIMATOR animator, _in_ AX_INT32 duration, _in_ AX_UINT8 startAlpha, _in_ AX_UINT8 endAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animator != NULL)
    {
        errorCode = reinterpret_cast<AXAnimator *>(animator)->doTransitionEffect(duration, startAlpha, endAlpha);

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] Duration[%d] AlphaRange[%d %d] errorCode[%d]\n", animator, duration, startAlpha, endAlpha, errorCode));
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
void AX_SetAnimationObjectForAnimator(_in_ AX_ANIMATOR animator, _in_ AX_ABSTRACT_ANIMATION pAnimObj)
{
    DBG((CVR_API, MOD_IF, " Enter\n"));
    if(animator != NULL)
    {
        reinterpret_cast<AXAnimator *>(animator)->setAnimObj(reinterpret_cast<AXAbstractAnimation *>(pAnimObj));    

        DBG((CVR_MJR, MOD_IF, " animator[0x%X] AnimObj[0x%x]\n", animator, pAnimObj));        
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));    
}
#endif /* ENABLE_UNIT_TEST_CASE */


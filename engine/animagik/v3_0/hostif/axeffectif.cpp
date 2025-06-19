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
#include "axinterpolator.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axanimatorstate.hpp"
#include "axclient.hpp"
#include "nativeanimobject.hpp"
#include "axabstractanimation.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axbasicanimation.hpp"
#include "axanimator.hpp"
#include "axabstracteffect.hpp"
#include "axfadeeffect.hpp"
#include "axmoveeffect.hpp"
#include "axrectangleeffect.hpp"
#include "axmultiframeeffect.hpp"
#include "axwindoweffect.hpp"
#include "axclipeffect.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

/*Effect */
AX_ERROR_CODE AX_CreateEffectList(_out_ AX_EFFECT_LIST *effectList)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        *effectList = static_cast<AX_EFFECT_LIST>(new AXEffectList());

        if(*effectList != NULL)
        {
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " EffectList Creation Failed\n"));
        }
        
        DBG((CVR_MJR, MOD_IF, " EffectList[0X%X]\n", *effectList));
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

AX_ERROR_CODE AX_SetMoveEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_POSITION startPos, _in_ AX_POSITION endPos)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        AX_Position start;
        AX_Position end;
        AXMoveEffect *moveObj = NULL;

        start.x = startPos.xPos;
        start.y = startPos.yPos;
        end.x = endPos.xPos;
        end.y = endPos.yPos;

        moveObj = new AXMoveEffect(start, end);

        if(moveObj != NULL)
        {
            reinterpret_cast<AXEffectList *>(effectList)->addEffect(moveObj);

            DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] StartPos[%d %d] EndPos[%d %d]\n", 
                                            effectList, start.x, start.y,
                                            end.x, end.y));
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Move Object Creation Failed\n"));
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

AX_ERROR_CODE AX_SetFadeEffect(_in_out_ AX_EFFECT_LIST effectList,_in_ AX_UINT8 startAlpha,_in_ AX_UINT8 endAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        AXFadeEffect *fadeObj = new AXFadeEffect(startAlpha, endAlpha);

        if(fadeObj != NULL)
        {
            reinterpret_cast<AXEffectList *>(effectList)->addEffect(fadeObj);

            DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] StartAlpha[%d] EndAlpha[%d]\n", 
                                            effectList, startAlpha, endAlpha));
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Fade Object Creation Failed\n"));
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

AX_ERROR_CODE AX_SetRectangleEffect(_in_out_ AX_EFFECT_LIST effectList,_in_ AX_COLOR_RECT startRect,_in_ AX_COLOR_RECT endRect)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        AX_ColRect start;
        AX_ColRect end;
        AXRectangleEffect *rectObj = NULL;

        start.color = startRect.color;
        start.rect.x = startRect.rect.x;
        start.rect.y = startRect.rect.y;
        start.rect.width = startRect.rect.width;
        start.rect.height = startRect.rect.height;

        end.color = endRect.color;
        end.rect.x = endRect.rect.x;
        end.rect.y = endRect.rect.y;
        end.rect.width = endRect.rect.width;
        end.rect.height = endRect.rect.height;

        rectObj = new AXRectangleEffect(start, end);

        if(rectObj != NULL)
        {
            reinterpret_cast<AXEffectList *>(effectList)->addEffect(rectObj);

            DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] Start[0x%X [%d %d %d %d]] End[0x%X [%d %d %d %d]]\n",
                                             effectList, start.color, start.rect.x, 
                                             start.rect.y, start.rect.width,
                                             start.rect.height, end.color, 
                                             end.rect.x, end.rect.y,
                                             end.rect.width, end.rect.height));
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " RectangleEffect Object Creation Failed\n"));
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

AX_ERROR_CODE AX_SetClipEffect(_in_out_ AX_EFFECT_LIST effectList,_in_ AX_RECT startClipRect,_in_ AX_RECT endClipRect)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        AXRect start;
        AXRect end;
        AXClipEffect *clipObj = NULL;

        start.x = startClipRect.x;
        start.y = startClipRect.y;
        start.width = startClipRect.width;
        start.height = startClipRect.height;

        end.x = endClipRect.x;
        end.y = endClipRect.y;
        end.width = endClipRect.width;
        end.height = endClipRect.height;

        clipObj = new AXClipEffect(startClipRect, endClipRect);

        if(clipObj != NULL)
        {
            reinterpret_cast<AXEffectList *>(effectList)->addEffect(clipObj);

            DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] Start[%d %d %d %d] End[%d %d %d %d]\n",
                                             effectList, start.x, start.y, start.width,
                                             start.height, end.x, end.y,
                                             end.width, end.height));
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Clip Object Creation Failed\n"));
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

AX_ERROR_CODE AX_SetMultiFrameEffect(_in_out_ AX_EFFECT_LIST effectList,_in_ AX_IMAGE_STRUCT *srcImageFrames,_in_ AX_UINT32 totalFrames)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((effectList != NULL) && (totalFrames > 0) && (srcImageFrames != NULL))
    {
        AX_UINT32 index = 0;
        AXMultiFrameEffect *multiFrameObj = NULL;
        AXImage *srcList = new AXImage[totalFrames];

        if(srcList != NULL)
        {
            for(index = 0; index < totalFrames; index++)
            {
                srcList[index].setParams(srcImageFrames[index]);
            }
        
            multiFrameObj = new AXMultiFrameEffect(srcList, totalFrames);

            if(multiFrameObj != NULL)
            {
                reinterpret_cast<AXEffectList *>(effectList)->addEffect(multiFrameObj);

                DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] TotalFrames[%d]\n", effectList, totalFrames));

                for(index = 0; index < totalFrames; index++)
                {
                    DBG((CVR_MJR, MOD_IF, "Index[%d] Bitmap[0x%x] Input[%d %d %d %d]\n",
                                                     index, srcList[index].getBitmapBuffer(),
                                                     srcList[index].getInputRect().x,
                                                     srcList[index].getInputRect().y,
                                                     srcList[index].getInputRect().width,
                                                     srcList[index].getInputRect().height));
                }
                errorCode = AX_OK;
            }
            else
            {
                errorCode = AX_ERROR_NO_MEM;
                DBG((CVR_ERR, MOD_IF, " MultiFrame Object Creation Failed\n"));
            }   
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " SrcList Object Creation Failed\n"));
        }  
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input Param Error totalFrames[%d]\n", totalFrames));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AX_SetWindowEffect(_in_out_ AX_EFFECT_LIST effectList, _in_ AX_WINDOW_PROPERTIES startWindow,_in_ AX_WINDOW_PROPERTIES endWindow)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        AX_WindowProp start;
        AX_WindowProp end;
        AXWindowEffect *windowObj = NULL;

        start.srcRect.x = startWindow.srcRect.x;
        start.srcRect.y = startWindow.srcRect.y;
        start.srcRect.width = startWindow.srcRect.width;
        start.srcRect.height = startWindow.srcRect.height;

        start.dstRect.x = startWindow.dstRect.x;
        start.dstRect.y = startWindow.dstRect.y;
        start.dstRect.width = startWindow.dstRect.width;
        start.dstRect.height = startWindow.dstRect.height;

        end.srcRect.x = endWindow.srcRect.x;
        end.srcRect.y = endWindow.srcRect.y;
        end.srcRect.width = endWindow.srcRect.width;
        end.srcRect.height = endWindow.srcRect.height;

        end.dstRect.x = endWindow.dstRect.x;
        end.dstRect.y = endWindow.dstRect.y;
        end.dstRect.width = endWindow.dstRect.width;
        end.dstRect.height = endWindow.dstRect.height;

        windowObj = new AXWindowEffect(start, end);

        if(windowObj != NULL)
        {
            reinterpret_cast<AXEffectList *>(effectList)->addEffect(windowObj);

            DBG((CVR_MJR, MOD_IF, "EffectList[0X%X] StartWindow[Src[%d %d %d %d] Dest[%d %d %d %d]] EndWindow[Src[%d %d %d %d] Dest[%d %d %d %d]]\n",
                                    effectList,
                                    start.srcRect.x, start.srcRect.y, start.srcRect.width, start.srcRect.height,
                                    start.dstRect.x, start.dstRect.y, start.dstRect.width, start.dstRect.height,
                                    end.srcRect.x, end.srcRect.y, end.srcRect.width, end.srcRect.height,
                                    end.dstRect.x, end.dstRect.y, end.dstRect.width, end.dstRect.height));
            errorCode = AX_OK;
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Window Object Creation Failed\n"));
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

AX_ERROR_CODE AX_DestroyEffectList(_in_ AX_EFFECT_LIST effectList)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(effectList != NULL)
    {
        reinterpret_cast<AXEffectList *>(effectList)->removeAll();    

        delete reinterpret_cast<AXEffectList *>(effectList);

        errorCode = AX_OK;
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



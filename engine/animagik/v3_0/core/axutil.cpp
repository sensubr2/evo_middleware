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
 *  Description         :  Class represents the implementation for utility functions.
 *  File Name           :  axutil.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "string.h"
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "nativeanimobject.hpp"
#include "dynamicarray.hpp"
#include "axclient.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axutil.hpp"
#include "axhost.hpp"
#include "axrenderlist.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


#ifndef MIN_VAL
#define MIN_VAL( a, b )     ( ((a) <= (b)) ? (a) : (b) )
#endif
#ifndef MAX_VAL
#define MAX_VAL( a, b )     ( ((a) >= (b)) ? (a) : (b) )
#endif

void AXUtil::getUnionRectangle(AXRect src1Rect,AXRect src2Rect,AXRect *unionRect)
{
    if(unionRect != NULL)
    {
        if((src1Rect.width > 0) && (src1Rect.height > 0))
        {
            if((src2Rect.width > 0) && (src2Rect.height > 0))
            {
                unionRect->x = AX_MIN ( src1Rect.x , src2Rect.x );
                unionRect->y = AX_MIN ( src1Rect.y , src2Rect.y );
                unionRect->width = (AX_MAX ( src1Rect.x + src1Rect.width - 1, src2Rect.x + src2Rect.width - 1)) - unionRect->x + 1;
                unionRect->height = (AX_MAX ( src1Rect.y + src1Rect.height - 1, src2Rect.y + src2Rect.height - 1 ) ) - unionRect->y + 1;
            }
            else
            {
                *unionRect =  src1Rect;
            }
        }
        else
        {
            *unionRect =  src2Rect;
        }
        if((unionRect->width == 0) || (unionRect->height == 0))
        {
            memset(unionRect, 0 , sizeof(AX_RECT));
        }        
    }    
}

/*****************************************************************************************
*  Function Name : applyClipOnSourceAndDestination
*  Description : this function updates source and destination areas properly depending on clip area.
*  Parameters    :    _in_ AX_RECT clipRect,
*                           _in_out_ AX_RECT *srcRect,
*                           _in_out_ AX_RECT *destRect
*                           _out_ AX_BOOL *IsClippedAreaVisible - indicates whether the clip is applied or not.
*  Returns       : returns appropriate error code AX_OK/AX_BAD_PARAM
*****************************************************************************************/
AX_ERROR_CODE  AXUtil::applyClipOnSourceAndDestination(AXRect clipRect, AXRect *srcRect, AXRect *destRect, AX_BOOL *isClippedAreaVisible)
{
    AX_ERROR_CODE er_code = AX_OK;
    AXRect currentDest;
    AX_BOOL areIntersected = AX_FALSE;

    if(destRect == NULL)
    {
            *isClippedAreaVisible = AX_FALSE;
            return AX_BAD_PARAM;
    }

    if(!((clipRect.width>0) && (clipRect.height>0)))
    {
        *isClippedAreaVisible = AX_TRUE;
        return AX_OK;

    }

    /* Intersected area of clip area and destnation area is visible and that is current destination area */
    er_code = getIntersection(*destRect, clipRect, &currentDest, &areIntersected);
      	/* ****************************************************************************** */
      if((er_code == AX_OK) && (srcRect != NULL))             /* Fill operation don't need to have a source. Ex: Rectangle Animtion */
      {
            /* Calculate/update proper source area depending on the current/intersected destination area */
            if(areIntersected == AX_TRUE)
            {
                AX_INT32 width = 0, height = 0;
                srcRect->x += (srcRect->width  * ( currentDest.x - destRect->x) / destRect->width);// floating point - floor
                srcRect->y += (srcRect->height * (currentDest.y - destRect->y) / destRect->height);//floating point - floor
                width = (srcRect->width * currentDest.width ) / (destRect->width);//floating ponint - floor
                height = (srcRect->height * currentDest.height) / (destRect->height);//floating ponint - floor
                /* Making Animagik clipping in sync with Graphics clipping. 
                 Since there was a one pixel variation in the calculation between Graphics and Animagik,
                 This variation happens only if the calculation results in floating piont.
				   
                Correcting only width and height, since calculating x and y are already in sync with Graphics calculation.
                floor:  2.1, 2.2, 2.3,..2.9 rounding to 2
                ceiling: 2.1, 2.2, 2.3,..2.9 rounding to 3
                */
                if((srcRect->width * currentDest.width ) % (destRect->width) != 0)
                {
                                width++ ; //floating point - ceiling
                }
                if((srcRect->height * currentDest.height) % (destRect->height) != 0)
                {
                                height++ ;//floating point - ceiling
                }
                srcRect->width = width;
                srcRect->height = height;
             }
            else
            {
                memset(srcRect, 0 , sizeof(*srcRect));
            }
            /* *************************************************************************** */
       }
        /* dest area becomes clipped destination area  */
        *destRect = currentDest;

		if(srcRect->width == 0 || srcRect->height == 0 || destRect->width == 0 || destRect->height == 0 )
		{
			areIntersected = AX_FALSE;
		}
        /* ****************************************** */
        *isClippedAreaVisible = areIntersected;
	return er_code;
}

/*************************************************************************************************************************
*  Function Name :  getIntersection
*
*  Description   :  Returns  common/intersected rectangle area of src1Rect and src2Rect
*
*  Parameters    :  _in_ AX_RECT src1Rect - input area
*                          _in_ AX_RECT src2Rect - input area
*                          _out_ AX_RECT *intersectRect - will be updated with intersection area of  src1Rect and src2Rect, if they are intersecting.
*                          _out_ AX_BOOL *areIntersected - indicates whether the input rectangles src1Rect and src2Rect are intersecting or not.
* Returns: returns proper error code AX_OK/AX_BAD_PARAM, if two input rectangles are not intersecting.
*************************************************************************************************************************/
AX_ERROR_CODE AXUtil::getIntersection(AXRect src1Rect, AXRect src2Rect, AXRect *intersectRect, AX_BOOL *areIntersected)
{
    AX_ERROR_CODE errCode = AX_OK;

    if ((intersectRect != NULL ) && (areIntersected != NULL))
    {
        intersectRect->x = MAX_VAL( src1Rect.x , src2Rect.x );
        intersectRect->y = MAX_VAL( src1Rect.y , src2Rect.y );
        intersectRect->width = ( MIN_VAL( src1Rect.x + src1Rect.width - 1, src2Rect.x + src2Rect.width - 1) ) - intersectRect->x + 1;
        intersectRect->height = ( MIN_VAL(src1Rect.y + src1Rect.height - 1, src2Rect.y + src2Rect.height - 1 ) ) - intersectRect->y + 1;

        if((intersectRect->width > 0) && (intersectRect->height > 0))
        {
            *areIntersected = AX_TRUE;
        }
        else /* provided two areas src1Rect and src2Rect  are not intersecting */
        {
            *areIntersected = AX_FALSE;
            memset(intersectRect, 0, sizeof(*intersectRect));
        }
    }
    else
    {
        errCode = AX_BAD_PARAM;
    }
    return errCode;
}

void AXUtil::updateDirtyRect(AXBasicAnimation *animObj, AXRect *rect)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AXRect intersectRect, updatedDirtyRect, srcRect;
    AX_BOOL areIntersected = AX_FALSE;
    AXClient *client = animObj->getAnimatorInstance()->getClient();
    AX_IMAGE_STRUCT destPlaneObj = { 0 };
    AX_RECT outParams = { 0 };
    
    /* Clipping the current animation dirty area(rect) with animation buffer area */

    srcRect = *rect;

    if(AXSys::pfGetDestOutRect != NULL)
    {
        AXSys::pfGetDestOutRect( animObj->getAnimationConfig().dstImage.getImageHandle(), &outParams);
    }
    
    
    //TODO: Need to analyse is this will come correct remove after testing
    getIntersection(srcRect, animObj->getAnimationConfig().dstImage.getInputRect(), &intersectRect, &areIntersected);
    
    if(areIntersected == AX_FALSE)
    {
        /*No need to update dirty rectangle,
        since rect area is not part od OSD area */
        return;
    }
	intersectRect.x += outParams.x;
	intersectRect.y += outParams.y;
	

    /* Updating dirty area with previous dirty area and current animation dirty area */
    getUnionRectangle (intersectRect, client->getCurrentDirtyRect(), &updatedDirtyRect);
    client->setCurrentDirtyRect(updatedDirtyRect);

    /*AX_DEBUG_LEVEL_2(("axutil.cpp: UpdateDirtyRect dirtyrect x[%d] y[%d] w[%d] h[%d] \n",
                                                animObj->getClientContext()->getCurrentDirtyRect().x,
                                                animObj->getClientContext()->getCurrentDirtyRect().y,
                                                animObj->getClientContext()->getCurrentDirtyRect().width,
                                                animObj->getClientContext()->getCurrentDirtyRect().height));*/
}

void AXUtil::updateDirtyRect(AXRenderView *viewObj, AXRect* prevRect)
{
    AXRect updatedDirtyRect;

    /* Updating dirty area with previous dirty area and current animation dirty area */
    getUnionRectangle (*prevRect, viewObj->getClientContext()->getCurrentDirtyRect(), &updatedDirtyRect);
    viewObj->getClientContext()->setCurrentDirtyRect(updatedDirtyRect);

    /*AX_DEBUG_LEVEL_2(("axutil.cpp: UpdateDirtyRect dirtyrect x[%d] y[%d] w[%d] h[%d] \n",
                                                viewObj->getClientContext()->currentDirtyRect.x,
                                                viewObj->getClientContext()->currentDirtyRect.y,
                                                viewObj->getClientContext()->currentDirtyRect.width,
                                                viewObj->getClientContext()->currentDirtyRect.height));*/
}

/*************************************************************************************************************************
*  Function Name : isRectIntersecting
*  Description : Returns AX_TRUE, if the specified rectangles area intersecting.
*                       Otherwise returns AX_FALSE
*
*  Parameters    :  AX_RECT src1Rect
*                   AX_RECT src2Rect
*************************************************************************************************************************/
AX_BOOL AXUtil::isRectIntersecting(AXRect src1Rect, AXRect src2Rect)
{
   AX_INT32 a_min_x, a_min_y, a_max_x, a_max_y;
   AX_INT32 b_min_x, b_min_y, b_max_x, b_max_y;

   a_min_x = src1Rect.x;
   a_max_x = src1Rect.x + src1Rect.width - 1;
   a_min_y = src1Rect.y;
   a_max_y = src1Rect.y + src1Rect.height - 1;

   b_min_x = src2Rect.x;
   b_max_x = src2Rect.x + src2Rect.width - 1;
   b_min_y = src2Rect.y;;
   b_max_y = src2Rect.y + src2Rect.height - 1;

   if(a_max_x < b_min_x || a_min_x > b_max_x) return AX_FALSE;
   if(a_max_y < b_min_y || a_min_y > b_max_y) return AX_FALSE;

   return AX_TRUE;
}


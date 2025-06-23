/* *************************************************************************************
*  Copyright (c) 2009  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Animagik
*  Task/Module Name    :  Animagik
*  Description         :  Utility api's for animation modules
*  File Name           :  axutil.c
*  Author              :  barathirajab
***************************************************************************************/

/**********************************************************************************************************************/
/*****************************************************INCLUDES*********************************************************/
/**********************************************************************************************************************/
#include "string.h"
#include "axtype.h"
#include "apiaxsys.h"
#include "axutil.h"


/*************************************************************************************************************************/
/*******************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/*************************************************************************************************************************/

/*************************************************************************************************************************
*  Function Name :  AXUtil_GetTransitionColor
*
*  Description   :  For a given start and end color, returns a color for the position given
*                   between the gradient range.
*
*  Parameters    :  _in_ AX_UINT32 startColor           -   Gradient start color
*                   _in_ AX_UINT32 endColor             -   Gradient end color
*                   _in_ AX_INT32 gradientRange         -   Max range of the gradient(linear distance)
*                   _in_ AX_INT32 curPos                -   Current gradient position
*                   _out_ AX_UINT32* curTransistionColor-   out param which returns corresponding transitioned color
*  Changes       :
*  Returns       :  On success returns AX_OK, else AX_BAD_PARAM
*************************************************************************************************************************/

AX_ERROR_CODE AXUtil_GetTransitionColor(_in_ AX_UINT32 startColor,
                                        _in_ AX_UINT32 endColor,
                                        _in_ AX_INT32 gradientRange,
                                        _in_ AX_INT32 curPos,
                                        _out_ AX_UINT32* curTransistionColor)
{
    AX_ERROR_CODE   erCode = AX_BAD_PARAM;
    AX_UINT8           a1=0,a2=0,a=0;
    AX_UINT8           r1=0,r2=0,r=0;
    AX_UINT8           g1=0,g2=0,g=0;
    AX_UINT8           b1=0,b2=0,b=0;

    if((gradientRange!= 0) && (curPos<=gradientRange) && (curTransistionColor!=NULL))
    {
        if(startColor == endColor) /* The most common case, when there is no color transistion  */
        {
            *curTransistionColor = startColor;
        }
        else
        {
            a1 = (AX_UINT8)((startColor >> 24) & 255);
            r1 = (AX_UINT8)((startColor >> 16) & 255);
            g1 = (AX_UINT8)((startColor >> 8) & 255);
            b1 = (AX_UINT8)(startColor & 255);

            a2 = (AX_UINT8)((endColor >> 24) & 255);
            r2 = (AX_UINT8)((endColor >> 16) & 255);
            g2 = (AX_UINT8)((endColor >> 8) & 255);
            b2 = (AX_UINT8)(endColor & 255);

            a = a1 + (AX_UINT8)(((a2-a1)*curPos)/gradientRange);
            r = r1 + (AX_UINT8)(((r2-r1)*curPos)/gradientRange);
            g = g1 + (AX_UINT8)(((g2-g1)*curPos)/gradientRange);
            b = b1 + (AX_UINT8)(((b2-b1)*curPos)/gradientRange);

            *curTransistionColor = ( ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b );
        }
        erCode = AX_OK;
    }
    return erCode;
}
/*************************************************************************************************************************
*  Function Name :  AXUtil_GetIntersectionRectangle
*
*  Description   :  Returns  common/intersected rectangle area of src1Rect and src2Rect
*
*  Parameters    :  _in_ AX_RECT src1Rect - input area
*                          _in_ AX_RECT src2Rect - input area
*                          _out_ AX_RECT *intersectRect - will be updated with intersection area of  src1Rect and src2Rect, if they are intersecting.
*                          _out_ AX_BOOL *areIntersected - indicates whether the input rectangles src1Rect and src2Rect are intersecting or not.
* Returns: returns proper error code AX_OK/AX_BAD_PARAM, if two input rectangles are not intersecting.
*************************************************************************************************************************/
AX_ERROR_CODE AXUtil_GetIntersectionRectangle(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect, _out_ AX_RECT *intersectRect, _out_ AX_BOOL *areIntersected)
{
    AX_ERROR_CODE errCode = AX_OK;

    if ((intersectRect != NULL ) && (areIntersected != NULL))
    {
        intersectRect->x = AX_MAX ( src1Rect.x , src2Rect.x );
        intersectRect->y = AX_MAX ( src1Rect.y , src2Rect.y );
        intersectRect->width = ( AX_MIN ( src1Rect.x + src1Rect.width - 1, src2Rect.x + src2Rect.width - 1) ) - intersectRect->x + 1; 
        intersectRect->height = ( AX_MIN(src1Rect.y + src1Rect.height - 1, src2Rect.y + src2Rect.height - 1 ) ) - intersectRect->y + 1;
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
        *areIntersected = AX_FALSE;    
        errCode = AX_BAD_PARAM;
    }
    return errCode;
}
/*************************************************************************************************************************
*  Function Name : AXUtil_AreRectanglesIntersecting
*
*  Description : Returns AX_TRUE, if the specified rectangles area intersecting.
*                       Otherwise returns AX_FALSE
*
*  Parameters    :  _in_ AX_RECT src1Rect
*                          _in_ AX_RECT src2Rect
*************************************************************************************************************************/
AX_BOOL AXUtil_AreRectanglesIntersecting(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect)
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
/****************************************************************************
*  Function Name : AXUtil_GetUnionRectangle
*
*  Description :  The UnionRect function creates the union of two rectangles. 
*                 The union is the smallest rectangle that contains both source rectangles.
*
*  Parameters  :  _in_ AX_RECT src1Rect - contains the first source rectangle.
*                 _in_ AX_RECT src2Rect - contains the second source rectangle.
*                 _out_ AX_RECT *unionRect  - this will receive a rectangle containing the 
*                                               rectangles pointed to by the src1Rect and src2Rect.
****************************************************************************/
void AXUtil_GetUnionRectangle(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect, _out_ AX_RECT *unionRect)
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




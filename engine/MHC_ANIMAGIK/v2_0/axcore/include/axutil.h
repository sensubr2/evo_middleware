/* ****************************************************************************
*  Copyright (c) 2009  : NDS Ltd.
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
*  Description	       :  Internal Interfaces for animagik util api's
*  File Name           :  axutil.h
*  Author              :  barathirajab
*  Originated          :
*
******************************************************************************/

#ifndef _AXUTIL_H
#define _AXUTIL_H


/*********************************************AE private macros ***********************************************************/

/* utils macros */

#define AX_ABS(a) (a<0?-a:a)                                    /*! < Macro to find the absolute value */

#define AX_SGN(x)         (((x) < 0) ? -1 : 1)                  /*! < Macro to return the sign value */

#define AX_MIN( a, b )     ( ((a) <= (b)) ? (a) : (b) )         /*! < Macro to return the minimum of two values */

#define AX_MAX( a, b )     ( ((a) >= (b)) ? (a) : (b) )         /*! < Macro to return the maximum of two values */

/*********************************************AE private Function Prototype***********************************************************/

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
AX_ERROR_CODE AXUtil_GetTransitionColor(_in_ AX_UINT32 startColor, _in_ AX_UINT32 endColor, _in_ AX_INT32 gradientRange, _in_ AX_INT32 curPos, _out_ AX_UINT32* curTransistionColor);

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
AX_ERROR_CODE AXUtil_GetIntersectionRectangle(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect, _out_ AX_RECT *intersectRect, _out_ AX_BOOL *areIntersected);
/*************************************************************************************************************************
*  Function Name : AXUtil_AreRectanglesIntersecting
*
*  Description : Returns AX_TRUE, if the specified rectangles area intersecting.
*                       Otherwise returns AX_FALSE
*
*  Parameters    :  _in_ AX_RECT src1Rect
*                          _in_ AX_RECT src2Rect
*************************************************************************************************************************/
AX_BOOL AXUtil_AreRectanglesIntersecting(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect);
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
void AXUtil_GetUnionRectangle(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect, _out_ AX_RECT *unionRect);


#endif /* _AXUTIL_H */



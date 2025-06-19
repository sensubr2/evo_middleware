
#ifndef __AX_UTIL_HPP__
#define __AX_UTIL_HPP__

#define AX_MIN( a, b )     ( ((a) <= (b)) ? (a) : (b) )         /*! < Macro to return the minimum of two values */

#define AX_MAX( a, b )     ( ((a) >= (b)) ? (a) : (b) )         /*! < Macro to return the maximum of two values */


class AXRenderView;
class AXBasicAnimation;

class AXUtil
{
    public:
        /*Method used to get the union of src1 and src2 and update the unioned value in unionRect*/
        static void getUnionRectangle(AXRect src1Rect,AXRect src2Rect,AXRect *unionRect);

        /*Method used to get the intersection of src1 and src2.*/
        static AX_ERROR_CODE getIntersection(AXRect src1Rect, AXRect src2Rect, AXRect *intersectRect, AX_BOOL *areIntersected);

        /*Method used to apply the clip on source and destination*/
        static AX_ERROR_CODE applyClipOnSourceAndDestination(AXRect clipRect, AXRect *srcRect, AXRect *destRect, AX_BOOL *isClippedAreaVisible);

        /*Method to update the dirty rect*/
        static void updateDirtyRect(AXBasicAnimation *animObj, AXRect *rect);

        /*Method to update the dirty rect*/
        static void updateDirtyRect(AXRenderView *viewObj, AXRect *prevRect);

        /*Method to check whether the given src rectangle intersects*/
        static AX_BOOL isRectIntersecting(AXRect src1Rect, AXRect src2Rect);

};
#endif /* !__AX_UTIL_HPP__ */


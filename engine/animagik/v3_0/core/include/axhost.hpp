
#ifndef __AX_HOST_HPP__
#define __AX_HOST_HPP__

class AXBasicAnimation;
class AXFrameProperties;
class AXAbstractAnimation;

class AXHost : public AXBase
{
    public:
        /* Render the animation to the destination buffer */
        virtual AX_ERROR_CODE renderAnimationFrame(AXBasicAnimation *animObj) = 0;

        /*
         * Clear the previously rendered animation.
         * If the isClearReqd is set to AX_TRUE it will clear the previous frame
         * Otherwise it will update the dirty rect.
         */
        virtual AX_ERROR_CODE clearFrame(AXBasicAnimation *animObj, AX_BOOL isClearReqd) = 0;

        /* Render the animation to the user buffer */
        virtual AX_ERROR_CODE renderAnimToCanvas(AXBasicAnimation *animObj, AXImage *lastFrameCacheCanvas) = 0;

        /*
         * Clear the previously rendered animation plane as a whole.
         * If the isClearReqd is set to AX_TRUE it will clear the frame.
         * Otherwise it will cleared by the Graphics Engine on Next Refresh
         */
        virtual AX_ERROR_CODE clearAnimPlane(AXImage *destPlane, AXRect *clearRect, AX_BOOL isClearRequired) = 0;

        /* Render the user data to the user provided visible plane.*/
        virtual AX_ERROR_CODE blitUserCanvasToVisibleScreen(AXImage *srcData, AXImage *visibleScreen) = 0;
};
#endif /* !__AX_HOST_HPP__ */


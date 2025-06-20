
#ifndef __AX_NONSHAREDSURFHOST_HPP__
#define __AX_NONSHAREDSURFHOST_HPP__

class AXNonSharedSurfHost : public AXHost
{
    public:
        /*Overriden API, Please see AXHost::renderAnimationFrame*/
        AX_ERROR_CODE renderAnimationFrame(AXBasicAnimation *animObj);

        /*Overriden API, Please see AXHost::renderAnimToCanvas*/
        AX_ERROR_CODE renderAnimToCanvas(AXBasicAnimation *animObj, AXImage *lastFrameCacheCanvas);

        /*Overriden API, Please see AXHost::clearFrame*/
        AX_ERROR_CODE clearFrame(AXBasicAnimation *animObj, AX_BOOL isClearReqd);

        /*Overriden API, Please see AXHost::blitUserCanvasToVisibleScreen*/
        AX_ERROR_CODE blitUserCanvasToVisibleScreen(AXImage *srcData, AXImage *visibleScreen);

        /*Overriden API, Please see AXHost::clearAnimPlane*/
        AX_ERROR_CODE clearAnimPlane(AXImage *destPlane, AXRect *clearRect, AX_BOOL isClearRequired);
};
#endif /* !__AX_NONSHAREDSURFHOST_HPP__*/


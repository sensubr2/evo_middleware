
#ifndef __RENDERLIST_HPP__
#define __RENDERLIST_HPP__

typedef DynamicArray<AXAnimator*> AXAnimatorList;

class AXRenderView : public AXBase
{
    private:
        AXClient *clientContext;
        AX_UINT32 curOSTime;

    public:
        AXRenderView(AXClient *client);
        ~AXRenderView();

        AXAnimatorList *animatorList;
        AX_ERROR_CODE addToAnimatorList(AXAnimator *animObj);
        AX_ERROR_CODE displayRenderList(AX_IMAGE_HANDLE planeToRender);
        AX_ERROR_CODE computeRenderList();
        AX_UINT32 getCurrentOSTime();
        AX_ERROR_CODE clearPlane();
        AXClient *getClientContext();
};

#endif /* !__RENDERLIST_HPP__ */


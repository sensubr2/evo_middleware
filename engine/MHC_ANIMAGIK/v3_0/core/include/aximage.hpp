#ifndef __AX_IMAGE_HPP__
#define __AX_IMAGE_HPP__

class AXImage : public AXBase
{
    public:
        AX_PIXEL_FORMAT getPixelFormat();
        AX_INT16 getBitmapWidth();
        AX_INT16 getBitmapHeight();
        void* getBitmapBuffer();
        void* getPaletteData();
        AXRect getInputRect();
        void* getUserData();
        AX_IMAGE_HANDLE getImageHandle();

        void setParams(AX_IMAGE_STRUCT imageInfo);
        AXImage();
        AXImage(AX_IMAGE_STRUCT axImage);
        ~AXImage();

    private:
        AX_PIXEL_FORMAT pixelFormat;
        AX_INT16 bitmapWidth;
        AX_INT16 bitmapHeight;
        AXRect inputRect;
        void *bitmapBuffer;
        void *paletteData;
        void *userData;
        AX_IMAGE_HANDLE imageHandle;
};
#endif /* !__AX_IMAGE_HPP__ */


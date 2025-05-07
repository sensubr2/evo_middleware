/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/bitmap2d_asset.h>
#include "type.h"
#include "davincidebug.h"



typedef void* DAVINCI_MEM_HANDLE;
typedef unsigned int STATUS;
#define DAVINCI_HEAP_USER_BITMAP_LOADER_3D (26)
extern "C"  STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h);
extern "C" DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size, int user);
extern "C" void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h);
extern "C" STATUS daVinciHEAP_unlock(DAVINCI_MEM_HANDLE h);


namespace MDE
{
    Bitmap2DAsset::Bitmap2DAsset(unsigned int width, unsigned int height, GLenum pixelFormat)
    {
        this->width = width;
        this->height = height;
        this->pixelFormat = pixelFormat;
        unsigned int bytesPrPixel = getByteSizeOfPixelFormat(pixelFormat);
        //pixels = (void*)(new unsigned char[width * height * bytesPrPixel]);
        this->bmHandle = (void*)daVinciHEAP_allocateMoveableBlock(width * height * bytesPrPixel, DAVINCI_HEAP_USER_BITMAP_LOADER_3D);
        pixels = daVinciHEAP_lock(this->bmHandle);
        MDE_CHECK(pixels != NULL, "Out of memory when allocating memory for bitmap");
    }

    Bitmap2DAsset::~Bitmap2DAsset()
    {
        //delete[] (unsigned char*)pixels;
        if (this->bmHandle)
        {
            if ( daVinciHEAP_unlock(this->bmHandle) == OK )
            {  
                if( daVinciHEAP_releaseMoveableBlock(this->bmHandle) == OK)
                {
                    DBG((CVR_FRQ, MOD_DV3D,"~Bitmap2DAsset :: daVinciHEAP_releaseMoveableBlock success"));
                }
                else
                {
                    DBG((CVR_ERR, MOD_DV3D,"~Bitmap2DAsset :: daVinciHEAP_releaseMoveableBlock failed "));
            }
            }
            else
            {
                DBG((CVR_ERR, MOD_DV3D," ~Bitmap2DAsset:: daVinciHEAP_unlock failed "));
            }     
            
            pixels = 0;
        }
    }

    Bitmap2DAsset* Bitmap2DAsset::create(unsigned int width, unsigned int height, GLenum pixelFormat)
    {
        return new Bitmap2DAsset(width, height, pixelFormat);
    }

    unsigned int Bitmap2DAsset::getWidth() 
    { 
        return width; 
    }
    
    unsigned int Bitmap2DAsset::getHeight() 
    { 
        return height; 
    }

    GLenum Bitmap2DAsset::getPixelFormat() 
    { 
        return pixelFormat; 
    }

    void* Bitmap2DAsset::getPixels() 
    { 
        return pixels; 
    }

    void Bitmap2DAsset::flipY()
    {
        int components = getByteSizeOfPixelFormat(pixelFormat);
        char* p = (char*)pixels;
        for (unsigned int y = 0; y < (height>>1); ++y)
        {
            int y2 = height-1-y;
            for (unsigned int x = 0; x < width*components; ++x)
            {
                char &a = p[y*width*components+x];
                char &b = p[y2*width*components+x];
                char swap = a;
                a = b;
                b = swap;
            }
        }
    }

    void Bitmap2DAsset::setData(void* newPixels)
    {
        MDE_CHECK(newPixels, "setData(): newPixels was NULL");

        // copy all data from the given array
        unsigned char* internalPixels = (unsigned char*)pixels;
        unsigned char* externalPixels = (unsigned char*)newPixels;

        for (unsigned int i = 0; i < width * height * getByteSizeOfPixelFormat(pixelFormat); i++)
        {
            internalPixels[i] = externalPixels[i];
        }
    }

    unsigned int Bitmap2DAsset::getByteSizeOfPixelFormat(GLenum pixelFormat)
    {
        switch (pixelFormat)
        {
            case GL_LUMINANCE:
            return 1;
            break;
            case GL_RGB:
            return 3;
            break;
            case GL_RGBA:
            return 4;
            break;
            default:
            MDE_GENERAL_ERROR("Unknown pixel format");
            return 0;
        }
    }

    Asset::Type Bitmap2DAsset::getType() 
    { 
        return TYPE_BITMAP2D; 
    }

    String Bitmap2DAsset::getClassName()
    {
        return "Bitmap2DAsset";
    }
}

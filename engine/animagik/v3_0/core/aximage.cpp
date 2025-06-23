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
 *  Description	        :  Class represents the animagik source/dest data
 *  File Name           :  aximage.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axrect.hpp"
#include "aximage.hpp"

AX_PIXEL_FORMAT AXImage::getPixelFormat()
{
    return pixelFormat;
}

AX_INT16 AXImage::getBitmapWidth()
{
    return bitmapWidth;
}

AX_INT16 AXImage::getBitmapHeight()
{
    return bitmapHeight;
}

void* AXImage::getBitmapBuffer()
{
    return bitmapBuffer;
}

void* AXImage::getPaletteData()
{
    return paletteData;
}

AXRect AXImage::getInputRect()
{
    return inputRect;
}

void * AXImage::getUserData()
{
    return userData;
}

AX_IMAGE_HANDLE AXImage::getImageHandle()
{
    return imageHandle;
}

void AXImage::setParams(AX_IMAGE_STRUCT imageInfo)
{
    this->pixelFormat = imageInfo.pixelFormat;
    this->bitmapWidth = imageInfo.bitmapWidth;
    this->bitmapHeight = imageInfo.bitmapHeight;

    this->inputRect.x = imageInfo.inputRect.x;
    this->inputRect.y = imageInfo.inputRect.y;
    this->inputRect.width = imageInfo.inputRect.width;
    this->inputRect.height = imageInfo.inputRect.height;

    this->bitmapBuffer = imageInfo.bitmap;
    this->paletteData = imageInfo.paletteData;
    this->userData = imageInfo.userData;
    this->imageHandle = imageInfo.imageHandle;
}

AXImage::AXImage()
{
    this->pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    this->bitmapWidth = 0;
    this->bitmapHeight = 0;

    this->inputRect.x = 0;
    this->inputRect.y = 0;
    this->inputRect.width = 0;
    this->inputRect.height = 0;

    this->bitmapBuffer = NULL;
    this->paletteData = NULL;
    this->userData = NULL;
    this->imageHandle = NULL;
}

AXImage::AXImage(AX_IMAGE_STRUCT imageInfo)
{
    this->pixelFormat = imageInfo.pixelFormat;
    this->bitmapWidth = imageInfo.bitmapWidth;
    this->bitmapHeight = imageInfo.bitmapHeight;

    this->inputRect.x = imageInfo.inputRect.x;
    this->inputRect.y = imageInfo.inputRect.y;
    this->inputRect.width = imageInfo.inputRect.width;
    this->inputRect.height = imageInfo.inputRect.height;

    this->bitmapBuffer = imageInfo.bitmap;
    this->paletteData = imageInfo.paletteData;
    this->userData = imageInfo.userData;
    this->imageHandle = imageInfo.imageHandle;
}

AXImage::~AXImage()
{

}


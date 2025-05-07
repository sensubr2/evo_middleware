/*****************************************************************************
*  Copyright (c) 2000 - 2001 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3.0
*  Task/Module Name    :    GUI
*  File Name           :    drawimg.c
*  Author              :    Ian Parsons
*  Originated          :
*
*  Description         :    Generic Image drawing
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.4  $$Author:   dharmendrap  $$Date:   Jul 03 2007 16:12:34  $
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "scrnman.h"
#include "ndsbmpv1.h"



/* Generic Image drawing fucntion - Replaces APIDrawBitmap & APIDrawBitmapPng */
/*STATUS APIDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);*/
/* Generic Image sizing fucntion - Replaces APIGetPngSize */
/*STATUS APIGetImageSize(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height);*/

static STATUS GuiImageTestArea(TAG area_tag, USHORT x, USHORT y, USHORT w, USHORT h);

/* in future registration by image renderer rather than specific calls */
static BOOLEAN GuiIsImageTypeSupportedBitmap(const UBYTE *image_data, ULONG length);
static STATUS GuiGetImageSizeBitmap(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height);
static STATUS GuiRenderImageBitmap(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);

extern BOOLEAN GuiIsImageTypeSupportedPng(const UBYTE *image_data, ULONG length);
extern STATUS GuiGetImageSizePng(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height);
extern STATUS GuiRenderImagePng(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);

/* Generic Image drawing fucntion - Replaces APIDrawBitmap & APIDrawBitmapPng */
STATUS APIDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length)
{
    STATUS status;
    USHORT width;
    USHORT height;

    if(image_data != NULL)
    {
        if(GuiIsImageTypeSupportedBitmap(image_data, length) != FALSE)
        {
            status = GuiGetImageSizeBitmap(image_data, length, &width, &height); 
            if(status == OK)
            {
                status = GuiImageTestArea(area_tag, x, y, width, height);
                if(status == OK)
                {
                    status = GuiRenderImageBitmap(area_tag, x, y, image_data, length);
                }
            }
        }
        else if(GuiIsImageTypeSupportedPng(image_data, length) != FALSE)
        {
            status = GuiGetImageSizePng(image_data, length, &width, &height); 
            if(status == OK)
        
            {
                status = GuiImageTestArea(area_tag, x, y, width, height);
                if(status == OK)
                {
                    status = GuiRenderImagePng(area_tag, x, y, image_data, length);
                }
            }
        }
        else if(GuiIsImageTypeSupportedNdsBitmapV01((UBYTE *)image_data, length) != FALSE)
        {
            if((status = GuiGetImageSizeNdsBitmapV01((UBYTE *)image_data, length, &width, &height)) == OK)
            {
                if((status = GuiImageTestArea(area_tag, x, y, width, height)) == OK)
                {
                    status = GuiRenderImageNdsBitmapV01(area_tag, x, y, (UBYTE *)image_data, length);
                }
            }
        }
        else
        {
            status = STATUS_IMAGE_TYPE_NOT_SUPPORTED;
        }
    }
    else
    {
        status = ERROR;
    }

    return(status);
}


static STATUS GuiImageTestArea(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height)
{
    STATUS status;
    USHORT w,h;

    status = GetAreaSize(area_tag, &w, &h);

    if(status == OK)
    {    
        if((x + width) > w)
        {
            status = STATUS_IMAGE_DOES_NOT_FIT;
        }

        if((y + height) > h)
        {
            status = STATUS_IMAGE_DOES_NOT_FIT;
        }
    }

    return(status);
}


/* Generic Image sizing fucntion - Replaces APIGetPngSize */
STATUS APIGetImageSize(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height)
{
    STATUS status;

    if(image_data != NULL)
    {
        if(GuiIsImageTypeSupportedBitmap(image_data, length) != FALSE)
        {
            /* do bitmap */
            status = GuiGetImageSizeBitmap(image_data, length, width, height); 
        }
        else if(GuiIsImageTypeSupportedPng(image_data, length) != FALSE)
        {
            /* do png */
            status = GuiGetImageSizePng(image_data, length, width, height); 
        }
        else
        {
            status = STATUS_IMAGE_TYPE_NOT_SUPPORTED;
        }
    }
    else
    {
        status = ERROR;
    }
    return(status);
}



/* check image type support */
static BOOLEAN GuiIsImageTypeSupportedBitmap(const UBYTE *image_data, ULONG length)
{
    BOOLEAN status = FALSE;
    BITMAP_IMAGE *bm_img = (BITMAP_IMAGE*)image_data;

#ifdef _EMMA2
    if (((ULONG)bm_img & 3) != (ULONG)NULL) /* check alignment */
    {
        return FALSE;
    }
#endif
    
    if(bm_img->prefix_type == BITMAP_IMAGE_NDS_PREFIX_TYPE)
    {
        /* NDS type */
        if(bm_img->bitmap_type == BITMAP_IMAGE_NDS_BITMAP_TYPE)
        {
            /* type Bitmap */
            status = TRUE;
        }
    }
    
    return(status);
}



static STATUS GuiGetImageSizeBitmap(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height)
{
    BITMAP_IMAGE *bm_img = (BITMAP_IMAGE*)image_data;
    STATUS status;

    if(bm_img->bm != NULL)
    {
        *width = bm_img->bm->width;
        *height = bm_img->bm->height;
        status = OK;
    }
    else
    {
        status = ERROR;
    }
    
    return(status);
}


static STATUS GuiRenderImageBitmap(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length)
{
    BITMAP_IMAGE *bitmap_image = (BITMAP_IMAGE *)image_data;
    STATUS status;

    status = APIDrawBitmap(area_tag, x, y, bitmap_image->bm, bitmap_image->colour_map, bitmap_image->scale); /* quick fix*/

    return(status);
}


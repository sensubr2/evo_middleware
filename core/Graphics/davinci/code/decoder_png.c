/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: decoder_png.c,v 1.7 2005/08/31 11:21:50 james Exp $

*************************************************************************** */
#ifdef PNGDECODE_USED
#include <stdio.h>
#include "type.h"
#include "hditype.h"

#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "davincidecoder.h"
#include "davinciconfig.h"

#include "zlib.h"
#include "pngconf.h"
#include "png.h"

#ifdef PNG_SHARED_LIB
#include "pngstruct.h"
#include "pnginfo.h"
#define png_voidp_NULL NULL
#endif


/* ************************************************************************ */

static BOOLEAN recognize(void *data, int length);
static int32_t init(void *data, int length, int bytesPerPixel,
                    DECODER_PROC_GETPIXEL pfGetPixel,
                    DECODER_PROC_WRITELINE pfWriteLine,
                    ImageDecoder **pThis,
                    DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat);
static int32_t finalize(ImageDecoder *THIS);
static int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight);
static int32_t decode(ImageDecoder *THIS, void *pdata);
static int32_t getImageType(void);

/* ************************************************************************ */

static
ImageDecoderClass _decoder_PNG = { recognize, init, finalize, getSize, getImageType, decode  };

ImageDecoderClass *decoder_PNG = &_decoder_PNG;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */

/* render a row with no color conversion */
static void
render_row(png_uint_32 row, void *data, ImageDecoder *THIS)
{

    uint8_t *p = (uint8_t *)data;
    uint8_t *d = (uint8_t *)data;
    uint32_t pix32,x;
    if(THIS->bytesPerPixel < 4)
    {
        for (x = 0; x < THIS->info_ptr->width; x++)
        {
            int i = 4 - THIS->bytesPerPixel;
            switch(THIS->bytesPerPixel)
            {
              case 3:
                *d++ = p[i++];
                *d++ = p[i++];
                *d++ = p[i];
                break;
              case 2:
                pix32 = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
                *(uint16_t *)d = THIS->pfGetPixel(THIS->private1.ptr, pix32);
                d += 2;
                break;
              case 1:
                *d++ = p[i];
                break;
            }
            p += 4;
        }
    }
    else
    {
        for (x = 0; x < THIS->info_ptr->width; x++)
        {
            pix32 = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
            *(uint32_t *)p  = THIS->pfGetPixel(THIS->private1.ptr, pix32);
            p += 4;
        }
    }
    THIS->pfWriteLine(THIS->private1.ptr, data, THIS->info_ptr->width, row);
}

/* render a row with color conversion */
static void
conv_render_row(png_uint_32 row, void *data, ImageDecoder *THIS)
{

    uint8_t *p = (uint8_t *)data;
    uint8_t *d = (uint8_t *)data;
    uint32_t  x,pix32;
    if(THIS->bytesPerPixel < 4)
    {
        for (x = 0; x < THIS->info_ptr->width; x++)
        {
            pix32 = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
            pix32 = THIS->pfGetPixel(THIS->private1.ptr, pix32);

            switch(THIS->bytesPerPixel)
            {
              case 3:
                *d++ = (uint8_t)(pix32 >> 16);
                *d++ = (uint8_t)(pix32 >> 8);
                *d++ = (uint8_t)pix32;
              break;
              case 2:
                *(uint16_t *)d = (uint16_t)pix32;
                d += 2;
                break;
              case 1:
                *d++ = pix32;
                break;
            }

            p += 4;
        }
    }
    else
    {
        for (x = 0; x < THIS->info_ptr->width; x++)
        {
            pix32 = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
            *(uint32_t *)p = THIS->pfGetPixel(THIS->private1.ptr, pix32);
            p += 4;
        }
    }

    THIS->pfWriteLine(THIS->private1.ptr, data, THIS->info_ptr->width, row); 
        
}


static
png_voidp user_malloc_fn(png_structp ptr, png_size_t size)
{
    png_voidp rc = NULL;

    /* force size up such that all pointers are on anonymous
       object alignment boundaries (malloc behaviour) */

#if 1 /* on some systems 8-byte alignment is required */
    size = size + sizeof(void*) - 1;
    size = size & -sizeof(void*);
#else
    size = (size + 7) & ~7;
#endif

    rc = (png_voidp)daVinciHEAP_allocate(size, DAVINCI_HEAP_USER_IMAGE_DECODE);
    return rc;
}

static
void user_free_fn(png_structp ptr, png_voidp p)
{
    daVinciHEAP_free ((void *)p);
}

static
void user_read_data(png_structp ptr, png_bytep data, png_size_t len)
{   
    unsigned char *p = (unsigned char *)ptr->io_ptr;
    memcpy(data, p, len);
    p+=len;
    ptr->io_ptr = (void*)p; 
}

static
void user_warning_fn(png_structp ptr, png_const_charp message)
{
    DBG((CVR_WRN, MOD_IMG, "PNG WARNING: %s", ((message == NULL) ? "UNKNOWN" : (char *)message)));
}

static
void user_error_fn(png_structp ptr, png_const_charp message)
{
    DBG((CVR_ERR, MOD_IMG, "PNG ERROR: %s", ((message == NULL) ? "UNKNOWN" : (char *)message)));
}

/* ************************************************************************ */

static
BOOLEAN recognize(void *data, int length)
{
    if (png_sig_cmp(data, 0, 8) != 0) return FALSE;
    return TRUE;
}


static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
    ImageDecoder *decoder = NULL;

    DBG((CVR_API, MOD_IMG, "Enter"));
    

    decoder =(ImageDecoder *)daVinciHEAP_allocate(sizeof(ImageDecoder), 
                                                DAVINCI_HEAP_USER_IMAGE_DECODE);
    
    if(decoder==NULL)
    {
        DBG((CVR_ERR, MOD_IMG, "EXIT with status ERR_DAVINCI_FAILED daVinciHEAP_allocate failed "));
        return ERR_DAVINCI_FAILED;
    }
    
    decoder->cls          =   decoder_PNG;
    decoder->pfGetPixel   =   pfGetPixel;
    decoder->pfWriteLine  =   pfWriteLine;
    decoder->source       =   data;
    decoder->sourceLength =   length;
    decoder->bytesPerPixel =  bytesPerPixel;
    decoder->pfGetPixelFormat = pfGetPixelFormat;
    decoder->png_ptr = png_create_read_struct_2(PNG_LIBPNG_VER_STRING,
                                       NULL,
                                       user_error_fn,
                                       user_warning_fn,
                                       png_voidp_NULL,
                                       user_malloc_fn,
                                       user_free_fn);
    if (decoder->png_ptr == NULL)
    {
        daVinciHEAP_free (decoder);
        DBG((CVR_ERR, MOD_IMG, "EXIT with status ERR_DAVINCI_FAILED png_create_read_struct_2 failed "));
        return ERR_DAVINCI_FAILED;        
    }
    
    decoder->info_ptr = png_create_info_struct(decoder->png_ptr);
    if(decoder->info_ptr != NULL )
    {
        decoder->end_info  = png_create_info_struct(decoder->png_ptr);
    }
    
    if ((decoder->info_ptr == NULL)||(decoder->end_info == NULL))
    {
        finalize(decoder);
        DBG((CVR_ERR, MOD_IMG, "EXIT with status ERR_DAVINCI_FAILED png_create_info_struct  failed "));
        return ERR_DAVINCI_FAILED;
    }
    
    pThis[0] = decoder;
    DBG((CVR_API, MOD_IMG, "EXIT with status ERR_DAVINCI_OK "));
    return ERR_DAVINCI_OK;
}

static
int32_t finalize(ImageDecoder *THIS)
{
    DBG((CVR_API, MOD_IMG, "Enter"));
    png_destroy_read_struct(&THIS->png_ptr, &THIS->info_ptr, &THIS->end_info);
    daVinciHEAP_free ((void *)THIS);
    DBG((CVR_API, MOD_IMG, "EXIT with status ERR_DAVINCI_OK"));
    return ERR_DAVINCI_OK;
}

static
int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight)
{
    DBG((CVR_API, MOD_IMG, "Enter"));
#ifdef PNG_SETJMP_SUPPORTED
    if (setjmp(png_jmpbuf(THIS->png_ptr)))
    {
        DBG((CVR_API, MOD_IMG, "EXIT with status ERR_DAVINCI_IMAGE_DECODE setjmp failed"));
        return ERR_DAVINCI_IMAGE_DECODE;
    }
#endif
    png_set_read_fn(THIS->png_ptr, png_voidp_NULL, (png_rw_ptr)user_read_data);    
    THIS->png_ptr->io_ptr = THIS->source;
    png_read_info(THIS->png_ptr, THIS->info_ptr);
    /* Checking whether DV3 is configured to support old transparency handling for PNGs.
       This is for HTMLEngine compatibility, where the first color entry in the PNG palette
       is considered as fully transparent if the transparency is not set inside the PNG image.    
     */
    if(THIS->png_ptr->num_trans == 0 && 
      (daVinciGLOB_GetFeaturesMask() & DAVINCI_FEATURE_HTMLENGINE_PNG_TRANSPARENCY))
    {
        if (THIS->png_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
        {
            png_byte trans[PNG_MAX_PALETTE_LENGTH];
            THIS->png_ptr->num_trans = 1;
            trans[0] = 0;
            png_set_tRNS(THIS->png_ptr, THIS->info_ptr, trans, THIS->png_ptr->num_trans, NULL);
            THIS->png_ptr->num_trans = THIS->info_ptr->num_trans;
        }
    }
    
    pwidth[0] = (int)THIS->png_ptr->width;
    pheight[0] = (int)THIS->png_ptr->height;
    DBG((CVR_FRQ, MOD_IMG, "Image width %d height %d", (int)THIS->png_ptr->width, (int)THIS->png_ptr->height));    
    
    DBG((CVR_API, MOD_IMG, "EXIT with status ERR_DAVINCI_OK"));    
    return ERR_DAVINCI_OK;
}

static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
    void (*render_func)(png_uint_32 row, void *data, ImageDecoder *_imageDecoder);
    png_bytep readRowData;
    int num_passes = 0;
    uint32_t scanline = 0;  
    ImageDecoderData *imd = NULL;
    int32_t rc = ERR_DAVINCI_FAILED;

    DBG((CVR_API, MOD_IMG, "Enter"));

    /********* Initialization ****************/
    imd = (ImageDecoderData *)pdata;

    num_passes = png_set_interlace_handling(THIS->png_ptr);
    if (num_passes > 1)
    {
        /* interlaced PNG decoding - not supported */
#if 0
        /*TODO - need to put this near progressive image decoding location when providing interlaced PNG support
            and have to free readRowData */
        /* interlaced image - have to read and write back whole image */
        uint32_t scanline;
        int rowbytes = (int)png_get_rowbytes(THIS->png_ptr, THIS->info_ptr);
        int readRowDataOffset;

        readRowData =(png_bytep)daVinciHEAP_allocate((rowbytes * THIS->info_ptr->height),DAVINCI_HEAP_USER_IMAGE_DECODE);
        if (readRowData != NULL)
        {
            int pass;

            for (pass = 0; pass < num_passes; pass++)
            {
                readRowDataOffset = 0;
                for (scanline = 0; scanline < THIS->info_ptr->height; scanline ++)
                {
                    png_read_row(THIS->png_ptr, NULL, &readRowData[readRowDataOffset]);
                    readRowDataOffset += rowbytes;
                }
            }
        }
        else
        {
            user_error_fn(THIS->png_ptr, "No memory for interlaced image data");
            return ERR_DAVINCI_NOMEM;
        }
#endif
        /*CQ# 1110508 - Oslo [VOD]- Assets with no poster retain the poster image of the previously selected asset in Explicit category.*/
        /* Todo:Remove below change when rendering of interlaced PNG's is handled in Graphics*/
        user_error_fn(THIS->png_ptr, "Interlaced PNG Decoding not supported");
        if (imd->canvas->driver->pfFill2D != NULL)
        {
            rc = imd->canvas->driver->pfFill2D(imd->canvas, imd->x, imd->y, imd->canvas->driverData->width, imd->canvas->driverData->height, (uint32_t)0);
        }
        return rc;
    }    
    
    if(imd->mode == WRITEIMAGELINEMODE_DECODER_DEFAULT)
    {
        imd->mode = WRITEIMAGELINEMODE_COPY;
    }

#ifdef PNG_SETJMP_SUPPORTED
    if (setjmp(png_jmpbuf(THIS->png_ptr)))
    {
        DBG((CVR_API, MOD_IMG, "EXIT with status ERR_DAVINCI_IMAGE_DECODE setjmp failed"));
        return ERR_DAVINCI_IMAGE_DECODE;
    }
#endif

#if defined(PNG_SET_OPTION_SUPPORTED) && defined(PNG_MAXIMUM_INFLATE_WINDOW)
    /*Trade off a little bit of memory for better compatibility with existing images
     Ref. "invalid distance too far back" explanation in libpng-manual.txt
	 https://sourceforge.net/p/libpng/bugs/222/ */
    png_set_option(THIS->png_ptr, PNG_MAXIMUM_INFLATE_WINDOW, PNG_OPTION_ON);
#endif

    THIS->private1.ptr = pdata;
    /* Convert palette images to RGB */
    if (THIS->png_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
    {
        int i;
        if (THIS->info_ptr->num_palette > PNG_MAX_PALETTE_LENGTH)
        {
            user_error_fn(THIS->png_ptr, " Exit with status ERR_DAVINCI_IMAGE_DECODE since Palette size > PNG_MAX_PALETTE_LENGTH");
            return ERR_DAVINCI_IMAGE_DECODE;
        } 
        if(THIS->paletteToUse == DAVINCI_USE_SYSTEM_PALETTE) /*If System palette is to be used, then update the image palette with the System palette*/
        {
            uint8_t *salpha = NULL;
            uint8_t *sred = NULL;
            uint8_t *sgreen = NULL;
            uint8_t *sblue = NULL;
            daVinci2D_DriverHook_getSystemPalettePointers(&salpha, &sred,
                                                              &sgreen, &sblue); /*Getting the system palette pointers*/
            for (i = 0; i < THIS->info_ptr->num_palette; i++)
            {
                /*Replacing the image palette with system palette colors one on one*/
                THIS->info_ptr->palette[i].red   = sred[i];
                THIS->info_ptr->palette[i].green = sgreen[i];
                THIS->info_ptr->palette[i].blue  = sblue[i];
                if (i < THIS->info_ptr->num_trans)
                {
                    THIS->info_ptr->trans_alpha[i] = salpha[i];
                }
            }
        }
        else
        {
            if (daVinciGLOB_GetFeaturesMask() & DAVINCI_FEATURE_LEGACY_COLOR_MATCHING)
            {
                /* daVinci is setup in legacy coremode.  This means that
                   we attempt to simulate a number of bugs in the Core4.2
                   PNG color matching code.  See CQ110249 for details.
                 */
          
                png_byte trans[PNG_MAX_PALETTE_LENGTH];
                uint8_t *salpha, *sred, *sgreen, *sblue;
                uint32_t last_rgb = 0;

                daVinci2D_DriverHook_getSystemPalettePointers(&salpha, &sred,
                                                              &sgreen, &sblue);

                THIS->info_ptr->palette[0].red   = 0;
                THIS->info_ptr->palette[0].green = 0;
                THIS->info_ptr->palette[0].blue  = 0;
                trans[0] = 0;
                for (i = 1; i < THIS->info_ptr->num_palette; i++)
                {
                    int r = THIS->info_ptr->palette[i].red;
                    int g = THIS->info_ptr->palette[i].green;
                    int b = THIS->info_ptr->palette[i].blue;
                    uint32_t rgb = (r << 16) | (g << 8) | b;
                    if (i < THIS->info_ptr->num_trans)
                    {
                        rgb |= THIS->info_ptr->trans_alpha[i] << 24;
                    }
                    else
                    {
                        rgb |= 0xff << 24;
                    }
                    if(r >= sred[i] - 3 && r <= sred[i] + 3 &&
                        g >= sgreen[i] - 3 && g <= sgreen[i] + 3 &&
                        b >= sblue[i] - 3 && b <= sblue[i] + 3)
                    {
                        THIS->info_ptr->palette[i].red = sred[i];
                        THIS->info_ptr->palette[i].green = sgreen[i];
                        THIS->info_ptr->palette[i].blue = sblue[i];
                        trans[i] = salpha[i];
                    }
                    else if(rgb == last_rgb)
                    {
                        /* This makes an initial run of black entries
                           render as transparent.  SteveT did it in Core,
                           so we must do it here too. */
                        THIS->info_ptr->palette[i] = THIS->info_ptr->palette[i-1];
                        trans[i] = trans[i-1];
                    }
                    else
                    {
                        uint32_t argb;
                        daVinci2D_findColorCore42(rgb, &argb);
                        trans[i] = argb >> 24;
                        THIS->info_ptr->palette[i].red = (argb >> 16) & 0xff;
                        THIS->info_ptr->palette[i].green = (argb >> 8) & 0xff;
                        THIS->info_ptr->palette[i].blue = argb & 0xff;
                    }
                    last_rgb = rgb;
                }
                /* This is completely incorrect, but that doesn't stop
                   Core doing it. */
                if ((THIS->info_ptr->num_trans > 0 ) && (THIS->info_ptr->num_trans <= PNG_MAX_PALETTE_LENGTH)) 
                {
                    trans[THIS->info_ptr->num_trans - 1] = 0;
                }

                png_set_tRNS(THIS->png_ptr, THIS->info_ptr, trans,
                             THIS->info_ptr->num_palette, NULL);
                THIS->png_ptr->num_trans = THIS->info_ptr->num_trans;
                
            }
        }
        if (THIS->bytesPerPixel == 1 || THIS->bytesPerPixel == 4)
        {
            /* convert palette colors to target native format */
            for (i = 0; i < THIS->info_ptr->num_palette; i++)
            {
                uint32_t argb = (THIS->info_ptr->palette[i].red << 16) |
                                (THIS->info_ptr->palette[i].green << 8) |
                                (THIS->info_ptr->palette[i].blue);
             
                uint32_t color;
                if (i < THIS->info_ptr->num_trans)
                {
                    argb |= THIS->info_ptr->trans_alpha[i] << 24;
                }
                else
                {
                    argb |= 0xff << 24;
                }
                
                color = THIS->pfGetPixel(THIS->private1.ptr, argb);
                
                THIS->info_ptr->palette[i].red   = color >> 16;
                THIS->info_ptr->palette[i].green = color >> 8;
                THIS->info_ptr->palette[i].blue  = color;
                if (i < THIS->info_ptr->num_trans)
                {
                    /* In libpng 1.5.2 trans is replaced with trans_alpha */
                    THIS->info_ptr->trans_alpha[i] = color >> 24;
                }
            }
        }
        png_set_palette_to_rgb(THIS->png_ptr);

        render_func = render_row;
    }
    else
    {
        render_func = conv_render_row;
    }

    /* Downsample 16 bits to 8 */
    if (THIS->png_ptr->bit_depth == 16)
        png_set_strip_16(THIS->png_ptr);

    /* Force low grey scales to 8 bit */
    if ((THIS->png_ptr->color_type == PNG_COLOR_TYPE_GRAY) && (THIS->png_ptr->bit_depth < 8))
        /* This function is changed to 
         * png_set_expand_gray_1_2_4_to_8  in libpng 1.5.2 
         */
        //png_set_gray_1_2_4_to_8(THIS->png_ptr);
        png_set_expand_gray_1_2_4_to_8(THIS->png_ptr);

    /* Convert grey scale to RGB */
    if (THIS->png_ptr->color_type == PNG_COLOR_TYPE_GRAY || THIS->png_ptr->color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(THIS->png_ptr);

    /* Apply any tRNS (transparency) we have to give us an alpha channel */
    if (png_get_valid(THIS->png_ptr, THIS->info_ptr, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(THIS->png_ptr);

    png_set_swap_alpha(THIS->png_ptr);

    /* Add filler for opaque (won't affect if we had an alpha channel */
    png_set_filler(THIS->png_ptr, 0xff, PNG_FILLER_BEFORE);

    num_passes = png_set_interlace_handling(THIS->png_ptr);

    png_read_update_info(THIS->png_ptr, THIS->info_ptr);
    THIS->png_ptr->num_rows = THIS->info_ptr->height; /* Make sure this is set correctly */

    /* progressive image - can read and write back one line at a time */
    readRowData =(png_bytep)daVinciHEAP_allocate(THIS->info_ptr->rowbytes,DAVINCI_HEAP_USER_IMAGE_DECODE);

    if (readRowData != NULL)
    {
        for (scanline = 0; scanline < THIS->info_ptr->height; scanline++)
        {
            png_read_row(THIS->png_ptr, readRowData, NULL);
            render_func(scanline, readRowData,THIS);
        }
    }
    else
    {
        user_error_fn(THIS->png_ptr, "EXIT with status ERR_DAVINCI_NOMEM since No memory for image row data");
        return ERR_DAVINCI_NOMEM;
    }

    if(readRowData != NULL)
    {
        daVinciHEAP_free(readRowData);
    }

    png_read_end(THIS->png_ptr, THIS->end_info);
    
    DBG((CVR_API, MOD_IMG, "Exit with status ERR_DAVINCI_OK "));
    return ERR_DAVINCI_OK;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_PNG;
}
#endif /* PNGDECODE_USED */
/* ************************************************************************ */



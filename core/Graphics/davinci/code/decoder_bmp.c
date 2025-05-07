/* This module is under implementation */
/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :    SkyLife TV Portal
*  Task/Module Name  :    daVinci3
*  File Name                :    decoder_bmp.c
*  Author                    :    Balaguru R
*  Originated          :    
*
*  Description         :    Support for Microsoft Windows BMP/DIB images in daVinci3
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"

#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "davincidecoder.h"
#include "davinciconfig.h"


#include "apigfx.h"


/* constants and macros for Windows BMP/DIB support */
#define BM_TYPE_OFFSET          (0)     /* WORD (unsigned short) */
#define BM_FILESIZE_OFFSET      (2)     /* DWORD (unsigned long) */
#define BM_OFFBITS_OFFSET       (10)    /* DWORD (unsigned long) */
#define BM_HEADERSIZE_OFFSET    (14)    /* DWORD (unsigned long) */
#define BM_WIDTH_OFFSET         (18)    /* LONG (long) */
#define BM_HEIGHT_OFFSET        (22)    /* LONG (long) */
#define BM_BITCOUNT_OFFSET      (28)    /* WORD (unsigned short) */
#define BM_COMPRESSION_OFFSET   (30)    /* WORD (unsigned short) */

#define BI_RGB  (0)
#define BI_RLE8 (1)

#define BM_READ_LONG(p) ((*(p) & 0xff) | ((*(p+1) & 0xff) << 8) | ((*(p+2) & 0xff) << 16) | ((*(p+3) & 0xff) << 24))
#define BM_READ_WORD(p) ((*(p) & 0xff) | ((*(p+1) & 0xff) << 8))

#define MAX_IMAGE_ROW_BYTES (4096)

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
ImageDecoderClass _decoder_BMP = { recognize, init, finalize, getSize, getImageType, decode };

ImageDecoderClass *decoder_BMP = &_decoder_BMP;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */

static ImageDecoder decoder;
static uint8_t      *scratch_heap          = NULL;
static uint8_t      *orgScratchHeap        = NULL;
static int32_t      scratch_remaining      = 0;
static uint32_t     *imagePaletteTranslate = NULL;
static uint8_t      *imageDecodeBuffer     = NULL;

static void
render_row(uint32_t row, void *data,uint32_t width)
{
    uint32_t *p = (uint32_t *)data;
    uint8_t  *d = (uint8_t *)data;
    uint32_t x,ui32Data; 

    if(decoder.bytesPerPixel < 4)
    {
        for (x = 0; x < width; x++)
        {
            ui32Data = *p;
            switch(decoder.bytesPerPixel)
            {
              case 3:
                *d++ = (uint8_t)(ui32Data >> 16);
                *d++ = (uint8_t)(ui32Data >> 8);
                *d++ = (uint8_t)(ui32Data);
                break;
              case 2:
                *(uint16_t*)d = (uint16_t)ui32Data;
                d += 2;
                break;
              case 1:
                *d++ = (uint8_t)(ui32Data);
                break;
            }
            p++;
        }
    }
    else if (decoder.pfGetPixelFormat(decoder.private1.ptr) == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
    {
        for (x = 0; x < width; x++)
        {
            *p = decoder.pfGetPixel(decoder.private1.ptr, *p);
            p++;
        }
    }
    decoder.pfWriteLine(decoder.private1.ptr, data, width, row);

}

static
void* user_malloc_fn( ULONG size)
{
    void* rc = NULL;

    /* force size up such that all pointers are on anonymous
       object alignment boundaries (malloc behaviour) */

#if 1 /* on some systems 8-byte alignment is required */
    size = size + sizeof(void*) - 1;
    size = size & -sizeof(void*);
#else
    size = (size + 7) & ~7;
#endif

    if (scratch_remaining >= (LONG)size)
    {
        rc = scratch_heap;
        scratch_heap += size;
        scratch_remaining -= (LONG)size;
    }
    return rc;
}


/* ************************************************************************ */
static
BOOLEAN recognize(void *data, int length)
{
    BOOLEAN supported = FALSE;
    uint8_t  *imageData = (uint8_t *)data;
    
    if ((length >= (BM_FILESIZE_OFFSET + 4))
        && (imageData[BM_TYPE_OFFSET] == 0x42)
        && (imageData[BM_TYPE_OFFSET+1]==0x4d))    /* 'BM' */
    {
        ULONG filesize = BM_READ_LONG(imageData + BM_FILESIZE_OFFSET);

        /* sanity-check size of bitmap */
        if (length >= filesize)
        {
            supported = TRUE;
        }
    }
    return(supported);
}


static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
    int32_t rc = ERR_DAVINCI_OK;

    lockImageDecoder(0);
    
    scratch_remaining = ( DAVINCI_HEAP_SCRATCH_RATIO * DAVINCI_HEAP_MAX ) / 100;
    scratch_heap = daVinciHEAP_allocate(scratch_remaining+8, DAVINCI_HEAP_USER_SCRATCH);
    orgScratchHeap = scratch_heap;
       /* Aligning memory to 8Bytes boundary */
    if((int)scratch_heap%8)
    {
        int32_t align_offset = (8-(int)scratch_heap%8);
        scratch_heap = (UBYTE *)scratch_heap + align_offset;
    }

    decoder.cls         =   decoder_BMP;
    decoder.pfGetPixel  =   pfGetPixel;
    decoder.pfWriteLine =   pfWriteLine;
    decoder.source      =   data;
    decoder.sourceLength=   length;
    decoder.bytesPerPixel = bytesPerPixel;
    decoder.pfGetPixelFormat = pfGetPixelFormat;

    pThis[0] = &decoder;

    return rc;
}

static
int32_t finalize(ImageDecoder *THIS)
{
    if(NULL != orgScratchHeap)
    {
        daVinciHEAP_free(orgScratchHeap);
        orgScratchHeap = NULL;
    }
    
    unLockImageDecoder();
    
    return ERR_DAVINCI_OK;
}

static
int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight)
{

    int32_t rc = ERR_DAVINCI_OK;
    uint8_t *imageData = (uint8_t *)decoder.source;

    if((decoder.source == NULL) || (pwidth == NULL || pheight == NULL))
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    
    if( rc == ERR_DAVINCI_OK)
    {
        pwidth[0]   = BM_READ_LONG(imageData + BM_WIDTH_OFFSET);
        pheight[0]  = BM_READ_LONG(imageData + BM_HEIGHT_OFFSET);
    }

    return rc;
}

static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
    int32_t rc = ERR_DAVINCI_OK;

    uint32_t width;
    uint32_t height;
    uint16_t bpp;
    uint16_t compression;
    uint32_t palette_offset;
    uint32_t offbits;

    uint8_t *imageData = (uint8_t *)decoder.source;

    ImageDecoderData * imd = NULL;

    decoder.private1.ptr = pdata;

    imd = (ImageDecoderData *)pdata;
    if(imd->mode == WRITEIMAGELINEMODE_DECODER_DEFAULT)
    {
        imd->mode = WRITEIMAGELINEMODE_COPY;
    }

    
    offbits        = BM_READ_LONG(imageData + BM_OFFBITS_OFFSET);
    palette_offset = BM_READ_LONG(imageData + BM_HEADERSIZE_OFFSET) + BM_HEADERSIZE_OFFSET;
    width          = BM_READ_LONG(imageData + BM_WIDTH_OFFSET);
    height         = BM_READ_LONG(imageData + BM_HEIGHT_OFFSET);
    bpp            = BM_READ_WORD(imageData + BM_BITCOUNT_OFFSET);
    compression    = BM_READ_WORD(imageData + BM_COMPRESSION_OFFSET);
    
    /* currently only support 256 colour DIB (uncompressed or RLE_8 bitmap data) */
    if ((bpp == 8)
       && ((compression == BI_RGB) || (compression == BI_RLE8))
       && (width <= MAX_IMAGE_ROW_BYTES))
    {
        uint32_t c;
        uint32_t line;
        /* bitmap rows are packed to 4 byte multiples (hence the use of line_packing) */
        uint32_t line_packing = ((width % 4) ? (4 - (width % 4)) : 0);
        uint32_t comp_offset = 0;
        uint32_t *pui32imagePaletteBuffer;
        uint8_t a,r,g,b;
        uint32_t argb;
        int32_t  i32ColumnCnt;

        /* colour table is located at (palette_offset) for (256 * 4) entries of BGRA bytes */
        /* read palette and find equivalent davinci colour palette indexes */
        imagePaletteTranslate = (uint32_t *)user_malloc_fn(256 * 4);
        if(imagePaletteTranslate == NULL) 
            return ERR_DAVINCI_NOMEM;

        for (c=0; c<256; c++)
        {
           /* BMP alpha would appear to be reverse of STB alpha... */
           r = *(imageData + palette_offset + (c * 4) + 2);
           g = *(imageData + palette_offset + (c * 4) + 1);
           b = *(imageData + palette_offset + (c * 4) + 0);
           a = 0xff - *(imageData + palette_offset + (c * 4) + 3);
           argb = (a << 24 | r <<16 | g <<8 | b);
          
           imagePaletteTranslate[c] = decoder.pfGetPixel(decoder.private1.ptr, argb); 
        }

        /*Allocate memory for storing output data of one row width in 32-bit ARGB format */
        imageDecodeBuffer = (uint8_t *)user_malloc_fn(width * 4);
        
        if(imageDecodeBuffer == NULL) 
            return ERR_DAVINCI_NOMEM; 
            
        /* bitmap bits are located at (imageData + offbits) */
        for (line = 0; line < height; line++)
        {
          if (compression == BI_RGB)
          {
              /* take a temporary copy of the bitmap line so that we can remap the palette */
              memcpy(imageDecodeBuffer, (imageData + offbits + (line * (width + line_packing))), (size_t)width);
          }
          else /* (compression == BI_RLE8) */
          {
              /* unpack the RLE compressed line data */
              UBYTE *p;
              int i;
              BOOLEAN bFinished = FALSE;

              c = 0;

              do
              {
                  p = (imageData + offbits + comp_offset);
                  if ((*p == 0) && (*(p+1) >= 3))
                  {
                      /* absolute mode - 2nd byte describes how many absolute pixel indexes follow */

                      for (i=0; i < *(p+1); i++)
                      {
                          imageDecodeBuffer[c++] = *(p + 2 + i);
                      }

                      comp_offset += (2 + *(p+1));

                      /* NB: this is packed to 2 byte boundary */
                      comp_offset += (*(p+1) % 2);
                  }
                  else if ((*p != 0))
                  {
                      /* encoded mode - 1st byte indicates how many times 2nd byte colour index is repeated */

                      for (i=0; i < *p; i++)
                      {
                          imageDecodeBuffer[c++] = *(p+1);
                      }

                      comp_offset += 2;
                  }
                  else
                  {
                      /* escape character - 2nd byte
                              0 = end of line
                              1 = end of bitmap
                              2 = delta --> next two bytes indicate horiz and vert offsets to next pixel
                      */

                      if ((*(p+1) == 0) || (*(p+1) == 1))
                      {
                          comp_offset += 2;
                          bFinished = TRUE;
                      }
                      else
                      {
                          /* TODO: not yet implemented (and can't see why it is needed either...) */
                          comp_offset += 4;
                      }
                  }
              } while (!bFinished);
          }

          pui32imagePaletteBuffer = (uint32_t *)imageDecodeBuffer;
          /* remap line palette indexes */
          for (i32ColumnCnt = width -1; i32ColumnCnt >=0 ; i32ColumnCnt--)
          {
                pui32imagePaletteBuffer[i32ColumnCnt] =  imagePaletteTranslate[imageDecodeBuffer[i32ColumnCnt]];
          }

          /* BMP/DIB is rendered from bottom to top for some bizarre Microsoft reason... */
          render_row((uint32_t)(height - line - 1),imageDecodeBuffer, (uint32_t)width);
          
        }
    }
    else
    {
        rc = ERR_DAVINCI_IMAGE_DECODE;
    }

    return rc;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_BMP;
}
/* ************************************************************************ */








/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

*************************************************************************** */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "davinci2d.h"
#include "davincidecoder.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinci_iframedecoder.h"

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


/****************************************************************************/
int32_t mpgSignCMP(UBYTE *sig, ULONG start, ULONG num_to_check);

/* ************************************************************************ */

static
ImageDecoderClass _decoder_MPG = { recognize, init, finalize, getSize, getImageType, decode };

ImageDecoderClass *decoder_MPG = &_decoder_MPG;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */

static ImageDecoder   decoder;

/****************************************************************************/

/* Helper function for recognising MPEG image.
First 4 bytes of MPG image are 00,00,01,B3*/
int32_t mpgSignCMP(UBYTE *sig, ULONG start, ULONG numToCheck)
{
    UBYTE mpgSignature[4] = {0x00,0x00,0x01,0xB3};

   if (numToCheck > 4)
      numToCheck = 4;
   else if (numToCheck < 1)
      return (-1);

   if (start + numToCheck > 4)
      numToCheck = 4 - start;

    if(start < 4)
        return ((int32_t)(memcmp(&sig[start], &mpgSignature[start], numToCheck)));
    else
        return (-1);
}

/*********************************************************************/

static
BOOLEAN recognize(void *data, int length)
{
    if(data==NULL) return FALSE;
    if (mpgSignCMP((UBYTE*)data, 0, 4) != 0) return FALSE;
    
    return TRUE;
}

static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
    int32_t status = ERR_DAVINCI_OK;
	
	lockImageDecoder(0);
	
    decoder.cls         =   decoder_MPG;
    decoder.pfGetPixel  =   NULL;
    decoder.pfWriteLine =   NULL;
    decoder.source      =   data;
    decoder.sourceLength=   length;
    decoder.bytesPerPixel = bytesPerPixel;
    decoder.pfGetPixelFormat = NULL;

    pThis[0] = &decoder;
  
    return status;
}

static
int32_t finalize(ImageDecoder *THIS)
{
    unLockImageDecoder();
    return ERR_DAVINCI_OK;
}

static
int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight)
{

    uint16_t width = 0, height = 0;
    int32_t status = ERR_DAVINCI_OK;
    uint8_t *src = NULL;
    uint8_t *srcNext = NULL;

    if ((decoder.source == NULL) || (pwidth == NULL) || (pheight == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    }
    
    if (status == ERR_DAVINCI_OK)
    {
        src = (UBYTE*) decoder.source;
     
        src+=4; /* first 4 bytes are for recognization of MPEG data */
        srcNext = src + 1;
        width = *src << 4  |  ((*srcNext >> 4) & 0xf); /* Next 12 bits are for width*/
        src++;
        srcNext = src + 1;
        height = ((((uint16_t)*src) & 0xf ) << 8) | *srcNext; /* Next 12 bits are for height*/
        
        pwidth[0] = (int)width;
        pheight[0] = (int)height;
    }
    
    return status;
}

static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
    ImageDecoderData * imd = NULL;
    void *inputImageBuffer = NULL;
    uint32_t inputBufferLength = 0;
    int32_t status = ERR_DAVINCI_OK;

    if (pdata == NULL)
    {
        status = ERR_DAVINCI_BADPARAM;
    }
    else
    {
    /********* Initialization ****************/
        decoder.private1.ptr = pdata; 
        imd = (ImageDecoderData *)pdata;
          
        inputImageBuffer  =  decoder.source;
        inputBufferLength = (ULONG)decoder.sourceLength;

        status = iframedecoder_decodeOnCanvas(imd->canvas, imd->x, imd->y, inputImageBuffer, inputBufferLength);
    } 
    
    return status;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_MPEG2_IFRAME;
}


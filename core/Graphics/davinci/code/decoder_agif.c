/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

*************************************************************************** */
#ifdef GIFDECODE_USED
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

#include "ucos.h"

#include "gif_event.h"
#include "gif_agif.h"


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
ImageDecoderClass _decoder_AGIF = { recognize, init, finalize, getSize, getImageType, decode };

ImageDecoderClass *decoder_AGIF = &_decoder_AGIF;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */

static ImageDecoder   decoder;

/* Helper function for recognising GIF image.
First 3 bytes of GIF image are 'G' ,'I', 'F '*/
static int
gif_sig_cmp(UBYTE *sig, ULONG start, ULONG num_to_check)
{
    UBYTE gif_signature[3] = {0x47,0x49,0x46};

    if (num_to_check > 3)
        num_to_check = 3;
    else if (num_to_check < 1)
        return (-1);

    if (start > 2)
        return (-1);

    if (start + num_to_check > 3)
        num_to_check = 3 - start;

    if(start < 3)
    {
        return ((int)(memcmp(&sig[start], &gif_signature[start], num_to_check)));
    }
    else
        return (-1);
    }


static
BOOLEAN recognize(void *data, int length)
{
    BOOLEAN isAnimated;
    
    if(data==NULL) 
        return FALSE;
    if (gif_sig_cmp((UBYTE*)data, 0, 3) != 0) 
        return FALSE;

    /* Support only static gif */
    APIIsAnimatedGif((UBYTE * )data, &isAnimated);

    if(isAnimated)
        return TRUE;
    else
        return FALSE;
}

static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
	int32_t davinci_ret_status = ERR_DAVINCI_OK;
    {
        /* Support only static gif */
        BOOLEAN isAnimated= 0;
        APIIsAnimatedGif((UBYTE * )data, &isAnimated);

        if(! isAnimated)
            return FALSE;
    }  
	      
    lockImageDecoder(0);
	
    decoder.cls         =   decoder_AGIF;
    decoder.pfGetPixel  =   pfGetPixel;
    decoder.pfWriteLine =   pfWriteLine;
    decoder.source      =   data;
    decoder.sourceLength=   length;
    decoder.bytesPerPixel = bytesPerPixel;
    decoder.pfGetPixelFormat = pfGetPixelFormat;

    pThis[0] = &decoder;

    return davinci_ret_status;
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
    USHORT width,height;
    STATUS status;

    status = APIGetGifSize((const UBYTE *)decoder.source,&width,&height);
    if(status == OK)
    {
        *pwidth = (int)width;
        *pheight = (int)height;
        
    }
    return status;
}

/* Decoding of animated gif is not supposed to be done here */
/* Animated GIF can be showen using the standard GIF API    */
static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
    return ((int32_t)ERROR); 
    /* animated gif decoding is not supposed to be done here.
       It should be done using the GIF APIs
    */
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_ANIM_GIF;
}
#endif





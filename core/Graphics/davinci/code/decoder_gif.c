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

/****************************************************************************/
static int32_t gif_sig_cmp(UBYTE *sig);

/* ************************************************************************ */

static
ImageDecoderClass _decoder_GIF = { recognize, init, finalize, getSize, getImageType, decode };

ImageDecoderClass *decoder_GIF = &_decoder_GIF;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */
static ImageDecoder   decoder;
static USHORT gif_width= 0; 
/****************************************************************************/


#define GET_ALPHA(argb,shift)  ((argb&0xFF000000)>>(24+8-shift))
#define GET_RED(argb,shift)    ((argb&0x00FF0000)>>(16+8-shift))
#define GET_GREEN(argb,shift)  ((argb&0x0000FF00)>>(8 +8-shift))
#define GET_BLUE(argb,shift)   ((argb&0x000000FF)>>  (8-shift))

#define GET_ARGB_1555(argb)  (  ((argb & 0xFF000000)? 0x8000:0x0000) | \
                                ((uint16_t)(((argb)&0x00F80000)>>9)) | \
                                ((uint16_t)(((argb)&0x0000F800)>>6)) | \
                                ((uint16_t)(((argb)&0x000000F8)>>3))     )

/* Helper function for recognising GIF image.
First 3 bytes of GIF image are 'G' ,'I', 'F '*/
static int32_t gif_sig_cmp(UBYTE *sig)
{
    UBYTE gif_signature[3] = {0x47,0x49,0x46};
    return ((int)(memcmp(&sig[0], &gif_signature[0], 3)));
}


static void
render_row(ULONG row, void *data,ULONG width,void *output16, COLOUR_DEPTH colour_depth)
{
    ULONG i;
    
    uint32_t *input_buffer32 = (uint32_t *)data;
    uint16_t *output_buffer16= (uint16_t*)output16;
    uint32_t argb, pixel_format;

    pixel_format = decoder.pfGetPixelFormat(decoder.private1.ptr);
    
    switch(decoder.pfGetPixelFormat(decoder.private1.ptr))
    {
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:

            if (output16 == NULL)
                return;
                
            output_buffer16= output16;
            for(i=0; i< width; i++)
            {   
                uint16_t a,r,g,b;
                argb = *input_buffer32++;
                a = (uint16_t) GET_ALPHA(argb,4);
                r = (uint16_t) GET_RED(argb,4);
                g = (uint16_t) GET_GREEN(argb,4);
                b = (uint16_t) GET_BLUE(argb,4);
                *output_buffer16++ = (a<<12) | (r<<8) | (g<<4) | b;
            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:

            if (output16 == NULL)
                return;
                
            output_buffer16= output16;
            for(i=0; i< width; i++)
            {   
                uint16_t a,r,g,b;
                argb = *input_buffer32++;
                a = (uint16_t) GET_ALPHA(argb,4);
                r = (uint16_t) GET_RED(argb,4);
                g = (uint16_t) GET_GREEN(argb,4);
                b = (uint16_t) GET_BLUE(argb,4);
                *output_buffer16++ = (a<<12) | (b<<8) | (g<<4) | r;
            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444             
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            if (output16 == NULL) 
                return; 
                
            output_buffer16= output16; 
            for(i = 0; i < width; i++) 
            {    
                uint16_t a,r,g,b; 
                a = r = g = b = 0;
                argb = *input_buffer32++; 
                a = (uint16_t)GET_ALPHA(argb, 4); 
                r = (uint16_t)GET_RED(argb, 4); 
                g = (uint16_t)GET_GREEN(argb, 4); 
                b = (uint16_t)GET_BLUE(argb, 4); 
                *output_buffer16++ = (r << 12) | (g << 8) | (b << 4) | a; 
            } 
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row); 
            break;
#endif            
        case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:

            if (output16 == NULL)
                return;
        		
            output_buffer16= output16;
            for(i=0; i< width; i++)
            {   
                uint16_t r,g,b;
                argb = *input_buffer32++;
                r = (uint16_t) GET_RED(argb,5);
                g = (uint16_t) GET_GREEN(argb,6);
                b = (uint16_t) GET_BLUE(argb,5);
                *output_buffer16++=  (r<<11) | (g<<5) | b;

            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;

        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:

            if (output16 == NULL)
                return;
        		
            output_buffer16= output16;
            for(i=0; i< width; i++)
            {
                argb = *input_buffer32++;
                *output_buffer16++ =  GET_ARGB_1555(argb);
            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;

        case DAVINCI_PIXEL_FORMAT_CLUT8:
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);
            break;
            
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);
            break;
          
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            for (i = 0; i < width; i++)
            {
                *input_buffer32 = decoder.pfGetPixel(decoder.private1.ptr, *input_buffer32);
                input_buffer32++;
                
            }
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);      
            break;
    }
}	


#ifdef RENDER_STATIC_GIF_DIRECT_RENDER
static void
render_row_GifRenderOutputLineBuffer(uint32_t row, void *data,uint32_t width)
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
                *(uint16_t*)d  = decoder.pfGetPixel(decoder.private1.ptr, ui32Data);
                d += 2;
                break;
              case 1:
                *d++ = decoder.pfGetPixel(decoder.private1.ptr, ui32Data);
                break;
            }
            p++;
        }
    }
    
    decoder.pfWriteLine(decoder.private1.ptr, data, width, row);

}

void GifRenderOutputLineBuffer(UBYTE *bufptr,ULONG width,ULONG row)
{
       render_row_GifRenderOutputLineBuffer(row,bufptr,width);
}
#endif 

static
void* user_malloc_fn(ULONG size)
{
    void *rc = NULL;
    /* force size up such that all pointers are on anonymous
       object alignment boundaries (malloc behaviour) */
#if 1 /* on some systems 8-byte alignment is required */
    size = size + sizeof(void*) - 1;
    size = size & -sizeof(void*);
#else
    size = (size + 7) & ~7;
#endif
    rc = daVinciHEAP_allocate(size, DAVINCI_HEAP_USER_IMAGE_DECODE);
    return rc;
}

static
void user_free_fn(void *p)
{
    daVinciHEAP_free(p);
    p = NULL;
}

/* ************************************************************************ */

static
BOOLEAN recognize(void *data, int length)
{
    BOOLEAN isAnimated;
    if(data==NULL) 
        return FALSE;
        
    if (gif_sig_cmp((UBYTE*)data) != 0) 
        return FALSE;

    /* Don't decode here, if the image is "Animated" GIF */
    APIIsAnimatedGif((UBYTE * )data, &isAnimated);
    if(isAnimated)
        return FALSE;
        
    return TRUE;
}

static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
	int32_t davinci_ret_status = ERR_DAVINCI_OK;
#ifdef ANIMATED_GIF_SUPPORTED_IN_DV3
    {
        /* Support only static gif */
        BOOLEAN isAnimated= 0;
        APIIsAnimatedGif((UBYTE * )data, &isAnimated);

        if(isAnimated)
            return FALSE;
    }        
#endif
    lockImageDecoder(0);
 
    decoder.cls         =   decoder_GIF;
    decoder.pfGetPixel  =   pfGetPixel;
    decoder.pfWriteLine =   pfWriteLine;
    decoder.source      =   data;
    decoder.sourceLength=   length;
    decoder.bytesPerPixel = bytesPerPixel;
    decoder.pfGetPixelFormat = pfGetPixelFormat;

    gif_width = 0;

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
        
         gif_width = width; /* Preserve it for using them in decode function */
    }
    
    return status;
}


extern OSDYUVCOLOUR *osd_palette;
extern OSDYUVCOLOUR *ayuv_palette; 

/* Only static gif image decoding is done here 
   This decoder doesn't support Animated GIF
*/
static int32_t decode(ImageDecoder *THIS, void *pdata)
{
    STATUS status = OK;
    int32_t rc = ERR_DAVINCI_OK;
    UBYTE *image_output_buffer;
    ImageDecoderData *imd=NULL;
    USHORT  gif_height_this = 0, gif_width_this = 0;
    ULONG *gif_data_raw = NULL;
    BYTE         *input_image_buffer;
    ULONG        input_buffer_length;
    COLOUR_DEPTH colour_depth;
    uint8_t hscale=1,vscale=1;
    uint8_t flag_copy_non_transp = 0;
    
    /********* Initialization ****************/
    input_image_buffer      = (BYTE *)decoder.source;
    input_buffer_length     = (ULONG)decoder.sourceLength;
    decoder.private1.ptr    = pdata;
    imd = (ImageDecoderData *)pdata;
    if(imd->mode == WRITEIMAGELINEMODE_DECODER_DEFAULT)
    {
        imd->mode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
    }
    if( imd->mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        flag_copy_non_transp = 1;
    }
	switch(decoder.bytesPerPixel)
	{
		case 1: 
            colour_depth = TWO_FIVE_SIX_COLOURS; 
            break;
		case 2: 
            colour_depth = SIXTEEN_BIT_COLOURS; 
            break;
		case 3: 
            colour_depth = TWENTYFOUR_BIT_COLOURS; 
            break;
		case 4: 
            colour_depth = THIRTYTWO_BIT_COLOURS; 
            break; 
		default:
            colour_depth = THIRTYTWO_BIT_COLOURS; 
            break;
	}

	/********* End of Initialization ****************/

    /* Check if input image buffer pointer is valid or not */
    if(input_image_buffer == NULL) {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Check if output colour depth is within the valid range */    
    if(colour_depth < TWO_FIVE_SIX_COLOURS || \
        colour_depth > THIRTYTWO_BIT_COLOURS) {
        return ERR_DAVINCI_BADPARAM;    
    }


    /* Decode the bitmap & form the 32bit raw data for each line*/

    decoder.private1.ptr = pdata;

    imd = (ImageDecoderData *)decoder.private1.ptr;
    {
        /* Support only static gif */
        BOOLEAN isAnimated= 0;
        APIIsAnimatedGif((UBYTE * )decoder.source, &isAnimated);

        if(isAnimated)
            return FALSE;
    }        
    status = APIGetGifSize(decoder.source, &gif_width_this, &gif_height_this);

    
    if( status != OK)
        return ERR_DAVINCI_BADPARAM;

    /* Get memory from scratch memory */   
    /* ULive01260546: Posting GIF Images in MyInfo application CRASHES the BOX, Recovers on Standby / Manual reboot  */
    /* bpp of Decoded data - 4 */
    image_output_buffer = (UBYTE *)user_malloc_fn(gif_width_this * gif_height_this * 4);
    if( image_output_buffer == NULL)
        return ERR_DAVINCI_NOMEM;

        /*  Decode gif into buffer so that it can be rendered on the canvas in 
            the later part of the function 
        */
    status = APIGifDecodeIntoBuffer(image_output_buffer, osd_palette/*ayuv_palette  osd_palette*/ /*  Palette set by application */, decoder.source);

    /* Output the decoded image */
    {
        /* Write the decoded image */
        uint32_t inner=0;
        uint32_t *scratch_row = NULL ; 
        uint8_t  *row_out8 = NULL;
        uint32_t row_num=0;

        /* Get the system palette components */
	                                                  
	    gif_data_raw = (ULONG *)image_output_buffer;  

	    /* Render the decoded image based on the Colour Depth supported by the Canvas */
        switch(colour_depth) 
        {
            case SIXTEEN_BIT_COLOURS:
                scratch_row = (uint32_t *)user_malloc_fn(gif_width_this*2*hscale);
                if (scratch_row == NULL)
                {
                    rc = ERR_DAVINCI_NOMEM;
                    break;
                }
                /* do not break here*/
            case TWENTYFOUR_BIT_COLOURS:
            case THIRTYTWO_BIT_COLOURS:

                for (row_num = 0; row_num < gif_height_this; row_num ++)
                {
                    /* Render single line on to the sanvas */
                    render_row(row_num*vscale, gif_data_raw, hscale*gif_width_this ,scratch_row, colour_depth);
                    gif_data_raw+=gif_width_this; /* Scaling is not taken care of */
                 }
                break;

            case TWO_FIVE_SIX_COLOURS:

                scratch_row = (uint32_t *)user_malloc_fn(gif_width_this*hscale);
                if (scratch_row == NULL)
                {
                    rc = ERR_DAVINCI_NOMEM;
                    break;
                }
                
                for (row_num = 0; row_num < gif_height_this; row_num ++)
                {
                    uint8_t palette_index = 0;
                    row_out8 = (uint8_t *)scratch_row;
                    for(inner=0 ; inner< gif_width_this; inner++)
                    {
                        palette_index = (uint8_t)daVinci2D_DriverHook_getGlobalPaletteIndexForColor( *gif_data_raw++);
                        if( flag_copy_non_transp)
                        {
                            /* 0xFF is treated as transparent in case of CORE, But DV3 treates 0x00 as transparent */
                            if( palette_index == 0xFF )
                               palette_index = 0;
                        }       
                        *row_out8++ = palette_index;
                    }

                    /* Render single line on to the sanvas */
                    render_row(row_num*vscale, scratch_row, hscale*gif_width_this, NULL, colour_depth);
                }

               break; /* End of  case TWO_FIVE_SIX_COLOURS: */
            default:
                break;
        } /* End of switch(colour_depth)      */

        if (scratch_row != NULL)
        {
            user_free_fn(scratch_row);
        }
        
    }/* End of switch scope */    

    if( rc == ERR_DAVINCI_OK && status != OK)
        rc = ERR_DAVINCI_IMAGE_DECODE;
        
    user_free_fn(image_output_buffer);
	
    return rc;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_GIF;
}
#endif




/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciDECODER.h,v 1.1 2004/06/14 14:00:49 steve Exp $

*************************************************************************** */

#ifndef __daVinciDECODER_h__
#define __daVinciDECODER_h__

typedef uint32_t (*DECODER_PROC_GETPIXEL)( void *privateData, uint32_t argb );
typedef int32_t (*DECODER_PROC_WRITELINE)( void *privateData, void *buffer, int nPixels, int scanline );
typedef uint32_t (*DECODER_PROC_GETPIXELFORMAT)( void *privateData);
#include <png.h>
typedef struct tagImageDecoder
{
    struct tagImageDecoderClass		*cls;
    DECODER_PROC_GETPIXEL	pfGetPixel;
    DECODER_PROC_WRITELINE	pfWriteLine;
    DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat;
    void					*source;
    int						sourceLength;
    int						bytesPerPixel;
    png_infop               info_ptr;
    png_infop               end_info;
    png_structp             png_ptr;
    uint8_t paletteToUse; /*Flag to indicate which palette to use while decoding image (sytem or image palette)*/
    union
    {
        void *ptr;
        int   i;
    } private1;
} ImageDecoder;

typedef struct tagImageDecoderClass
{
	BOOLEAN (*recognizes)( void *data, int length);
	int32_t (*init)( void *data, int length, int bytesPerPixel, DECODER_PROC_GETPIXEL pfGetPixel, DECODER_PROC_WRITELINE pfWriteLine, ImageDecoder **pTHIS,DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat);
	int32_t (*finalize)( ImageDecoder *THIS );
	int32_t	(*getSize)( ImageDecoder *THIS, int *pwidth, int *pheight );
   	int32_t (*getImageType)(void);
	int32_t (*decode)( ImageDecoder *THIS, void *pdata );
} ImageDecoderClass;

typedef struct ImageDecoderData {
    DavinciCanvas *canvas;
    uint32_t mode;
    int32_t x, y;
} ImageDecoderData;

extern ImageDecoderClass *getImageDecoder( void *data, int length );

/*******************************************************************************
 *
 *  Function Name : initialise()
 *  Description   : Initialises the decoder semaphore.
 *  Parameters    : None
 *  Returns       : status code
 *    
 ******************************************************************************/
int32_t initialise(void);

/*******************************************************************************
 *
 *  Function Name : lockImageDecoder()
 *  Description   : Acquires the decoder semaphore. 
 *  Parameters    : timeout
 *  Returns       : nothing
 *    
 ******************************************************************************/
int32_t lockImageDecoder(uint16_t timeout);

/*******************************************************************************
 *
 *  Function Name : unLockImageDecoder()
 *  Description   : Releases the decoder semaphore.  This should be called
 *                  once decoding is complete .
 *  Parameters    : None
 *  Returns       : nothing
 *    
 ******************************************************************************/
void unLockImageDecoder(void);

#endif /* __daVinciDECODER_h__ */



/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciDECODER.c,v 1.3 2005/06/01 19:10:46 steve Exp $

*************************************************************************** */

#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davincidecoder.h"

extern ImageDecoderClass *decoder_BM;
extern ImageDecoderClass *decoder_BMP;
#ifdef PNGDECODE_USED
extern ImageDecoderClass *decoder_PNG;
#endif 
#ifdef JPEGDECODE_USED
extern ImageDecoderClass *decoder_JPG;
#endif
#ifdef GIFDECODE_USED
extern ImageDecoderClass *decoder_GIF;
extern ImageDecoderClass *decoder_AGIF;
#endif

extern ImageDecoderClass *decoder_MPG;

/* Semaphore for protection of decoding of images */
static OS_EVENT *f_decoderSem = NULL;

ImageDecoderClass *getImageDecoder( void *data, int length )
{
    ImageDecoderClass *rc = NULL;

#ifdef PNGDECODE_USED
    if ( decoder_PNG->recognizes( data, length ) )
    {
        DBG((CVR_FRQ, MOD_IMG, "PNG DECODER"));
        rc = decoder_PNG;
    }
    else if ( decoder_BM->recognizes(data,length))
#else 
    if ( decoder_BM->recognizes(data,length))    
#endif 
    {   
        DBG((CVR_FRQ, MOD_IMG, "BM DECODER"));
        rc = decoder_BM;
    }
#ifdef JPEGDECODE_USED
    else if ( decoder_JPG->recognizes( data, length ) )
    {
        DBG((CVR_FRQ, MOD_IMG, "JPEG DECODER"));
        rc = decoder_JPG;
    }
#endif
    else if(decoder_BMP->recognizes(data,length))
    {
        DBG((CVR_FRQ, MOD_IMG, "BMP DECODER"));
        rc = decoder_BMP;
    }
#ifdef GIFDECODE_USED
    else if(decoder_GIF->recognizes(data,length))
    {
        DBG((CVR_FRQ, MOD_IMG, "GIF DECODER"));        
        rc = decoder_GIF;
    }
    else if(decoder_AGIF->recognizes(data, length))
    {
        DBG((CVR_FRQ, MOD_IMG, "AGIF DECODER"));    
        rc = decoder_AGIF;
    }
#endif    
    else if(decoder_MPG->recognizes(data, length))
    {
        DBG((CVR_FRQ, MOD_IMG, "MPEG DECODER"));    
      rc = decoder_MPG;
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : initialise()
 *  Description   : Initialises the decoder semaphore.
 *  Parameters    : None
 *  Returns       : status code
 *    
 ******************************************************************************/
int32_t initialise(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (f_decoderSem == NULL)
    {
        f_decoderSem = OSSemCreate(1);
        if(f_decoderSem == NULL)
        {   
            rc = ERR_DAVINCI_FAILED;
        }
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : lockImageDecoder()
 *  Description   : Acquires the decoder semaphore. 
 *  Parameters    : timeout
 *  Returns       : nothing
 *    
 ******************************************************************************/
int32_t lockImageDecoder(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;

    if(f_decoderSem)
        OSSemPend(f_decoderSem, timeout, (UBYTE *)&err);

    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

/*******************************************************************************
 *
 *  Function Name : unLockImageDecoder()
 *  Description   : Releases the decoder semaphore.  This should be called
 *                  once decoding is complete .
 *  Parameters    : None
 *  Returns       : nothing
 *    
 ******************************************************************************/
void unLockImageDecoder(void)
{
    if(f_decoderSem)
        OSSemPost(f_decoderSem);
}


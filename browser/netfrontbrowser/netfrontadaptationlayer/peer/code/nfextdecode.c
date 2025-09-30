/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Netfront Browser
*  Task/Module Name    : NetFront external image decoder
*  File Name           : nfextdecode.c
*  Author              : sasikumard
*
*  ACCESS Document     : NF4.1SP01 API for External Image Decoding Rev.0.0.2
*  Description         : Implementation of external image decoder on platform side
*                        for jpeg, png, gif & i-frame.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"

#include "api_dvci.h"
#include "davinciapi.h"

#include "nfengine.h"

#include "nfwavepeer.h"
#include "netfrontdebug.h"

#if defined (STB_EXT_PIXMAP) && defined (SLIM_CONFIG_USE_MPG)

#ifdef NF_DEBUG
    #define NF_DBG(_msg_)   NF_EXTDECODE_DBG(_msg_)
#else
    #define NF_DBG(_msg_)
#endif /* NF_DEBUG */


typedef struct _EXT_DECODE_INFO
{
    UBYTE            *image_data;
    LONG             image_data_len;
    DavinciImageInfo image_info;

} EXT_DECODE_INFO;

static EXT_DECODE_INFO f_ext_decode_info;


/*{{{ TODO: Remove these externs once we get the header file from ACCESS */
extern slim_int waveExtDecodeInitPeer(void);

#ifdef PLATFORM_CALCULATES_SIZE
extern slim_int waveExtDecodeGetSizePeer(void *in_buffer, slim_int in_cur_len,
    slim_int in_whole_len, slim_int *out_width, slim_int *out_height);
#endif /* PLATFORM_CALCULATES_SIZE */

extern slim_int waveExtDecodeNewBufferPeer(slim_opaque in_buffer, slim_word in_buffer_len);

extern slim_int waveExtDecodeGetPixelsPeer(slim_byte **out_pixmap,
    slim_int in_pixelFormat, slim_int in_linePitch);

extern slim_int waveExtDecodeFreeBufferPeer(void);

extern slim_int waveExtDecodeTermPeer(void);
/*}}}*/


/*****************************************************************************
* Function Name : waveExtDecodeInitPeer
* Description   : Initialize external image decoder
* Parameters    : none
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeInitPeer(void)
{
    slim_int nfengine_status = SLIM_E_OK;

    NF_ENTRY_DBG(("waveExtDecodeInitPeer"));

    NF_DBG(("waveExtDecodeInitPeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeInitPeer"));
    return nfengine_status;
}


#ifdef PLATFORM_CALCULATES_SIZE

/*****************************************************************************
* Function Name : waveExtDecodeGetSizePeer
* Description   : Get the resolution of given image buffer from platform
* Parameters    : in_buffer    - encoded image buffer base
*                 in_cur_len   - current length of the in_buffer
*                 in_whole_len - total length of the in_buffer
*                 out_width    - image width
*                 out_height   - image height
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeGetSizePeer(void *in_buffer, slim_int in_cur_len,
    slim_int in_whole_len, slim_int *out_width, slim_int *out_height)
{
    slim_int nfengine_status = SLIM_POLL_ERROR;
    STATUS   davinci_status  = ERR_DAVINCI_FAILED;

    NF_ENTRY_DBG(("waveExtDecodeGetSizePeer"));
    NF_PARAM_DBG(("waveExtDecodeGetSizePeer: in_buffer[%p] in_cur_len[%d] "
        "in_whole_len[%d] out_width[%p] out_height[%p]", in_buffer, in_cur_len,
        in_whole_len, out_width, out_height));

    if ((slim_nil != in_buffer) && (0 < in_cur_len)
        && (slim_nil != out_width) && (slim_nil != out_height))
    {
        memset(&f_ext_decode_info, 0, sizeof(EXT_DECODE_INFO));

        davinci_status = APIDavinci_GetImageInfo((UBYTE *)in_buffer, in_cur_len, &f_ext_decode_info.image_info);

        if (ERR_DAVINCI_OK == davinci_status)
        {
            NF_DBG(("waveExtDecodeGetSizePeer: imageType[%ld] width[%ld] height[%ld]",
                f_ext_decode_info.image_info.imageType, f_ext_decode_info.image_info.width,
                f_ext_decode_info.image_info.height));

            *out_width      = (slim_int)f_ext_decode_info.image_info.width;
            *out_height     = (slim_int)f_ext_decode_info.image_info.height;
            nfengine_status = SLIM_E_OK;
        }
        else
        {
            NF_ERROR_DBG(("waveExtDecodeGetSizePeer: APIDavinci_GetImageInfo "
                "failed, davinci_status[%d]", davinci_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("waveExtDecodeGetSizePeer: Invalid arg(s)"));
    }

    NF_DBG(("waveExtDecodeGetSizePeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeGetSizePeer"));
    return nfengine_status;
}

#endif /* PLATFORM_CALCULATES_SIZE */


/*****************************************************************************
* Function Name : waveExtDecodeNewBufferPeer
* Description   : Request for external image decoding
*                 image of the in_buffer
* Parameters    : in_buffer     - encoded image buffer base
*                 in_buffer_len - total length of the in_buffer
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeNewBufferPeer(slim_opaque in_buffer, slim_word in_buffer_len)
{
    slim_int nfengine_status = SLIM_POLL_ERROR;

    NF_ENTRY_DBG(("waveExtDecodeNewBufferPeer"));
    NF_PARAM_DBG(("waveExtDecodeNewBufferPeer: in_buffer[%p] in_buffer_len[%d]",
        in_buffer, in_buffer_len));

    if ((slim_nil != in_buffer) && (0 < in_buffer_len))
    {
        f_ext_decode_info.image_data     = (UBYTE *)in_buffer;
        f_ext_decode_info.image_data_len = in_buffer_len;

        nfengine_status = SLIM_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("waveExtDecodeNewBufferPeer: Invalid arg(s)"));
    }

    NF_DBG(("waveExtDecodeNewBufferPeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeNewBufferPeer"));
    return nfengine_status;
}


/*****************************************************************************
* Function Name : waveExtDecodeGetPixelsPeer
* Description   : Get the decoded image data based on given pixelFormat & linePitch
* Parameters    : out_pixmap     - pre allocated pixmap to be filled with data
*                 in_pixelFormat - type of the out_pixmap
*                 in_linePitch   - num of bytes per line
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeGetPixelsPeer(slim_byte **out_pixmap,
    slim_int in_pixelFormat, slim_int in_linePitch)
{
    DavinciImageData image_data;
    DavinciBitmap    bitmap_info;
    slim_int         nfengine_status = SLIM_POLL_ERROR;
    STATUS           davinci_status  = ERR_DAVINCI_FAILED;

    NF_ENTRY_DBG(("waveExtDecodeGetPixelsPeer"));
    NF_PARAM_DBG(("waveExtDecodeGetPixelsPeer: out_pixmap[%p] in_pixelFormat[%d] "
        "in_linePitch[%d]", out_pixmap, in_pixelFormat, in_linePitch));

    if ((slim_nil != out_pixmap) && (0 < in_linePitch))
    {
        memset(&image_data, 0, sizeof(DavinciImageData));
        memset(&bitmap_info, 0, sizeof(DavinciBitmap));

        bitmap_info.width              = f_ext_decode_info.image_info.width;
        bitmap_info.height             = f_ext_decode_info.image_info.height;

        /* Line pitch validation (image width * number of bytes per pixel) is not done,
           b'coz multiple pixel format selection is not supported in graphics component.
           NF Engine is taking bytes per pixel value based on current pixel format */
        bitmap_info.bytes_per_scanline = in_linePitch;

        bitmap_info.buffer             = *out_pixmap;
        bitmap_info.bytes_per_pixel    = NetFrontWavePeer_GetBytesPerPixel();

        /* TODO: Pixel format conversion is not handled in graphics component.
           So it's taking value from current OSD configuration */
        bitmap_info.pixelFormat        = in_pixelFormat;

        image_data.bufftype            = DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM;
        image_data.buff.bitmap         = &bitmap_info;
        image_data.destRect.width      = (SHORT)f_ext_decode_info.image_info.width;
        image_data.destRect.height     = (SHORT)f_ext_decode_info.image_info.height;
        image_data.imageData           = f_ext_decode_info.image_data;
        image_data.imageDataLen        = f_ext_decode_info.image_data_len;

        davinci_status = APIDavinci_DecodeImageOnClientBuffer(&image_data);

        if (ERR_DAVINCI_OK == davinci_status)
        {
            nfengine_status = SLIM_E_OK;
        }
        else
        {
            NF_ERROR_DBG(("waveExtDecodeGetPixelsPeer: APIDavinci_DecodeImageOnClientBuffer "
                "failed, davinci_status[%d]", davinci_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("waveExtDecodeGetPixelsPeer: Invalid arg(s)"));
    }

    NF_DBG(("waveExtDecodeGetPixelsPeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeGetPixelsPeer"));
    return nfengine_status;
}


/*****************************************************************************
* Function Name : waveExtDecodeFreeBufferPeer
* Description   : Releases the decoder Buffer
* Parameters    : none
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeFreeBufferPeer(void)
{
    slim_int nfengine_status = SLIM_E_OK;

    NF_ENTRY_DBG(("waveExtDecodeFreeBufferPeer"));

    NF_DBG(("waveExtDecodeFreeBufferPeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeFreeBufferPeer"));
    return nfengine_status;
}


/*****************************************************************************
* Function Name : waveExtDecodeTermPeer
* Description   : Terminate external image decoder
* Parameters    : none
* Changes       : 
* Returns       : SLIM_E_OK       - Succeeded
*                 SLIM_POLL_ERROR - Failed
*****************************************************************************/
slim_int waveExtDecodeTermPeer(void)
{
    slim_int nfengine_status = SLIM_E_OK;

    NF_ENTRY_DBG(("waveExtDecodeTermPeer"));

    NF_DBG(("waveExtDecodeTermPeer: nfengine_status[%d]", nfengine_status));
    NF_EXIT_DBG(("waveExtDecodeTermPeer"));
    return nfengine_status;
}

#endif /* STB_EXT_PIXMAP && SLIM_CONFIG_USE_MPG */


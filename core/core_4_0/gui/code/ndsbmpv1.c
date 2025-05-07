/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Bitmap Format Version 1 Manipulation Functions
*  Task/Module Name    :    GUI
*  File Name           :    NdsBmpV1.c
*  Author              :    Chris Power
*  Originated          :    26/11/01
*
*  Description         :    This file contains the manipulation function
*                      :    implementations for NDS Bitmap Version 1 format
*                      :    images. A description of this image format can be
*                      :    found in the appendix of the CASM Core Interface
*                      :    document STA 2797
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:55:06  $
*
******************************************************************************/

/***************************************************************************
NDS Bitmap version 1 format

UBYTE[0] 'N'
UBYTE[1] 'D'
UBYTE[2] 'S'
UBYTE[3] 0x01
UBYTE[4] image width msb
UBYTE[5] image width lsb
UBYTE[6] image height msb
UBYTE[7] image height lsb
UBYTE[8] flags field
    bits 0-1 Bits-Per-Pixel
            00 = BPP1
            01 = BPP2
            10 = BPP4
            11 = BPP8
    bits 2-3 Colour Resolution of Colour Table
            00 = 2
            01 = 4
            10 = 16
            11 = 256
    bit 4
            0 = RGB colour format
            1 = YUV colour format
    bit 5
            0 = Not RLE encoded
            1 = RLE encoded
    bits 6-7
            00 = scale_1_1
            01 = scale_1_2
            10 = scale_2_1
            11 = scale_2_2
UBYTE[9] background colour
UBYTE[>9] bitmap raw data
***************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "ndsbmpv1.h"
#include "enqutils.h"

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetBitmapWidth
 *  Description   : This function will returnb the width of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT NdsBmpV01GetBitmapWidth(UBYTE *p_bitmap)
{
    return((p_bitmap[NDS_BMP_V01_WIDTH_MSB_OFFSET] *
            BYTE_OFFSET) +
            p_bitmap[NDS_BMP_V01_WIDTH_LSB_OFFSET]);
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetBitmapHeight
 *  Description   : This function will return the height of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT NdsBmpV01GetBitmapHeight(UBYTE *p_bitmap)
{
    return((p_bitmap[NDS_BMP_V01_HEIGHT_MSB_OFFSET] *
            BYTE_OFFSET) +
            p_bitmap[NDS_BMP_V01_HEIGHT_LSB_OFFSET]);
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetColourLookupTable
 *  Description   : This function will return a pointer to the pallet of the
 *                : bitmap data
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE *NdsBmpV01GetColourLookupTable(UBYTE *p_bitmap)
{
    return(&p_bitmap[NDS_BMP_V01_HEADER_LEN]);
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetColourDepth
 *  Description   : This function will return the colour depth of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : COLOUR_DEPTH
 *
 ******************************************************************************/
COLOUR_DEPTH NdsBmpV01GetColourDepth(UBYTE *p_bitmap)
{
    UBYTE colour_depth = (p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
                         NDS_BMP_V01_CLR_RES_MASK) >>
                         NDS_BMP_V01_CLR_RES_MASK_ROT;

    if(colour_depth == 0x02) return(SIXTEEN_COLOURS);
    if(colour_depth == 0x03) return(TWO_FIVE_SIX_COLOURS);

    return(FOUR_COLOURS);
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetScaleFactor
 *  Description   : This function will return the scale factor of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT NdsBmpV01GetScaleFactor(UBYTE *p_bitmap)
{
    UBYTE scale_factor = (p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
                         NDS_BMP_V01_SCALE_FACT_MASK) >>
                         NDS_BMP_V01_SCALE_FACT_MASK_ROT;

    if(scale_factor == 0x00) return(SF_1_1);
    if(scale_factor == 0x01) return(SF_1_2);
    if(scale_factor == 0x02) return(SF_2_1);

    return(SF_2_2);
/*
    return((p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
                         NDS_BMP_V01_SCALE_FACT_MASK) >>
                         NDS_BMP_V01_SCALE_FACT_MASK_ROT);
*/
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetBitmapBitsPerPixel
 *  Description   : This function will return the bits-per-pixel of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : BPP
 *
 ******************************************************************************/
BPP NdsBmpV01GetBitmapBitsPerPixel(UBYTE *p_bitmap)
{
    if((p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
       NDS_BMP_V01_BPP_MASK) == 0x00)
        return(BPP1);
    if((p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
       NDS_BMP_V01_BPP_MASK) == 0x01)
        return(BPP2);
    if((p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
       NDS_BMP_V01_BPP_MASK) == 0x02)
        return(BPP4);
    return(BPP8);
/*
    return(p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
           NDS_BMP_V01_BPP_MASK);
*/
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetCompression
 *  Description   : This function will return the compression type of the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE NdsBmpV01GetCompression(UBYTE *p_bitmap)
{
    return((p_bitmap[NDS_BMP_V01_FLAGS_FIELD_OFFSET] &
           NDS_BMP_V01_CMPR_MASK) >>
           NDS_BMP_V01_CMPR_MASK_ROT);
}

/****************************************************************************
 *
 *  Function Name : NdsBmpV01GetRawData
 *  Description   : This function will return a pointer to the raw data of
 *                : the bitmap
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *
 *  Changes       : 
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE *NdsBmpV01GetRawData(UBYTE *p_bitmap)
{
    USHORT offset_to_data;
    
    switch(NdsBmpV01GetColourDepth(p_bitmap))
    {
        case FOUR_COLOURS:
            offset_to_data = BYTES_IN_4_COLOUR_CLUT;
            break;
        case SIXTEEN_COLOURS:
            offset_to_data = BYTES_IN_16_COLOUR_CLUT;
            break;
        case TWO_FIVE_SIX_COLOURS:
            offset_to_data = BYTES_IN_256_COLOUR_CLUT;
            break;
        default:
            offset_to_data = 0x00;
            break;
    }

    return(&p_bitmap[NDS_BMP_V01_HEADER_LEN + offset_to_data]);
}

/****************************************************************************
 *
 *  Function Name : GuiIsImageTypeSupportedNdsBitmapV01
 *  Description   : This function will return true if the bitmap format is
 *                : recognised. Length is passed to keep a common signature
 *                : for this type of function.
 *
 *  Parameters    : UBYTE *p_bitmap     IN
 *                : ULONG length        IN
 *
 *  Changes       : 
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GuiIsImageTypeSupportedNdsBitmapV01(UBYTE *p_bitmap, ULONG length)
{
    if(p_bitmap[0] != 'N') return(FALSE);
    if(p_bitmap[1] != 'D') return(FALSE);
    if(p_bitmap[2] != 'S') return(FALSE);
    if(p_bitmap[3] != NDS_BMP_V01) return(FALSE);

    return(TRUE);
}

/****************************************************************************
 *
 *  Function Name : GuiGetImageSizeNdsBitmapV01
 *  Description   : This function will return the height and width of the
 *                : bitmap. Length is passed to keep a common signature for
 *                : this type of function.
 *
 *  Parameters    : UBYTE *p_bitmap
 *                : ULONG length
 *                : USHORT *width
 *                : USHORT *height
 *
 *  Changes       : 
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GuiGetImageSizeNdsBitmapV01(UBYTE *p_bitmap, ULONG length, USHORT *width, USHORT *height)
{
    *width = NdsBmpV01GetBitmapWidth(p_bitmap);
    *height = NdsBmpV01GetBitmapHeight(p_bitmap);
    return(OK);
}

/****************************************************************************
 *
 *  Function Name : GuiRenderImageNdsBitmapV01
 *  Description   : This function will render the image. Length is passed to
 *                : keep a common signature for this type of function.
 *
 *  Parameters    : TAG area_tag
 *                : USHORT x
 *                : USHORT y
 *                : UBYTE *p_bitmap
 *                : ULONG length
 *
 *  Changes       : 
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GuiRenderImageNdsBitmapV01(TAG area_tag, USHORT x, USHORT y, UBYTE *p_bitmap, ULONG length)
{
    /* convert to app bitmap */
    BITMAP bm;

    bm.width = NdsBmpV01GetBitmapWidth(p_bitmap);
    bm.height = NdsBmpV01GetBitmapHeight(p_bitmap);
    bm.bits_per_pixel = NdsBmpV01GetBitmapBitsPerPixel(p_bitmap);
    bm.compression = NdsBmpV01GetCompression(p_bitmap);
    bm.data = NdsBmpV01GetRawData(p_bitmap);

    /* draw the image as a direct (use
       the colour map of OSD) bitmap */
    return(APIDrawBitmap(area_tag,
                         x,
                         y,
                         &bm,
                         NdsBmpV01GetColourLookupTable(p_bitmap),
                         NdsBmpV01GetScaleFactor(p_bitmap)));
}


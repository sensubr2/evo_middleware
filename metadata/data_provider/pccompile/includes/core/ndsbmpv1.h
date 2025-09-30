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
*  File Name           :    NdsBmpV1.h
*  Author              :    Chris Power
*  Originated          :    26/11/01
*
*  Description         :    This file contains the manipulation function
*                      :    prototypes for NDS Bitmap Version 1 format images.
*                      :    A description of this image format can be found
*                      :    in the appendix of the CASM Core Interface
*                      :    document STA 2797
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.0  $$Author:   POWERC  $$Date:   20 Dec 2001 11:56:42  $
*
******************************************************************************/

#ifndef __NDSBMPV1_H__
#define __NDSBMPV1_H__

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

#define NDS_BMP_V01                     (0x01)

#define NDS_BMP_V01_WIDTH_MSB_OFFSET    (4)
#define NDS_BMP_V01_WIDTH_LSB_OFFSET    (5)
#define NDS_BMP_V01_HEIGHT_MSB_OFFSET   (6)
#define NDS_BMP_V01_HEIGHT_LSB_OFFSET   (7)
#define NDS_BMP_V01_FLAGS_FIELD_OFFSET  (8)

#define NDS_BMP_V01_BPP_MASK            (0x03)
#define NDS_BMP_V01_CLR_RES_MASK        (0x0C)
#define NDS_BMP_V01_CLR_TYPE_MASK       (0x10)
#define NDS_BMP_V01_CMPR_MASK           (0x20)
#define NDS_BMP_V01_SCALE_FACT_MASK     (0xC0)

#define NDS_BMP_V01_CLR_RES_MASK_ROT    (0x02)
#define NDS_BMP_V01_CLR_TYPE_MASK_ROT   (0x04)
#define NDS_BMP_V01_CMPR_MASK_ROT       (0x05)
#define NDS_BMP_V01_SCALE_FACT_MASK_ROT (0x06)

#define NDS_BMP_V01_HEADER_LEN          (10)

#define BYTES_PER_COLOUR                (0x04)

#define BYTES_IN_4_COLOUR_CLUT          (4)
#define BYTES_IN_16_COLOUR_CLUT         (16)
#define BYTES_IN_256_COLOUR_CLUT        (256)

#define BYTES_IN_4_COLOUR_PALLET        (0x04 * BYTES_PER_COLOUR)
#define BYTES_IN_16_COLOUR_PALLET       (0x0F * BYTES_PER_COLOUR)
#define BYTES_IN_256_COLOUR_PALLET      (0xFF * BYTES_PER_COLOUR)

/* manipulation functions */
USHORT NdsBmpV01GetBitmapWidth(UBYTE *p_bitmap);
USHORT NdsBmpV01GetBitmapHeight(UBYTE *p_bitmap);
UBYTE *NdsBmpV01GetColourLookupTable(UBYTE *p_bitmap);
COLOUR_DEPTH NdsBmpV01GetColourDepth(UBYTE *p_bitmap);
USHORT NdsBmpV01GetScaleFactor(UBYTE *p_bitmap);
BPP NdsBmpV01GetBitmapBitsPerPixel(UBYTE *p_bitmap);

/* rendering functions */
BOOLEAN GuiIsImageTypeSupportedNdsBitmapV01(UBYTE *p_bitmap, ULONG length);
STATUS GuiGetImageSizeNdsBitmapV01(UBYTE *p_bitmap, ULONG length, USHORT *width, USHORT *height);
STATUS GuiRenderImageNdsBitmapV01(TAG area_tag, USHORT x, USHORT  y, UBYTE *p_bitmap, ULONG length);

#endif /* __NDSBMPV1_H__ */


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
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   WILLETD  $$Date:   Oct 16 2002 18:10:46  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#include "scrnman.h"

#include "hditype.h"
#include "hdiosd.h"

#ifdef TWOFIVESIX_COLOURS_USED
static STATUS Extract8BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix);
static STATUS Extract4BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix);
static STATUS Extract2BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix);
static STATUS Extract1BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix);
static STATUS Extract1BitCompressedLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix);
static UBYTE pixel_buffer[720];
#endif

static STATUS DrawIndirectBitmap2To16ColourRL1(TAG hw_area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);

/***********************************************************************************************
 *
 * Function Name:   DrawDirectBitmap4Colour
 * Description:     Draws a 2 bit  direct bitmap to the OSD one scan line at a time (via an
 *                  HDI routine). The function will not work with compressed bitmaps and an
 *                  error is returned if this is the case.
 *                  The bitmap offset is calculated, this can be 0,2,4 or 6 bits (because
 *                  each pixel is 2 bits). The pixel data from the bitmap data is added to
 *                  the line buffer using the pixel offsets to find each byte.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/

STATUS DrawDirectBitmap4Colour(TAG area, USHORT x, USHORT y,  const BITMAP *bm, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    const UBYTE *pix_data;
    USHORT pix_offset, pix_offset2;
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = bm->data;

    pix_offset = (x%4)*2; /* the number of pixels offset from bitmap to output */

    pix_offset2 = 8 - pix_offset; /* the offset in the other direction  */


    w = (bm->width - (4-(x%4)) - ((x+bm->width)%4))/4;  /* no of whole bytes to write */

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *(lb++) = (*pix_data) >> pix_offset;
        for(xx = x; xx < x+w; xx++)
        {
            *(lb++) = ((*pix_data) << pix_offset2) | ((*(pix_data+1)) >> pix_offset);
            pix_data++;
        }
        *lb = (*pix_data) << pix_offset2;
        pix_data++;
        (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, bm->width);
    }
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawDirectBitmap16Colour
 * Description:     Draws a 4 bit  direct bitmap to the OSD one scan line at a time (via an
 *                  HDI routine). The function will not work with compressed bitmaps and an
 *                  error is returned if this is the case.
 *                  If the bitmap is aligned ( i.e. 'x' is even) then the pixel data is
 *                  copied from the bitmap data to the line buffer 1 byte at a time. If the
 *                  bitmap is not aligned then the bitmap data must be aligned before being
 *                  displayed on the OSD. This is done by taking the low nibble from one
 *                  byte together with the high nibble from the next byte, and inserting the
 *                  resulting byte into the line buffer.
 *                  The above procedure is repeated for each row of the bitmap to be displayed.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawDirectBitmap16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    const UBYTE *pix_data;
    /*USHORT pix_offset, pix_offset2;*/

    /*BOOLEAN odd_pixel;*/
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = bm->data;

    if(x&1)  /* not aligned */
    {
        w = (bm->width/2) - 1;
        for(yy = 0; yy < bm->height; yy++)
        {

            lb = line_buf;
            *(lb++) = *pix_data >> 4;
            for(xx = x; xx < (USHORT)(x+w); xx++)
            {
                *(lb++) = (*pix_data << 4) | (*(pix_data+1) >> 4);
                pix_data++;
            }
            *lb = *pix_data << 4;
            (void) HDIDrawOSDRow(hw_area, x, (USHORT)(yy+y), line_buf, bm->width);
            pix_data++;
        }
    }
    else /* aligned */
    {
        w = bm->width/2;
        for(yy = 0; yy < bm->height; yy++)
        {
            lb = line_buf;
            for(xx = x; xx < (USHORT)(x+w); xx++)
            {
                *(lb++) = *(pix_data++);
            }
            (void) HDIDrawOSDRow(hw_area, x, (USHORT)(yy+y), line_buf, bm->width);
        }
    }
    ReleaseLineBuf();
    return(OK);
}

#ifdef TWOFIVESIX_COLOURS_USED
/***********************************************************************************************
 *
 * Function Name:   DrawDirectBitmap256Colour
 * Description:     Draws a 8 bit  direct bitmap to the OSD one scan line at a time (via an
 *                  HDI routine). The function will not work with compressed bitmaps and an
 *                  error is returned if this is the case.
 *                  The above procedure is repeated for each row of the bitmap to be displayed.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawDirectBitmap256Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale)
{
    USHORT yy, w, bottom_margin;
    UBYTE *pix_data;

    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = (UBYTE *)bm->data;

    w = bm->width;
    bottom_margin = y + bm->height;
    for(yy = y; yy < bottom_margin; yy++)
    {
        (void) HDIDrawOSDRow(hw_area, x, (USHORT)(yy), pix_data, w); 
        pix_data += w;
    }

    ReleaseLineBuf();
    return(OK);
}

#endif /* TWOFIVESIX_COLOURS_USED */


/***********************************************************************************************
 *
 * Function Name:   DrawIndirectBitmap2To4Colour
 * Description:     Maps a 1 bit (2 Colour) bitmap to a 2 bit (4 Colour) image on the OSD
 *                  using the Colour mapping data. The function will not work with compressed
 *                  bitmaps and an error is returned if this is the case. Each 'bit' of the
 *                  bitmap is mapped to a 2 bit colour in the colour map and these 2 bits
 *                  are added to the line buffer. If the pixel is transparent (i.e colour
 *                  map value is 255) then whatever data has so far been written to the line
 *                  buffer is displayed on the OSD. The line buffer is then reset and the
 *                  procedure starts again from the next bit.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      map         : colour map for bitmap
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/
STATUS DrawIndirectBitmap2To4Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    USHORT pix_in;
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *lb = 0;
        w = 0;
        pix_in = x%4;
        for(xx = x; xx < x+bm->width; xx++)
        {
            switch((pix_in++)%8)
            {
                case 0:
                    pix = (*pix_data)>>7;
                    break;
                case 1:
                    pix = (*pix_data)>>6;
                    break;
                case 2:
                    pix = (*pix_data)>>5;
                    break;
                case 3:
                    pix = (*pix_data)>>4;
                    break;
                case 4:
                    pix = (*pix_data)>>3;
                    break;
                case 5:
                    pix = (*pix_data)>>2;
                    break;
                case 6:
                    pix = (*pix_data)>>1;
                    break;
                case 7:
                    pix = (*pix_data);
                    pix_data++;
                    break;
                    
                default:
                   break;
            }
            pix = map[pix&0x01];

            if(pix != 255)
            {
                drawing = TRUE;
                switch(xx%4)
                {
                    case 0:
                        *lb  = pix << 6;
                        break;
                    case 1:
                        *lb |= pix << 4;
                        break;
                    case 2:
                        *lb |= pix << 2;
                        break;
                    case 3:
                        *lb |= pix;
                        lb++;;
                        break;
                        
                    default:
                        break;
                }
                w++;
            }
            else /* hit a transparent pixel */
            {
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
                        w = 0;
                    }
                    lb = line_buf;
                }
            }
        }
        if(w != 0)
        {
            (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
        }
    }
    ReleaseLineBuf();
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   DrawIndirectBitmap4Colour
 * Description:     Draws a 2 bit  indirect bitmap to the OSD one scan line at a time (via
 *                  an HDI routine). The function will not work with compressed bitmaps
 *                  and an error is returned if this is the case.
 *                  The bitmap data is added to the line buffer 2 bits (i.e. 1 pixel) at a
 *                  time, using the 'map' data to map to the required colour. If the pixel
 *                  is transparent (i.e colour map value is 255) then whatever data has so
 *                  far been written to the line buffer is displayed on the OSD. The line
 *                  buffer is then reset and the procedure starts again from the next nibble.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      map         : colour map for bitmap
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawIndirectBitmap4Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    USHORT pix_in;
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *lb = 0;
        pix_in = 0;
        w = 0;
        for(xx = x; xx < x+bm->width; xx++)
        {
            switch((pix_in++)%4)
            {
                case 0:
                    pix = (*pix_data)>>6;
                    break;
                case 1:
                    pix = (*pix_data)>>4;
                    break;
                case 2:
                    pix = (*pix_data)>>2;
                    break;
                case 3:
                    pix = (*pix_data);
                    pix_data++;
                    break;
                    
                default:
                    break;
            }
            pix = map[pix&0x03];

            if(pix != 255)
            {
                drawing = TRUE;
                switch(xx%4)
                {
                    case 0:
                        *lb  = pix << 6;
                        break;
                    case 1:
                        *lb |= pix << 4;
                        break;
                    case 2:
                        *lb |= pix << 2;
                        break;
                    case 3:
                        *lb |= pix;
                        lb++;
                        break;
                    default:
                        break;
                }
                w++;
            }
            else /* hit a transparent pixel */
            {
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
                        w = 0;
                    }
                    lb = line_buf;
                }
            }
        }
        if(w != 0)
        {
            (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
        }
    }
    ReleaseLineBuf();
    return(OK);
}

STATUS DrawIndirectBitmap2To16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    BOOLEAN odd_pixel_out;
    USHORT pix_in;
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression == BMP_CMPR_RL1)
    {
        return(DrawIndirectBitmap2To16ColourRL1(hw_area, x, y, bm, map, scale));
    }
    else if(bm->compression != BMP_CMPR_NONE)
    {
        return(ERROR);
    }

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *lb = 0;
        w = 0;
        odd_pixel_out = x&1;
        pix_in = 0;
        for(xx = x; xx < x+bm->width; xx++)
        {
            switch((pix_in++)%8)
            {
                case 0:
                    pix = (*pix_data)>>7;
                    break;
                case 1:
                    pix = (*pix_data)>>6;
                    break;
                case 2:
                    pix = (*pix_data)>>5;
                    break;
                case 3:
                    pix = (*pix_data)>>4;
                    break;
                case 4:
                    pix = (*pix_data)>>3;
                    break;
                case 5:
                    pix = (*pix_data)>>2;
                    break;
                case 6:
                    pix = (*pix_data)>>1;
                    break;
                case 7:
                    pix = (*pix_data);
                    pix_data++;
                    break;
                    
                default:
                    break;
            }
            pix = map[pix&0x01];

            if(pix != 255)
            {
                drawing = TRUE;
                if(odd_pixel_out)
                {
                    *lb |= pix;
                    lb++;
                }
                else
                {
                    *lb = pix << 4;
                }
                w++;
            }
            else /* hit a transparent pixel */
            {
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
                        w = 0;
                    }
                    lb = line_buf;
                }
            }
            odd_pixel_out = !odd_pixel_out;
        }
        if(w != 0)
        {
            (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
        }
    }
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawIndirectBitmap4To16Colour
 * Description:     Maps a 2 bit (4 Colour) bitmap to a 4 bit (16 Colour) image on the OSD
 *                  using the Colour mapping data. The function will not work with compressed
 *                  bitmaps and an error is returned if this is the case. Every 2 bits of
 *                  the bitmap are mapped to a 4 bit colour in the colour map data, and
 *                  these 4 bits are added to the line buffer. If the pixel is transparent
 *                  (i.e colour map value is 255) then whatever data has so far been written
 *                  to the line buffer is displayed on the OSD. The line buffer is then
 *                  reset and the procedure starts again from the next bit.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      map         : colour map for bitmap
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawIndirectBitmap4To16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    BOOLEAN odd_pixel_out;
    USHORT pix_in;
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    TAG hw_area;
    volatile UBYTE tmp;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *lb = 0;
        w = 0;
        odd_pixel_out = x&1;
        pix_in = 0;
        for(xx = x; xx < x+bm->width; xx++)
        {
            switch((pix_in++)%4)
            {
                case 0:
                    pix = (*pix_data)>>6;
                    break;
                case 1:
                    pix = (*pix_data)>>4;
                    break;
                case 2:
                    pix = (*pix_data)>>2;
                    break;
                case 3:
                    pix = (*pix_data);
                    pix_data++;
                    break;
                    
                default:
                    break;
            }
            pix = map[pix&0x03];

            if(pix != 255)
            {
                drawing = TRUE;
                if(odd_pixel_out)
                {
                /* This causes transparency problems on boundaries MErtl March 98
                    *lb |= pix;
                 */
                    tmp = (*lb & 0xF0);
                    *lb = tmp | pix;
                    lb++;
                }
                else
                {
                /* This causes transparency problems on boundaries MErtl March 98
                    *lb = pix << 4;
                */
                    tmp = (*lb & 0x0F);
                    *lb = tmp | (pix<<4);
                }
                w++;
            }
            else /* hit a transparent pixel */
            {
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
                        w = 0;
                    }
                    lb = line_buf;
                }
            }
            odd_pixel_out = !odd_pixel_out;
        }
        if(w != 0)
        {
            (void) HDIDrawOSDRow(hw_area, (USHORT)(xx-w), (USHORT)(yy+y), line_buf, w);
        }
    }
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawIndirectBitmap16Colour
 * Description:     Draws a 4 bit  indirect bitmap to the OSD one scan line at a time (via
 *                  an HDI routine). The function will not work with compressed bitmaps and
 *                  an error is returned if this is the case.The bitmap data is added to the
 *                  line buffer one nibble (i.e. 1 pixel) at a time, using the 'map' data to
 *                  map to the required colour. If the pixel is transparent (i.e colour map
 *                  value is 255) then whatever data has so far been written to the line buffer
 *                  is displayed on the OSD. The line buffer is then reset and the procedure
 *                  starts again from the next nibble.
 *                  N.B. Use of the 'Scale' parameter has not been implemented.
 *
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      map         : colour map for bitmap
 *      scale       : scale at which to draw bitmap
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawIndirectBitmap16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, x_scale, y_scale, s, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    BOOLEAN odd_pixel_in, odd_pixel_out;
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    TAG hw_area;

    if(GetAreaHardwareTag(area, &hw_area) != OK) return(ERROR);

    if(bm->compression != BMP_CMPR_NONE) return(ERROR);

    if((scale == SF_2_1) || (scale == SF_2_2))
    {
        x_scale = 2;
    }
    else
    {
        x_scale = 1;
    }

    if((scale == SF_1_2) || (scale == SF_2_2))
    {
        y_scale = 2;
    }
    else
    {
        y_scale = 1;
    }


    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < (bm->height*y_scale); yy+=y_scale)
    {
        lb = line_buf;
        *lb = 0;
        w = 0;
        odd_pixel_out = x&1;
        odd_pixel_in = 0;
        for(xx = 0; xx < (bm->width*x_scale); xx+=x_scale)
        {
            if(odd_pixel_in)
            {
                pix = (*pix_data) & 0x0F;
                pix_data++;
                odd_pixel_in = FALSE;
            }
            else
            {
                pix = (*pix_data)>>4;
                odd_pixel_in = TRUE;
            }
            pix = map[pix];

            if(pix != 255)
            {
                drawing = TRUE;
                s = x_scale;
                while(s)
                {
                    if(odd_pixel_out)
                    {
                        *lb |= pix;
                        lb++;
                    }
                    else
                    {
                        *lb = pix << 4;
                    }
                    odd_pixel_out = !odd_pixel_out;
                    s--;
                }
                w+=x_scale;
            }
            else /* hit a transparent pixel */
            {
                if(x_scale & 1)
                {
                    odd_pixel_out = !odd_pixel_out;
                }
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    DrawMultiRow(hw_area, (USHORT)(x+xx-w), (USHORT)(yy+y), w, y_scale, line_buf);
                    w = 0;
                    lb = line_buf;
                    *lb = 0;
                }
            }
        }
        if(w != 0)
        {
            /*
             * CQ900257:An Extra line is displayed from the sides of the bitmap.
             */
            drawing = FALSE;
		
            DrawMultiRow(hw_area, (USHORT)(x+xx-w), (USHORT)(yy+y), w, y_scale, line_buf);
        }
    }
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawIndirectBitmap2To16ColourRL1(TAG hw_area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE pix;
    const UBYTE *pix_data;
    BOOLEAN odd_pixel_out;
    USHORT pix_in;
    UBYTE rl = 0;
    BOOLEAN drawing;  /* switches at boundaries of transparent */

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    for(yy = 0; yy < bm->height; yy++)
    {
        lb = line_buf;
        *lb = 0;
        w = 0;
        odd_pixel_out = x&1;
        pix_in = 0;
        xx = 0;
        while(xx < bm->width)
        {
            switch(pix_in)
            {
                case 0:
                    rl = (*pix_data) >> 3;
                    if((*pix_data) & 0x04)
                    {
                        pix = 1;
                    }
                    else
                    {
                        pix = 0;
                    }
                    pix_in = 2;
                    break;
                case 2:
                    rl = (*pix_data) & 0x03;
                    pix_data++;
                    rl = (rl<<3) | ((*pix_data)>>5);
                    if((*pix_data) & 0x10)
                    {
                        pix = 1;
                    }
                    else
                    {
                        pix = 0;
                    }
                    pix_in = 4;
                    break;
                case 4:
                    rl = (*pix_data) & 0x0F;
                    pix_data++;
                    rl = (rl<<1) | ((*pix_data)>>7);
                    if((*pix_data) & 0x40)
                    {
                        pix = 1;
                    }
                    else
                    {
                        pix = 0;
                    }
                    pix_in = 6;
                    break;
                case 6:
                    rl = ((*pix_data)>>1) & 0x1F;
                    if((*pix_data) & 0x01)
                    {
                        pix = 1;
                    }
                    else
                    {
                        pix = 0;
                    }
                    pix_data++;
                    pix_in = 0;
                    break;
                    
                default:
                    break;
            }
            pix = map[pix];
            if(rl == 0) rl = 32;

            if(pix != 255)
            {
                drawing = TRUE;
                xx += rl;
                w  += rl;
                while(rl)
                {
                    if(odd_pixel_out)
                    {
                        *lb |= pix;
                        lb++;
                        odd_pixel_out = FALSE;
                    }
                    else
                    {
                        *lb = pix << 4;
                        odd_pixel_out = TRUE;
                    }
                    rl--;
                }
            }
            else /* hit a transparent pixel run */
            {
                if(drawing) /* were drawing until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        (void) HDIDrawOSDRow(hw_area, (USHORT)(x+xx-w), (USHORT)(yy+y), line_buf, w);
                        w = 0;
                    }
                    lb = line_buf;
                }
                if(rl & 1)
                {
                    odd_pixel_out = !odd_pixel_out;
                }
                xx += rl;
            }
        }
        if(w != 0)
        {
            (void) HDIDrawOSDRow(hw_area, (USHORT)(x+xx-w), (USHORT)(yy+y), line_buf, w);
        }
        if(pix_in) pix_data++;
    }
    ReleaseLineBuf();
    return(OK);
}

/* 256 Colour Support */
#ifdef TWOFIVESIX_COLOURS_USED
/***********************************************************************************************
 *
 * Function Name:   DrawGuiBitmap
 *
 * Description:     Maps a 1,2,4,8 bit bitmap (2,4,16,256 colour) to a 1,2,8 bit (2,4,256 Colour) image on the OSD
 *                  using the Colour mapping data. 
 *                  If the pixel is transparent   (i.e colour map value is 255) 
 *                  then whatever data has so far been written to the line buffer is displayed on the OSD. 
 *                    If with_bg is set, the the border object defined within tag is put into the
 *                   line_buf, the bitmap pixels are then added to the line_buf and only then one whole
 *                   line of object width is drawn.
 *                     If with_bg is NOT set, line_buf is filled with bitmap pixels up to the next
 *                   transparent pixel at which point the partial line is drawn, and line_buf is
 *                   reset for the next run of pixels on that line.
 *
 * Parameters:
 *      area        : TAG for OSD area
 *      x,y         : pixel co-ordinates at which to display bitmap
 *      bm          : pointer to the bitmap to be drawn
 *      map         : colour map for bitmap, pass in NULL for a direct bitmap 
 *      scale       : scale at which to draw bitmap
        tag         : obj tag
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 *
 **********************************************************************************************/

STATUS DrawGuiBitmap(BPP bm_bpp, TAG area,  USHORT x, USHORT y,  
                        const BITMAP *bm, const UBYTE *map,  enum SF scale,
                        DRAW_OBJECT *draw)
{
    USHORT xx, yy, w;
    UBYTE *lb;
    UBYTE masked_lb;
    const UBYTE *pix_data;
    const UBYTE *repeat_pix_data; /* saved pointer to pixel data for y-scaled drawing */
    BOOLEAN drawing;  /* switches at boundaries of transparent */
    USHORT x_scale, y_scale;
    USHORT x_loop, y_scale_loop;
    BOOLEAN compression_RL1 = FALSE;
    BOOLEAN odd_pixel_out;
    STATUS (*ExtractFn) ( USHORT length, const UBYTE **, UBYTE *);

    if((bm->compression == BMP_CMPR_RL1) && (bm_bpp == BPP1))
    {
      compression_RL1 = TRUE;  /* ok to decode RL1 bitmaps */
    }
    else if(bm->compression != BMP_CMPR_NONE)
    {
        return(ERROR);
    }

    if((scale == SF_2_1) || (scale == SF_2_2))
    {
        x_scale = 2;
    }
    else
    {
        x_scale = 1;
    }

    if((scale == SF_1_2) || (scale == SF_2_2))
    {
        y_scale = 2;
    }
    else
    {
        y_scale = 1;
    }

    /* ??? */
    switch (bm_bpp)
    {
    case BPP1:
       if (compression_RL1 == TRUE)
       {
         ExtractFn = Extract1BitCompressedLineFromData;
       }
       else
       {
         ExtractFn = Extract1BitLineFromData;
       }
       break;

    case BPP2:
       ExtractFn = Extract2BitLineFromData;
       break;

    case BPP4:
       ExtractFn = Extract4BitLineFromData;
       break;

    case BPP8:
       ExtractFn = Extract8BitLineFromData;
       break;

    default:
       return(ERROR);
       break;
    }

    AccessLineBuf();

    pix_data = bm->data;
    drawing = FALSE;

    y_scale_loop = y_scale;


    for(yy = 0; yy < bm->height * y_scale; yy++)
    {

        repeat_pix_data = pix_data; /* In case a y scale is used with drawing border */

        lb = line_buf;
        w = 0;
        xx = 0;

        (*ExtractFn)(bm->width, &pix_data, &pixel_buffer[0]);

        while (xx < bm->width)
        {
            odd_pixel_out = (x + (x_scale * xx)) & 1;

            if (map != NULL)
            {
              pixel_buffer[xx] = map[pixel_buffer[xx]]; /* Convert the pixel for indirect bitmaps */
            }

            if(pixel_buffer[xx] != 255)
            {
               drawing = TRUE;
               for (x_loop = 0; x_loop < x_scale; x_loop++)
               {
                  if (draw->area_bpp == BPP4)
                  {
                     if(odd_pixel_out)
                     {
                        masked_lb = *lb & 0xF0;
                        *lb = masked_lb | pixel_buffer[xx];
                        lb++;
                     }
                     else /* not odd pixel out */
                     {
                        masked_lb = *lb & 0x0F;
                        *lb = masked_lb | (pixel_buffer[xx] << 4);
                     }
                     odd_pixel_out = !odd_pixel_out;
                  }
                  else /* area_bpp == BPP8 */
                  {
                     *lb = pixel_buffer[xx];
                     lb++;
                  }
               }
               w += x_scale;
            }
            else /* hit a transparent pixel */
            {
                if(drawing) /* were drawing bitmap without border until now */
                {
                    drawing = FALSE;
                    if(w != 0)
                    {
                        HDIDrawOSDRow(draw->hw_area_tag, (USHORT)(x + (xx*x_scale) -w), (USHORT)(yy+y), line_buf, w);
                        if (y_scale == 2)
                        {
                           HDIDrawOSDRow(draw->hw_area_tag, (USHORT)(x + (xx*x_scale) -w), (USHORT)(yy+y+1), line_buf, w);
                        }
                        w = 0;
                    }
                    lb = line_buf;
                }
            }
            xx++; /* if there is a run length then several pixels are drawn */
       }

      if(w != 0) /* draw a run of non transparent pixels */
      {
         HDIDrawOSDRow(draw->hw_area_tag, (USHORT)(x + (xx*x_scale) -w), (USHORT)(yy+y), line_buf, w);
         if (y_scale == 2)
         {
            HDIDrawOSDRow(draw->hw_area_tag, (USHORT)(x + (xx*x_scale) -w), (USHORT)(yy+y+1), line_buf, w);
         }
      }
      yy+= (y_scale-1); /* yy must move faster than 1 in for loop since multi lines are drawn */
    }
    ReleaseLineBuf();
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   ExtractLineFromData
 *
 * Description:     Get a pixel from the bitmap data passed in. p_pix_data is incremented when
                    necessary. 
 *
 * Parameters:
 *                  bm_bpp              - bits per pixel of bitmap
                    compression_RL1     - TRUE if it's a compressed 1 bit bitmap
                    p_pix_data          - pointer to the pixel data pointer (updated)
                    p_pix_in            - pointer to the pixel count        (updated)
                    p_rl                - pointer to the run length         (updated)
                    p_pix               - pointer to the returned pixel
 * Changes:
 * Returns:
 *      status      : OK
 *
 *
 **********************************************************************************************/

static STATUS Extract8BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   while (length--)
   {
      *p_pix = **p_pix_data;
      (*p_pix_data)++;
      p_pix++;
   }
   return(OK);
}

static STATUS Extract4BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   UBYTE *pix_data = (UBYTE *) *p_pix_data;
   USHORT pix_in = 0; 

   while (length--)
   {
      if (pix_in == 0)
      {
         *p_pix = (*pix_data)>>4;
         pix_in=1;
      }
      else
      {
         pix_in=0;
         *p_pix = (*pix_data);
         pix_data++;
      }

      *p_pix &= 0x0F;
      p_pix++;
   }

   if (pix_in)
   {
      pix_data++;
   }
   *p_pix_data = pix_data;

   return (OK);
}

static UBYTE shift_table_2_bit [4] = {6, 4, 2, 0};
static STATUS Extract2BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   UBYTE *pix_data = (UBYTE *) *p_pix_data;
   USHORT pix_in = 0; 

   while (length--)
   {
      *p_pix = (*pix_data)>>shift_table_2_bit[pix_in];
      pix_in++;

      if (pix_in == 4)
      {
         pix_in=0;
         pix_data++;
      }

      *p_pix &= 0x03;
      p_pix++;
   }

   if (pix_in)
   {
         pix_data++;
   }
   *p_pix_data = pix_data;

   return (OK);
}

static UBYTE shift_table_1_bit [8] = {7, 6, 5, 4, 3, 2, 1, 0};
static STATUS Extract1BitLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   UBYTE *pix_data = (UBYTE *) *p_pix_data;
   USHORT pix_in = 0; 

   while (length--)
   {
      *p_pix = (*pix_data)>>shift_table_1_bit[pix_in];
      pix_in++;

      if (pix_in == 8)
      {
         pix_in=0;
         pix_data++;
      }

      *p_pix &= 0x01;
      p_pix++;
   }

   if (pix_in)
   {
      pix_data++;
   }
   *p_pix_data = pix_data;

   return (OK);
}

static STATUS Extract1BitCompressedLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   UBYTE *pix_data = (UBYTE *) *p_pix_data;
   USHORT pix_in = 0; 
   UBYTE  rl;
   USHORT current_length=0;
   UBYTE pix;

   while (current_length != length)
   {
      switch(pix_in)
      {
      case 0:
         rl = (*pix_data) >> 3;
         if((*pix_data) & 0x04)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 2;
         break;
      case 2:
         rl = (*pix_data) & 0x03;
         pix_data++;
         rl = (rl<<3) | ((*pix_data)>>5);
         if((*pix_data) & 0x10)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 4;
         break;
      case 4:
         rl = (*pix_data) & 0x0F;
         pix_data++;
         rl = (rl<<1) | ((*pix_data)>>7);
         if((*pix_data) & 0x40)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 6;
         break;
      case 6:
         rl = ((*pix_data)>>1) & 0x1F;
         if((*pix_data) & 0x01)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_data++;
         pix_in = 0;
         break;
               
      default:
         break;
      }
      if(rl == 0) rl = 32;
      current_length += rl;
      while (rl--)
      {
         *p_pix = pix;
         p_pix++;
      }
   }

   /* Update the changed variables */
   if (pix_in)
   {
      pix_data++;
   }
   *p_pix_data = pix_data;

   return (OK);
}
#endif /* TWOFIVESIX_COLOURS_USED */ 


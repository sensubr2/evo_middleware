/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id$

*************************************************************************** */

#include <string.h>

#include "type.h"

#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "softwarerender.h"
#include "genutil.h"
#include "inline.h" /* defines how the keyword 'inline' should be treated */
#include "cdi.h"

/*********************************************************************************************/
static void adjustAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data ,uint32_t color, int32_t stride);
static void adjustAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data ,uint32_t color, int32_t stride);
static void fillColorUsingAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride);
static void fillColorUsingAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride);
static void swRenderBlendARGBToARGBPremult( uint32_t *dest, uint32_t pixLength, void *data, int32_t stride);
static inline void swRenderAxxx32FillLine(uint32_t *dest, uint32_t width, uint32_t color);
static inline void swRenderxxxx16FillLine(uint16_t *dest, uint32_t width, uint16_t color);
static inline void swRenderAxxx32ShadeLine(uint32_t *dest, uint32_t width, uint8_t a, uint8_t sr, uint8_t sg, uint8_t sb);
static inline void swRenderAxxx16ShadeLine(uint16_t *dest, uint32_t width, uint8_t a, uint8_t sr, uint8_t sg, uint8_t sb);
static void writeLineUsingAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride);
static void writeLineUsingAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride);
static void swRenderAxxx32HorizontalLineMultiple(uint32_t *src , uint32_t *dest, uint32_t srcWidth, uint32_t dstWidth);
static int32_t validateScaledOperationParams(int32_t srcWidth, int32_t srcHeight,int32_t dstWidth, int32_t dstHeight);

static int32_t blitCopyMultipleCompleteArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,uint8_t globalAlpha, int8_t Opmode, int32_t blitParams);
/*****************************************************************************************************/
static uint32_t adjustARGB(uint32_t argb, uint32_t amount)
{
    int a = (argb >> 24) & 0xff;
    int r = (argb >> 16) & 0xff;
    int g = (argb >> 8) & 0xff;
    int b = argb & 0xff;
    r = r * amount / 65535;
    g = g * amount / 65535;
    b = b * amount / 65535;
    if(amount < 255)
    {
        a += (255 - amount) * (255 - a) / 255;
    }
    else if(amount > 255)
    {
        a += (255 - 255 * 255 / amount) * (255 - a) / 255;
    }
    if(r > 255)
        r = 255;
    if(g > 255)
        g = 255;
    if(b > 255)
        b = 255;
    return (a << 24) | (r << 16) | (g << 8) | b;
}

static uint32_t adjustARGBPremult(uint32_t argb, uint32_t amount)
{
    uint32_t a_delta=0;
    uint32_t ap =0;
    uint32_t rp = 0;
    uint32_t gp =0;
    uint32_t bp =0;

    ap = (argb >> 24) & 0xff;
    rp = (argb >> 16) & 0xff;
    gp = (argb >> 8) & 0xff;
    bp = argb & 0xff;
    if(amount < 0xFF)
    {
        a_delta = (0xFF - amount) * (0xFF - ap) / 0xFF;
    }
    else if(amount > 0xFF)
    {
        a_delta= (0xFF - 0xFF * 0xFF / amount) * (0xFF - ap) / 0xFF;
    }
    rp = (( rp * amount ) + ( rp * amount * a_delta /ap ) + 65536) >> 16;/* 65536 is added to avoid the divide operation by (2^16 -1). So by adding we can use shift operation*/
    gp = (( gp * amount ) + (( gp * amount * a_delta /ap )) + 65536) >> 16;
    bp = (( bp * amount ) + (( bp * amount * a_delta /ap )) + 65536) >> 16;
    if(rp > 0xFF)
        rp = 0xFF;
    if(gp > 0xFF)
        gp = 0xFF;
    if(bp > 0xFF)
        bp = 0xFF;
    return (shiftLeft24Bits[ ap ] | shiftLeft16Bits[ rp ] | shiftLeft8Bits[ gp ] | bp);
}

static uint32_t adjustAYUV(uint32_t ayuv, uint32_t amount)
{
    int a = (ayuv >> 24) & 0xff;
    int y = (ayuv >> 16) & 0xff;
    int u = (ayuv >> 8) & 0xff;
    int v = ayuv & 0xff;
    y = y * amount / 255;
    if(amount < 255)
    {
        a += (255 - amount) * (255 - a) / 255;
    }
    else if(amount > 255)
    {
        a += (255 - 255 * 255 / amount) * (255 - a) / 255;
    }
    if(y > 255)
        y = 255;
    return (a << 24) | (y << 16) | (u << 8) | v;
}

/*** CLUT8 ***/

int32_t daVinci2D_clut8_writeline(uint8_t *dest, uint32_t len, void *data,
                                  int32_t mode, uint32_t color, int32_t stride)
{
    int32_t     rc = ERR_DAVINCI_OK;
    uint8_t     *source = (uint8_t*)data;
    DBG((CVR_API, MOD_DV3, "daVinci2D_clut8_writeline"));
    if (mode == WRITEIMAGELINEMODE_COPY)
    {
        if(stride == 1 || stride == -1)
        {
            if(stride < 0)
                dest -= len - 1;
            memmove(dest, source, len);
        }
        else
        {
            while(len-- > 0)
            {
                *dest = *source;
                dest += stride;
                source++;
            }
        }
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP || mode == WRITEIMAGELINEMODE_TRANSP_BLEND )
    {
        while(len-- > 0)
        {
            if (source[0])
                dest[0] = source[0];
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] != 0)
                *dest = color;
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] != 0)
                *dest = source[0];
            else
                *dest = color;
            dest += stride;
            source++;
        }
    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {

        while (len-- > 0)
        {
             register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
             s_alpha =  *source;
             if (s_alpha == 0)/* Source alpha = 0 */
             {
                source++;
             }
            else if ( s_alpha == 0xff) /* Source alpha > 0 */
            {
                /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
                *dest = color;
                source++;
            }
            else
            {
                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                da = (uint8_t)(*dest >> 24);
                dr  = (uint8_t)(*dest >> 16); /* Auto ending is used */
                dg  = (uint8_t)(*dest >> 8 );
                db  = (uint8_t)*dest;

                sr = (uint8_t)(color >> 16);
                sg = (uint8_t)(color >> 8 );
                sb = (uint8_t)color;
                sa =(uint8_t)(color >> 24);
                da =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
                dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
                dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
                db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);
                /* slap pixel values together */
                *dest = (da << 24) | (dr <<16) | (dg <<8 ) | db;
                source++;
             }
            dest += stride;
         }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else
    {
        rc = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_clut8_writeline - status:0x%0X", rc));
    return rc;
}

int32_t
daVinci2D_clut8_writeline8bpp(uint8_t *dest, uint32_t len, uint8_t *data,
                              uint8_t *translationTable, uint32_t *palette,
                              int32_t mode)
{
    uint8_t table[256];
    int32_t rc = ERR_DAVINCI_OK;

    if (palette != NULL)
    {
        int i, j;
        if (translationTable == NULL)
        {
            for (i = 0; i < 256; i++)
            {
                table[i] = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(palette[i]);
            }
        } else {
            for (i = 0; i < 256; i++)
            {
                j = translationTable[i];
                table[i] = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(palette[j]);
            }
        }
        translationTable = table;
        palette = NULL;
    }

    if (translationTable == NULL)
    {
        rc = daVinci2D_clut8_writeline(dest, len, data, mode, 0, 1);
    }
    else if(mode == WRITEIMAGELINEMODE_COPY)
    {
        while(len-- > 0)
        {
            *dest++ = translationTable[*data++];
        }
    }
    else if(mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while(len-- > 0)
        {
            uint8_t c = translationTable[*data];
            if (c != 0)
                *dest = c;
            dest++;
            data++;
        }
    }
    else
    {
        rc = ERR_DAVINCI_UNIMPLEMENTED;
    }
    return rc;
}

int32_t daVinci2D_clut8_fill(uint8_t *dest, int32_t stride,
                             uint32_t w, uint32_t h, uint32_t color)
{
    int32_t rc = 0;
    DBG((CVR_API, MOD_DV3, "daVinci2D_clut8_fill"));
    while(h-- > 0)
    {
        memset(dest, color, w);
        dest += stride;
    }
    DBG((CVR_API, MOD_DV3, "daVinci2D_clut8_fill - status:0x%0X", rc));
    return rc;
}

int32_t daVinci2D_clut8_adjust(uint8_t *data, int32_t w, uint32_t h,
                               uint32_t stride, uint32_t amount)
{
    uint8_t table[256];
    int i;
    for(i = 0; i < 256; i++)
    {
        uint32_t argb = daVinci2D_DriverHook_getColorFromIndex(i);
        argb = adjustARGB(argb, amount);
        table[i] = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(argb);
    }
    while(h-- > 0)
    {
        for(i = 0; i < w; i++)
        {
            data[i] = table[data[i]];
        }
        data += stride;
    }
    return ERR_DAVINCI_OK;
}

/* Balaguru - 1555ARGB */
int32_t daVinci2D_argb1555_writeline(uint16_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t *source = NULL;
    DBG((CVR_API, MOD_DV3, "daVinci2D_argb1555_writeline"));

    if(data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    source = (uint16_t*)data;

    if (mode == WRITEIMAGELINEMODE_COPY)
    {
          if(stride == 1)
          {
            memcpy(dest,source,len * 2);
          }
          else
          {
              while(len-- > 0)
              {
                  *dest = *source++;
                  dest += stride;
              }
          }
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP || mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
        while (len-- > 0)
        {
            if (source[0] & 0x8000)
                  *dest  = source[0];
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0x8000)
                  *dest  = replaceZeroColor;
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0x8000)
            {
                *dest = source[0];
            }
            else
            {
                *dest = replaceZeroColor;
            }
            source++;
            dest += stride;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {

        if (replaceZeroColor > 255)
        {
            replaceZeroColor = 255;
        }

        while (len-- > 0)
        {
            /* calculate transparent colour. R, G, B calculated separately */
            /* dest = (dest.(255-alpha) + new.alpha) / 255 */
            /* where alpha is the source pixel alpha added to the
               master blend value (not greater than 255) */
            /* the original (true) inter-plane alpha values on the
               plane are not touched */
            /* replaceZeroColor is the master blend ratio - 255 = max
               blend, 0 = completely transparent */
            int r, g, b, sr, sg, sb, da, sa;
            int alpha, inv_alpha, ida;

            alpha = ((*source >> 15) & 0x01)? 255:0;            /* Balaguru - FIX ME????*/
            alpha -= (255 - replaceZeroColor);
              if(alpha > 0 )                                                    /* Balaguru - FIX ME????*/
                    alpha = 255;
                else
                    alpha = 0;

            if (alpha > 0)
            {
                /* only do calculation if alpha level > 0 (otherwise
                   source completely invisible) */
                inv_alpha = 255 - alpha;

                /* is destination pixel already completely transparent? */
                da = (*dest >> 15) & 0x01;
                if (da > 0)
                {
                    /* ..if not then we must do a blend - so pull out
                       R G B components */
                    r  = (*dest >> 10) & 0x1f;
                    g  = (*dest >> 5 ) & 0x1f;
                    b  = (*dest ) & 0x1f;

                    sr = (*source >> 10) & 0x1f;
                    sg = (*source >> 5 ) & 0x1f;
                    sb = (*source ) & 0x1f;

                    /* perform calculation */
                    /* need to divide by 255, but we also need to
                       shift to correct pos and mask off */
                    sa = da + alpha * (255 - da) / 255;
                    da = inv_alpha * da / 255;
                    ida = 255 - da;
                    r  = (r * da + sr * ida) / 255;
                    g  = (g * da + sg * ida) / 255;
                    b  = (b * da + sb * ida) / 255;

                    /* slap pixel values together */
                    *dest = (sa << 15) | (r << 10) | (g << 5) | b;
                }
                else
                {
                    /* ..if pixel is already completely transparent
                       then use the supplied pixel colours directly
                       but use alpha value minus the master blend
                       ratio to match transparency with blended
                       areas */
                    sa = alpha << 15;
                    r  = *source & 0x7fff;

                    *dest = sa | r;
                }
            }
             dest += stride;
            source ++;
        }
    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {
        uint8_t *source8Bit = NULL;
        source8Bit = (uint8_t*)data;
        while (len-- > 0)
        {
             register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
             s_alpha =  *source8Bit;
             if (s_alpha == 0)/* Source alpha = 0 */
             {
                source8Bit++;
             }
            else if( s_alpha == 0xff)/* Source alpha > 0 */
            {
                /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
                *dest = replaceZeroColor;
                source8Bit++;
            }
            else
            {
                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */

                da = (uint8_t)(*dest >> 24);
                dr  = (uint8_t)(*dest >> 16); /* Auto ending is used */
                dg  = (uint8_t)(*dest >> 8 );
                db  = (uint8_t)*dest;

                sr = (uint8_t)(replaceZeroColor >> 16);
                sg = (uint8_t)(replaceZeroColor >> 8 );
                sb = (uint8_t)replaceZeroColor;
                sa =(uint8_t)(replaceZeroColor >> 24);
                da =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
                dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
                dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
                db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);

                /* slap pixel values together */
                *dest = (da << 24) | (dr <<16) | (dg <<8 ) | db;
                source8Bit++;
             }
            dest += stride;
         }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: WRITEIMAGELINEMODE_ (%d) is not supported on this canvas\n", mode));
        rc = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_argb1555_writeline - status:0x%0X", rc));
    return rc;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
int32_t swRenderXXXA4444BufferWriteline (uint16_t *dest, uint16_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor, int32_t stride)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    uint16_t *source = data;
    uint16_t *bufferedsource = NULL;
    if (dest != NULL && data != NULL)
    {
        if ((dest - source) < len)
        {
            if (dest == source)
                return ERR_DAVINCI_OK;
            daVinciHEAP_getScratchSpace((void **)&bufferedsource, NULL);
            memcpy(bufferedsource, source, len * BYTES_PER_PIXEL_ABGR4444);
            source = bufferedsource;
        }
        rc = swRenderXXXA4444Writeline(dest, len, source, mode, replaceZeroColor, stride);
    }
    return rc;
}
#endif
/*
    We need to take care, while copying from left-to-right.
    If the source and destnation are of same type(Dynamic canvas)  and
    source and destination areas are intersecting.
*/
int32_t swRenderAxxx4444BufferWriteline (uint16_t *dest, uint16_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    uint16_t *source = data;
    uint16_t *bufferedsource = NULL;

    /*if(abs(dest-data)<=len) */
    if(dest != NULL && data != NULL)
    {
        if((dest - source)< len)
        {
            if(dest == data)
                return OK;
            daVinciHEAP_getScratchSpace((void **)&bufferedsource, NULL);
            memcpy(bufferedsource, source, len * BYTES_PER_PIXEL_ABGR4444);
            source = bufferedsource;
        }

        rc = swRenderAxxx4444Writeline (dest, len, source, mode, replaceZeroColor, stride);
    }

    return rc;

}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
int32_t swRenderXXXA4444Writeline(uint16_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor, int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t *source = NULL;
    
    DBG((CVR_API, MOD_DV3, "swRenderXXXA4444Writeline\n"));

    if (data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    source = (uint16_t*)data;
    if (mode == WRITEIMAGELINEMODE_COPY)
    {
        if (stride == 1)
        {
            memcpy(dest, source, len * 2);
        }
        else
        {
            while(len-- > 0)
            {
                *dest = *source++;
                dest += stride;
            }
        }
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while (len-- > 0)
        {
            if (source[0] & 0x000F)
            {
                *dest  = source[0];
            }    
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0x000F)
                  *dest  = replaceZeroColor;
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0x000F)
            {
                *dest = source[0];
            }
            else
            {
                *dest = replaceZeroColor;
            }
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
        register uint8_t sr, sg, sb, db, dg, dr, srcAlpha, da, sa, ida;   /* This algo doesnt work, if you make these variables bigger than this */
        sr = sg = sb = db = dg = dr = srcAlpha = da = sa = ida = 0;
        while (len-- > 0)
        {
            srcAlpha = (uint8_t)(*source & 0x000F);  
            if (srcAlpha == 0)
            {
                source++;
            }
            else if (srcAlpha == 0xf)
            {
                *dest = *source++;
            }
            else
            {
                da = (uint8_t)(*dest & 0x000F);
                if (da == 0)
                {
                    *dest = *source++;
                }
                else
                {
                    dr = (uint8_t)(*dest >> 12) & 0X000F; /* Auto ending is used */
                    dg = (uint8_t)(*dest >> 8) & 0X000F;
                    db = (uint8_t)(*dest >> 4) & 0X000F;
                    sr = (uint8_t)(*source >> 12) & 0X000F;
                    sg = (uint8_t)(*source >> 8) & 0X000F;
                    sb = (uint8_t)(*source >> 4) & 0X000F;
                    source++;
                    sa = (uint8_t)(da + srcAlpha * (15 - da) / 15) ; /* sa is the alpha value of the resultant pixel */
                    da = (uint8_t)(da * (15 - srcAlpha) / 15);  /* destinatin alpha X weightage */
                    ida = 15 - da;
                    db = (uint8_t)((db * da + sb * ida + 15) >> 4) ;
                    dg = (uint8_t)((dg * da + sg * ida + 15) >> 4) ;
                    dr = (uint8_t)((dr * da + sr * ida + 15) >> 4) ;
                    *dest = (dr << 12) | (dg <<8) | (db << 4) | sa;
                }
            }
            dest += stride;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_ADJUST_ALPHA) 
    {
        uint8_t alphaWeight = 0;
        register uint8_t sr = 0, sg = 0, sb = 0, db = 0, dg = 0, dr = 0, srcAlpha = 0, da = 0, sa = 0, ida = 0; /* This algo doesnt give performance, if you make these variables bigger than this */		
   
        alphaWeight = (uint8_t)(replaceZeroColor);

        if (alphaWeight != 0)
        {
            while (len-- > 0)
            {
                srcAlpha = (uint8_t)(*source & 0x000F);
                if (srcAlpha == 0) /* quick & easy */
                {
                    source++;
                }  
                else
                {
                    srcAlpha = srcAlpha * (alphaWeight) / 0xff;      /* Calculate source value after global alpha */
                    da = (uint8_t)(*dest & 0x000F);
                    if (da == 0) /* quick & easy */
                    {
                        *dest = (*source & 0XFFF0) | srcAlpha;
                        source++;     /* Copy the result to destination - no need to blend */
                    }
                    else
                    {
                        dr = (uint8_t)(*dest >> 12) & 0X000F;
                        dg = (uint8_t)(*dest >> 8) & 0X000F;
                        db = (uint8_t)(*dest >> 4) & 0X000F;
                        sr = (uint8_t)(*source >> 12) & 0X000F;
                        sg = (uint8_t)(*source >> 8) & 0X000F;
                        sb = (uint8_t)(*source >> 4) & 0X000F;
                        source++;
                        sa = (uint8_t)(da + srcAlpha * (15 - da) / 15); /* sa is the alpha value of the resultant pixel */
                        da = (uint8_t)(da * (15 - srcAlpha) / 15);  /* destinatin alpha X weightage */
                        ida = 15 - da;
                        dr  = (uint8_t)((dr * da + sr * ida + 15) >> 4); 
                        dg  = (uint8_t)((dg * da + sg * ida + 15) >> 4);
                        db  = (uint8_t)((db * da + sb * ida + 15) >> 4); 
                        *dest = (dr << 12) | (dg << 8) | (db << 4 ) | sa;
                    }
                }    
                dest += stride;
            }
        }
    }
    else if (mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
    {
        uint8_t *source8Bit = (uint8_t*)data;
        register uint8_t sr, sg, sb, db, dg, dr, srcAlpha, da, sa; 
        sr = sg = sb = db = dg = dr = srcAlpha = da = sa = 0; 
        while (len-- > 0)
        {
            srcAlpha = *source8Bit;
            if (srcAlpha == 0)/* Source alpha = 0 */
            {
                source8Bit++;
            }
            else if( srcAlpha == 0xff) /* Source alpha > 0 */
            {
                *dest = replaceZeroColor;
                source8Bit++;
            }
            else
            {
                da = (uint8_t)(*dest & 0X000F);
                dr = (uint8_t)(*dest >> 12); /* Auto ending is used */
                dg = (uint8_t)(*dest >> 8);
                db = (uint8_t)(*dest >> 4);
                sr = (uint8_t)(replaceZeroColor >> 16);
                sg = (uint8_t)(replaceZeroColor >> 8);
                sb = (uint8_t)replaceZeroColor;
                sa = (uint8_t)(replaceZeroColor >> 24);
                da = (uint8_t)(((255 - srcAlpha) * da + sa * srcAlpha) / 255);
                dr = (uint8_t)((dr * (255 - srcAlpha) + sr * srcAlpha) / 255);
                dg = (uint8_t)((dg * (255 - srcAlpha) + sg * srcAlpha) / 255);
                db = (uint8_t)((db * (255 - srcAlpha) + sb * srcAlpha) / 255);
                *dest = da | (dr << 12) | (dg << 8) | (db << 4);
                source8Bit++;
            }
            dest += stride;
        }
    }
    else
    {
        DBG((CVR_FRQ, MOD_DV3, "CRASH&BURN: WRITEIMAGELINEMODE_ (%d) is not supported on this canvas\n", mode));
        rc = ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_API, MOD_DV3, "swRenderAxxx4444Writeline - status:0x%0X", rc));
    return rc;
}   
#endif

int32_t swRenderAxxx4444Writeline(uint16_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t *source = NULL;
    uint8_t *source8Bit = NULL;
    DBG((CVR_API, MOD_DV3, "swRenderAxxx4444Writeline"));

    if(data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    source = (uint16_t*)data;

    if (mode == WRITEIMAGELINEMODE_COPY)
    {
          if(stride == 1)
          {
            memcpy(dest,source,len * 2);
          }
          else
          {
              while(len-- > 0)
              {
                  *dest = *source++;
                  dest += stride;
              }
          }
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while (len-- > 0)
        {
            if (source[0] & 0xF000)
                  *dest  = source[0];
            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0xF000)
                  *dest  = replaceZeroColor;

            dest += stride;
            source++;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0xF000)
            {
                *dest = source[0];
            }
            else
            {
                *dest = replaceZeroColor;
            }
            source++;
            dest += stride;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa, ida; /* This algo doesnt work, if you make these variables bigger than this */

        while (len-- > 0)
        {
            /* calculate transparent colour. R, G, B calculated separately
            dest = (dest.(255-alpha) + new.alpha) / 255
            where alpha is the source pixel alpha added to the  master blend value (not greater than 255)
            the original (true) inter-plane alpha values on the  plane are not touched */

            s_alpha = (uint8_t)(*source >> 12); /* & 0xf is not needed as s_alpha is uint8_t*/

            if (s_alpha == 0)
            {
                source++;
            }
            else if(s_alpha == 0xf) /* Source alpha > 0 */
            {
            /*  If source pixels is completely opaque just copy it to dest. No need to blend    */
                *dest = *source++;
            }
            else
            {
                da = (uint8_t)(*dest >> 12);
                if (0 == da)
                {
                    *dest = *source++;
                }
                else
                {
                    /* Source alpha is not Opaque */
                    /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                    db  = (uint8_t)(*dest >> 8) & 0X000F; /* Auto ending is used */
                    dg  = (uint8_t)(*dest >> 4 ) & 0X000F;
                    dr  = (uint8_t)*dest & 0X000F;

                    sb = (uint8_t)(*source >> 8) & 0X000F;
                    sg = (uint8_t)(*source >> 4 ) & 0X000F;
                    sr = (uint8_t)(*source++ ) & 0X000F;

                    sa = (uint8_t)(da + s_alpha * (15 - da ) / 15) ; /* sa is the alpha value of the resultant pixel */

                    da  = (uint8_t)(da * (15 - s_alpha)/ 15);  /* destinatin alpha X weightage */
                    ida = 15 - da;

                    db  = (uint8_t)((db * da + sb * ida +15) >> 4) ;
                    dg  = (uint8_t)((dg * da + sg * ida +15) >> 4) ;
                    dr  = (uint8_t)((dr * da + sr * ida +15) >> 4) ;
                    /* slap pixel values together */
                    *dest = (sa << 12) | (db <<8) | (dg <<4 ) | dr;
                }
            }
            dest += stride;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_ADJUST_ALPHA)
    {
        uint8_t alpha_weight;
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa, ida; /* This algo doesnt give performance, if you make these variables bigger than this */

        alpha_weight = (uint8_t)(replaceZeroColor) ;

        if(alpha_weight != 0)
        {
            while (len-- > 0)
            {

                s_alpha = (uint8_t)(*source >>12);

                if (s_alpha == 0) /* quick & easy */
                {
                    source++;
                }
                else
                {
                    s_alpha = s_alpha * (alpha_weight)/0xff;      /* Calculate source value after global alpha */
                    da = (uint8_t)(*dest >> 12);
                    if (da == 0) /* quick & easy */
                    {
                        *dest = (*source & 0X0FFF) | (s_alpha <<12);
                        source++;     /* Copy the result to destination - no need to blend */
                    }
                    else
                    {
                        db = (uint8_t)(*dest >> 8 ) & 0X000F;
                        dg = (uint8_t)(*dest >> 4 ) & 0X000F;
                        dr = (uint8_t)*dest  & 0X000F;

                        sb = (uint8_t)(*source >> 8) & 0X000F;
                        sg = (uint8_t)(*source >> 4) & 0X000F;
                        sr = (uint8_t)*source & 0X000F;
                        source++;

                        sa = (uint8_t)(da + s_alpha * (15 - da ) / 15); /* sa is the alpha value of the resultant pixel */

                        da = (uint8_t)(da * (15 - s_alpha)/ 15);  /* destinatin alpha X weightage */
                        ida = 15 - da;

                        dr  = (uint8_t)((dr * da + sr * ida +15) >> 4);
                        dg  = (uint8_t)((dg * da + sg * ida +15) >> 4);
                        db  = (uint8_t)((db * da + sb * ida +15) >> 4);
                        /* slap pixel values together */
                        *dest = (sa << 12) | (db <<8) | (dg <<4 ) | dr;
                    }
                }
                dest += stride;
            }
        }

    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {
         source8Bit = (uint8_t*)data;
        while (len-- > 0)
        {
             register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
             s_alpha =  *source8Bit;
             if (s_alpha == 0)/* Source alpha = 0 */
             {
                source8Bit++;
             }
            else if( s_alpha == 0xff) /* Source alpha > 0 */
            {
                /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
                 *dest = replaceZeroColor;
                source8Bit++;
            }
             else
             {
                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                da  = (uint8_t)(*dest >> 24);
                db  = (uint8_t)(*dest >> 16); /* Auto ending is used */
                dg  = (uint8_t)(*dest >> 8 );
                dr  = (uint8_t)*dest;

                sb = (uint8_t)(replaceZeroColor >> 16);
                sg = (uint8_t)(replaceZeroColor >> 8 );
                sr = (uint8_t)replaceZeroColor;
                sa =(uint8_t)(replaceZeroColor >> 24);
                da =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
                dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
                dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
                db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);

                /* slap pixel values together */
                *dest = (da << 24) | (db <<16) | (dg <<8 ) | dr;
                source8Bit++;
             }
             dest += stride;
         }

    }

    else
    {
        DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: WRITEIMAGELINEMODE_ (%d) is not supported on this canvas\n", mode));
        rc = ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_API, MOD_DV3, "swRenderAxxx4444Writeline - status:0x%0X", rc));
    return rc;

}

/*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
/*Added the Api to provide with the buffered Source for copy.*/
int32_t swRenderAxxx32BufferLine (uint32_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t Color,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    uint32_t *source = data;
    uint32_t *bufferedsource = NULL;

    if(dest != NULL && data != NULL)
    {
        if((dest - source)< len)
        {
            if(dest == data)
                return OK;
            daVinciHEAP_getScratchSpace((void **)&bufferedsource, NULL);
            memcpy(bufferedsource, source, len*4);
            source = bufferedsource;
        }
        rc = swRenderAxxx32Line (dest, len, source, mode, Color, stride);
    }
    return rc;
}

int32_t swRenderAxxx32PremultBufferLine (uint32_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t Color,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    uint32_t *source = data;
    uint32_t *bufferedsource = NULL;
    if(dest != NULL && data != NULL)
    {
        if((dest - source)< len)
        {
            if(dest == data)
                return OK;
            daVinciHEAP_getScratchSpace((void **)&bufferedsource, NULL);
            memcpy(bufferedsource, source,len*4);
            source = bufferedsource;
        }
    rc = swRenderAxxx32PremultLine (dest, len, source, mode, Color, stride);
    }
    return rc;
}

int32_t axxx32CanvasWriteline(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t length, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,int32_t stride)
{
    uint32_t *dest  = NULL;
    int32_t rc = ERR_DAVINCI_BADPARAM;
    canvas->driver->pfGetPointer(canvas, x, y, (void*)&dest, canvas);
    rc= swRenderAxxx32Line(dest, length, data, mode, replaceZeroColor, stride);
    canvas->driver->pfReleasePointer(canvas);
    return rc;
}

static inline void swRenderAxxx32FillLine(uint32_t *dest, uint32_t width, uint32_t color)
{
    while (width > 0)
    {
        *dest++ = color;
        width--;
    }
}

static inline void swRenderxxxx16FillLine(uint16_t *dest, uint32_t width, uint16_t color)
{
    while (width > 0)
    {
        *dest++ = color;
        width--;
    }
}

static inline void swRenderAxxx32ShadeLine(uint32_t *dest, uint32_t width, uint8_t a, uint8_t sr, uint8_t sg, uint8_t sb)
{
    if (a == 0)
        return;

    if (a == 0xFF)
    {
        swRenderAxxx32FillLine(dest, width, (shiftLeft24Bits[a] | shiftLeft16Bits[sr] | shiftLeft8Bits[sg] | sb ) );
        return;
    }

    while (width > 0)
    {
        register uint8_t da, db, dg, dr, sa, ida;

        da = (uint8_t)(*dest >> 24);
        dr = (uint8_t)(*dest >> 16);
        dg = (uint8_t)(*dest >> 8 );
        db = (uint8_t)*dest;

        sa = (uint8_t)(da + a * (255 - da ) / 255); /* sa is the alpha value of the resultant pixel */
        da = (uint8_t)(da * (255 - a) / 255);  /* destinatin alpha X weightage */
        ida = 255 - da;

        dr = (uint8_t)((dr * da + sr * ida + 256) >> 8);
        dg = (uint8_t)((dg * da + sg * ida + 256) >> 8);
        db = (uint8_t)((db * da + sb * ida + 256) >> 8);

        *dest++ = (shiftLeft24Bits[ sa ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg] | db );
        width--;
    }
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
static inline void swRenderXXXA4444ShadeLine(uint16_t *dest, uint32_t width, uint8_t a, uint8_t sr, uint8_t sg, uint8_t sb)
{
    if (a == 0)
        return;
    if (a == 0x0F)
    {
        swRenderxxxx16FillLine(dest, width, (sr << 12) | (sg << 8) | (sb << 4) | a);
        return;
    }
    while (width > 0)
    {
        register uint8_t da, db, dg, dr, sa, ida; 
        da = db = dg = dr = sa = ida = 0;
        dr = (uint8_t)((*dest >> 12) & 0x00F);
        dg = (uint8_t)((*dest >> 8) & 0x00F);
        db = (uint8_t)((*dest >> 4) & 0x00F);
        da = (uint8_t)(*dest & 0x0F);
        sa = (uint8_t)(da + a * (15 - da) / 15) ; /* sa is the alpha value of the resultant pixel */
        da  = (uint8_t)(da * (15 - a) / 15);  /* destinatin alpha X weightage */
        ida = 15 - da;
        dr  = (uint8_t)((dr * da + sr * ida) / 15) ; 
        dg  = (uint8_t)((dg * da + sg * ida) / 15) ;
        db  = (uint8_t)((db * da + sb * ida) / 15) ; 
        *dest++ = (((uint16_t)dr) << 12) | (dg << 8) | (db << 4) | sa;
        width--;
    }
}
#endif

static inline void swRenderAxxx16ShadeLine(uint16_t *dest, uint32_t width, uint8_t a, uint8_t sr, uint8_t sg, uint8_t sb)
{
    if (a == 0)
        return;

    if (a == 0x0F)
    {
        swRenderxxxx16FillLine(dest, width, (a << 12) | (sr <<8) | (sg <<4 ) | sb);
        return;
    }

    while (width > 0)
    {
        register uint8_t da, db, dg, dr, sa, ida;

        da = (uint8_t)((*dest >> 12) & 0x00F);
        dr = (uint8_t)((*dest >> 8) & 0x00F);
        dg = (uint8_t)((*dest >> 4) & 0x00F);
        db = (uint8_t)(*dest & 0x0F);

        sa = (uint8_t)(da + a * (15 - da ) / 15) ; /* sa is the alpha value of the resultant pixel */
        da  = (uint8_t)(da * (15 - a)/ 15);  /* destinatin alpha X weightage */
        ida = 15 - da;

        dr  = (uint8_t)((dr * da + sr * ida ) / 15) ;
        dg  = (uint8_t)((dg * da + sg * ida ) / 15) ;
        db  = (uint8_t)((db * da + sb * ida ) / 15) ;

        *dest++ = (((uint16_t)sa) << 12) | (dr <<8) | (dg <<4 ) | db;

        width--;
    }
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
int32_t swRenderXXXA4444CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t height, uint32_t color)
{
    uint16_t *dest  = NULL; 
    uint8_t r = (uint8_t)((color >> 12) & 0x0F);
    uint8_t g = (uint8_t)((color >> 8) & 0x0F);
    uint8_t b = (uint8_t)((color >> 4) & 0x0F);
    uint8_t a = (uint8_t)(color & 0x0F);
    uint32_t offSet = 0;
    uint32_t rc = ERR_DAVINCI_OK;

    canvas->driver->pfGetPointer(canvas, x, y, (void*)&dest, canvas);

    if (dest == NULL)      /*NO Heap Memory case*/
    {
        rc = ERR_DAVINCI_NOMEM;  
    }
    else
    {
        offSet = genUtil_GetStride(canvas);  

        while(height)
        {
            swRenderXXXA4444ShadeLine(dest, w, a, r, g, b);
            height = height - 1;
            dest += offSet;
        }
    }
    canvas->driver->pfReleasePointer(canvas);   
    return rc;
}
#endif

int32_t swRenderAxxx16CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    uint16_t *dest  = NULL;
    uint32_t i = 0;
    uint8_t a = (uint8_t)((color >> 12) & 0x0F);
    uint8_t r = (uint8_t)((color >> 8) & 0x0F);
    uint8_t g = (uint8_t)((color >> 4) & 0x0F);
    uint8_t b = (uint8_t)(color & 0x0F);

    for(i = 0; i < h; i++)
    {
        canvas->driver->pfGetPointer(canvas, x, y + i, (void*)&dest, canvas);
        if(dest != NULL)
            swRenderAxxx16ShadeLine(dest, w, a, r, g, b);
        canvas->driver->pfReleasePointer(canvas);
    }
    return ERR_DAVINCI_OK;
}

int32_t swRenderAxxx32CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    uint32_t *dest  = NULL;
    uint32_t i = 0;
    uint8_t a = (uint8_t)(color >> 24);
    uint8_t r = (uint8_t)(color >> 16);
    uint8_t g = (uint8_t)(color >> 8);
    uint8_t b = (uint8_t)color;

    for(i = 0; i < h; i++)
    {
        canvas->driver->pfGetPointer(canvas, x, y + i, (void*)&dest, canvas);
        if(dest != NULL)
            swRenderAxxx32ShadeLine(dest, w, a, r, g, b);
        canvas->driver->pfReleasePointer(canvas);
    }
    return ERR_DAVINCI_OK;
}

int32_t axxx32PremultCanvasWriteline(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t length, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,int32_t stride)
{
    uint32_t *dest  = NULL;
    int32_t rc = ERR_DAVINCI_BADPARAM;
    canvas->driver->pfGetPointer(canvas, x, y, (void*)&dest, canvas);
    rc= swRenderAxxx32PremultLine(dest, length, data, mode, replaceZeroColor, stride);
    canvas->driver->pfReleasePointer(canvas);
    return rc;
}

/*** ARGB32/AYUV ***/
int32_t swRenderAxxx32Line(uint32_t *dest, uint32_t length, void *data,
                                   int32_t mode, uint32_t color,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t len = length ;
    uint32_t *source = NULL;
    uint8_t *source8Bit = NULL;

    if(data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
    {
        source8Bit=(uint8_t*)data;
    }
    else
    {
        source = (uint32_t*)data;
    }

    if ((mode == WRITEIMAGELINEMODE_COPY) || (mode == WRITEIMAGELINEMODE_COPY_MULTIPLES))
    {
#if defined ( __mips__   ) && !defined (  GRAPHICS_USE_MEMCPY )             /* MIPS has many registers so unroll loop */
        if(stride == 1)
        {
            uint32_t a, b, c, d;
            while(len > 3)
            {
                a = source[0];
                len -= 4;
                b = source[1];
                dest[0] = a;
                c = source[2];
                dest[1] = b;
                d = source[3];
                dest[2] = c;
                source += 4;
                dest[3] = d;
                dest += 4;
            }
            while(len-- > 0)
            {
                *dest++ = *source++;
            }
        }
        else
#endif
        {
#ifdef GRAPHICS_USE_MEMCPY
            /* memcpy can be used only if it simple copy
               for reverse copy or vertical , verticalreverse copy memcpy cannot be used */
            if ( stride == 1)
            {
                memcpy ( (void*)dest,(void*)source , len*4 );
            }
            else
            {
                while(len-- > 0)
                {
                    *dest = *source++;
                    dest += stride;
                }
            }
#else
            while(len-- > 0)
            {
                *dest = *source++;
                dest += stride;
            }
#endif
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while (len-- > 0)
        {
            if (source[0] & 0xFF000000)
                *dest = source[0];
            dest += stride;
            source++;
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
      swRenderBlendARGB(dest, length, data, stride);
      return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_ADJUST_ALPHA)
    {
      adjustAlphaARGB(dest, length, data, color, stride);
      return ERR_DAVINCI_OK; /* Quick & Easy */
    }

    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while (len-- > 0)
        {
            if (source[0] & 0xFF000000)
                *dest = color;
            dest += stride;
            source++;
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
     {
        while(len-- > 0)
        {
          if (source[0] &0xFF000000)
              *dest = source[0];
          else
              *dest = color;
               source++;
          dest += stride;
       }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {
        fillColorUsingAlphaARGB(dest, length, data, color, stride);
        return ERR_DAVINCI_OK; /* Quick & Easy */
    }
    else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA_32BIT)
    {
        writeLineUsingAlphaARGB(dest, length, data, color, stride);
        return ERR_DAVINCI_OK; /* Quick & Easy */
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: WRITEIMAGELINEMODE_ (%d) is not supported on this canvas\n", mode));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;

}

int32_t swRenderAxxx32PremultLine(uint32_t *dest, uint32_t length, void *data,
                                   int32_t mode, uint32_t color,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t len = length ;
    uint32_t *source = NULL;
    uint8_t *source8Bit = NULL;

    if(data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
    {
        source8Bit=(uint8_t*)data;
    }
    else
    {
        source = (uint32_t*)data;
    }

    if ((mode == WRITEIMAGELINEMODE_COPY)|| (mode == WRITEIMAGELINEMODE_COPY_MULTIPLES))
    {
#if defined ( __mips__   ) && !defined (  GRAPHICS_USE_MEMCPY )             /* MIPS has many registers so unroll loop */
        if(stride == 1)
        {
            uint32_t a, b, c, d;
            while(len > 3)
            {
                a = source[0];
                len -= 4;
                b = source[1];
                dest[0] = a;
                c = source[2];
                dest[1] = b;
                d = source[3];
                dest[2] = c;
                source += 4;
                dest[3] = d;
                dest += 4;
            }
            while(len-- > 0)
            {
                *dest++ = *source++;
            }
        }
        else
#endif
        {
#ifdef GRAPHICS_USE_MEMCPY
                /* memcpy can be used only if it simple copy
                   for reverse copy or vertical , verticalreverse copy memcpy cannot be used */
                if ( stride == 1)
                {
                    memcpy ( (void*)dest,(void*)source , len*4 );
                }
                else
                {
                    while (len-- > 0)
                    {
                        *dest = *source++;
                        dest += stride;
                    }
                }
#else
                while(len-- > 0)
                {
                    *dest = *source++;
                    dest += stride;
                }
#endif
            }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while (len-- > 0)
        {
            if (source[0] & 0xFF000000)
                *dest = source[0];
            dest += stride;
                    source++;
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
        swRenderBlendARGBPremult(dest, length, data, stride);
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_ADJUST_ALPHA)
    {
        adjustAlphaARGBPremult(dest, length, data, color, stride);
        return ERR_DAVINCI_OK; /* Quick & Easy */
    }

    else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] & 0xFF000000)
            *dest = color;
            dest += stride;
            source++;
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
    {
        while(len-- > 0)
        {
            if (source[0] &0xFF000000)
                *dest = source[0];
            else
                *dest = color;
            source++;
            dest += stride;
        }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {
        fillColorUsingAlphaARGBPremult(dest, length, data, color, stride);
        return ERR_DAVINCI_OK; /* Quick & Easy */
    }
    else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA_32BIT)
    {
        writeLineUsingAlphaARGBPremult(dest, length, data, color, stride);
        return ERR_DAVINCI_OK; /* Quick & Easy */
    }     
    else
    {
        DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: WRITEIMAGELINEMODE_ (%d) is not supported on this canvas\n", mode));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;

}

/* This function taken input as ARGB32, converts it to ARGB32Premult and renders the line onto destination
This function ALWAYS BLENDS the source pixels to the destination */
int32_t swRenderBlendLineAxxx32ToAxxx32Premult(uint32_t *dest, uint32_t length, void *data, uint32_t color, int32_t stride)
{
    if(data == NULL || dest == NULL)
        return ERR_DAVINCI_BADPARAM;

    swRenderBlendARGBToARGBPremult(dest, length, data, stride);
    return ERR_DAVINCI_OK; /* Early return for optimisation */
}

static int32_t
argb1555_writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data,
                     uint8_t *translationTable, uint32_t *palette,int32_t mode)
{
    int32_t err = ERR_DAVINCI_OK;
    uint32_t pal[256];
    int i;

    if(palette == NULL)
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(i);
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(c);
            }
        }
    }
    else
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = palette[i];
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = palette[c];
            }
        }
    }

    if(mode == WRITEIMAGELINEMODE_COPY)
    {
        uint32_t pixel;
        uint16_t pix16;
        while(len-- > 0)
        {
               pixel = pal[*data++];
               pix16 = ((pixel & 0x80000000) >> 16 ) | ((pixel & 0x00F80000) >> 9) | ((pixel & 0x0000F800) >> 6) | ((pixel & 0x000000F8) >> 3);
               *dest++ = pix16;
        }
    }
    else if(mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        uint16_t pix16;
        while(len-- > 0)
        {
            uint32_t pix = pal[*data];
            if (pix & 0xff000000)
            {
                  pix16 = ((pix & 0x80000000) >> 16 ) | ((pix & 0x00F80000) >> 9) | ((pix & 0x0000F800) >> 6) | ((pix & 0x000000F8) >> 3);
                 *dest = pix16;
            }
            data++;
            dest++;
        }
    }
    else
    {
        err = ERR_DAVINCI_UNIMPLEMENTED;
    }

    return err;
}


static int32_t
axxx32_writeline8bpp(uint32_t *dest, uint32_t len, uint8_t *data,
                     uint8_t *translationTable, uint32_t *palette,
                     int32_t mode, int yuv)
{
    int32_t err = ERR_DAVINCI_OK;
    uint32_t pal[256];
    int i;

    if(palette == NULL)
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(i);
                if(yuv)
                {
                    pal[i] = ARGB2AYUV(pal[i]);
                }
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(c);
                if(yuv)
                {
                    pal[i] = ARGB2AYUV(pal[i]);
                }
            }
        }
    }
    else
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = palette[i];
                if(yuv)
                {
                    pal[i] = ARGB2AYUV(pal[i]);
                }
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = palette[c];
                if(yuv)
                {
                    pal[i] = ARGB2AYUV(pal[i]);
                }
            }
        }
    }

    if(mode == WRITEIMAGELINEMODE_COPY)
    {
        while(len-- > 0)
        {
            *dest++ = pal[*data++];
        }
    }
    else if(mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        while(len-- > 0)
        {
            uint32_t pix = pal[*data];
            if (pix & 0xff000000)
                *dest = pix;
            data++;
            dest++;
        }
    }
    else
    {
        err = ERR_DAVINCI_UNIMPLEMENTED;
    }

    return err;
}

/* Balaguru - 1555ARGB */
int32_t
daVinci2D_argb1555_writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data,
                               uint8_t *translationTable, uint32_t *palette,
                               int32_t mode)
{
    return argb1555_writeline8bpp(dest, len, data, translationTable, palette,mode);
}


int32_t
swRenderAxxx4444Writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data,
                               uint8_t *translationTable, uint32_t *palette,
                               int32_t mode)
{
    int32_t err = ERR_DAVINCI_OK;
    uint32_t pal[256];
    int i;

    if(palette == NULL)
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(i);
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(c);
            }
        }
    }
    else
    {
        if(translationTable == NULL)
        {
            for(i = 0; i < 256; i++)
            {
                pal[i] = palette[i];
            }
        }
        else
        {
            for(i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = palette[c];
            }
        }
    }

    if(mode == WRITEIMAGELINEMODE_COPY)
    {
        uint32_t pixel;
        uint16_t pix16;
        while(len-- > 0)
        {
               pixel = pal[*data++];
               pix16 = ((pixel & 0xF0000000) >> 16 ) | ((pixel & 0x00F00000) >> 12) | ((pixel & 0x0000F000) >> 8) | ((pixel & 0x000000F0) >> 4);
               *dest++ = pix16;
        }
    }
    else if(mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        uint16_t pix16;
        while(len-- > 0)
        {
            uint32_t pix = pal[*data];
            if (pix & 0xff000000)
            {
                  pix16 = ((pix & 0xF0000000) >> 16 ) | ((pix & 0x00F00000) >> 12) | ((pix & 0x0000F000) >> 8) | ((pix & 0x000000F0) >> 4);
                 *dest = pix16;
            }
            data++;
            dest++;
        }
    }
    else
    {
        err = ERR_DAVINCI_UNIMPLEMENTED;
    }

    return err;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
int32_t
swRenderRGBA4444Writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data,
                               uint8_t *translationTable, uint32_t *palette,
                               int32_t mode)
{
    int32_t err = ERR_DAVINCI_OK;
    uint32_t pal[256] = {0};
    int i = 0;
    if (palette == NULL)
    {
        if (translationTable == NULL)
        {
            for (i = 0; i < 256; i++)
            {
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(i);
            }
        }
        else
        {
            for (i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = daVinci2D_DriverHook_getColorFromIndex(c);
            }
        }
    }
    else
    {
        if (translationTable == NULL)
        {
            for (i = 0; i < 256; i++)
            {
                pal[i] = palette[i];
            }
        }
        else
        {
            for (i = 0; i < 256; i++)
            {
                int c = translationTable[i];
                pal[i] = palette[c];
            }
        }
    }
    if (mode == WRITEIMAGELINEMODE_COPY)
    {
        uint32_t pixel = 0;
        uint16_t pix16 = 0;
        while (len-- > 0)
        {
            pixel = pal[*data++];
            pix16 = ((pixel & 0xF0000000) >> 28) | ((pixel & 0x00F00000) >> 8) | ((pixel & 0x0000F000) >> 4) | (pixel & 0x000000F0);
            *dest++ = pix16;
        }
    }
    else if(mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        uint16_t pix16;
        while(len-- > 0)
        {
            uint32_t pix = pal[*data];
            if (pix & 0xff000000)
            {
                pix16 = ((pix & 0xF0000000) >> 28) | ((pix & 0x00F00000) >> 8) | ((pix & 0x0000F000) >> 4) | (pix & 0x000000F0);
                *dest = pix16;
            }
            data++;
            dest++;
        }
    }
    else
    {
        err = ERR_DAVINCI_UNIMPLEMENTED;
    }
    return err;
}
#endif

int32_t
daVinci2D_argb32_writeline8bpp(uint32_t *dest, uint32_t len, uint8_t *data,
                               uint8_t *translationTable, uint32_t *palette,
                               int32_t mode)
{
    return axxx32_writeline8bpp(dest, len, data, translationTable, palette,
                                mode, 0);
}

int32_t
daVinci2D_ayuv32_writeline8bpp(uint32_t *dest, uint32_t len, uint8_t *data,
                               uint8_t *translationTable, uint32_t *palette,
                               int32_t mode)
{
    return axxx32_writeline8bpp(dest, len, data, translationTable, palette,
                                mode, 1);
}

int32_t swRenderAxxx4444Adjust(uint16_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount)
{
    int i;
    uint16_t pixel16;
    uint32_t pixel32;

    while(h-- > 0)
    {
        for(i = 0; i < w; i++)
        {
              pixel16 = data[i];
              pixel32 = (((pixel16 & 0xF000) << 16) | ((pixel16 & 0x0F00) << 12 ) | ((pixel16 & 0x00F0) << 8) | ((pixel16 & 0x000F) << 4));
              pixel32 = adjustARGB(pixel32, amount);
              pixel16 = ((pixel32  & 0xF0000000) >> 16 ) | ((pixel32  & 0x00F00000) >> 12) | ((pixel32  & 0x0000F000) >> 8) | ((pixel32  & 0x000000F0) >> 4);
              data[i] = pixel16;
        }
        data += stride;
    }

    return ERR_DAVINCI_OK;
}

/* Balaguru - 1555ARGB */
int32_t daVinci2D_argb1555_adjust(uint16_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount)
{
    int i;
    uint16_t pixel16;
    uint32_t pixel32;

    while(h-- > 0)
    {
        for(i = 0; i < w; i++)
        {
              pixel16 = data[i];
              pixel32 = (((pixel16 & 0x8000) << 16) | ((pixel16 & 0x7C00) << 9 ) | ((pixel16 & 0x03E0) << 6) | ((pixel16 & 0x001F) << 3));
             pixel32 = adjustARGB(pixel32, amount);
              pixel16 = ((pixel32  & 0x80000000) >> 16 ) | ((pixel32  & 0x00F80000) >> 9) | ((pixel32  & 0x0000F800) >> 6) | ((pixel32  & 0x000000F8) >> 3);
              data[i] = pixel16;
        }
        data += stride;
    }

    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_argb32_adjust(uint32_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount)
{
    int i;
    while(h > 0)
    {
        for(i = 0; i < w; i++)
        {
            data[i] = adjustARGB(data[i], amount);
        }
        data += stride;
        h--;
    }
    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_argb32Premult_adjust(uint32_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount)
{
    int32_t count;
    while(h > 0)
    {
        for(count = 0; count < w; count++)
        {
            data[count] = adjustARGBPremult(data[count], amount);
        }
        data += stride;
        h--;
    }
    return ERR_DAVINCI_OK;
}
int32_t daVinci2D_ayuv32_adjust(uint32_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount)
{
    int i;
    while(h > 0)
    {
        for(i = 0; i < w; i++)
        {
            data[i] = adjustAYUV(data[i], amount);
        }
        data += stride;
        h--;
    }
    return ERR_DAVINCI_OK;
}

uint32_t ARGB2AYUV(uint32_t argb)
{
    int a = (int)((argb>> 24)&255);
    int r = (int)((argb>>16)&255);
    int g = (int)((argb>> 8)&255);
    int b = (int)((argb)&255);
    int y,u,v;

    y = ( (263 * r) + (516 * g) + (100 * b)) / 1024 + 16;
    u = (-(152 * r) - (298 * g) + (450 * b)) / 1024 + 128;
    v = ( (450 * r) - (377 * g) -  (73 * b)) / 1024 + 128;

    if (y < 0) y = 0; if (y > 255) y = 255;
    if (u < 0) u = 0; if (u > 255) u = 255;
    if (v < 0) v = 0; if (v > 255) v = 255;
    return ((a << 24) | (y << 16) | (u << 8) | (v));
}

uint32_t AYUV2ARGB(uint32_t ayuv)
{
    int a = (int)((ayuv>> 24)&255);
    int y = (int)((ayuv>>16)&255);
    int u = (int)((ayuv>> 8)&255);
    int v = (int)((ayuv)&255);
    int r,g,b;

    y -= 16;
    u -= 128;
    v -= 128;

    r = ((1192 * y)              + (1634 * v)) / 1024;
    g = ((1192 * y) -  (400 * u) -  (833 * v)) / 1024;
    b = ((1192 * y) + (2066 * u)             ) / 1024;

    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;

    return ((a << 24) | (r << 16) | (g << 8) | (b));
}

void swRenderBlendARGB( uint32_t *dest, uint32_t pixLength, void *data, int32_t stride)
{
    uint32_t *source = (uint32_t*)data;
    register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa, ida; /* This algo doesnt work, if you make these variables bigger than this */

    while (pixLength > 0)
    {
        /* calculate transparent colour. R, G, B calculated separately
        dest = (dest.(255-alpha) + new.alpha) / 255
        where alpha is the source pixel alpha added to the  master blend value (not greater than 255)
        the original (true) inter-plane alpha values on the  plane are not touched         */
        s_alpha = (uint8_t)(*source >> 24); /* & 0xff is not needed as s_alpha is uint8_t*/

        if (s_alpha == 0)
        {
            source++;
        }
        else if (s_alpha == 0xff) /* Source alpha > 0 */
        {
            /*  If source pixels is completely opaque just copy it to dest. No need to blend */
            *dest= *source++;
        }
        else /* Source alpha > 0 */
        {
            da = (uint8_t)(*dest >> 24);
            if (0 == da)
            {
                *dest = *source++;
            }
            else
            {
                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                dr = (uint8_t)(*dest >> 16); /* Auto ending is used */
                dg = (uint8_t)(*dest >> 8 );
                db = (uint8_t)*dest;
                sr = (uint8_t)(*source >> 16);
                sg = (uint8_t)(*source >> 8 );
                sb = (uint8_t)*source++;
                sa = (uint8_t)(da + s_alpha * (255 - da ) / 255); /* sa is the alpha value of the resultant pixel */
                da  = (uint8_t)(da * (255 - s_alpha)/ 255);  /* destinatin alpha X weightage */
                ida = 255 - da;
                dr = (uint8_t)((dr * da + sr * ida +256)>> 8);
                dg = (uint8_t)((dg * da + sg * ida +256) >> 8);
                db = (uint8_t)((db * da + sb * ida +256) >> 8);
                /* slap pixel values together */
                *dest = (shiftLeft24Bits[ sa ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg] | db );
            }
        }
        dest += stride;
        pixLength--;
    }
}


static uint32_t convertAxxx32ToAxxxPremult32(uint32_t argb, uint8_t a)
{
uint8_t r, g, b;

if (a == 0)
{
    return 0;
}
else if (a < 0xFF)
{
    r = (((argb >> 16) & 0xFF) * a) / 0xFF;
    g = (((argb >> 8) & 0xFF)* a) / 0xFF;
    b = ((argb & 0xFF) * a) / 0xFF;
    return (shiftLeft24Bits[a] | shiftLeft16Bits[r] | shiftLeft8Bits[g] | (b));
}
else
{
    return argb;
}
}

/* This function is used to get premultiplied r, g and b values - so that blend function can directly use them */
static void getPremultRGBFromAxxx32(uint32_t argb, uint8_t a, uint8_t *pr, uint8_t *pg, uint8_t *pb)
{
    if (a == 0xFF)
    {
        *pr = (uint8_t)(argb >> 16);
        *pg = (uint8_t)(argb >> 8);
        *pb = (uint8_t)argb;
    }
    else if (a == 0)
    {
        *pr = (uint8_t)0;
        *pg = (uint8_t)0;
        *pb = (uint8_t)0;
    }
    else
    {
        *pr = (uint8_t)((((argb >> 16) & 0xFF) * a) / 0xFF);
        *pg = (uint8_t)((((argb >> 8) & 0xFF)* a) / 0xFF);
        *pb = (uint8_t)(((argb & 0xFF) * a) / 0xFF);
    }
}

/*  Source is ARGB32 and destination is ARGB32Premult.
    Blends the source and Destination updates the destination */
static void swRenderBlendARGBToARGBPremult( uint32_t *dest, uint32_t pixLength, void *data, int32_t stride)
{
    uint32_t *source = (uint32_t*)data;
    /* This algo doesnt work, if you make these variables bigger than uint8 */
    uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;

    while (pixLength > 0)
    {
        /* calculate transparent colour. R, G, B calculated separately
        dest = (dest.(255-alpha) + new.alpha) / 255
        where alpha is the source pixel alpha added to the  master blend value (not greater than 255)
        the original (TRUE) inter-plane alpha values on the  plane are not touched         */
        s_alpha = (uint8_t)(*source >> 24); /* & 0xff is not needed as s_alpha is uint8_t*/
        da = ((*dest >> 24) & 0xff);

        if(s_alpha == 0xff || 0 == da)
        {
            /*  If source pixels is completely opaque or destination is transperant, just copy it to dest. No need to blend    */
            if(s_alpha != 0xff)
            {
                *dest = convertAxxx32ToAxxxPremult32(*source, s_alpha);
            }
            else
            {
                *dest = *source;
            }
        }
        else if(s_alpha > 0)
        {
            /* Source alpha is not Opaque */
            /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
            dr  = (*dest >> 16); /* Auto ending is used */
            dg  = (*dest >> 8 );
            db  = *dest;

            getPremultRGBFromAxxx32(*source, s_alpha, &sr, &sg, &sb);

            sa = da + s_alpha * (255 - da)  / 255; /* sa is the alpha value of the resultant pixel */
            dr = sr + (dr * (255 - s_alpha)) / 255;
            dg = sg + (dg * (255 - s_alpha)) / 255;
            db = sb + (db * (255 - s_alpha)) / 255;
            *dest = ( shiftLeft24Bits[ sa ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ]  | db );
        }
        /* else nothing to write */

        source++;
        dest += stride;
        pixLength--;
    }
}

void swRenderBlendARGBPremult( uint32_t *dest, uint32_t pixLength, void *data, int32_t stride)
{
    uint32_t *source = (uint32_t*)data;
    register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa; /* This algo doesnt work, if you make these variables bigger than this */

    while (pixLength > 0)
    {
        /* calculate transparent colour. R, G, B calculated separately
        dest = (dest.(255-alpha) + new.alpha) / 255
        where alpha is the source pixel alpha added to the  master blend value (not greater than 255)
        the original (TRUE) inter-plane alpha values on the  plane are not touched         */
        s_alpha = (uint8_t)(*source >> 24); /* & 0xff is not needed as s_alpha is uint8_t*/
        if (s_alpha == 0)
        {
            source++;
        }
        else if(s_alpha == 0xff)
        {
            /*  If source pixels is completely opaque or destination is transperant, just copy it to dest. No need to blend    */
            *dest = *source++;
        }
        else /* Source alpha > 0 */
        {
            da = ((*dest >> 24) & 0xff);
            if (0 == da)
            {
                *dest = *source++;
            }
            else
            {
                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                dr  = (*dest >> 16); /* Auto ending is used */
                dg  = (*dest >> 8 );
                db  = *dest;
                sr = (*source >> 16);
                sg = (*source >> 8 );
                sb = *source++;
                sa = da + s_alpha * (255 - da ) / 255; /* sa is the alpha value of the resultant pixel */
                dr = sr + (dr * (255 - s_alpha)) / 255;
                dg = sg + (dg* (255 - s_alpha) )/ 255;
                db = sb + (db * (255 - s_alpha)) / 255;
                *dest = ( shiftLeft24Bits[ sa ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ]  | db );
            }
        }
        dest += stride;
        pixLength--;
    }
}


static void adjustAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data ,uint32_t color, int32_t stride)
{
    uint32_t *source = (uint32_t*)data;
    uint8_t alpha_weight;
    register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa; /* This algo doesnt give performance, if you make these variables bigger than this */
    alpha_weight = (uint8_t)(color >> 24);
    if(alpha_weight != 0)
    {
        while (pixLength > 0)
        {
            s_alpha = (uint8_t)(*source >> 24);
            if (s_alpha == 0) /* quick & easy */
            {
                source++;
            }
            else
            {
                da = (uint8_t)(*dest >> 24);
                s_alpha = s_alpha * (alpha_weight)/0xff;      /* Calculate source value after global alpha */
                if (da == 0) /* quick & easy */
                {
                    *source = (*source & 0X00FFFFFF) | (s_alpha << 24);
                    *dest = *source++;     /* Copy the result to destination - no need to blend */
                }
                else
                {
                    s_alpha = s_alpha * (alpha_weight)/0xff;
                    dr  = (*dest >> 16); /* Auto ending is used */
                    dg = (*dest >> 8 );
                    db = *dest;
                    sr = (*source >> 16);
                    sg = (*source >> 8 );
                    sb = *source++;
                    sa = da + s_alpha * (255 - da ) / 255; /* sa is the alpha value of the resultant pixel */
                    dr = sr + (dr * (255 - s_alpha)) / 255;
                    dg = sg + (dg * (255 - s_alpha) )/ 255;
                    db = sb + (db * (255 - s_alpha)) / 255;
                    *dest = (shiftLeft24Bits[ sa] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ] | db);
                }
            }
            dest += stride;
            pixLength--;
        }
    }
}

static void adjustAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data ,uint32_t color, int32_t stride)
{
    uint8_t alpha_weight;
    register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa, ida; /* This algo doesnt give performance, if you make these variables bigger than this */
    uint32_t *source = (uint32_t*)data;
    alpha_weight = (uint8_t)(color) ;
    if(alpha_weight != 0)
    {
        while (pixLength > 0)
        {
            s_alpha = (uint8_t)(*source >> 24);
            if (s_alpha == 0) /* quick & easy */
            {
                source++;
            }
            else
            {
                s_alpha = s_alpha * (alpha_weight) /0xff;      /* Calculate source value after global alpha */
                da = (uint8_t)(*dest >> 24);
                if (da == 0) /* quick & easy */
                {
                    *dest = (*source & 0X00FFFFFF) | (s_alpha << 24); /* Copy the result to destination - no need to blend */
                    source++;
                }
                else
                {
                    dr = (uint8_t)(*dest >> 16);
                    dg = (uint8_t)(*dest >> 8 );
                    db = (uint8_t)*dest;
                    sr = (uint8_t)(*source >> 16);
                    sg = (uint8_t)(*source >> 8 );
                    sb = (uint8_t)*source++;
                    sa = (uint8_t)(da + s_alpha * (255 - da ) / 255); /* sa is the alpha value of the resultant pixel */
                    da = (uint8_t)(da * (255 - s_alpha)/ 255);  /* destinatin alpha X weightage */
                    ida = 255 - da;
                    dr  = (uint8_t)((dr * da + sr * ida +256) >> 8);
                    dg  = (uint8_t)((dg * da + sg * ida +256) >> 8);
                    db  = (uint8_t)((db * da + sb * ida +256) >> 8);
                    /* slap pixel values together */
                    *dest = (shiftLeft24Bits[ sa ] |shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ] | db);
                }
            }
            dest += stride;
            pixLength--;
        }
    }
}
static void fillColorUsingAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride)
{
    uint8_t *source8Bit = (uint8_t*)data;

    while (pixLength > 0)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
        s_alpha =  *source8Bit;
        if (s_alpha == 0)/* Source alpha = 0 */
        {
            source8Bit++;
        }
        else if(s_alpha == 0xff)/* Source alpha > 0 */
        {
            /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
            *dest = color;
            source8Bit++;
        }
        else
        {
            /* Source alpha is not Opaque */
            /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
            da = (uint8_t)(*dest >> 24);
            dr = (uint8_t)(*dest >> 16); /* Auto ending is used */
            dg = (uint8_t)(*dest >> 8 );
            db = (uint8_t)*dest;
            sr = (uint8_t)(color >> 16);
            sg = (uint8_t)(color >> 8 );
            sb = (uint8_t)color;
            sa =(uint8_t)(color >> 24);
            da =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
            dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
            dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
            db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);
            /* slap pixel values together */
            *dest = (shiftLeft24Bits[ da ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ] | db);
            source8Bit++;
        }
        dest += stride;
        pixLength--;
    }
}

static void writeLineUsingAlphaARGB( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride)
{
    uint32_t *source32Bit = (uint32_t*)data;

    while (pixLength > 0)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa; 
        s_alpha =  *source32Bit >> 24;
        if (s_alpha == 0)/* Source alpha = 0 */
        {
            source32Bit++;
        }
        else if(s_alpha == 0xff)/* Source alpha > 0 */
        {
            /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
            *dest = *source32Bit;
            source32Bit++;
        }
        else
        {
            /* Source alpha is not Opaque */
            /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
            da = (uint8_t)(*dest >> 24);
            dr = (uint8_t)(*dest >> 16); /* Auto ending is used */
            dg = (uint8_t)(*dest >> 8 );
            db = (uint8_t)*dest;
            sr = (uint8_t)(*source32Bit >> 16);
            sg = (uint8_t)(*source32Bit >> 8 );
            sb = (uint8_t)*source32Bit ;
            sa = (uint8_t)(color >> 24);
            da = (uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
            dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
            dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
            db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);
            /* slap pixel values together */
            *dest = (shiftLeft24Bits[ da ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ] | db);
            source32Bit++;
        }
        dest += stride;
        pixLength--;
    }
}

static void writeLineUsingAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride)
{
    uint32_t *source32Bit = (uint32_t*)data;

    while (pixLength > 0)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa,aRes; 
        uint8_t dr1 = 0, dr2 = 0, dg1 = 0, dg2 = 0, db1 = 0, db2 = 0, saComp = 0;
        s_alpha =  *source32Bit >> 24;
        if (s_alpha == 0)/* Source alpha = 0 */
        {
            source32Bit++;
        }
        else if(s_alpha == 0xff)/* Source alpha > 0 */
        {
            /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
            *dest = (*source32Bit & 0X00FFFFFF) | (color & 0XFF000000);
            source32Bit++;
        }
        else
        {
            /* Source alpha is not Opaque */
            /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
            da = (uint8_t)(*dest >> 24);
            dr = (uint8_t)(*dest >> 16); /* Auto ending is used */
            dg = (uint8_t)(*dest >> 8 );
            db = (uint8_t)*dest;
            sr = (uint8_t)(*source32Bit >> 16);
            sg = (uint8_t)(*source32Bit >> 8 );
            sb = (uint8_t)*source32Bit ;
            sa = (uint8_t)(color >> 24);
            aRes =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
            if(da)
            {
                saComp = 255 - s_alpha;
                dr1 = ((saComp * dr) / da);
                dg1 = ((saComp * dg) / da);
                db1 = ((saComp * db) / da);
            }
            if(sa)
            {
                dr2 = ((sr * s_alpha) / sa);
                dg2 = ((sg* s_alpha) / sa);
                db2 = ((sb * s_alpha) / sa);
            }
            saComp = ((aRes+256) >>8);
            dr = (uint8_t)((dr1 + dr2) * saComp);
            dg = (uint8_t)((dg1 + dg2) * saComp);
            db = (uint8_t)((db1 + db2) * saComp);
            *dest = ( shiftLeft24Bits[ aRes ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ]  | db );
            source32Bit++;
        }
        dest += stride;
        pixLength--;
    }
}

static void fillColorUsingAlphaARGBPremult( uint32_t *dest, uint32_t pixLength, void *data,  uint32_t color, int32_t stride)
{
    uint8_t *source8Bit = (uint8_t*)data;
    while (pixLength > 0)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa,aRes;
        uint8_t dr1 = 0, dr2 = 0, dg1 = 0, dg2 = 0, db1 = 0, db2 = 0, saComp = 0;
        s_alpha =  *source8Bit;
        if (s_alpha == 0)/* Source alpha = 0 */
        {
            source8Bit++;
        }
        else if(s_alpha == 0xff) /* Source alpha > 0 */
        {
            /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
            *dest = color;
            source8Bit++;
        }
        else
        {
            /* Source alpha is not Opaque */
            /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
            da = (uint8_t)(*dest >> 24);
            dr = (uint8_t)(*dest >> 16); /* Auto ending is used */
            dg = (uint8_t)(*dest >> 8 );
            db = (uint8_t)*dest;
            sr = (uint8_t)(color >> 16);
            sg = (uint8_t)(color >> 8 );
            sb = (uint8_t)color;
            sa = (uint8_t)(color >> 24);
            aRes =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
            if(da)
            {
                saComp = 255 - s_alpha;
                dr1 = ((saComp * dr) / da);
                dg1 = ((saComp * dg) / da);
                db1 = ((saComp * db) / da);
            }
            if(sa)
            {
                dr2 = ((sr * s_alpha) / sa);
                dg2 = ((sg* s_alpha) / sa);
                db2 = ((sb * s_alpha) / sa);
            }
            saComp = ((aRes+256) >>8);
            dr = (uint8_t)((dr1 + dr2) * saComp);
            dg = (uint8_t)((dg1 + dg2) * saComp);
            db = (uint8_t)((db1 + db2) * saComp);
            *dest = ( shiftLeft24Bits[ aRes ] | shiftLeft16Bits[ dr ] | shiftLeft8Bits[ dg ]  | db );
            source8Bit++;
        }
        dest += stride;
        pixLength--;
    }
}

int32_t BlitterSW_Operation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    /* Below changes is required for 64 bit platform to avoid invalid memory calculatio when 
    the direction is in negative. Since variable direction is considered as 32 bit and in 64 bit platform 
    pointer is in 64 bit so subtraction is went wrong. */
#ifdef ENABLE_LP64_SUPPORT
    long direction = 1;
#else
    int32_t direction = 1;
#endif
	uint32_t dstCanvasStride = 0 ,srcCanvasStride = 0 ,bytesPerPixel = 0 , osdFormat = 0;

	uint8_t *sourceData = NULL ;
	uint8_t *destData = NULL;
	writeLineFn writeFn = NULL;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    bytesPerPixel = dstCanvas->driver->pfBytesPerPixel();
	cdi_getosdformat( &osdFormat );

    switch (bytesPerPixel)
    {
        case 4:
        {
            if(osdFormat != DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                writeFn = (writeLineFn)&swRenderAxxx32Line;
            else
                writeFn = (writeLineFn)swRenderAxxx32PremultLine;
        }
        break;
        case 2:
        {
            if(osdFormat == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED)
                writeFn = (writeLineFn)&daVinci2D_argb1555_writeline;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
			else if (osdFormat == DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED)
				writeFn = (writeLineFn)&swRenderXXXA4444Writeline;
#endif
			else
                writeFn = (writeLineFn)&swRenderAxxx4444Writeline;
        }
        break;
        case 1:
            writeFn = (writeLineFn)&daVinci2D_clut8_writeline;
            break;
        default:
            rc = ERR_DAVINCI_BADPARAM;
			DBG((CVR_ERR, MOD_DAL, "Exit rc = %x\n",rc));
			return rc;
    }
    if (srcCanvas->driver == dstCanvas->driver && srcY < dstY)
    {
        srcY += srcHeight - 1;
        dstY += srcHeight - 1;
        direction = -1;
    }

    dstCanvasStride = GenUtil_GetCanvasStride(dstCanvas);
    srcCanvasStride = GenUtil_GetCanvasStride(srcCanvas);

	rc = srcCanvas->driver->pfGetPointer(srcCanvas, srcX, srcY, (void**)&sourceData, srcCanvas);
	rc = dstCanvas->driver->pfGetPointer(dstCanvas, dstX, dstY, (void**)&destData, dstCanvas);
    
	
    while (srcHeight > 0)
    {
        if (srcCanvas == dstCanvas && (srcY == dstY && dstX - srcX < srcWidth))
        {
            uint32_t *bufferedSource = NULL;
            daVinciHEAP_getScratchSpace((void **)&bufferedSource, NULL);
            memcpy(bufferedSource, sourceData, (srcWidth * bytesPerPixel));
		    writeFn(destData, srcWidth, bufferedSource,
                                   Opmode, blitParams,
                                   1);
        }
		else
		{
		    writeFn(destData, srcWidth, sourceData,
                                   Opmode, blitParams,
                                   1);
		}
        srcHeight--;

		sourceData = sourceData + ((srcCanvasStride * bytesPerPixel) * direction);
		destData = destData + ((dstCanvasStride * bytesPerPixel) * direction);
    }

	srcCanvas->driver->pfReleasePointer(srcCanvas);
	dstCanvas->driver->pfReleasePointer(dstCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return rc;
}
int32_t swRenderARGB4444ToABGR4444Writeline(uint16_t *destDataABGR4444, uint32_t len, void *srcDataARGB4444,
                                               int32_t mode, uint32_t replaceZeroColor, int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint16_t *source = NULL;

    if(srcDataARGB4444 == NULL || destDataABGR4444 == NULL)
        return ERR_DAVINCI_BADPARAM;

    source = (uint16_t*)srcDataARGB4444;

    if (mode == WRITEIMAGELINEMODE_COPY)
    {
        register uint8_t sr, sg, sb, sa;

        while(len-- > 0)
        {
            sa = (uint8_t)(*source >> 12) & 0X000F;
            sr = (uint8_t)(*source >> 8) & 0X000F;
            sg = (uint8_t)(*source >> 4 ) & 0X000F;
            sb = (uint8_t)(*source++ ) & 0X000F;
            *destDataABGR4444 = (sa << 12) | (sb <<8) | (sg <<4 ) | sr;
            destDataABGR4444 += stride;
        }
    }
    else if (mode == WRITEIMAGELINEMODE_TRANSP_BLEND)
    {
        register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa, ida; /* This algo doesnt work, if you make these variables bigger than this */

        while (len-- > 0)
        {
             /* calculate transparent colour. R, G, B calculated separately
                    destDataABGR4444 = (destDataABGR4444.(255-alpha) + new.alpha) / 255
                    where alpha is the source pixel alpha added to the  master blend value (not greater than 255)
                    the original (true) inter-plane alpha values on the  plane are not touched         */
            s_alpha = (uint8_t)(*source >> 12); /* & 0xf is not needed as s_alpha is uint8_t*/

            if (s_alpha == 0)
            {
             source++;
            }
            else if( (s_alpha == 0xf) ) /* Source alpha > 0 */
            {
                /*  If source pixels is completely opaque or destination is transperant, just copy it to dest. No need to blend    */
                sr = (uint8_t)(*source >> 8) & 0X000F;
                sg = (uint8_t)(*source >> 4 ) & 0X000F;
                sb = (uint8_t)(*source++ ) & 0X000F;
                *destDataABGR4444 = (s_alpha << 12) | (sb <<8) | (sg <<4 ) | sr;
            }
            else
            {
               da = (uint8_t)(*destDataABGR4444 >> 12);

                if (0 == da)
                {
                    sr = (uint8_t)(*source >> 8) & 0X000F;
                    sg = (uint8_t)(*source >> 4 ) & 0X000F;
                    sb = (uint8_t)(*source++ ) & 0X000F;
                    *destDataABGR4444 = (s_alpha << 12) | (sb <<8) | (sg <<4 ) | sr;
                }
                else
                {
                    /* Source alpha is not Opaque */
                    /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */
                    db  = (uint8_t)(*destDataABGR4444 >> 8) & 0X000F; /* Auto ending is used */
                    dg  = (uint8_t)(*destDataABGR4444 >> 4 ) & 0X000F;
                    dr  = (uint8_t)*destDataABGR4444 & 0X000F;

                    sr = (uint8_t)(*source >> 8) & 0X000F;
                    sg = (uint8_t)(*source >> 4 ) & 0X000F;
                    sb = (uint8_t)(*source++ ) & 0X000F;

                    sa = (uint8_t)(da + s_alpha * (15 - da ) / 15) ; /* sa is the alpha value of the resultant pixel */

                    da  = (uint8_t)(da * (15 - s_alpha)/ 15);  /* destinatin alpha X weightage */
                    ida = 15 - da;

                    db  = (uint8_t)((db * da + sb * ida +15) >> 4) ;
                    dg  = (uint8_t)((dg * da + sg * ida +15) >> 4) ;
                    dr  = (uint8_t)((dr * da + sr * ida +15) >> 4) ;
                    /* slap pixel values together */
                    *destDataABGR4444 = (sa << 12) | (db <<8) | (dg <<4 ) | dr;
                }
            }
            destDataABGR4444 += stride;
         }
    }

    return rc;

}


int32_t BlitterSW_ScaledOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    int32_t verticalMultiple = 0 ;
	uint32_t dstCanvasStride = 0 ,srcCanvasStride = 0 ,bytesPerPixel = 0 , osdFormat = 0 , verticalCount = 0;
    uint32_t widthCount = 0, horizontalCount =0, horizontalMultiple = 0 , verticalLineCount = 0;
	uint8_t *sourceData = NULL ;
	uint8_t *destData = NULL;
	writeLineFn writeFn = NULL;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    rc = validateScaledOperationParams(srcWidth, srcHeight, dstWidth, dstHeight);
	if(rc != ERR_DAVINCI_OK)
	{
	    DBG((CVR_ERR, MOD_DAL, "Exit Badparams rc = %x\n",rc));
	    return rc;
	}
	/* check whether the entire area to copy is within clip bounds */
	if(
		  (dstX >= dstCanvas->boundsX ) && 
	      (dstX + dstWidth -1 <=  dstCanvas->boundsX2)&&
		  (dstY  >=  dstCanvas->boundsY) && 
		  (dstY + dstHeight -1 <= dstCanvas->boundsY2) 
	  )
	{
		 /* since the entire area to BLIT is under clip , no need to 
		 perform lenear check to 
		 Use the optimized approach to perform blit mode copy multiiple */
         rc = blitCopyMultipleCompleteArea(srcCanvas, srcX, srcY,
                             srcWidth, srcHeight,
                             dstCanvas, dstX, dstY,
                             dstWidth, dstHeight,globalAlpha, Opmode, blitParams);
		  DBG((CVR_API, MOD_DAL, "Exit complete copy \n",rc));
		 return rc;
	}
	/* Copy only the area which is under CLIP */
    bytesPerPixel = dstCanvas->driver->pfBytesPerPixel();
	cdi_getosdformat(&osdFormat);

    switch (bytesPerPixel)
    {
        case 4:
        {
            if(osdFormat != DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                writeFn = (writeLineFn)&swRenderAxxx32Line;
            else
                writeFn = (writeLineFn)swRenderAxxx32PremultLine;
        }
        break;
        default:
            rc = ERR_DAVINCI_BADPARAM;
			DBG((CVR_ERR, MOD_DAL, "Exit rc = %x\n",rc));
			return rc;
    }
 
    dstCanvasStride = GenUtil_GetCanvasStride(dstCanvas);
    srcCanvasStride = GenUtil_GetCanvasStride(srcCanvas);

	rc = srcCanvas->driver->pfGetPointer(srcCanvas, srcX, srcY, (void**)&sourceData, srcCanvas);
	rc = dstCanvas->driver->pfGetPointer(dstCanvas, dstX, dstY, (void**)&destData, dstCanvas);

	verticalMultiple = dstHeight/srcHeight;
	horizontalMultiple = dstWidth/srcWidth;
	
    while(srcHeight > 0)
    {
        uint32_t verticalOffset = dstY + (verticalLineCount * verticalMultiple);
		for ( verticalCount = 0 ; verticalCount < verticalMultiple ; verticalCount++) 
		{					
			uint32_t *destDataTemp = (uint32_t *)destData;
			uint32_t *srcDataTemp = (uint32_t *)sourceData;
			uint32_t widthOffSetPerPixel = 0 ;
			if (
					((verticalCount + verticalOffset)  >=  dstCanvas->boundsY) && 
					((verticalCount + verticalOffset)  <= dstCanvas->boundsY2) 
				)	
			{
				for(widthCount = 0; widthCount<srcWidth; widthCount++)
				{
				    widthOffSetPerPixel = dstX + (widthCount * horizontalMultiple);
					for(horizontalCount = 0; horizontalCount< horizontalMultiple; horizontalCount++)
					{
					    if(
							((horizontalCount +  widthOffSetPerPixel) >=  dstCanvas->boundsX ) && 
							((horizontalCount +  widthOffSetPerPixel) <=  dstCanvas->boundsX2) 
						  )	
					    {
					        *destDataTemp = *srcDataTemp;
					    }
						destDataTemp++;
					}
				    srcDataTemp++;
				}
			}
			destData = destData + (dstCanvasStride * bytesPerPixel);	
		}
		verticalLineCount++;
        srcHeight--;
		sourceData = sourceData + (srcCanvasStride * bytesPerPixel);
		
    }

	srcCanvas->driver->pfReleasePointer(srcCanvas);
	dstCanvas->driver->pfReleasePointer(dstCanvas);

    DBG((CVR_API, MOD_DAL, "Exit1 \n"));

    return rc;
}


static int32_t blitCopyMultipleCompleteArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    int32_t verticalMultiple = 0 ;
	uint32_t dstCanvasStride = 0 ,srcCanvasStride = 0 ,bytesPerPixel = 0 , osdFormat = 0 , count = 0;

	uint8_t *sourceData = NULL ;
	uint8_t *destData = NULL;
	uint8_t *prevDestData = NULL;
	writeLineFn writeFn = NULL;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    bytesPerPixel = dstCanvas->driver->pfBytesPerPixel();
	cdi_getosdformat( &osdFormat );

    switch (bytesPerPixel)
    {
        case 4:
        {
            if(osdFormat != DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                writeFn = (writeLineFn)&swRenderAxxx32Line;
            else
                writeFn = (writeLineFn)swRenderAxxx32PremultLine;
        }
        break;
        default:
            rc = ERR_DAVINCI_BADPARAM;
			DBG((CVR_ERR, MOD_DAL, "Exit rc = %x\n",rc));
			return rc;
    }
 
    dstCanvasStride = GenUtil_GetCanvasStride(dstCanvas);
    srcCanvasStride = GenUtil_GetCanvasStride(srcCanvas);

	rc = srcCanvas->driver->pfGetPointer(srcCanvas, srcX, srcY, (void**)&sourceData, srcCanvas);
	rc = dstCanvas->driver->pfGetPointer(dstCanvas, dstX, dstY, (void**)&destData, dstCanvas);

	verticalMultiple = dstHeight/srcHeight;
	
    while(srcHeight > 0)
    {
        swRenderAxxx32HorizontalLineMultiple((uint32_t*)sourceData, (uint32_t*)destData , srcWidth ,dstWidth);
		prevDestData = destData;
		destData = destData + (dstCanvasStride * bytesPerPixel);
		/* One line is already formed through swRenderAxxx32HorizontalLineMultiple */
		for ( count = 0 ; count < verticalMultiple-1 ; count++) 
		{
		    writeFn(destData , dstWidth, prevDestData,
                                   WRITEIMAGELINEMODE_COPY, blitParams,
                                   1);
			destData = destData + (dstCanvasStride * bytesPerPixel);
			
		}
        srcHeight--;
		sourceData = sourceData + (srcCanvasStride * bytesPerPixel);
		
    }

	srcCanvas->driver->pfReleasePointer(srcCanvas);
	dstCanvas->driver->pfReleasePointer(dstCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return rc;
}



static void swRenderAxxx32HorizontalLineMultiple(uint32_t *src , uint32_t *dest, uint32_t srcWidth, uint32_t dstWidth)
{
    uint32_t widthCount = 0, multiplCount =0, horizontalMultiple = 0;
	
	horizontalMultiple = dstWidth/srcWidth;
    for(widthCount = 0; widthCount<srcWidth; widthCount++)
    {
        for(multiplCount = 0; multiplCount< horizontalMultiple; multiplCount++)
        {
            *dest = *src;
			dest++;
        }
		src++;
    }
}


static int32_t validateScaledOperationParams(int32_t srcWidth, int32_t srcHeight,int32_t dstWidth, int32_t dstHeight)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));
	if(dstWidth%srcWidth)
	{
	    DBG((MOD_DAL, CVR_ERR, "width not in multiples \n"));
		return ERR_DAVINCI_BADPARAM;
	}

    if(dstHeight%srcHeight)
	{
		DBG((CVR_ERR, MOD_DAL, " Height not in multiples \n"));
		return ERR_DAVINCI_BADPARAM;
	}

	if(dstWidth == srcWidth)
	{
	    DBG((CVR_ERR, MOD_DAL, " src and dst width are same \n"));
		return ERR_DAVINCI_BADPARAM;
	}
	
	if(dstHeight == srcHeight)
	{
	    DBG((CVR_ERR, MOD_DAL, " src and dst height are same \n"));
		return ERR_DAVINCI_BADPARAM;
	}
	DBG((CVR_API, MOD_DAL, "Exit \n"));
	return ERR_DAVINCI_OK;
}

int32_t swRenderLine(void *dest, uint32_t destPixelFormat, uint32_t length,
                                   void *src, uint32_t srcPixelFormat, 
                                   int32_t mode, uint32_t color,
                                   int32_t stride)
{
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "ENTRY: swRenderLine()"));
    if((dest != NULL) && (src != NULL))
    {
        if(destPixelFormat == srcPixelFormat)
        {
            switch(srcPixelFormat)
            {
                case DAVINCI_PIXEL_FORMAT_CLUT8:
                    rc = daVinci2D_clut8_writeline((uint8_t *)dest, length, src, mode, color, stride);
                    break;
                case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    rc = swRenderAxxx4444Writeline((uint16_t *)dest, length, src, mode, color,stride);
                    break;
                case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
                    rc = daVinci2D_argb1555_writeline((uint16_t *)dest, length, src, mode, color,stride);
                    break;
                case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    rc = swRenderAxxx32Line((uint32_t *)dest, length, src, mode, color,stride);
                    break;
                case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    rc = swRenderAxxx32PremultLine((uint32_t *)dest, length, src, mode, color,stride);
                    break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444                     
                case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
                    rc = swRenderXXXA4444Writeline((uint16_t *)dest, length, src, mode, color,stride);
                    break;
#endif
                default:
                    rc = ERR_DAVINCI_NOT_SUPPORTED; 
                    DBG((CVR_WRN, MOD_DV3, " Pixel Format not Found"));
                    break;
            }
       }
       else
       {
            rc = ERR_DAVINCI_NOT_SUPPORTED;
            DBG((CVR_WRN, MOD_DV3, " Feature not supported if dest and src pixel formats are different"));
       }
    }
    else
    {
        rc = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_DV3, " swRenderLine(): Either dest or src pointers is NULL"));
    }
    DBG((CVR_API, MOD_DV3, "EXIT: swRenderLine() with status = %d",rc));
    return rc;
}




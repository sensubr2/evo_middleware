
/* Copyright (C) 2007-2014 Monotype Imaging Inc. All rights reserved. */

/* Confidential Information of Monotype Imaging Inc. */

/* fs_openvg.c */

#include "fs_itype.h"

#ifdef FS_OPENVG

#if defined(FS_BITMAPS) || defined(FS_GRAYMAPS)

#include <VG/openvg.h>
#include "fs_openvg.h"
#include "fs_bitmap.h"
#include "fs_graymap.h"

/*****************************/
/* Public OpenVG functions   */
/*****************************/

/**
* Public function that returns a FS_VGGLYPH object depending on the glyph ID 
* and glyph type. The FS_VGGLYPH object contains metric information and OpenVG data.
* The OpenVG data may either be a VGPath or VGImage object depending on the 
* specified type.
*/
FS_VGGLYPH *FSS_get_VGglyph(_DS_ FS_ULONG id, FS_USHORT type)
{
    FS_VGGLYPH *glyph=0;
    STATE.error = 0;

    if( (type & FS_VGPATHSCALED) || (type & FS_VGPATHUNSCALED) )
    {
        glyph = FSS_get_VGPath(_PS_ id, type);
        return glyph;
    }
    if(type == FS_VGBITMAP)
    {
        glyph = FSS_get_VGImage_bitmap(_PS_ id);
        return glyph;
    }
    if(type == FS_VGGRAYMAP)
    {
        glyph = FSS_get_VGImage_graymap(_PS_ id);
        return glyph;
    }
    STATE.error = ERR_NOT_SUPPORTED;
    return glyph; /* invalid type */
}

/*****************************/
/* Private OpenVG functions  */
/*****************************/

/**
* Private function to get a glyph outline as a VGPath data. 
* This function is called from FS_get_VGglyph.
*/
FS_VGGLYPH* FSS_get_VGPath(_DS_ FS_ULONG id, FS_USHORT type)
{
    FS_ULONG index;
    FS_OUTLINE *outl;
    FS_ULONG glyphSize;
    FS_USHORT num_coord_pairs;
    FS_VGGLYPH *glyph;
    FS_VGPATHDATA *path;
    FS_SHORT in_seg, out_seg;
    FS_ULONG out_p, in_p;
    FS_ULONG pathSegmentsSize, pathDataSize;
    FS_FIXED scale[4];

    STATE.flags |= FLAGS_GRAYSCALE;      /* set grayscale to use autohinting  */ 

    /* save the current scale and lpm */
    SYS_MEMCPY(scale,STATE.scale,16);

    if(type == FS_VGPATHUNSCALED)
    {
        FSS_set_scale(_PS_ 2048<<16,0,0,2048<<16);
        if (STATE.error)
        {
            FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
            return 0;
        }
    }

    /* character id to index */
    index = map_char(_PS_ id, 0);
    if (STATE.error)
        return 0;

    if (check_sfnt(_PS0_))
        return 0;

    if ((STATE.cur_lfnt->fontflags & FONTFLAG_STIK)!=FONTFLAG_STIK && 
        (STATE.cur_lfnt->fnt_type != PFR_TYPE) && 
        (STATE.cur_sfnt->ref_lines[RTGA_BEEN_THERE] == 0))
        get_ref_lines(_PS0_); /* get RTGAH ref lines since not already done */

    /* get data from cache or make it */
#ifdef FS_CACHE_OPENVG
    glyph = find_openvg_in_cache(_PS_ index,type);
    if(glyph)
    {
        if(type == FS_VGPATHUNSCALED)
        {
            /* restore original scale */
            FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
        }
        return glyph;
    }
#endif

    outl = find_or_make_outline(_PS_ STATE.cur_lfnt, STATE.cur_sfnt, id, index);
    if(!outl)
    {
        if(type == FS_VGPATHUNSCALED)
        {
            /* restore original scale */
            FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
        }
        return NULL;
    }

#ifdef FS_STIK
    /* expand the outline if stroke font */
    if ((STATE.cur_lfnt->fontflags & FONTFLAG_STIK) && 
        outl->num && !(outl->type[0] & OUTLINE_CHAR))
    {
        FS_LONG n_types, n_points;

        outl = expand_stik(_PS_ outl,&n_types,&n_points);
        if (!outl)
        {
            if(type == FS_VGPATHUNSCALED)
            {
                /* restore original scale */
                FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
            }
            return NULL;
        }
    }
#endif

    num_coord_pairs = outl->np;
    pathSegmentsSize = outl->num;
    if(pathSegmentsSize % 4) 
        pathSegmentsSize += (4-(pathSegmentsSize%4));  /* pad to 4-byte boundary */
    pathDataSize = 8 * num_coord_pairs;

    /* allocate the FS_VGGLYPH including room for path segments and path data */
    glyphSize = sizeof(FS_VGGLYPH) + sizeof(FS_VGPATHDATA) + pathSegmentsSize + pathDataSize;

    glyph = (FS_VGGLYPH *)FSS_malloc(_PS_ glyphSize);
    if (!glyph)
    {
        if(type == FS_VGPATHUNSCALED)
        {
            /* restore original scale */
            FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
        }
        FSS_free_char(_PS_ outl);
        return NULL;
    }

    glyph->cache_ptr = 0;
    glyph->size = glyphSize;
    glyph->type = type;

    path = (FS_VGPATHDATA *)glyph->vgdata; /* for writing into data area */

    path->numSegments = outl->num;  /* may be zero for space character */
    path->numCoord = num_coord_pairs;
    if(path->numSegments)
    {
        path->pathSegments = (FS_BYTE *)glyph + sizeof(FS_VGGLYPH) + sizeof(FS_VGPATHDATA);
        path->pathData  = (FS_FLOAT *)(path->pathSegments + pathSegmentsSize);
    }
    else
    {
        path->pathSegments = 0;
        path->pathData = 0;
    }

    if(type == FS_VGPATHUNSCALED)
    {
        glyph->lo_x = FixDiv(outl->lo_x,2048<<16);
        glyph->lo_y = FixDiv(outl->lo_y,2048<<16);
        glyph->hi_x = FixDiv(outl->hi_x,2048<<16);
        glyph->hi_y = FixDiv(outl->hi_y,2048<<16);
        glyph->i_dx = 0;
        glyph->i_dy = 0;
        glyph->dx = FixDiv(outl->dx,2048<<16);
        glyph->dy = FixDiv(outl->dy,2048<<16);
        path->scale = 1.0f/2048.0f;
    }
    else
    {
        glyph->lo_x = outl->lo_x;
        glyph->lo_y = outl->lo_y;
        glyph->hi_x = outl->hi_x;
        glyph->hi_y = outl->hi_y;
        glyph->i_dx = outl->i_dx;
        glyph->i_dy = outl->i_dy;
        glyph->dx   = outl->dx;
        glyph->dy   = outl->dy;
        path->scale = 1.0f;
    }

    if(outl->num)
    {
        FS_BYTE  *pathSegments = path->pathSegments;
        FS_FLOAT *pathData = path->pathData;

        /* convert outl data into VGPath data */
        out_seg = 0;
        in_p  = 0;
        out_p = 0;

        /* for each outline segment store the euivalent vg segment */
        for(in_seg=0;in_seg<outl->num;in_seg++)
        {
            FS_BYTE in, out;
            /*    iType outline type to vg pathSegment */
            in = outl->type[in_seg] & 0x7F;  /* because the hi bit is used for a flag */
            switch(in)
            {
            case FS_MOVETO:
                out = VG_MOVE_TO_ABS;
                break;
            case FS_LINETO:
                out = VG_LINE_TO_ABS;
                break;
            case FS_QUADTO:
                out = VG_QUAD_TO_ABS;
                break;
            case FS_CUBETO:
                out = VG_CUBIC_TO_ABS;
                break;
            default:
                {    /* this "can't happen" */
                    if(type == FS_VGPATHUNSCALED)
                    {
                        /* restore original scale */
                        FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
                    }
                    FSS_free_char(_PS_ outl);
                    return NULL;
                }
            }
            pathSegments[out_seg++] = out;

            /*    iType outline type to vg pathSegment */
            
            /*    put coordinate */
            switch(in)
            {
            case FS_CUBETO:
                pathData[out_p++] = (FS_FLOAT)((double)outl->x[in_p  ]/65536.0);
                pathData[out_p++] = (FS_FLOAT)((double)outl->y[in_p++]/65536.0);
                /* FALLTHROUGH */
            case FS_QUADTO:
                pathData[out_p++] = (FS_FLOAT)((double)outl->x[in_p  ]/65536.0);
                pathData[out_p++] = (FS_FLOAT)((double)outl->y[in_p++]/65536.0);
                /* FALLTHROUGH */
            case FS_MOVETO:    
                /* FALLTHROUGH */
            case FS_LINETO:
                pathData[out_p++] = (FS_FLOAT)((double)outl->x[in_p  ]/65536.0);
                pathData[out_p++] = (FS_FLOAT)((double)outl->y[in_p++]/65536.0);
                break;
            default: break;
            }
        } /* for each outline segment store the euivalent vg segment */
    }

#ifdef FS_CACHE_OPENVG
    save_openvg_to_cache(_PS_ index,glyph,type);
#endif
#ifdef FS_STATS
    if (glyph) made_openvg++;
#endif

    if(type == FS_VGPATHUNSCALED)
    {
        /* restore original scale */
        FSS_set_scale(_PS_ scale[0],scale[1],scale[2],scale[3]);
    }
    FSS_free_char(_PS_ outl);

    return glyph;
}

/**
* Private function to get a glyph as grayscale VGImage data. 
* This function is called from FS_get_VGglyph when a OpenVG object of type
* FS_VGGRAYMAP is requested. It returns a FS_VGGLYPH containing a VGImage
* object of type VG_A_8 (8-bit alpha grayscale).
*/
FS_VGGLYPH* FSS_get_VGImage_graymap(_DS_ FS_ULONG id)
{
    FS_USHORT index;
    FS_GRAYMAP *gmap;
    FS_VGGLYPH *glyph;
    FS_VGIMAGEDATA *image;
    FS_USHORT width, height;
    FS_BYTE *src, *dst;
    FS_ULONG glyphSize;
    FS_SHORT y;

    /* character id to index */
    index = map_char(_PS_ id, 0);
    if (STATE.error)
        return 0;

    if (check_sfnt(_PS0_))
        return 0;

    if ((STATE.cur_lfnt->fontflags & FONTFLAG_STIK)!=FONTFLAG_STIK && 
        (STATE.cur_lfnt->fnt_type != PFR_TYPE) && 
        (STATE.cur_sfnt->ref_lines[RTGA_BEEN_THERE] == 0))
        get_ref_lines(_PS0_); /* get RTGAH ref lines since not already done */

    /* find in cache or we have to make it */
#ifdef FS_CACHE_OPENVG
    glyph = find_openvg_in_cache(_PS_ index,FS_VGGRAYMAP);
    if(glyph)
    {
        return glyph;
    }
#endif
    
    gmap = get_graymap(_PS_ id, index, FS_MAP_GRAYMAP8,0,0);
    if(!gmap)
        return NULL;

    glyphSize = sizeof(FS_VGGLYPH) + 2*sizeof(FS_USHORT) + sizeof(FS_BYTE *) + gmap->width*gmap->height;

    glyph = (FS_VGGLYPH *)FSS_malloc(_PS_ glyphSize);
    if (!glyph)
    {
        FSS_free_char(_PS_ gmap);
        return NULL;
    }

    glyph->cache_ptr = 0;
    glyph->size = glyphSize;
    glyph->type = FS_VGGRAYMAP;
    glyph->lo_x = (FS_FIXED)(gmap->lo_x)<<16;
    glyph->lo_y = (FS_FIXED)(gmap->hi_y - gmap->height)<<16;
    glyph->hi_x = (FS_FIXED)(gmap->lo_x + gmap->width)<<16;
    glyph->hi_y = (FS_FIXED)(gmap->hi_y)<<16;
    glyph->i_dx = gmap->i_dx;
    glyph->i_dy = gmap->i_dy;
    glyph->dx   = gmap->dx;
    glyph->dy   = gmap->dy;

    /* copy iType data into image data */
    /* input data format is 8 bits / pixel, output is 8 bits per pixel   */
    image = (FS_VGIMAGEDATA *)glyph->vgdata;
    image->width  = width  = gmap->width;
    image->height = height = gmap->height;
    image->stride = gmap->bpl;

    if(!gmap->bpl)   /* space character */
    {
        FSS_free_char(_PS_ gmap);
        return glyph;
    }
    src = gmap->bits;
    dst = image->pixels + width*(height-1);
    for (y=0; y<height; y++)
    {
        SYS_MEMCPY(dst,src,width);
        src += width;
        dst -= width;
    }

    FSS_free_char(_PS_ gmap);
#ifdef FS_CACHE_OPENVG
    save_openvg_to_cache(_PS_ index,glyph,FS_VGGRAYMAP);
#endif
#ifdef FS_STATS
    if (glyph) made_openvg++;
#endif
    return glyph;
}

/**
* Private function to get a glyph as monochrome VGImage data. 
* This function is called from FS_get_VGglyph when a OpenVG object of type
* FS_VGBITMAP is requested. It returns a FS_VGGLYPH containing a VGImage
* object of type VG_BW_1 (1-bit monochrome bitmap).
*/
FS_VGGLYPH* FSS_get_VGImage_bitmap(_DS_ FS_ULONG id)
{
    FS_USHORT   index;
    FS_BITMAP   *bmap;
    FS_VGGLYPH  *glyph;
    FS_VGIMAGEDATA *image;
    FS_BYTE     *dst, *src;
    FS_SHORT    width, height;
    FS_ULONG glyphSize;
    FS_SHORT x, y;
    FS_BYTE src_mask, dst_mask;
    
    /* character id to index */
    index = map_char(_PS_ id, 0);
    if (STATE.error)
        return 0;

    if (check_sfnt(_PS0_))
        return 0;
    /* no need to get RTGAH ref lines for bitmaps */

    /* find in cache or we have to make it */
#ifdef FS_CACHE_OPENVG
    glyph = find_openvg_in_cache(_PS_ index,FS_VGBITMAP);
    if(glyph)
    {
        return glyph;
    }
#endif
    
    bmap = get_bitmap(_PS_ id, index,FS_VGBITMAP);
    if(!bmap)
        return NULL;

    glyphSize = 46 + bmap->bpl*bmap->height;

    glyph = (FS_VGGLYPH *)FSS_calloc(_PS_ glyphSize);
    if (!glyph)
    {
        FSS_free_char(_PS_ bmap);
        return NULL;
    }

    glyph->cache_ptr = 0;
    glyph->size = glyphSize;
    glyph->type = FS_VGBITMAP;
    glyph->lo_x = (FS_FIXED)(bmap->lo_x)<<16;
    glyph->lo_y = (FS_FIXED)(bmap->hi_y - bmap->height)<<16;
    glyph->hi_x = (FS_FIXED)(bmap->lo_x + bmap->width)<<16;
    glyph->hi_y = (FS_FIXED)(bmap->hi_y)<<16;
    glyph->i_dx = bmap->i_dx;
    glyph->i_dy = bmap->i_dy;
    glyph->dx   = bmap->dx;
    glyph->dy   = bmap->dy;
    
    image = (FS_VGIMAGEDATA *)glyph->vgdata;
    image->width  = width  = bmap->width;
    image->height = height = bmap->height;
    image->stride = bmap->bpl;

    if(!bmap->bpl)   /* space character */
    {
        FSS_free_char(_PS_ bmap);
        return glyph;
    }

    /* convert and copy iType data into VGImage data */
    /* input data format is 1 bit / pixel, MSB is position 0;        **
    ** output is 1 bit per pixel, LSB is position 0                  */

    for (y=0; y<height; y++)
    {
        src_mask = 0x80;
        dst_mask = 1;

        src = bmap->bits + bmap->bpl * y;
        dst = image->pixels + bmap->bpl * (height - y -1);
        for (x=0; x<width; x++)
        {
            if (!src_mask)
            {
                src_mask = 0x80;
                dst_mask = 1;
                dst++;
                src++;
                *dst = (*src & src_mask) ? dst_mask : 0;
                src_mask = src_mask >> 1;
                dst_mask = dst_mask << 1;
            }
            else
            {
                *dst = (*src & src_mask) ? *dst | dst_mask : *dst;
                src_mask = src_mask >> 1;
                dst_mask = dst_mask << 1;
            }
        }
    }

    FSS_free_char(_PS_ bmap);
#ifdef FS_CACHE_OPENVG
    save_openvg_to_cache(_PS_ index,glyph,FS_VGBITMAP);
#endif
#ifdef FS_STATS
    if (glyph) made_openvg++;
#endif
    return glyph;
}

#else
#error OpenVG support requires FS_BITMAPS or FS_GRAYMAPS be defined
#endif /* if defined(FS_BITMAPS) || defined(FS_GRAYMAPS) */

#endif /* FS_OPENVG */

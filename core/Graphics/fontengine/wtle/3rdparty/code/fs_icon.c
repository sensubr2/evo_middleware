
/* Copyright (C) 2001-2014 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_icon.c */


#include "fs_itype.h"
#ifdef FS_ICONS
/**
 * 'Icon' table -- must start on a LONG boundary, contains the following data:
 *
 * Note: raster icons are now supported through CBLC/CBDT tables
 *
 * FS_ULONG tag  = tag_Icon;           'Icon'
 * FS_LONG  version = 2;               current supported version
 * FS_LONG num_entries;                number of icons in table
 * FS_ULONG entries[num_entries];      must be in ascending numerical order
 * FS_ULONG offsets[num_entries+1];    offset from start of table, must be in ascending numerical order
 * [ icon 0 ]
 * [ icon 1 ]
 *   ...
 * [ icon num_entries-1 ]
 *
 *
 * entries are composed of 32 bits:
 *    <USHORT id, BYTE xppm, BYTE yppm >
 * the short is in big-endian byte order.
 * Non-zero xppm, yppm indicated a RASTER icon (no longer used).
 * Zero values for xppm, yppm indicate VECTOR icon.
 *
 */

/* local private functions */
static FS_VOID scale_icon_metrics(FS_GLYPHMAP *icon,
                                  FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11,
                                  FS_USHORT unitsPerEm);

/**
* query the icon table for the requested glyph index and return a FS_GLYPHMAP if found.
* The metrics for vector icons must be scaled using the current scale transformation
* and unitsPerEm.
* The index provided is only guaranteed to point to an icon with the proper key.
* This routine must further search for the proper icon index given the requested icon
* type and current scale size.
*/
FS_GLYPHMAP *get_icon(_DS_ FS_USHORT gIndex, FS_USHORT type)
{
    SFNT *sfnt;
    LFNT *lfnt;
    SENV *senv;
    TTF *ttf;
    FS_ULONG num, entry, minEntry, maxEntry;
    FS_ULONG key, offset, *entries, offsets[2], length;
    FS_USHORT metricType = 0;
    FS_GLYPHMAP *icon;
    FS_BYTE *data;

    STATE.error = SUCCESS;

    lfnt = STATE.cur_lfnt; /* set in map_char */
    sfnt = STATE.cur_sfnt;
    if (!lfnt || !sfnt)
    {
        STATE.error = ERR_NO_CURRENT_SFNT;
        return 0;
    }
    ttf = (FS_VOID *)(lfnt->fnt);

    if (!ttf || !ttf->icon_offset)
    {
        STATE.error = ERR_NO_ICONS;
        return 0;
    }

    senv = (SENV *)(sfnt->senv);

    /* check tag and version */
    offset = ttf->icon_offset;

    ttf_read_buf(_PS_ ttf, offset, 8, (FS_BYTE *)&offsets[0]);

    offsets[0] = SWAPL(offsets[0]);
    offsets[1] = SWAPL(offsets[1]);

    /* iType 2.3 Supported Icon table version 1.
    *  Patch and later versions now have width and height fields,
    *  which requires Icon table version 2.
    */
    if (offsets[0] != TAG_Icon || offsets[1] != 2 /* Version 2 */)
    {
        STATE.error = ERR_TABLE_UNSUPPORTED;
        return 0;
    }
    offset += 8;

    /* see how many icons there are */
    ttf_read_buf(_PS_ ttf, offset, 4, (FS_BYTE *)&num);
    offset += 4;
    num = SWAPL(num);

    /* validate gIndex */
    gIndex -= ttf->maxp->numGlyphs;
    if (gIndex >= num)
    {
        STATE.error = ERR_BAD_ICON_INDEX;
        return 0;
    }

    /* read entries array */
#ifdef FS_MEM_DBG
    STATE.memdbgid = "icon->entries";
#endif
    entries = (FS_ULONG *)ttf_read(_PS_ ttf, offset, 4 * num);
    if (entries == 0)
        return 0;

    /* get the key from the requested index and define search range */
    entry = SWAPL(entries[gIndex]);
    minEntry = entry & 0xFFFF0000;
    maxEntry = (entry < 0xFFFF0000) ? (minEntry + 0x10000) : 0xFFFF0000;

    /* no size involved with vector icons */
    key = minEntry;

    /* possibly search for the entry that matches key */
    if (entry > key)
    {
        while ( (gIndex > 0) && (entry >= minEntry) )
        {
            gIndex--;
            entry = SWAPL(entries[gIndex]);
            if (entry == key)
                break;
        }
    }
    else if (entry < key)
    {
        num -= 1;
        while ( (gIndex < num) && (entry < maxEntry) )
        {
            gIndex++;
            entry = SWAPL(entries[gIndex]);
            if (entry == key)
                break;
        }
    }

    FSS_free(_PS_ entries);
    if (entry != key)
    {
        STATE.error = ERR_BAD_ICON_INDEX;
        return 0;
    }

    /* now have a valid icon gIndex               */
    /* advance offset to the start of the entries */
    offset += 4 * num;

    /* read the index-th and 1+index-th element of the offset table */
    offset += 4 * gIndex;
    ttf_read_buf(_PS_ ttf, offset, 8, (FS_BYTE *)&offsets[0]);

#if NEED_TO_SWAP
    offsets[0] = SWAPL(offsets[0]);
    offsets[1] = SWAPL(offsets[1]);
#endif

    offset = ttf->icon_offset + offsets[0];
    length = offsets[1] - offsets[0];

    /* allocate the data */
#ifdef FS_MEM_DBG
    STATE.memdbgid = "icon(data)";
#endif
    data = (FS_BYTE *)FSS_malloc(_PS_ length);
    if (data == (FS_BYTE *)NULL)
        return 0;

    /* read data from table */
    ttf_read_buf(_PS_ ttf, offset, length, data);

    if (type == FS_MAP_VECTOR_ICON)
        metricType = (FS_USHORT)(*data);
    else
        return 0;

    /* allocate glyph map and transfer data */
    num = sizeof(FS_GLYPHMAP) + length - 12; /* glyphmap + data - (smallGlyphMetric + metricType)*/

#ifdef FS_MEM_DBG
    STATE.memdbgid = "icon";
#endif
    icon = (FS_GLYPHMAP *) FSS_malloc(_PS_ num);
    if (icon == (FS_GLYPHMAP *)NULL)
    {
        FSS_free(_PS_ data);
        return 0;
    }
    icon->size = num;
    icon->bitsPerPixel = 0; /* not applicable */
    icon->bpl = 0;  /* not applicable */
    icon->embedded = 0;
    icon->type = type;

    {
        icon->height = (FS_SHORT)GET_xWORD(data + 2);
        icon->width = (FS_SHORT)GET_xWORD(data + 4);
        icon->lo_x = (FS_SHORT)GET_xWORD(data + 6);
        icon->hi_y = (FS_SHORT)GET_xWORD(data + 8);
        icon->i_dx = (FS_SHORT)GET_xWORD(data + 10);
        if (metricType == 1)
        {
            /* bigGlyphMetrics */
            icon->i_dy = (FS_SHORT)GET_xWORD(data + 12);
            SYS_MEMCPY(icon->bits, data + 18, length - 18);
        }
        else
        {
            /* smallGlyphMetrics */
            icon->i_dy = 0;
            SYS_MEMCPY(icon->bits, data + 12, length - 12);
        }
        icon->dx = (FS_FIXED)(icon->i_dx << 16);
        icon->dy = (FS_FIXED)(icon->i_dy << 16);
    }

    FSS_free(_PS_ data);
    /* icons are not being cached currently */
    icon->cache_ptr = 0;

    /* scale metrics for vector icons */
    if (type == FS_MAP_VECTOR_ICON)
    {
        FS_FIXED s00 = STATE.scale[0];
        FS_FIXED s01 = STATE.scale[1];
        FS_FIXED s10 = STATE.scale[2];
        FS_FIXED s11 = STATE.scale[3];
        FS_USHORT unitsPerEm = ttf->head->unitsPerEm;

        if (senv->vanilla)
        {
            icon->width = FS_ROUND((LongMulDiv(s00, icon->width, unitsPerEm)));
            icon->height = FS_ROUND((LongMulDiv(s11, icon->height, unitsPerEm)));
            icon->lo_x = FS_ROUND((LongMulDiv(s00, icon->lo_x, unitsPerEm)));
            icon->hi_y = FS_ROUND((LongMulDiv(s11, icon->hi_y, unitsPerEm)));
            icon->i_dx = FS_ROUND((LongMulDiv(s11, icon->i_dx, unitsPerEm)));
            icon->i_dy = FS_ROUND((LongMulDiv(s11, icon->i_dy, unitsPerEm)));
            icon->dx = (FS_FIXED)(icon->i_dx << 16);
            icon->dy = (FS_FIXED)(icon->i_dy << 16);
        }
        else
        {
            scale_icon_metrics(icon, s00, s01, s10, s11, unitsPerEm);
        }
    }

    if (icon)
        STATE.error = SUCCESS;

    return icon;
}

/**
* scale the bounding box and escapement of an icon using a non-vanilla scale transformation
*/
static FS_VOID scale_icon_metrics(FS_GLYPHMAP *icon,
                                  FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11,
                                  FS_USHORT unitsPerEm)
{
    FS_FIXED lo_x, hi_y, width, height, ppm;
    FS_FIXED cx, cy, cx2, cy2, x, y, x1, y1;
    FS_FIXED units = ((FS_FIXED)unitsPerEm) << 16;
    FIXED_VECTOR v;

    /* normalized quantities */
    lo_x = FixDiv(((FS_FIXED)(icon->lo_x)) << 16, units);
    hi_y = FixDiv(((FS_FIXED)(icon->hi_y)) << 16, units);
    width = FixDiv(((FS_FIXED)(icon->width)) << 16, units);
    height = FixDiv(((FS_FIXED)(icon->height)) << 16, units);

    /* center of icon bounding box */
    cx = (FS_FIXED)(lo_x + (width >> 1));
    cy = (FS_FIXED)(hi_y - (height >> 1));

    /* rotated center point */
    cx2 = FixMul(s00, cx) + FixMul(s01, cy);
    cy2 = FixMul(s10, cx) + FixMul(s11, cy);

    /* corner of bounding box translated to origin */
    x1 = lo_x - cx;
    y1 = hi_y - cy;

    /* scale the point and translate to new rotated center point */
    x = FixMul(s00, x1) + FixMul(s01, y1);
    y = FixMul(s10, x1) + FixMul(s11, y1);
    icon->lo_x = FS_ROUND((x + cx2));
    icon->hi_y = FS_ROUND((y + cy2));

    /* scale height and width */
    v.x = -s10;
    v.y = s00;
    fixed_norm(&v);
    ppm = FixMul(s01, v.x) + FixMul(s11, v.y);
    icon->width = FS_ROUND(FixMul(ppm, width));
    icon->height = FS_ROUND(FixMul(ppm, height));

    /* scale advance */
    x1 = (FS_FIXED)(icon->i_dx << 16);
    x1 = FixDiv(x1, units);
    y1 = (FS_FIXED)(icon->i_dy << 16);
    y1 = FixDiv(y1, units);
    x = FixMul(s00, x1) + FixMul(s01, y1);
    y = FixMul(s10, x1) + FixMul(s11, y1);
    icon->i_dx = FS_ROUND(x);
    icon->i_dy = FS_ROUND(y);
    icon->dx = (FS_FIXED)(icon->i_dx << 16);
    icon->dy = (FS_FIXED)(icon->i_dy << 16);
}

/*************************************************************/
#ifdef FS_DUMP
FS_VOID dump_icon(FS_GLYPHMAP *icon)
{
    FS_SHORT width, height, lo_x, hi_y, i_dx, i_dy;
    FS_FIXED dx, dy;

    width = icon->width;
    height = icon->height;
    lo_x = icon->lo_x;
    hi_y = icon->hi_y;
    i_dx = icon->i_dx;
    i_dy = icon->i_dy;
    dx = icon->dx;
    dy = icon->dy;

    FS_PRINTF(("w=%d h=%d lo_x=%d hi_y=%d i_dx=%d i_dy=%d dx=%f dy=%f\n",
               width, height, lo_x, hi_y, i_dx, i_dy, dx / 65536., dy / 65536.));

    if (icon->type == FS_MAP_VECTOR_ICON)
    {
        FS_LONG iconsize = icon->size - sizeof(FS_GLYPHMAP);
        FS_BYTE *p = icon->bits;

        while (iconsize--)
        {
            FS_PRINTF(("%c", *p++));
        }
        FS_PRINTF(("\n"));
    }
}
#endif /* FS_DUMP */
/*************************************************************/
#endif /* FS_ICONS */

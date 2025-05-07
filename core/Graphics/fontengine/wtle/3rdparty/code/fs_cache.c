
/* Copyright (C) 2001-2008, 2015-2016 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_cache.c */

#include "fs_itype.h"

#ifdef FS_CACHE
#ifdef FS_EDGE_RENDER
#include "adf.h"
#endif
/* all user accessible flags relevant to caching */
/* Note that the "one-bit-set" version of each on/off pair should be used in
    this define: it is used as a bitmask below */
#define FLAGS_USER_CACHE (FLAGS_EMBOSSED | FLAGS_ENGRAVED \
    | FLAGS_OUTLINED_1PIXEL | FLAGS_OUTLINED_2PIXEL   | FLAGS_OUTLINEBOLD \
    | FLAGS_SOFTENED_ON \
    | FLAGS_HINTS_OFF       | FLAGS_DROPOUTS_ON       | FLAGS_CHECK_CONTOUR_WINDING_ON \
    | FLAGS_VERTICAL_ON     | FLAGS_VERTICAL_ROTATE_RIGHT_ON | FLAGS_VERTICAL_ROTATE_LEFT_ON \
    | FLAGS_OUTLINED_UNFILLED | FLAGS_OUTLINED_FILLED \
    | FLAGS_OUTLINED_SOFT   | FLAGS_ADD_WEIGHT \
    | FLAGS_DEFAULT_CSM_ON  | FLAGS_MAZ_ON            | FLAGS_GRAYSCALE_ON \
    | FLAGS_AUTOHINT_OFF    | FLAGS_FORCE_AUTOHINT | FLAGS_AUTOHINT_YONLY_ON)

/****************************************************************/
#ifdef FS_DUMP
static FS_VOID dump_cache_bucket(CACHE_ENTRY *c, FS_BOOLEAN refd)
{
    if (c)
    {
        CACHE_ENTRY *p;
        for (p = c; (p != 0); p = (CACHE_ENTRY *)(p->next))
        {
            if (!refd || (p->ref_counter > 0))
                FS_PRINTF(("\tsfnt=%p, lpm=%d type=%5d index=%3d data=%p ref_count=%lu prev=%p next=%p\n",
                           (FS_VOID *)p->sfnt, p->sfnt->senv->yppm,
                           p->type, p->index, p->data, (long)p->ref_counter, (FS_VOID *)(p->prev),
                           (FS_VOID *)(p->next)));
        }
    }
    else
    {
        FS_PRINTF(("\t-- EMPTY --\n"));
    }
}

FS_VOID dump_cache(FILECHAR *s, CACHE_ENTRY **cache, FS_BOOLEAN refd)
{
    FS_USHORT i;


    FS_PRINTF(("%s\n", s));
    for (i = 0; i < CACHE_MOD; i++)
    {
        FS_PRINTF(("cache[%d]\n", i));
        dump_cache_bucket(cache[i], refd);
    }
}
#endif

/****************************************************************/
/****************************************************************/
/****************************************************************/

#define MAKE_HASH(a,b,c) (FS_USHORT)(((FS_ULONG)a * (FS_ULONG)b * (FS_ULONG)c) % CACHE_MOD)

FS_VOID *find_in_cache(_DS_ FS_USHORT type, FS_ULONG index, FS_SHORT phase)
{
    SFNT *sfnt;
    CACHE_ENTRY *p, *head, **cache;
    FS_USHORT hash;
    FS_BYTE add_weight = 0;
    FS_ULONG flags;
    FS_SHORT  n_pixel_outl;
    FS_USHORT outline_width = STATE.outline_width;
    FS_FIXED  opacity = STATE.outline_opacity;
    FS_BOOLEAN isBBOX = 0;
#ifdef FS_STIK
    LFNT *lfnt;
    FS_SHORT stik;
    FS_SHORT sw = 1;
#endif

#ifdef FS_PSEUDO_BOLD
    FS_SHORT bw = 0;
#endif

#ifdef FS_EDGE_RENDER
    ADF_F32        outsideCutoff = 0;
    ADF_F32        insideCutoff = 0;
    ADF_F32        gamma = 0;
    FS_BOOLEAN     edge_type = 0;
    if ( (type <= CACHE_ADF_GRAYMAP) )
    {
        edge_type = 1;
        if (STATE.flags & FLAGS_DEFAULT_CSM_ON)
        {
            insideCutoff  = STATE.insideCutoff  + STATE.insideCutoffAdj;
            outsideCutoff = STATE.outsideCutoff + STATE.outsideCutoffAdj;
            gamma = STATE.gamma;
        }
        else
        {
            insideCutoff  = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.insideCutoff;
            outsideCutoff = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.outsideCutoff;
            gamma = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.gamma;
        }
    }
#endif

#ifdef FS_STATS
    cache_calls++;
#endif /* FS_STATS */

    if (type == CACHE_OUTLINE)
    {
        if (STATE.flags & FLAGS_ADD_WEIGHT)
        {
            add_weight = 1;
            STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
        }
        STATE.flags &= FLAGS_NO_EFFECT;
        STATE.flags &= FLAGS_NO_GRAYMAP_EFFECT;
        STATE.flags &= FLAGS_DEFAULT_CSM_OFF;
    }
    flags = STATE.flags & FLAGS_USER_CACHE;

    sfnt = STATE.cur_sfnt;
    if (!sfnt)
    {
        STATE.error = ERR_NO_CURRENT_SFNT;
        return 0;
    }

    n_pixel_outl = (FS_SHORT)(STATE.flags &
                              (FLAGS_OUTLINED_UNFILLED | FLAGS_OUTLINED_FILLED | FLAGS_OUTLINED_SOFT));

    cache = STATE.server->cache;

#if defined(FS_STIK)
    lfnt = STATE.cur_lfnt;
    stik = (lfnt->fontflags & FONTFLAG_STIK) == FONTFLAG_STIK;
    if (stik)
    {
        sw = FS_ROUND(STATE.lpm * STATE.stroke_pct);
        sw = MAX(1, sw);
    }
#endif

#ifdef FS_PSEUDO_BOLD
    if ( (add_weight) && (type == CACHE_OUTLINE) )
        bw = 0;
    else
        bw = FS_ROUND(STATE.lpm * (STATE.bold_pct + STATE.cur_typeset.tfntarray[STATE.cur_font].cfnt->bold_pct));
#endif

    if (type == CACHE_BBOX_GMAP4    || type == CACHE_BBOX_GMAP2 ||
        type == CACHE_BBOX_GMAP8    || type == CACHE_BBOX_ADF4  ||
        type == CACHE_BBOX_ADF2     || type == CACHE_BBOX_ADF8  ||
        type == CACHE_BBOX_RGBv4    || type == CACHE_BBOX_RGBv8 ||
        type == CACHE_BBOX_RGBh4    || type == CACHE_BBOX_RGBh8 )
    {
        isBBOX = 1;
    }

    hash = MAKE_HASH((unsigned long)sfnt, type, index);

    for (p = head = (CACHE_ENTRY *)(cache[hash]); p; p = (CACHE_ENTRY *)(p->next))
    {

#ifdef FS_STATS
        cache_probes++;
#endif

        if ((SFNT *)(p->sfnt) == sfnt && p->type == type && p->flags == flags && p->index == index

#ifdef FS_STIK
                /* if a stik font then ... it's an outline OR the stroke width must match */
                && (!stik || type == CACHE_OUTLINE || p->stroke_width == sw)
#endif

#ifdef FS_PSEUDO_BOLD
                /* the bold_width must match too */
                && (p->bold_width == bw)
#endif

#ifdef FS_PHASED
                /* the phases must match too */
                && (p->phase == phase)
#endif

#ifdef FS_EDGE_RENDER
                && ( !(edge_type) ||
                     ( (p->insideCutoff == insideCutoff) && (p->outsideCutoff == outsideCutoff )
                       && (p->gamma == gamma)))
#endif
                /* if n-pixel outline then it's an outline OR                       */
                /* it's a bitmap or phased graymap and the outline_width matches OR */
                /* it's a graymap and the outline_width AND opacity matches         */
                && ( !n_pixel_outl ||
                     type == CACHE_OUTLINE ||
                     ( ((type == CACHE_BITMAP ) || (type == CACHE_BBOX_BMAP)) && (p->outline_width == outline_width) ) ||
                     ( (p->outline_width == outline_width) && (p->outline_opacity == opacity) &&
                       ((type == CACHE_GRAYMAP      || type == CACHE_GRAYMAP2     ||
                        type == CACHE_GRAYMAP8     || type == CACHE_ADF_GRAYMAP  ||
                        type == CACHE_ADF_GRAYMAP2 || type == CACHE_ADF_GRAYMAP8 ||
                        type == CACHE_ADF_RGBv4    || type == CACHE_ADF_RGBv8   || 
                        type == CACHE_ADF_RGBh4    || type == CACHE_ADF_RGBh8    ) || isBBOX)
                     )
                   ) /* end of !n_pixel_outl condition */

        ) /* end of "p->sfnt==sfnt ..." conditional */
        {
            /* move to front of list */
            if (p != head)
            {
                /* was LRU */
                if (p == (CACHE_ENTRY *)(head->prev))
                {
                    cache[hash] = p;
                    p->next = head;
                    head->prev = p;
                    p->prev->next = 0;
                }
                else
                {
                    /* unlink p */
                    if (p->prev)
                        p->prev->next = p->next;
                    if (p->next)
                        p->next->prev = p->prev;

                    /* move p to head of list */
                    p->prev = head->prev;
                    p->next = head;
                    head->prev = p;
                    cache[hash] = p;
                }
            }

            /* increment the cache entry ref_count */
            p->ref_counter++;

            /* increment the SFNT's active_count if the cache entry
            changed to be active from non-active */
            if ( p->ref_counter == 1 )
                p->sfnt->active_count++;

            /* update hints info. according to the cache entry */
            STATE.any_hints = p->any_hints;

            /* return the character data */
            return (FS_BYTE *)(p->data);
        }
    } /* for p */

#ifndef FS_PHASED
    (void)phase; /* fix compiler warning */
#endif
    return 0; /* not found in cache */
}

/****************************************************************/
FS_LONG save_to_cache(_DS_ FS_USHORT type, FS_ULONG index, FS_SHORT phase, FS_BYTE *data)
{
    SFNT *sfnt;
    CACHE_ENTRY *p, *head, **cache;
    FS_USHORT hash;
    FS_LONG *size = (FS_LONG *)data;
    FS_LONG max_size = FS_CACHE_MAX_SIZE;
    FS_BYTE add_weight = 0;
    FS_ULONG flags;
#if defined(FS_STIK)
    int stik;
#endif

    if (type == CACHE_OUTLINE)
    {
        if (STATE.flags & FLAGS_ADD_WEIGHT)
        {
            add_weight = 1;
            STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
        }
        STATE.flags &= FLAGS_NO_EFFECT;
        STATE.flags &= FLAGS_NO_GRAYMAP_EFFECT;
        STATE.flags &= FLAGS_DEFAULT_CSM_OFF;
    }
    flags = STATE.flags & FLAGS_USER_CACHE;

    /* ? no data */
    if (data == 0)
        return STATE.error = SUCCESS;

    if (type == CACHE_ADF_RGBv4 || type == CACHE_ADF_RGBv8 ||
        type == CACHE_ADF_RGBh4 || type == CACHE_ADF_RGBh8 )
        max_size <<= 2;

    /* ? too big to cache ... quit gracefully */
    size++; /* size is second pointer in data */
    if (*size > max_size)
    {
#ifdef FS_STATS
        uncached_too_big++;
#endif
        return STATE.error = SUCCESS;
    }

    /* what are we looking at */
    sfnt = STATE.cur_sfnt;
    if (!sfnt)
        return STATE.error = ERR_NO_CURRENT_SFNT;
    cache = STATE.server->cache;

    hash = MAKE_HASH((unsigned long)sfnt, type, index); /* regular glyph cache */

    /* make a new hash entry and fill it */
#ifdef FS_MEM_DBG
    STATE.memdbgid = "CACHE_ENTRY";
#endif
#ifdef FS_NO_FS_LUMP
    p = (CACHE_ENTRY *)FSS_calloc(_PS_ sizeof(CACHE_ENTRY));
#else
    p = CACHE_ENTRY_calloc(_PS0_);
#endif
    if (p == 0)
        return STATE.error;

    p->flags = flags;
    p->sfnt  = sfnt;
    p->type = type;
    p->index = (FS_USHORT)index;
    p->data  = data;
    p->ref_counter = 1;

    p->outline_width = STATE.outline_width;
    p->outline_opacity = STATE.outline_opacity;
#if defined(FS_STIK)
    stik = (STATE.cur_lfnt->fontflags & FONTFLAG_STIK) == FONTFLAG_STIK;
    if (stik)
    {
        FS_SHORT temp = FS_ROUND(STATE.lpm * STATE.stroke_pct);
        p->stroke_width = MAX(1, temp);
    }
    else
        p->stroke_width = 0;
#endif

#ifdef FS_PSEUDO_BOLD
    if (add_weight)
        p->bold_width = 0;
    else
        p->bold_width = FS_ROUND(STATE.lpm * (STATE.bold_pct + STATE.cur_typeset.tfntarray[STATE.cur_font].cfnt->bold_pct));
#endif

#ifdef FS_PHASED
    p->phase = phase;
#else
    (void)phase; /* fix compiler warning */
#endif

#ifdef FS_EDGE_RENDER
    if ( (type <= CACHE_ADF_GRAYMAP) )
    {
        if (STATE.flags & FLAGS_DEFAULT_CSM_ON)
        {
            p->insideCutoff  = STATE.insideCutoff  + STATE.insideCutoffAdj;
            p->outsideCutoff = STATE.outsideCutoff + STATE.outsideCutoffAdj;
            p->gamma = STATE.gamma;
        }
        else
        {
            p->insideCutoff = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.insideCutoff;
            p->outsideCutoff = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.outsideCutoff;
            p->gamma = STATE.cur_typeset.tfntarray[STATE.cur_font].adfRenderAttrs.gamma;
        }
    }
#endif

    /* prepend to proper hash bucket */
    head = (CACHE_ENTRY *)(cache[hash]);
    if (head)
    {
        p->prev = head->prev;
        p->next = head;
        head->prev = p;
        cache[hash] = p;
    }
    else
    {
        p->prev = p;
        p->next = 0;
        cache[hash] = p;
    }

    /* Set p->data's backpointer into the cache. */
    /* Pretending they are all FS_BITMAP's does */
    /* assume that the cache_ptr is in the same */
    /* location for all cached object structures */
    ((FS_BITMAP *)(p->data))->cache_ptr = p;

    /* bump the SFNT's cached_count and active_count */
    sfnt->cache_count++;
    sfnt->active_count++;
    p->any_hints = STATE.any_hints; /* store hints info. for cache entry */
    return STATE.error = SUCCESS;
}

/****************************************************************/

/* delete all cache entries for the SFNT */
FS_VOID delete_fs_cache(_DS_ SFNT *sfnt)
{
    CACHE_ENTRY **cache, *p, *head, *lru, *next;
    FS_USHORT i;

    cache = STATE.server->cache;
    for (i = 0; i < CACHE_MOD; i++)
    {
        for (p = head = (CACHE_ENTRY *)(cache[i]); p; p = (CACHE_ENTRY *)(next))
        {
            next = p->next;
            if ((SFNT *)(p->sfnt) == sfnt)
            {
                if (p->ref_counter != 0)
                {
                    /* this shouldn't ever happen */
                    STATE.error = ERR_FONT_IN_USE;
                    return;
                }
                lru = (CACHE_ENTRY *)(head->prev);

                /* ? singleton ... kill the entire chain */
                if ((CACHE_ENTRY *)(p->prev) == p)
                    cache[i] = 0;
                else if (p == head)
                {
                    cache[i] = p->next;
                    head = (CACHE_ENTRY *)(cache[i]);
                    cache[i]->prev = p->prev;
                }
                else if (p == lru)
                {
                    head->prev = lru->prev;
                    lru->prev->next = 0;
                }
                else
                {
                    p->next->prev = p->prev;
                    p->prev->next = p->next;
                }
                /* now REALLY free the data and the cache_entry */
                FSS_free(_PS_ (FS_BYTE *)(p->data));
#ifdef FS_NO_FS_LUMP
                FSS_free(_PS_ p);
#else
                CACHE_ENTRY_free(_PS_ p);
#endif
            }
        }
    }
    /* the sfnt now has no cached characters */
    sfnt->cache_count = 0;
    sfnt->active_count = 0;
}
#endif /* FS_CACHE */

/****************************************************************/
/* now functions for specific cache types */

/****************************************************************/
/****************************************************************/
#ifdef FS_CACHE_ADVANCE
FS_ADVANCE* find_advance_in_cache(_DS_ FS_ULONG index, FS_USHORT type)
{
    FS_ADVANCE *advance;
    FS_USHORT cache_type;
#ifdef FS_EDGE_RENDER
    FS_FIXED insideCutoff, outsideCutoff, cutoff;
#endif
    FS_ULONG flags = STATE.flags;

    STATE.flags |= FLAGS_GRAYSCALE;      /* set grayscale as default */
    STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
    STATE.flags &= FLAGS_NO_EFFECT;
    STATE.flags &= FLAGS_NO_GRAYMAP_EFFECT;
    STATE.flags &= FLAGS_DEFAULT_CSM_OFF;

    if (type & FS_MAP_RASTER_ICON) {
        STATE.flags = 0; /* Cache uses flag field to identify between bitmap and graymap but it does not effect for color emoji or raster icon. */
        cache_type = CACHE_ADVANCE_RASTER_ICON;
    }
#ifdef FS_EDGE_RENDER
    else if(type & (FS_MAP_EDGE_GRAYMAP4|FS_MAP_EDGE_RGBv4|FS_MAP_EDGE_RGBh4))
        cache_type = CACHE_ADVANCE_ADF4;
    else if(type & (FS_MAP_EDGE_GRAYMAP8|FS_MAP_EDGE_RGBv8|FS_MAP_EDGE_RGBh8))
        cache_type = CACHE_ADVANCE_ADF8;
    else if (type & FS_MAP_EDGE_GRAYMAP2)
        cache_type = CACHE_ADVANCE_ADF2;
#endif
    else if (type & FS_MAP_GRAYMAP4)
        cache_type = CACHE_ADVANCE_GMAP4;
    else if (type & FS_MAP_GRAYMAP8)
        cache_type = CACHE_ADVANCE_GMAP8;
    else if (type & FS_MAP_GRAYMAP2)
        cache_type = CACHE_ADVANCE_GMAP2;
    else if (type & FS_MAP_BITMAP)
    {
        cache_type = CACHE_ADVANCE_BMAP;
        STATE.flags &= ~FLAGS_GRAYSCALE;      /* no autohinting for bitmaps */
    }
    else
    {
        STATE.flags = flags;
        return 0;
    }

#ifdef FS_EDGE_RENDER
    /* save current cutoff values and state flag */
    insideCutoff  = STATE.insideCutoff;
    outsideCutoff = STATE.outsideCutoff;

    if(cache_type <= CACHE_ADF_GRAYMAP)
    {
        /* get the CSM values for Edge cache types */
        if((type & FS_MAP_DISTANCEFIELD))
        {   /* use standard CSM values for distance fields */
            /* compute appropriate CSM values to get a distance field */
            cutoff = FIXED_ONE + 10486*STATE.lpm; /* 1.0 + 0.16*STATE.lpm */
            FS_set_csm(_PS_ cutoff, -cutoff, FIXED_ONE);
            FS_set_flags(_PS_ FLAGS_DEFAULT_CSM_ON);
            STATE.flags |= FLAGS_GRAYSCALE;  /* use grayscale autohinting if applicable */
        }
        else
        {
            LFNT *lfnt = STATE.cur_lfnt;
            TTF *ttf;
            TFNT *tfnt = &STATE.cur_typeset.tfntarray[STATE.cur_font];

            if (lfnt==0)
                return 0;

            /* get CSM values from the adfh table, if present */
            ttf = (TTF *)(lfnt->fnt);
            if (!ttf)
                return 0;

            /* get the CSM data for this glyph index from the adfh table   */
            /* If the font does not contain CSM value for this glyph index */
            /* and scale, use the defaults in STATE. Otherwise search the  */
            /* ADFH table for the appropriate CSM values based on scale.   */
            adfGetCSMValues(_PS_ ttf,index,&tfnt->adfRenderAttrs);

            /* apply any user adjustments */
            tfnt->adfRenderAttrs.insideCutoff  += STATE.insideCutoffAdj;
            tfnt->adfRenderAttrs.outsideCutoff += STATE.outsideCutoffAdj;
        }
    }
#endif /* FS_EDGE_RENDER */

    advance = (FS_ADVANCE *)find_in_cache(_PS_ cache_type, index, 0);

#ifdef FS_STATS
    if (advance) cached_advance++;
#endif

#ifdef FS_EDGE_RENDER
    if((type & FS_MAP_DISTANCEFIELD))
    {
        STATE.insideCutoff = insideCutoff;
        STATE.outsideCutoff = outsideCutoff;
    }
#endif

    STATE.flags = flags;
    return advance;
}

FS_LONG save_advance_to_cache(_DS_ FS_ULONG index, FS_USHORT type, FS_ADVANCE *p)
{
    FS_USHORT cache_type;
    FS_ULONG flags = STATE.flags;
    FS_LONG error;

    STATE.flags |= FLAGS_GRAYSCALE;      /* set grayscale as default */
    STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
    STATE.flags &= FLAGS_NO_EFFECT;
    STATE.flags &= FLAGS_NO_GRAYMAP_EFFECT;
    STATE.flags &= FLAGS_DEFAULT_CSM_OFF;

    if (type & FS_MAP_RASTER_ICON) {
        STATE.flags = 0; /* Cache uses flag field to identify between bitmap and graymap but it does not effect for color emoji or raster icon. */
        cache_type = CACHE_ADVANCE_RASTER_ICON;
    } else if(type & (FS_MAP_EDGE_GRAYMAP4|FS_MAP_EDGE_RGBv4|FS_MAP_EDGE_RGBh4))
        cache_type = CACHE_ADVANCE_ADF4;
    else if(type & (FS_MAP_EDGE_GRAYMAP8|FS_MAP_EDGE_RGBv8|FS_MAP_EDGE_RGBh8))
        cache_type = CACHE_ADVANCE_ADF8;
    else if (type & FS_MAP_EDGE_GRAYMAP2)
        cache_type = CACHE_ADVANCE_ADF2;
    else if (type & FS_MAP_GRAYMAP4)
        cache_type = CACHE_ADVANCE_GMAP4;
    else if (type & FS_MAP_GRAYMAP8)
        cache_type = CACHE_ADVANCE_GMAP8;
    else if (type & FS_MAP_GRAYMAP2)
        cache_type = CACHE_ADVANCE_GMAP2;
    else if (type & FS_MAP_BITMAP)
    {
        cache_type = CACHE_ADVANCE_BMAP;
        STATE.flags &= ~FLAGS_GRAYSCALE;      /* no autohinting for bitmaps */
    }
    else
    {
        STATE.flags = flags;
        return 0;
    }

    error = save_to_cache(_PS_ cache_type, index, 0, (FS_BYTE *)p);

    STATE.flags = flags;

    return error;
}
#endif /* FS_CACHE_ADVANCE */

#ifdef FS_CACHE_BOUNDINGBOX
FS_BOUNDINGBOX* find_bbox_in_cache(_DS_ FS_ULONG index, FS_USHORT type)
{
    FS_BOUNDINGBOX *bbox;
    FS_USHORT cache_type;
#ifdef FS_EDGE_RENDER
    FS_FIXED insideCutoff, outsideCutoff, cutoff;
#endif
    FS_ULONG flags = STATE.flags;

    STATE.flags |= FLAGS_GRAYSCALE;      /* set grayscale as default */

    if ((type & FS_MAP_ANY_EDGE_SUBPIXEL) == 0) /* effects are not needed for subpixel case*/
    {
        STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
        STATE.flags &= FLAGS_DEFAULT_CSM_OFF;
    }

    if (type & FS_MAP_RASTER_ICON) {
        STATE.flags = 0; /* Cache uses flag field to identify between bitmap and graymap but it does not effect for color emoji or raster icon. */
        cache_type = CACHE_BBOX_RASTER_ICON;
    } else if (type & FS_MAP_GRAYMAP4)
        cache_type = CACHE_BBOX_GMAP4;
    else if (type & FS_MAP_GRAYMAP8)
        cache_type = CACHE_BBOX_GMAP8;
    else if (type & FS_MAP_GRAYMAP2)
        cache_type = CACHE_BBOX_GMAP2;
#ifdef FS_EDGE_RENDER
    else if (type & (FS_MAP_EDGE_GRAYMAP4))
        cache_type = CACHE_BBOX_ADF4;
    else if (type & FS_MAP_DISTANCEFIELD)
        cache_type = CACHE_BBOX_ADF8;
    else if (type & (FS_MAP_EDGE_GRAYMAP8))
        cache_type = CACHE_BBOX_ADF8;
    else if (type & FS_MAP_EDGE_GRAYMAP2)
        cache_type = CACHE_BBOX_ADF2;
    else if (type & FS_MAP_EDGE_RGBv4)
        cache_type = CACHE_BBOX_RGBv4;
    else if (type & FS_MAP_EDGE_RGBv8)
        cache_type = CACHE_BBOX_RGBv8;
    else if (type & FS_MAP_EDGE_RGBh4)
        cache_type = CACHE_BBOX_RGBh4;
    else if (type & FS_MAP_EDGE_RGBh8)
        cache_type = CACHE_BBOX_RGBh8;
#endif
    else if (type & FS_MAP_BITMAP)
    {
        cache_type = CACHE_BBOX_BMAP;
        STATE.flags &= ~FLAGS_GRAYSCALE;      /* no autohinting for bitmaps */
    }
    else
    {
        STATE.flags = flags;
        return 0;
    }

#ifdef FS_EDGE_RENDER
    /* save current cutoff values and state flag */
    insideCutoff  = STATE.insideCutoff;
    outsideCutoff = STATE.outsideCutoff;

    if(cache_type <= CACHE_ADF_GRAYMAP)
    {
        /* get the CSM values for Edge cache types */
        if((type & FS_MAP_DISTANCEFIELD))
        {   /* use standard CSM values for distance fields */
            /* compute appropriate CSM values to get a distance field */
            cutoff = FIXED_ONE + 10486*STATE.lpm; /* 1.0 + 0.16*STATE.lpm */
            FS_set_csm(_PS_ cutoff, -cutoff, FIXED_ONE);
            FS_set_flags(_PS_ FLAGS_DEFAULT_CSM_ON);
            STATE.flags |= FLAGS_GRAYSCALE;  /* use grayscale autohinting if applicable */
        }
        else
        {
            LFNT *lfnt = STATE.cur_lfnt;
            TTF *ttf;
            TFNT *tfnt = &STATE.cur_typeset.tfntarray[STATE.cur_font];

            if (lfnt==0)
                return 0;

            /* get CSM values from the adfh table, if present */
            ttf = (TTF *)(lfnt->fnt);
            if (!ttf)
                return 0;

            /* get the CSM data for this glyph index from the adfh table   */
            /* If the font does not contain CSM value for this glyph index */
            /* and scale, use the defaults in STATE. Otherwise search the  */
            /* ADFH table for the appropriate CSM values based on scale.   */
            adfGetCSMValues(_PS_ ttf,index,&tfnt->adfRenderAttrs);

            /* apply any user adjustments */
            tfnt->adfRenderAttrs.insideCutoff  += STATE.insideCutoffAdj;
            tfnt->adfRenderAttrs.outsideCutoff += STATE.outsideCutoffAdj;
        }
    }
#endif /* FS_EDGE_RENDER */

    bbox = (FS_BOUNDINGBOX *)find_in_cache(_PS_ cache_type, index, 0);

#ifdef FS_STATS
    if (bbox) cached_bbox++;
#endif

#ifdef FS_EDGE_RENDER
    if((type & FS_MAP_DISTANCEFIELD))
    {
        STATE.insideCutoff = insideCutoff;
        STATE.outsideCutoff = outsideCutoff;
    }
#endif

    STATE.flags = flags;
    return bbox;
}

FS_LONG save_bbox_to_cache(_DS_ FS_ULONG index, FS_USHORT type, FS_BOUNDINGBOX *p)
{
    FS_USHORT cache_type;
    FS_LONG ret;
#ifdef FS_EDGE_RENDER
    FS_FIXED insideCutoff, outsideCutoff, cutoff;
#endif
    FS_ULONG flags = STATE.flags;

    STATE.flags |= FLAGS_GRAYSCALE;      /* set grayscale as default */

    if ((type & FS_MAP_ANY_EDGE_SUBPIXEL) == 0) /* effects are not needed for subpixel case*/
    {
        STATE.flags &= FLAGS_ADD_WEIGHT_OFF;
        STATE.flags &= FLAGS_DEFAULT_CSM_OFF;
    }

    if (type & FS_MAP_RASTER_ICON) {
        STATE.flags = 0; /* Cache uses flag field to identify between bitmap and graymap but it does not effect for color emoji or raster icon. */
        cache_type = CACHE_BBOX_RASTER_ICON;
    } else if (type & FS_MAP_EDGE_GRAYMAP4)
        cache_type = CACHE_BBOX_ADF4;
    else if (type & FS_MAP_DISTANCEFIELD)
        cache_type = CACHE_BBOX_ADF8;
    else if (type & FS_MAP_EDGE_GRAYMAP8)
        cache_type = CACHE_BBOX_ADF8;
    else if (type & FS_MAP_EDGE_GRAYMAP2)
        cache_type = CACHE_BBOX_ADF2;
    else if (type & FS_MAP_GRAYMAP4)
        cache_type = CACHE_BBOX_GMAP4;
    else if (type & FS_MAP_GRAYMAP8)
        cache_type = CACHE_BBOX_GMAP8;
    else if (type & FS_MAP_GRAYMAP2)
        cache_type = CACHE_BBOX_GMAP2;
    else if (type & FS_MAP_EDGE_RGBv4)
        cache_type = CACHE_BBOX_RGBv4;
    else if (type & FS_MAP_EDGE_RGBv8)
        cache_type = CACHE_BBOX_RGBv8;
    else if (type & FS_MAP_EDGE_RGBh4)
        cache_type = CACHE_BBOX_RGBh4;
    else if (type & FS_MAP_EDGE_RGBh8)
        cache_type = CACHE_BBOX_RGBh8;
    else if (type & FS_MAP_BITMAP)
    {
        cache_type = CACHE_BBOX_BMAP;
        STATE.flags &= ~FLAGS_GRAYSCALE;      /* no autohinting for bitmaps */
    }
    else {
        STATE.flags = flags;
        return 0;
    }

#ifdef FS_EDGE_RENDER
    /* save current cutoff values and state flag */
    insideCutoff  = STATE.insideCutoff;
    outsideCutoff = STATE.outsideCutoff;

    if(cache_type <= CACHE_ADF_GRAYMAP)
    {
        /* get the CSM values for Edge cache types */
        if((type & FS_MAP_DISTANCEFIELD))
        {   /* use standard CSM values for distance fields */
            /* compute appropriate CSM values to get a distance field */
            cutoff = FIXED_ONE + 10486*STATE.lpm; /* 1.0 + 0.16*STATE.lpm */
            FS_set_csm(_PS_ cutoff, -cutoff, FIXED_ONE);
            FS_set_flags(_PS_ FLAGS_DEFAULT_CSM_ON);
            STATE.flags |= FLAGS_GRAYSCALE;  /* use grayscale autohinting if applicable */
        }
        else
        {
            LFNT *lfnt = STATE.cur_lfnt;
            TTF *ttf;
            TFNT *tfnt = &STATE.cur_typeset.tfntarray[STATE.cur_font];

            if (lfnt==0)
                return 0;

            /* get CSM values from the adfh table, if present */
            ttf = (TTF *)(lfnt->fnt);
            if (!ttf)
                return 0;

            /* get the CSM data for this glyph index from the adfh table   */
            /* If the font does not contain CSM value for this glyph index */
            /* and scale, use the defaults in STATE. Otherwise search the  */
            /* ADFH table for the appropriate CSM values based on scale.   */
            adfGetCSMValues(_PS_ ttf,index,&tfnt->adfRenderAttrs);

            /* apply any user adjustments */
            tfnt->adfRenderAttrs.insideCutoff  += STATE.insideCutoffAdj;
            tfnt->adfRenderAttrs.outsideCutoff += STATE.outsideCutoffAdj;
        }
    }
#endif /* FS_EDGE_RENDER */

    ret = save_to_cache(_PS_ cache_type, index, 0, (FS_BYTE *)p);

#ifdef FS_EDGE_RENDER
    if((type & FS_MAP_DISTANCEFIELD))
    {
        STATE.insideCutoff = insideCutoff;
        STATE.outsideCutoff = outsideCutoff;
    }
#endif

    STATE.flags = flags;
    return ret;
}
#endif /* FS_CACHE_BOUNDINGBOX */

#ifdef FS_CACHE_OUTLINES
FS_OUTLINE* find_outline_in_cache(_DS_ FS_ULONG index)
{
    FS_OUTLINE *outl;
    FS_ULONG flags = STATE.flags;

    outl = (FS_OUTLINE *)find_in_cache(_PS_ CACHE_OUTLINE, index, 0);
#ifdef FS_STATS
    if (outl) cached_outl++;
#endif
    STATE.flags = flags;
    return outl;
}

FS_LONG save_outline_to_cache(_DS_ FS_ULONG index, FS_OUTLINE *p)
{
    FS_LONG ret;
    FS_ULONG flags = STATE.flags;

    ret = save_to_cache(_PS_ CACHE_OUTLINE, index, 0, (FS_BYTE *)p);

    STATE.flags = flags;
    return ret;
}
#endif /* FS_CACHE_OUTLINES */

/****************************************************************/

#ifdef FS_CACHE_BITMAPS
FS_BITMAP* find_bitmap_in_cache(_DS_ FS_ULONG index)
{
    FS_BITMAP *bmap;

    bmap = (FS_BITMAP *)find_in_cache(_PS_ CACHE_BITMAP, index, 0);
#ifdef FS_STATS
    if (bmap)
        cached_bmap++;
#endif
    return bmap;
}

FS_LONG save_bitmap_to_cache(_DS_ FS_ULONG index, FS_BITMAP *p)
{
    return save_to_cache(_PS_ CACHE_BITMAP, index, 0, (FS_BYTE *)p);
}
#endif /* FS_CACHE_BITMAPS */

#ifdef FS_CACHE_RASTER_ICON
FS_GLYPHMAP* find_raster_icon_in_cache(_DS_ FS_ULONG index)
{
    FS_GLYPHMAP *gmap;
    FS_ULONG flags = STATE.flags;

    STATE.flags = 0; /* Cache uses flag field to identify between bitmap and graymap but it does not effect for color emoji or raster icon. */
    gmap = (FS_GLYPHMAP *)find_in_cache(_PS_ CACHE_RASTER_ICON, index, 0);
#ifdef FS_STATS
    if (gmap)
        cached_raster_icon++;
#endif
    STATE.flags = flags;
    return gmap;
}

FS_LONG save_raster_icon_to_cache(_DS_ FS_ULONG index, FS_GLYPHMAP *p)
{
    FS_LONG err;
    FS_ULONG flags = STATE.flags;

    STATE.flags = 0;
    err = save_to_cache(_PS_ CACHE_RASTER_ICON, index, 0, (FS_BYTE *)p);
    STATE.flags = flags;
    return err;
}
#endif /* FS_CACHE_RASTER_ICON */

/****************************************************************/

#if defined(FS_CACHE_GRAYMAPS) || defined(FS_CACHE_EDGE_GLYPHS)
FS_GRAYMAP* find_graymap_in_cache(_DS_ FS_ULONG index, FS_USHORT cache_type, 
                                  FS_SHORT phasex, FS_SHORT phasey)
{
    FS_SHORT phase = phasex | (phasey<<4);
    FS_GRAYMAP *gmap;

    gmap = (FS_GRAYMAP *)find_in_cache(_PS_ cache_type, index, phase);
#ifdef FS_STATS
    if (gmap) 
        cached_gmap++;
#endif
    return gmap;
}

FS_LONG save_graymap_to_cache(_DS_ FS_ULONG index, FS_GRAYMAP *p,  
                               FS_USHORT cache_type,
                               FS_SHORT phasex, FS_SHORT phasey)
{
    FS_SHORT phase = phasex | (phasey << 4);
    return save_to_cache(_PS_ cache_type, index, phase, (FS_BYTE *)p);
}
#endif /* FS_CACHE_GRAYMAPS or FS_CACHE_EDGE_GLYPHS */

/****************************************************************/

#if defined(FS_OPENVG) && defined(FS_CACHE_OPENVG)
FS_VGGLYPH* find_openvg_in_cache(_DS_ FS_ULONG index, FS_USHORT type)
{
    FS_VGGLYPH *glyph;
    FS_USHORT cache_type;

    if (type & FS_VGPATHSCALED)
        cache_type = CACHE_VGPATHSCALED;
    else if (type & FS_VGPATHUNSCALED)
        cache_type = CACHE_VGPATHUNSCALED;
    else if (type & FS_VGBITMAP)
        cache_type = CACHE_VGBITMAP;
    else if (type & FS_VGGRAYMAP)
        cache_type = CACHE_GRAYMAP;
    else if (type & FS_VGEDGEMAP)
        cache_type = CACHE_VGEDGEMAP;
    else
        return 0;

    glyph = (FS_VGGLYPH *)find_in_cache(_PS_ cache_type, index, 0);
#ifdef FS_STATS
    if (glyph) cached_openvg++;
#endif
    return glyph;
}

FS_LONG save_openvg_to_cache(_DS_ FS_ULONG index, FS_VGGLYPH *p, FS_USHORT type)
{
    FS_USHORT cache_type;

    if (type & FS_VGPATHSCALED)
        cache_type = CACHE_VGPATHSCALED;
    else if (type & FS_VGPATHUNSCALED)
        cache_type = CACHE_VGPATHUNSCALED;
    else if (type & FS_VGBITMAP)
        cache_type = CACHE_VGBITMAP;
    else if (type & FS_VGGRAYMAP)
        cache_type = CACHE_GRAYMAP;
    else if (type & FS_VGEDGEMAP)
        cache_type = CACHE_VGEDGEMAP;
    else
        return 0;

    return save_to_cache(_PS_ cache_type, index, 0, (FS_BYTE *)p);
}
#endif /* FS_OPENVG and FS_CACHE_OPENVG */

/****************************************************************/

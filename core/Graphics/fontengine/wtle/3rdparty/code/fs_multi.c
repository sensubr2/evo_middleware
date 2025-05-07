
/* Copyright (C) 2001-2007 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_multi.c */


/* since we have multiple states (even within a single thread),
 * you must pass the pointers to the current FS_STATE information
 * explicitly to each function.
 *
 * Since it is possible to have multiple FS_STATE objects in a
 * single thread, you may not be able to use the _PS_ macro. You
 * may need to actually use the pointer names ...
 *
 * Note this also means that you may not be able to use the STATE
 * macro ...
 *
 * Since all functions can <potentially> used shared resources
 * we initially use the heavy handed approach of a single mutex
 * for any iType API call.  This is slow but safe.  If speed
 * proves to be an issue we can reduce the granularity of the
 * mutex. This could be faster but unsafe unless carefully done.
 */

#include "fs_port.h"

#ifdef FS_MULTI_THREAD

#include "fs_object.h"
#include "fs_function.h"
#include "fs_mutex.h"
#include "fs_err.h"


/****************************************************************/
FS_LONG FS_init(FS_STATE *sp,  FS_ULONG heap_size)
{
    /* zero the state */
    SYS_MEMSET(sp, 0, sizeof(FS_STATE));

    sp->error = FS_create_mutex(sp);
    if (sp->error)
    {
        return sp->error;
    }
    sp->error = FS_obtain_mutex(sp);
    if (sp->error)
    {
        return sp->error;
    }

    FSS_init(sp, heap_size);
    if (sp->error)
    {
        /* FSS_init() failed, but it cleans up residual before return */
        /* therefore no need to call FSS_exit().   We might want to   */
        /* clean up the above MP-created stuff, though.  TBD.         */
    }
    FS_release_mutex(sp);

    return sp->error;
}

/****************************************************************/
FS_LONG FS_set_font(FS_STATE *sp,  FILECHAR *name)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_set_font(sp, name);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_set_scale(FS_STATE *sp, FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_set_scale(sp, s00, s01, s10, s11);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_scale(FS_STATE *sp, FS_FIXED *s00, FS_FIXED *s01, FS_FIXED *s10, FS_FIXED *s11)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_get_scale(sp, s00, s01, s10, s11);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_USHORT FS_get_design_units(FS_STATE *sp)
{
    FS_USHORT units;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    units = FSS_get_design_units(sp);

    FS_release_mutex(sp);
    return units;
}

/****************************************************************/
FS_LONG FS_set_cmap(FS_STATE *sp, FS_USHORT platform, FS_USHORT encoding)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_set_cmap(sp, platform, encoding);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_cmap(FS_STATE *sp, FS_USHORT *platform, FS_USHORT *encoding)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_get_cmap(sp, platform, encoding);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_OUTLINE *FS_get_outline(FS_STATE *sp, FS_ULONG id)
{
    FS_OUTLINE *outl;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
    {
        return 0;
    }

    outl = FSS_get_outline(sp, id);

    FS_release_mutex(sp);
    return outl;
}

/****************************************************************/
FS_LONG FS_get_gpos_scale(FS_STATE *sp, FS_USHORT index, FS_USHORT *du,
                          FS_FIXED *s00, FS_FIXED *s01, FS_FIXED *s10, FS_FIXED *s11,
                          FS_FIXED *xppm, FS_FIXED *yppm,
                          FS_USHORT *idRangeStart, FS_USHORT *idRangeEnd)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    sp->error = FSS_get_gpos_scale(sp, index, du, s00, s01, s10, s11, xppm, yppm, idRangeStart, idRangeEnd);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_gpos_pts(FS_STATE *sp, FS_USHORT index, FS_USHORT num, FS_USHORT *pts, FS_LONG *x, FS_LONG *y)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    sp->error = FSS_get_gpos_pts(sp, index, num, pts, x, y);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_GLYPHMAP *FS_get_glyphmap(FS_STATE *sp, FS_ULONG id, FS_USHORT type)
{
    FS_GLYPHMAP *gmap;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    gmap = FSS_get_glyphmap(sp, id, type);

    FS_release_mutex(sp);
    return gmap;
}

/****************************************************************/
FS_BITMAP *FS_get_bitmap(FS_STATE *sp, FS_ULONG id)
{
    FS_BITMAP *bmap;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    bmap = FSS_get_bitmap(sp, id);

    FS_release_mutex(sp);
    return bmap;
}

/****************************************************************/
FS_GRAYMAP *FS_get_graymap(FS_STATE *sp, FS_ULONG id)
{
    FS_GRAYMAP *gmap;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    gmap = FSS_get_graymap(sp, id);

    FS_release_mutex(sp);
    return gmap;
}

/****************************************************************/
FS_BOUNDINGBOX *FS_get_boundingbox(FS_STATE *sp, FS_ULONG id, FS_USHORT type)
{
    FS_BOUNDINGBOX *bbox;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    bbox = FSS_get_boundingbox(sp, id, type);

    FS_release_mutex(sp);
    return bbox;
}

/****************************************************************/
FS_LONG FS_get_advance(FS_STATE *sp, FS_ULONG id, FS_USHORT type,
                       FS_SHORT *i_dx, FS_SHORT *i_dy,
                       FS_FIXED *dx, FS_FIXED *dy)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_get_advance(sp, id, type, i_dx, i_dy, dx, dy);

    FS_release_mutex(sp);
    return sp->error;
}


/****************************************************************/
#ifdef FS_PHASED

FS_GLYPHMAP *FS_get_phased(FS_STATE *sp, FS_ULONG id, FS_USHORT type, FS_FIXED posx, FS_FIXED posy)
{
    FS_GLYPHMAP *gmap;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    gmap = FSS_get_phased(sp, id, type, posx, posy);

    FS_release_mutex(sp);
    return gmap;
}

#endif /* FS_PHASED */

/****************************************************************/
#ifdef FS_OPENVG

FS_VGGLYPH *FS_get_VGglyph(FS_STATE *sp, FS_ULONG id, FS_USHORT type)
{
    FS_VGGLYPH *vgmap;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    vgmap = FSS_get_VGglyph(sp, id, type);

    FS_release_mutex(sp);
    return vgmap;
}

#endif /* FS_OPENVG */

/****************************************************************/
FS_LONG FS_get_kerning(FS_STATE *sp, FS_ULONG id1, FS_ULONG id2, FS_FIXED *dx, FS_FIXED *dy)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_get_kerning(sp, id1, id2, dx, dy);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_free_char(FS_STATE *sp, FS_VOID *p)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_free_char(sp, p);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_resize(FS_STATE *sp, FS_ULONG new_size)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_resize(sp, new_size);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_exit(FS_STATE *sp )
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
    {
        return sp->error;
    }

    sp->error = FSS_exit(sp);

    FS_release_mutex(sp);

    FS_delete_mutex(sp);

    return sp->error;
}

/****************************************************************/
FS_LONG FS_add_font(FS_STATE *sp, FILECHAR *name, FILECHAR *path, FS_BYTE *memptr, FS_ULONG index)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_add_font(sp, name, path, memptr, index);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_add_font_with_offset(FS_STATE *sp, FILECHAR *name,
                                FILECHAR *path,
                                FS_BYTE *memptr,
                                FS_ULONG index,
                                FS_ULONG data_offset,
                                FS_ULONG data_length)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_add_font_with_offset(sp, name, path, memptr, index, data_offset, data_length);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_font_name(FS_STATE *sp, FILECHAR *path, FS_BYTE *memptr, FS_ULONG index, FS_ULONG name_len, FILECHAR *name)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_font_name(sp, path, memptr, index, name_len, name);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_load_font(FS_STATE *sp, FILECHAR *path, FS_BYTE *memptr, FS_ULONG index, FS_ULONG name_len, FILECHAR *name)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_load_font(sp, path, memptr, index, name_len, name);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_load_font_with_offset(FS_STATE *sp, FILECHAR *path, FS_BYTE *memptr, FS_ULONG index,
                                 FS_ULONG name_len, FILECHAR *name, FS_ULONG data_offset, FS_ULONG data_length)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_load_font_with_offset(sp, path, memptr, index, name_len,
                                          name, data_offset, data_length);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_delete_font(FS_STATE *sp, FILECHAR *name)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_delete_font(sp, name);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_link_info(FS_STATE *sp, FILECHAR *path, FS_BYTE *memptr, FsLtt*info)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_link_info(sp, path, memptr, info);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_font_path(FS_STATE *sp, FILECHAR *name,
                         FS_BYTE **memptr_p,
                         FILECHAR *path_buffer, FS_ULONG buffer_length,
                         FS_ULONG *index_p,
                         FS_ULONG *offset_p,
                         FS_ULONG *length_p)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_font_path(sp, name, memptr_p,
                                  path_buffer, buffer_length,
                                  index_p, offset_p, length_p);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_name(FS_STATE *sp, FS_ULONG id, FS_ULONG name_len, FILECHAR *name)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_name(sp, id, name_len, name);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_USHORT FS_get_ppem_size(FS_STATE *sp, FS_USHORT pixel_height, FS_USHORT max_ppem)
{
    FS_USHORT ppem;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    ppem = FSS_get_ppem_size(sp, pixel_height, max_ppem);

    FS_release_mutex(sp);
    return ppem;
}

/****************************************************************/
FS_LONG FS_get_glyph_metrics(FS_STATE *sp,  FS_USHORT index,
                             FS_SHORT *lsb, FS_SHORT *aw,
                             FS_SHORT *tsb, FS_SHORT *ah )
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_glyph_metrics(sp, index, lsb, aw, tsb, ah);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_font_metrics(FS_STATE *sp, FONT_METRICS *fm)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_font_metrics(sp, fm);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_ascender_descender_leading(FS_STATE *sp,
        FS_FIXED *ascender,
        FS_FIXED *descender,
        FS_FIXED *leading,
        FsAscDescLeadSource *source)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_ascender_descender_leading(sp,
                                                   ascender,
                                                   descender,
                                                   leading,
                                                   source);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_table_structure(FS_STATE *sp, FS_ULONG tag, FS_VOID *tableptr)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_table_structure(sp, tag, tableptr);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_LONG FS_get_vdmx_pair(FS_STATE *sp, FS_SHORT *yMax, FS_SHORT *yMin)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_get_vdmx_pair(sp, yMax, yMin);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_USHORT FS_map_char(FS_STATE *sp, FS_ULONG id)
{
    FS_USHORT index;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    index = FSS_map_char(sp, id);

    FS_release_mutex(sp);
    return index;
}

/****************************************************************/
FS_ULONG FS_inverse_map_char(FS_STATE *sp, FS_ULONG gi)
{
    FS_ULONG index;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    index = FSS_inverse_map_char(sp, gi);

    FS_release_mutex(sp);
    return index;
}

/****************************************************************/
FS_USHORT FS_map_char_variant(FS_STATE *sp, FS_ULONG id, FS_ULONG varSelector)
{
    FS_USHORT index;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    index = FSS_map_char_variant(sp, id, varSelector);

    FS_release_mutex(sp);
    return index;
}

/****************************************************************/
FS_VOID *FS_calloc(FS_STATE *sp, FS_ULONG n)
{
    FS_VOID *result;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    result = FSS_calloc(sp, n);

    FS_release_mutex(sp);
    return result;
}

/****************************************************************/
FS_VOID *FS_malloc(FS_STATE *sp, FS_ULONG n)
{
    FS_VOID *result;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    result = FSS_malloc(sp, n);

    FS_release_mutex(sp);
    return result;
}

/****************************************************************/
FS_VOID *FS_realloc(FS_STATE *sp, FS_VOID * p, FS_ULONG n)
{
    FS_VOID *result;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    result = FSS_realloc(sp, p, n);

    FS_release_mutex(sp);
    return result;
}

/****************************************************************/
FS_LONG FS_free(FS_STATE *sp, FS_VOID *p)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_free(sp, p);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_BYTE *FS_get_table(FS_STATE *sp, FS_ULONG tag, FS_BYTE mode, FS_ULONG *len)
{
    FS_BYTE *result;

    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return 0;

    result = FSS_get_table(sp, tag, mode, len);

    FS_release_mutex(sp);
    return result;
}

/****************************************************************/
FS_LONG FS_free_table(FS_STATE *sp, FS_VOID *p)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    sp->error = FSS_free_table(sp, p);

    FS_release_mutex(sp);
    return sp->error;
}

/****************************************************************/
FS_STATE *FS_new_client(FS_STATE *sp, FS_ULONG heap_size)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error)
    {
        return 0;
    }
    else
    {
        FS_STATE *state;

        state = FSS_new_client(sp, heap_size);
        if (state)
        {
            state->FS_mutex_ptr = sp->FS_mutex_ptr;
        }

        FS_release_mutex(sp);

        return state;
    }
}

/****************************************************************/
FS_ULONG FS_end_client(FS_STATE *sp)
{
    FS_STATE tmp;

    if (sp == NULL)
        return ERR_INVALID_ADDRESS;

    tmp.FS_mutex_ptr = sp->FS_mutex_ptr;

    sp->error = FS_obtain_mutex(&tmp);
    if (sp->error)
    {
        return sp->error;
    }
    else
    {
        FS_ULONG error;

        error = FSS_end_client(sp);

        FS_release_mutex(&tmp);

        return error;
    }
}

FS_LONG FS_get_available_fonts(FS_STATE *sp, FS_STYLE style, FS_FACE face,
                               FILECHAR **list, FS_ULONG *lstlen)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_get_available_fonts(sp, style, face, list, lstlen);

    FS_release_mutex(sp);
    return sp->error;
}

FS_LONG FS_set_outline(FS_STATE *sp, FS_OUTLINE *outl,
                       FS_BOOLEAN doScaling, FS_USHORT unitsPerEm)
{
    sp->error = FS_obtain_mutex(sp);
    if (sp->error != SUCCESS)
        return sp->error;

    FSS_set_outline(sp, outl, doScaling, unitsPerEm);

    FS_release_mutex(sp);
    return sp->error;
}

#endif /* FS_MULTI_THREAD */

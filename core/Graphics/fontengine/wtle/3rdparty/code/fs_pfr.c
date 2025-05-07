
/* Copyright (C) 2001-2007 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_pfr.c */


#include "fs_object.h"

/********************* IMPORTANT: Please Note:    **********************
 iType can be used to render outline fonts encoded in PFR format, provided
 that such rendering is to be used to achieve compliance with digital TV
 standards developed by DAVIC (ISO/IEC 16500), DVB and/or Digital TV Group.
********************* IMPORTANT: Please Note:    **********************/
#ifdef FS_PFRR        /* conditionally compile entire module */

#include "fs_function.h"
#include "fs_pfr.h"
#include "fs_err.h"
#include "fs_fixed.h"

FS_BYTE *pfr_read_buf(_DS_ PFR *pfr, FS_ULONG offset, FS_ULONG size);
FS_VOID readSnapTables(FS_BYTE *ptr, PFR *p);
static FS_SHORT find_char(_DS_ PFR *pfr, FS_ULONG id);
static FS_VOID get_pfr_chardata(_DS_ FS_BYTE *ptr, PFR *pfr, PFR_SCALEINFO *si, PFR_POINTERINFO *pi,
                         FS_FIXED xPos, FS_FIXED yPos, FS_OUTLINE *outl);
static FS_VOID get_pfr_charsize(_DS_ FS_BYTE *ptr, PFR *pfr, PFR_GETSIZEINFO *si);
static FS_VOID get_pfr_chardata_simple(FS_BYTE *ptr, PFR_SCALEINFO *si, PFR_POINTERINFO *pi,
                                FS_FIXED xPos, FS_FIXED yPos, FS_OUTLINE *outl);
static FS_VOID get_pfr_charsize_simple(FS_BYTE *ptr, PFR_GETSIZEINFO *si);
FS_VOID process_pfr_hints(PFR *pfr, PFR_SCALEINFO *, PFR_GETSIZEINFO *si, PFR_POINTERINFO *pi, FS_OUTLINE *outl);
static FS_VOID add_pair(FS_FIXED o, FS_FIXED n, FS_FIXED *oldv, FS_FIXED *newv, FS_SHORT *num);
static FS_VOID sort_hints(int n, FS_FIXED *oldv, FS_FIXED *newv);
extern FS_LONG check_scale_pfr(_DS_ PFR *pfr, FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11);


FS_VOID *load_pfr(_DS_ FILECHAR *path, FS_BYTE *memptr, FS_ULONG index,
                  FS_FILE *fp)
{
    PFR pfrtemp = {0}, *pfr;
    FS_BYTE *ptr = (FS_BYTE *)memptr;
    FS_SHORT i;
    FS_LONG fontBctSize = 0L;
    FS_BYTE flags;
    FS_LONG offs;
    FS_LONG physFontMaxSize;
    FS_LONG physFontMaxSizeHighByte;
    FS_LONG physFontSectionOffset;
    FS_BYTE *savep;

    pfrtemp.memptr = memptr;
    pfrtemp.path = path;
    pfrtemp.fp = fp;

    /* file based font ? */
    if (path) {
        ptr = pfr_read_buf(_PS_ & pfrtemp, 0, 58);
        if (STATE.error) {
            return 0;
        }
    }

    if (!ptr) {
        STATE.error = ERR_FONT_NOT_FOUND;
        return 0;
    }

    savep = ptr;
    if (*ptr++ != 'P')
        return 0;
    if (*ptr++ != 'F')
        return 0;
    if (*ptr++ != 'R')
        return 0;
    if (*ptr++ != '0')
        return 0;

    ptr += 18;

    {
        FS_SHORT maxSize = GETSWAP16(ptr);
        physFontMaxSize = (FS_LONG) maxSize;
    }
    ptr += 5;

    physFontSectionOffset = GETSWAP24(ptr);
    ptr += 3;

    pfrtemp.gpsMaxSize = GETSWAP16(ptr);
    ptr += 2;

    pfrtemp.gpsSectionSize = GETSWAP24(ptr);
    ptr += 3;

    pfrtemp.gpsSectionOffset = GETSWAP24(ptr);
    ptr += 3;

    pfrtemp.maxBlueValues = *ptr++;
    pfrtemp.maxXorus = *ptr++;
    pfrtemp.maxYorus = *ptr++;
    physFontMaxSizeHighByte = *ptr++;

    physFontMaxSize += 65536L * physFontMaxSizeHighByte;

    flags = *ptr++;
    pfrtemp.pfntInvertBitmap = flags & 0x2;
    pfrtemp.pfrBlackPixel = flags & 0x1;

    ptr += 9;


    pfrtemp.nPhysFonts = GETSWAP16(ptr);
    ptr += 2;

    pfrtemp.maxStemSnapVsize = *ptr++;
    pfrtemp.maxStemSnapHsize = *ptr++;

    pfrtemp.maxChars = GETSWAP16(ptr);


    /* if file based pointer need to free memory allocated
       inside pfr_read_buf, otherwise, no memory to free
    */
    if (!memptr && fp)
        FSS_free(_PS_ savep);

    if ((FS_USHORT)index > pfrtemp.nPhysFonts)
        return 0;

    offs = physFontSectionOffset;
    /* skip to the requested physical font */
    while (index > 0) {
        ptr = pfr_read_buf(_PS_ & pfrtemp, offs, physFontMaxSize);
        if (!ptr || STATE.error) {
            return 0;
        }

        ptr += 15;
        offs += 15;

        flags = *ptr++;
        offs++;

        if ((flags & 0x4) == 0) {
            ptr += 2;
            offs += 2;
        }

        if (flags & 0x80) {
            FS_BYTE nExtraItems = *ptr++;
            offs++;
            fontBctSize = 0;

            for (i = 0; i < nExtraItems; i++) {
                FS_BYTE size = *ptr++;
                FS_BYTE eType = *ptr++;
                offs = size + 2;

                if (eType == 1)
                    fontBctSize = GETSWAP24(ptr);
                ptr += size;
            }
        }

        {
            FS_LONG nAuxBytes = GETSWAP24(ptr);
            ptr += 3 + nAuxBytes;
            offs += 3 + nAuxBytes;
        }

        {
            FS_BYTE nBlueValues = *ptr;
            offs += 1 + nBlueValues * 2;
            ptr  += 1 + nBlueValues * 2;
        }


        offs += 6;
        ptr += 6;

        {

            FS_SHORT nCharacters = GETSWAP16(ptr);
            ptr += 2;
            offs += 2;

            if (flags & 2)
                offs += 2 * nCharacters;
            else
                offs += nCharacters;

            if (flags & 4)
                offs += 2 * nCharacters;

            if (flags & 8)
                offs += nCharacters;

            if (flags & 0x10)
                offs += 2 * nCharacters;
            else
                offs += nCharacters;

            if (flags & 0x20)
                offs += 3 * nCharacters;
            else
                offs += 2 * nCharacters;
        }

        /* skip over bitmaps */
        offs += fontBctSize;

        /* if file based pointer need to free memory allocated
           inside pfr_read_buf, otherwise, no memory to free
        */
        if (!memptr && fp)
            FSS_free(_PS_ ptr);

        index--;

    }

    /* now get correct font */
    ptr = pfr_read_buf(_PS_ & pfrtemp, offs, physFontMaxSize);
    if (STATE.error || !ptr) {
        return 0;
    }

    /* first get total size of font */
    {
        FS_BYTE nBlueValues;
        FS_BYTE sshSize = (FS_BYTE)0;
        FS_BYTE ssvSize = (FS_BYTE)0;
        FS_SHORT nCharacters;
        FS_LONG size;

        savep = ptr;

        ptr += 14;

        flags = *ptr++;

        if ((flags & 0x4) == 0) {
            ptr += 2;
        }

        if (flags & 0x80) {
            FS_BYTE nExtraItems = *ptr++;
            /*fontBctSize = 0;*/

            for (i = 0; i < nExtraItems; i++) {
                FS_BYTE esize = *ptr++;
                FS_BYTE eType = *ptr++;

                /****
                if(eType == 1)
                    fontBctSize = GETSWAP24(ptr);
                ****/
                if (eType == 3) {
                    sshSize = (*ptr) & 0xf;
                    ssvSize = (*ptr) >> 4;
                }

                ptr += esize;
            }
        }

        {
            FS_LONG nAuxBytes = GETSWAP24(ptr);
            ptr += 3 + nAuxBytes;
        }

        {
            nBlueValues = *ptr;
            ptr  += 1 + nBlueValues * 2;
        }


        ptr += 6;


        nCharacters = GETSWAP16(ptr);

        size = (((FS_SHORT)sizeof(PFR) + 2) & 0xfffc) +
               (((nBlueValues + 3) & 0xfc) + ((sshSize + 3) & 0xfc) + ((ssvSize + 3) & 0xfc)) * 2 +
               sizeof(PFR_CHARRECORD) * nCharacters;

#ifdef FS_MEM_DBG
        STATE.memdbgid = "pfr";
#endif
        pfr = (PFR *)FSS_calloc(_PS_ size);

        if (!pfr)
            return 0;

        SYS_MEMCPY(pfr, &pfrtemp, sizeof(PFR));
        pfr->memptr = memptr;
        pfr->fp = fp;
        pfr->path = path;


        pfr->blueValues = (FS_SHORT *)((FS_BYTE *)pfr + (((FS_SHORT)sizeof(PFR) + 3) & 0xfffc)); /* put blue vals at end of PFR */
        pfr->hSnapValues = pfr->blueValues + ((nBlueValues + 3) & 0xfc);
        pfr->vSnapValues = pfr->hSnapValues + ((sshSize + 3) & 0xfc);
        pfr->characters = (PFR_CHARRECORD *)(pfr->vSnapValues + ((ssvSize + 3) & 0xfc));

        ptr = savep;

    }


    pfr->fontRefNumber = GETSWAP16(ptr);
    ptr += 2;

    pfr->outlineResolution = GETSWAP16(ptr);
    ptr += 2;

    pfr->metricsResolution = GETSWAP16(ptr);
    ptr += 2;

    pfr->xMin = GETSWAP16(ptr);
    ptr += 2;

    pfr->yMin = GETSWAP16(ptr);
    ptr += 2;

    pfr->xMax = GETSWAP16(ptr);
    ptr += 2;

    pfr->yMax = GETSWAP16(ptr);
    ptr += 2;

    pfr->flags = *ptr++;

    if ((pfr->flags & 0x4) == 0) {
        pfr->standardSetWidth = GETSWAP16(ptr);
        ptr += 2;
    }

    if (pfr->flags & 0x80) {
        FS_BYTE nExtraItems = *ptr++;

        for (i = 0; i < nExtraItems; i++) {
            FS_BYTE size = *ptr++;
            FS_BYTE eType = *ptr++;

            switch (eType) {
            case 1:
                ptr += size;
                break;

            case 2:
#ifdef FS_MEM_DBG
                STATE.memdbgid = "pfr->name";
#endif
                pfr->name = FS_strdup(_PS_ (FILECHAR *)ptr);
                ptr += size;
                break;

            case 3:
                readSnapTables(ptr, pfr);
                ptr += size;
                break;

            default:
                ptr += size;
                break;
            }
        }
    }

    {
        FS_SHORT blocklen;
        FS_SHORT blocktype;
        FS_LONG nAuxBytes = GETSWAP24(ptr);
        ptr += 3;

        while (nAuxBytes) {
            blocklen = GETSWAP16(ptr);
            ptr += 2;

            blocktype = GETSWAP16(ptr);
            ptr += 2;

            if (blocklen == 0 && blocktype == 0)
                break;

            if (blocktype == 2) {
                ptr += 10;
                pfr->ascent = GETSWAP16(ptr);
                ptr += 2;

                pfr->descent = GETSWAP16(ptr);
                ptr += 6;

                pfr->externalleading = GETSWAP16(ptr);
                ptr += blocklen - 22;
            } else {
                ptr += blocklen - 4;
            }
        }

    }

    pfr->nBlueValues = *ptr++;


    for (i = 0; i < pfr->nBlueValues; i++) {
        pfr->blueValues[i] = GETSWAP16(ptr);
        ptr += 2;
    }

    pfr->blueFuzz = *ptr++;
    pfr->blueScale = *ptr++;

    pfr->stdVW = GETSWAP16(ptr);
    ptr += 2;

    pfr->stdHW = GETSWAP16(ptr);
    ptr += 2;

    pfr->nCharacters = GETSWAP16(ptr);
    ptr += 2;


    for (i = 0; i < pfr->nCharacters; i++) {
        if (pfr->flags & 2) {
            pfr->characters[i].charCode = GETSWAP16(ptr);
            ptr += 2;
        } else {
            pfr->characters[i].charCode = (FS_SHORT)(*ptr++);
        }

        if (pfr->flags & 4) {
            pfr->characters[i].charSetWidth = GETSWAP16(ptr);
            ptr += 2;
        } else
            pfr->characters[i].charSetWidth = pfr->standardSetWidth;

        if (pfr->flags & 8) {
            pfr->characters[i].asciiCodeValue = (FS_BYTE)(*ptr++);
        }

        if (pfr->flags & 0x10) {
            pfr->characters[i].gpsSize = GETSWAP16(ptr);
            ptr += 2;
        } else {
            pfr->characters[i].gpsSize = (FS_SHORT)(*ptr++);
        }

        if (pfr->flags & 0x20) {
            pfr->characters[i].gpsOffset = GETSWAP24(ptr);
            ptr += 3;
        } else {
            FS_SHORT gpsOffset;
            gpsOffset = GETSWAP16(ptr);
            pfr->characters[i].gpsOffset = (FS_LONG)gpsOffset;
            ptr += 2;
        }
    }

    /* if file based pointer need to free memory allocated
       inside pfr_read_buf, otherwise, no memory to free
    */
    if (!memptr && fp)
        FSS_free(_PS_ savep);

    return pfr;
}

FS_BYTE *pfr_read_buf(_DS_ PFR *pfr, FS_ULONG offset, FS_ULONG size)
{

    FS_BYTE *ptr;

    /* ? read 0 bytes ... just return */
    if (size == 0)
        return 0;

    if (pfr->memptr) {
        return (pfr->memptr + offset);
    }

    else if (pfr->fp) {
#ifdef FS_MEM_DBG
        STATE.memdbgid = "pfr_read_buf";
#endif
        ptr = (FS_BYTE *)FSS_malloc(_PS_ size);
        if (ptr == 0 || STATE.error)
            return 0;

        /* do the file IO */
        FS_seek(_PS_ pfr->fp, offset, SEEK_SET);
        FS_read(_PS_ pfr->fp, ptr, size);
        return ptr;
    }

    return 0;

}




FS_VOID readSnapTables(FS_BYTE *ptr, PFR *p)
{
    FS_LONG i;

    p->nHSnapValues = (*ptr) >> 4;
    p->nVSnapValues = (*ptr) & 0xf;
    ptr++;


    for (i = 0; i < p->nVSnapValues; i++) {
        p->vSnapValues[i] = GETSWAP16(ptr);
        ptr += 2;
    }

    for (i = 0; i < p->nHSnapValues; i++) {
        p->hSnapValues[i] = GETSWAP16(ptr);
        ptr += 2;
    }


}

/****************************************************************/
FS_LONG check_scale_pfr(_DS_ PFR *pfr, FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11)
{
    FS_FIXED lim, limg, xppm, yppm, lpm, x, y;
    FS_FIXED f00, f01, f10, f11;

    STATE.flags &=  ~ FLAGS_GRAY_LIMIT;

    /* ? too small */
    if (s10 == 0) {
        xppm = ABS(s00);
        yppm = ABS(s11);
    } else {
        /* we need to rotate the matrix to find xppm and yppm
        * note: my scale matrix is transposed from the common usage
        *
        *     S     x           R            = D
        *
        *  s00    s10   cos(theta)  sin(theta)   d00  d10
        *           x                        =
        *  s01  s11      -sin(theta) cos(theta)   d01  d11
        *
        * for some theta, d01 will be zero and ABS(d00) will
        * xppm, and ABS(d11) will be yppm (or vice versa)
        *
        * d01 = S(row 0) x R(col 1)
        * d01 = [s00,s10] x [sin,cos]
        * d01 = s00*sin + s10*cos
        * want 0 = s00*sin + s10*cos
        * -s00*sin = s10*cos
        * sin = s10*cos/-s00
        * sin/cos = s10/-s00
        * normalize (s10,-s00) to get <sin> and <cos>
        *
        * Then we can calaulate
        * d00 = S(row 0) * R(col 0)
        *     = [s00,s10] * [cos,-sin]
        *     = s00*cos - s10*sin
        *
        * d11 = S(row 1) * R(col 1)
        *     = [s01,s11] * [sin,cos]
        *     = s01*sin + s11*cos
        */

        FIXED_VECTOR v;

        v.x = s01;
        v.y = s11;
        fixed_norm(&v);
        xppm = FixMul(s00, v.y) - FixMul(s10, v.x);

        v.x = -s10;
        v.y = s00;
        fixed_norm(&v);
        yppm = FixMul(s01, v.x) + FixMul(s11, v.y);

        xppm = ABS(xppm);
        yppm = ABS(yppm);
    }

    /* customer request - rasterize down to 1 PPEM (for greeking purposes) */
    lim = 1L << 16;

    if (xppm < lim || yppm < lim)
        return ERR_SCALE_LIMIT;


    /* too large ? ... > 16384 pixels per em */
    lim = (16384L << 16);
    limg = (4096L << 16);
    if (ABS(s00) >= lim || ABS(s01) >= lim || ABS(s10) >= lim || ABS(s11) >= lim)
        return ERR_SCALE_LIMIT;

    /* check for degenerate transformation matrix */
    if ((s00 == 0 && s01 == 0) || (s10 == 0 && s11 == 0))
        return ERR_SCALE_DEGENERATE;
    if (FixDiv(s00, s10) == FixDiv(s01, s11))
        return ERR_SCALE_DEGENERATE;

    /* convert to multipliers */
    lpm = (FS_FIXED)pfr->outlineResolution << 16;
    f00 = FixDiv(s00, lpm);
    f01 = FixDiv(s01, lpm);
    f10 = FixDiv(s10, lpm);
    f11 = FixDiv(s11, lpm);

    /* scale the font bounding box ... recheck for size */
    x = f00 * pfr->xMin + f01 * pfr->yMin;
    y = f10 * pfr->xMin + f11 * pfr->yMin;
    if (ABS(x) >= lim || ABS(y) >= lim)
        return ERR_SCALE_LIMIT;
    if (ABS(x) >= limg || ABS(y) >= limg)
        STATE.flags |= FLAGS_GRAY_LIMIT;

    x = f00 * pfr->xMin + f01 * pfr->yMax;
    y = f10 * pfr->xMin + f11 * pfr->yMax;
    if (ABS(x) >= lim || ABS(y) >= lim)
        return ERR_SCALE_LIMIT;
    if (ABS(x) >= limg || ABS(y) >= limg)
        STATE.flags |= FLAGS_GRAY_LIMIT;

    x = f00 * pfr->xMax + f01 * pfr->yMin;
    y = f10 * pfr->xMax + f11 * pfr->yMin;
    if (ABS(x) >= lim || ABS(y) >= lim)
        return ERR_SCALE_LIMIT;
    if (ABS(x) >= limg || ABS(y) >= limg)
        STATE.flags |= FLAGS_GRAY_LIMIT;

    x = f00 * pfr->xMax + f01 * pfr->yMax;
    y = f10 * pfr->xMax + f11 * pfr->yMax;
    if (ABS(x) >= lim || ABS(y) >= lim)
        return ERR_SCALE_LIMIT;
    if (ABS(x) >= limg || ABS(y) >= limg)
        STATE.flags |= FLAGS_GRAY_LIMIT;

    /* so far so good */
    return SUCCESS;
}

/* args are in PIXELS ... (12<<16),0,0,(12<<16) for 12 pixels_per_em */
FS_LONG scale_font_pfr(_DS_ SFNT *sfnt, FS_FIXED s00, FS_FIXED s01, FS_FIXED s10, FS_FIXED s11)
{
    PFR *pfr = (FS_VOID *)(STATE.cur_lfnt->fnt);
    FS_FIXED f00, f01, f10, f11, xppm, yppm, tan_s;
    FS_FIXED lpm;
    PFR_SCALEINFO *si;
    FS_BYTE *key;
    int i;
    FS_LONG size, error;

    STATE.error = check_scale_pfr(_PS_ pfr, s00, s01, s10, s11);
    if (STATE.error)
        return STATE.error;

    size = sizeof(PFR_SCALEINFO) +
           (pfr->nBlueValues + pfr->nHSnapValues + pfr->nVSnapValues) * sizeof(FS_FIXED);
#ifdef FS_MEM_DBG
    STATE.memdbgid = "PFR_SCALEINFO";
#endif
    key = FSS_malloc(_PS_ size);
    if (key == 0)
        return STATE.error;
    si = (PFR_SCALEINFO *)key;

    si->blueValues = (FS_FIXED *)(key + sizeof(PFR_SCALEINFO));
    si->hSnapValues = si->blueValues + pfr->nBlueValues;
    si->vSnapValues = si->hSnapValues + pfr->nHSnapValues;

    /* set the <senv> */
#ifdef FS_MEM_DBG
    STATE.memdbgid = "SENV";
#endif
    sfnt->senv = (SENV *) FSS_calloc(_PS_ sizeof(SENV));
    if (sfnt->senv == 0)
        return STATE.error;

    sfnt->lfnt = STATE.cur_lfnt;
    sfnt->senv->ttkey = key;
    sfnt->user_scale[0] = s00;
    sfnt->user_scale[1] = s01;
    sfnt->user_scale[2] = s10;
    sfnt->user_scale[3] = s11;

    error = get_scale_inputs(sfnt->user_scale, &xppm, &yppm, &tan_s);
    if (error) {
        FSS_free(_PS_ sfnt->senv);
        sfnt->senv = NULL;
        return STATE.error;
    }

    sfnt->senv->xppm = FS_ROUND(xppm);
    sfnt->senv->yppm = FS_ROUND(yppm);

    /* vanilla transform -- no rotation,  oblique, rotation, mirroring */
    sfnt->senv->vanilla = (s00 > 0 && s01 == 0 && s10 == 0 && s11 > 0);

#ifdef FS_HINTS
    if (!sfnt->senv->vanilla)
        sfnt->rtgah_suitable = RTGAH_NOPE;
#endif


    /* the height is the more common use for size */
    STATE.lpm = sfnt->senv->yppm;

    /* convert to multipliers */
    lpm = (FS_FIXED)pfr->outlineResolution << 16;
    f00 = FixDiv(s00, lpm);
    f01 = FixDiv(s01, lpm);
    f10 = FixDiv(s10, lpm);
    f11 = FixDiv(s11, lpm);


    si->s00 = s00;
    si->s01 = s01;
    si->s10 = s10;
    si->s11 = s11;

    si->f00 = f00;
    si->f01 = f01;
    si->f10 = f10;
    si->f11 = f11;

    si->blueFuzz = pfr->blueFuzz * si->f11;
    for (i = 0; i < pfr->nBlueValues; i++) {
        si->blueValues[i] = pfr->blueValues[i] * si->f11;
    }

    si->stdVW = pfr->stdVW * si->f00;
    si->stdHW = pfr->stdHW * si->f11;

    for (i = 0; i < pfr->nHSnapValues; i++) {
        si->hSnapValues[i] = pfr->hSnapValues[i] * si->f11;
    }
    for (i = 0; i < pfr->nVSnapValues; i++) {
        si->vSnapValues[i] = pfr->vSnapValues[i] * si->f00;
    }

#ifdef FS_PSEUDO_BOLD
    sfnt->bold_pct = STATE.bold_pct;
    size = STATE.bold_pct * STATE.lpm;
    sfnt->senv->bold_width = FS_ROUND(size);
#endif


    return SUCCESS;
}

static FS_SHORT find_char(_DS_ PFR *pfr, FS_ULONG id)
{
    FS_USHORT i;

    for (i = 0; i < pfr->nCharacters; i++) {
        if (pfr->characters[i].charCode == id)
            return i;
    }

    STATE.error = ERR_BAD_GLYF_INDEX;
    return -1;
}

FS_OUTLINE *make_outline_pfr(_DS_ SFNT *sfnt, FS_ULONG gIndex)
{
    PFR_SCALEINFO *si = (FS_VOID *)((SENV *)(sfnt->senv)->ttkey);
    PFR *pfr = (FS_VOID *)((LFNT *)(sfnt->lfnt)->fnt);

    FS_LONG offset = pfr->gpsSectionOffset;
    FS_BYTE *ptr;
    FS_OUTLINE *outl;
    PFR_GETSIZEINFO gi;
    PFR_POINTERINFO pi;
    FS_LONG size;
    FS_FIXED *hintbuffer;
    FS_SHORT index;

    STATE.flags |= FLAGS_FIX_DROPOUTS;

    if (STATE.flags & FLAGS_CMAP_OFF)    /* no current cmap - treat input as glyph index */
        index = (FS_SHORT)gIndex;
    else    /* mapping in effect - treat input as Unicode */
        index = find_char(_PS_ pfr, gIndex);

    if (STATE.error || index < 0)
        return 0;

    offset += pfr->characters[index].gpsOffset;

    ptr = pfr_read_buf(_PS_ pfr, offset, pfr->characters[index].gpsSize);
    if (STATE.error || !ptr)
        return 0;

    gi.numcontours = 0;
    gi.numpoints = 0;
    gi.numelements = 0;
    gi.nXorus = 0;
    gi.nYorus = 0;
    gi.nXSstrokes = 0;
    gi.nYSstrokes = 0;
    gi.nXSedges = 0;
    gi.nYSedges = 0;

    get_pfr_charsize(_PS_ ptr, pfr, &gi);

    size = sizeof(FS_OUTLINE) + ((gi.numelements + 3) & 0xfffc) * sizeof(FS_BYTE)
           + 2 * gi.numpoints * sizeof(FS_FIXED);

#ifdef FS_MEM_DBG
    STATE.memdbgid = "FS_OUTLINE";
#endif
    outl = (FS_OUTLINE *)FSS_calloc(_PS_ size);
    if (STATE.error || !outl) {
        if (!pfr->memptr && pfr->fp)
            FSS_free(_PS_ ptr);
        return 0;
    }

    outl->size = size;

    outl->dx = si->f00 * pfr->characters[index].charSetWidth;
    outl->dy = si->f10 * pfr->characters[index].charSetWidth;

    outl->type = (FS_BYTE *)outl + sizeof(FS_OUTLINE);
    outl->x = (FS_FIXED *)(outl->type + ((gi.numelements + 3) & 0xfffc) * sizeof(FS_BYTE));
    outl->y = outl->x + gi.numpoints;
    outl->nc = gi.numcontours;
    outl->num = 0;
    outl->polarity = -1;

    if (outl->nc == 0) {
        if (!pfr->memptr && pfr->fp)
            FSS_free(_PS_ ptr);
        FSS_free(_PS_ outl);
        return 0;  /*  space character */
    }

    size = (gi.nXorus + gi.nYorus +     /* Xorus, Yorus */
            gi.nXSstrokes + gi.nXSstrokes +   /* XSstrokes - 2 vals each */
            gi.nYSstrokes + gi.nYSstrokes +   /* YSstrokes - 2 vals each */
            gi.nXSedges + gi.nXSedges  + gi.nXSedges + /* Xedges - 3 vals each */
            gi.nYSedges + gi.nYSedges + gi.nYSedges) * sizeof(FS_FIXED) + /* Yedges - 3 vals each */
           ((gi.numpoints + 3) & 0xfffc) + /* processed */
           (gi.nYorus + gi.nYSstrokes + gi.nYSstrokes +   /* newYorus, newYSstrokes - 2 vals for newYSstrokes */
            gi.nXorus + gi.nXSstrokes + gi.nXSstrokes) * sizeof(FS_FIXED) /* newXorus, newXSstrokes - 2 vals for newXStrokes */
           + (gi.numpoints + 2 + gi.numpoints + 2) * sizeof(FS_FIXED);  /* oldv,newv (each require numpoints + 1 each for min and max val) */

#ifdef FS_MEM_DBG
    STATE.memdbgid = "pfr(hintbuffer)";
#endif
    hintbuffer = (FS_FIXED *)FSS_calloc(_PS_ size);
    if (STATE.error) {
        if (!pfr->memptr &&  pfr->fp)
            FSS_free(_PS_ ptr);
        FSS_free(_PS_ outl);
        return 0;
    }

    pi.etype = outl->type;
    pi.x = outl->x;
    pi.y = outl->y;
    pi.topXorus = pi.Xorus = hintbuffer;
    pi.topYorus = pi.Yorus = pi.Xorus + gi.nXorus;
    pi.topXSstroke = pi.XSstroke = pi.Yorus + gi.nYorus;
    pi.topYSstroke = pi.YSstroke = pi.XSstroke + gi.nXSstrokes * 2;
    pi.topXSedge = pi.XSedge = pi.YSstroke + gi.nYSstrokes * 2;
    pi.topYSedge = pi.YSedge = pi.XSedge + gi.nXSedges * 3;
    pi.processed = (FS_BYTE *)(pi.YSedge + gi.nYSedges * 3);
    pi.newYorus = (FS_FIXED *)(pi.processed + ((gi.numpoints + 3) & 0xfffc));
    pi.newYSstroke = pi.newYorus + gi.nYorus;
    pi.newXorus = pi.newYSstroke + gi.nYSstrokes + gi.nYSstrokes;
    pi.newXSstroke = pi.newXorus + gi.nXorus;
    pi.newv = pi.newXSstroke + gi.nXSstrokes + gi.nXSstrokes;
    pi.oldv = pi.newv + gi.numpoints + 2; /*  numpoints + 1 each for min and max */

    get_pfr_chardata(_PS_ ptr, pfr, si, &pi, 0, 0, outl);

    if (!pfr->memptr && pfr->fp)
        FSS_free(_PS_ ptr);


    /* reset pointers to top of arrays */
    pi.Xorus = pi.topXorus;
    pi.Yorus = pi.topYorus;
    pi.XSstroke = pi.topXSstroke;
    pi.YSstroke = pi.topYSstroke;
    pi.XSedge = pi.topXSedge;
    pi.YSedge = pi.topYSedge;


    process_pfr_hints(pfr, si, &gi, &pi, outl);

    FSS_free(_PS_ hintbuffer);


#ifdef FS_PSEUDO_BOLD
    /* can't pseudo-bold stik fonts here because we don't */
    /* yet know the aspect ratio to use in <expand_stik> */
    /* which is required before we can call <embolden_outline> */
    if (STATE.bold_pct != 0 ) {
        FS_OUTLINE *tmp;
        FS_LONG ntypes = gi.numelements;
        FS_LONG npoints = gi.numpoints;
        tmp = embolden_outline(_PS_ outl, &ntypes, &npoints);
        if (tmp != outl) /* passed back arg untouched - do NOT free it */
            FSS_free_char(_PS_ outl);
        outl = tmp;
    }
#endif /* FS_PSEUDO_BOLD */

    return outl;
}


static FS_VOID get_pfr_chardata_simple(FS_BYTE *ptr, PFR_SCALEINFO *si, PFR_POINTERINFO *pi,
                                       FS_FIXED xPos, FS_FIXED yPos, FS_OUTLINE *outl)
{
    FS_BYTE flags = *ptr++;
    FS_BYTE nXorus = 0;
    FS_BYTE nYorus = 0;
    FS_LONG i;
    FS_BYTE op;
    FS_FIXED xprev;
    FS_FIXED yprev;
    FS_FIXED xloopstart;
    FS_FIXED yloopstart;
    FS_FIXED tempx, tempy;
    FS_FIXED *orusptr;
    FS_BYTE twoByteCoord = (FS_BYTE)0;

    if (flags & 4) {
        nYorus = (*ptr) >> 4;
        nXorus = (*ptr) & 0xf;
        ptr++;
    } else {
        if (flags & 1)
            nXorus = *ptr++;
        if (flags & 2)
            nYorus = *ptr++;
    }

    orusptr = pi->Xorus;
    for (i = 0; i < nXorus + nYorus; i++) {
        if ((i & 7) == 0) {
            twoByteCoord = *ptr++;
        }
        if (i == nXorus)
            orusptr = pi->Yorus;
        if (twoByteCoord & (1 << (i & 7))) {
            /* need to store orValues */
            FS_SHORT val;
            val = (ptr[0] << 8) | ptr[1];
            *orusptr = (FS_FIXED)val;
            ptr += 2;
            orusptr++;
        } else {
            if (i == 0)
                *orusptr++ = (FS_FIXED)(*ptr++);
            else if (i == nXorus)
                *orusptr++ = pi->Xorus[nXorus - 1] + (FS_FIXED)(*ptr++);
            else {
                *orusptr = *(orusptr - 1);
                *orusptr += (FS_FIXED)(*ptr++);
                orusptr++;
            }
        }
    }

    if (flags & 8) {
        FS_BYTE nExtraItems = *ptr++;
        for (i = 0; i < nExtraItems; i++) {
            FS_BYTE size = *ptr++;
            FS_BYTE type = *ptr++;

            switch (type) {
                FS_SHORT nXSstrokes;
                FS_SHORT nYSstrokes;
                FS_SHORT nXSedges;
                FS_SHORT nYSedges;
                FS_SHORT j;
            case 1:
                nXSstrokes = *ptr++;

                for (j = 0; j < nXSstrokes * 2; j += 2) {
                    FS_SHORT stroke;
                    stroke = GETSWAP16(ptr);
                    pi->XSstroke[j] = stroke;

                    pi->XSstroke[j] = (pi->XSstroke[j] /* + xPos*/) * si->f00;
                    pi->XSstroke[j] += xPos;
                    ptr += 2;
                    stroke = GETSWAP16(ptr);
                    pi->XSstroke[j + 1] = stroke;

                    pi->XSstroke[j + 1] = (pi->XSstroke[j + 1] /*+ xPos*/) * si->f00;
                    pi->XSstroke[j + 1] += xPos;
                    ptr += 2;
                }
                pi->XSstroke += nXSstrokes * 2;
                nYSstrokes = *ptr++;
                for (j = 0; j < nYSstrokes * 2; j += 2) {
                    FS_SHORT stroke;

                    stroke = GETSWAP16(ptr);
                    pi->YSstroke[j] = stroke;

                    pi->YSstroke[j] = (pi->YSstroke[j] /*+ yPos*/) * si->f11;
                    pi->YSstroke[j] += yPos;
                    ptr += 2;
                    stroke = GETSWAP16(ptr);
                    pi->YSstroke[j + 1] = stroke;

                    pi->YSstroke[j + 1] = (pi->YSstroke[j + 1] /*+ yPos*/) * si->f11;
                    pi->YSstroke[j + 1] += yPos;
                    ptr += 2;
                }
                pi->YSstroke += nYSstrokes * 2;

                break;
            case 2:
                nXSedges = *ptr++;
                for (j = 0; j < nXSedges * 3; j += 3) {
                    FS_SHORT deltaOrus;
                    FS_SHORT index;
                    FS_BYTE thresh;
                    FS_BYTE flag;
                    flag = *ptr++;
                    if ((flag & 0x80) == 0) {
                        index = (flag & 0x70) >> 4;
                        deltaOrus = (flag & 0xf);
                        if (flag & 0x8) /*  negative value */
                            deltaOrus |= 0xffc;
                        thresh = 16;
                        continue;
                    } else {
                        thresh = 16;
                        if ( (flag & 0x40) == 0)
                            thresh = *ptr++;
                        index = (flag & 0x3f) - 1;
                        deltaOrus = *(FS_TINY *)ptr++;
                        if (deltaOrus == 0) {      /* deltaOrus */
                            deltaOrus = GETSWAP16(ptr);
                            ptr += 2;
                        }
                    }
                    if (index < nXorus) {
                        pi->XSedge[j] = pi->Xorus[index];
                        pi->XSedge[j + 1] = pi->Xorus[index] + deltaOrus;
                    } else {
                        pi->XSedge[j] = pi->XSstroke[index - nXorus];
                        pi->XSedge[j + 1] = pi->XSstroke[index - nXorus] + deltaOrus;
                    }

                    pi->XSedge[j + 2] = thresh;
                    pi->XSedge[j] = (pi->XSedge[j]/* + xPos*/) * si->f00;
                    pi->XSedge[j + 1] = (pi->XSedge[j + 1]/* + xPos*/) * si->f00;
                    pi->XSedge[j + 2] = (pi->XSedge[j + 2]) * si->f00;
                    pi->XSedge[j] += xPos;
                    pi->XSedge[j + 1] += xPos;
                }

                pi->XSedge += nXSedges * 3;

                nYSedges = *ptr++;
                for (j = 0; j < nYSedges * 3; j += 3) {
                    FS_SHORT deltaOrus;
                    FS_SHORT index;
                    FS_BYTE thresh;
                    FS_BYTE flag;
                    flag = *ptr++;
                    if ((flag & 0x80) == 0) {
                        index = (flag & 0x70) >> 4;
                        deltaOrus = (flag & 0xf);
                        if (flag & 0x8) /*  negative value */
                            deltaOrus |= 0xffc;
                        thresh = 16;
                        continue;
                    }

                    thresh = 16;
                    if ( (flag & 0x40) == 0)
                        thresh = *ptr++;

                    index = (flag & 0x3f) - 1;
                    deltaOrus = *(FS_TINY *)ptr++;
                    if (deltaOrus == 0) {      /* deltaOrus */
                        deltaOrus = GETSWAP16(ptr);
                        ptr += 2;
                    }
                    if (index < nYorus) {
                        pi->YSedge[j] = pi->Yorus[index];
                        pi->YSedge[j + 1] = pi->Yorus[index] + deltaOrus;
                    } else {
                        pi->YSedge[j] = pi->YSstroke[index - nYorus];
                        pi->YSedge[j + 1] = pi->Yorus[index - nYorus] + deltaOrus;
                    }

                    pi->YSedge[j + 2] = thresh;
                    pi->YSedge[j] = (pi->YSedge[j] /*+ yPos*/) * si->f11;
                    pi->YSedge[j + 1] = (pi->YSedge[j + 1]/* + yPos*/) * si->f11;
                    pi->YSedge[j + 2] = (pi->YSedge[j + 2]) * si->f00;
                    pi->YSedge[j] += xPos;
                    pi->YSedge[j + 1] += xPos;

                }
                pi->YSedge += nYSedges * 3;
                break;
            default:
                ptr += size;
            }

        }
    }


    xprev = 0;
    yprev = 0;
    xloopstart = 0;
    yloopstart = 0;

    op = *ptr++;
    while (op) {
        FS_BYTE yformat;
        FS_BYTE xformat;
        if ( (op & 0xe0) == 0x40) {
            if (xprev != xloopstart || yprev != yloopstart) {
                *pi->etype++ = FS_LINETO;
                outl->num++;
                *pi->x++ = si->f00 * xloopstart + si->f01 * yloopstart;
                *pi->y++ = si->f10 * xloopstart + si->f11 * yloopstart;
            }
            *pi->etype++ = FS_MOVETO;
            outl->num++;
            yformat = (op & 0xc) >> 2;
            xformat = op & 0x3;
            switch (xformat) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->x = pi->Xorus[index];
                break;
            case 1:
                *pi->x = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->x = xprev + inc;
                break;
            case 3:
                *pi->x = xprev;
                break;
            default:
                break;
            }

            switch (yformat) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->y = pi->Yorus[index];
                break;
            case 1:
                *pi->y = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->y = yprev + inc;
                break;
            case 3:
                *pi->y = yprev;
                break;
            default:
                break;
            }
            xprev = *pi->x;
            yprev = *pi->y;

            xloopstart = *pi->x;
            yloopstart = *pi->y;
            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;
        }
        if ( (op & 0xf0) == 0x10) {
            *pi->etype++ = FS_LINETO;
            outl->num++;
            yformat = (op & 0xc) >> 2;
            xformat = op & 0x3;
            switch (xformat) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->x = pi->Xorus[index];
                break;
            case 1:
                *pi->x = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->x = xprev + inc;
                break;
            case 3:
                *pi->x = xprev;
                break;
            default:
                break;
            }

            switch (yformat) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->y = pi->Yorus[index];
                break;
            case 1:
                *pi->y = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *ptr++;
                *pi->y = yprev + inc;
                break;
            case 3:
                *pi->y = yprev;
                break;
            default:
                break;
            }
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;
        }
        if ( (op & 0x80) == 0x80) {
            FS_BYTE yformat1;
            FS_BYTE xformat1;
            FS_BYTE yformat2;
            FS_BYTE xformat2;
            FS_BYTE yformat3;
            FS_BYTE xformat3;

            yformat1 = (op & 0xc) >> 2;
            xformat1 = op & 0x3;
            *pi->etype++ = FS_CUBETO;
            outl->num++;
            switch (xformat1) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->x = pi->Xorus[index];
                break;
            case 1:
                *pi->x = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->x = xprev + inc;
                break;
            case 3:
                *pi->x = xprev;
                break;
            default:
                break;
            }

            switch (yformat1) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->y = pi->Yorus[index];
                break;
            case 1:
                *pi->y = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->y = yprev + inc;
                break;
            case 3:
                *pi->y = yprev;
                break;
            default:
                break;
            }
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;


            yformat3 = ((*ptr) & 0xc0) >> 6;
            xformat3 = ((*ptr) & 0x30) >> 4;
            yformat2 = ((*ptr) & 0xc) >> 2;
            xformat2 = (*ptr) & 0x3;
            ptr++;

            switch (xformat2) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->x = pi->Xorus[index];
                break;
            case 1:
                *pi->x = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->x = xprev + inc;
                break;
            case 3:
                *pi->x = xprev;
                break;
            default:
                break;
            }

            switch (yformat2) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->y = pi->Yorus[index];
                break;
            case 1:
                *pi->y = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->y = yprev + inc;
                break;
            case 3:
                *pi->y = yprev;
                break;
            default:
                break;
            }
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

            switch (xformat3) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->x = pi->Xorus[index];
                break;
            case 1:
                *pi->x = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->x = xprev + inc;
                break;
            case 3:
                *pi->x = xprev;
                break;
            default:
                break;
            }

            switch (yformat3) {
                FS_BYTE index;
                FS_TINY inc;
            case 0:
                index = *ptr++;
                *pi->y = pi->Yorus[index];
                break;
            case 1:
                *pi->y = GETSWAP16(ptr);
                ptr += 2;
                break;
            case 2:
                inc = *(FS_TINY *)ptr++;
                *pi->y = yprev + inc;
                break;
            case 3:
                *pi->y = yprev;
                break;
            default:
                break;
            }
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;


        }

        if ( (op & 0xf0) == 0x20) {
            *pi->etype++ = FS_LINETO;
            outl->num++;
            *pi->x = pi->Xorus[op & 0xf];
            *pi->y = yprev;
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;
        }
        if ((op & 0xf0) == 0x30) {
            *pi->etype++ = FS_LINETO;
            outl->num++;
            *pi->x = xprev;
            *pi->y = pi->Yorus[op & 0xf];
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;
        }


        if ( (op & 0xf0) == 0x60) {
            *pi->etype++ = FS_CUBETO;
            outl->num++;

            *pi->x = xprev + *(FS_TINY *)ptr++;
            *pi->y = yprev;
            /*xprev = *pi->x;*/
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

            *pi->x = pi->Xorus[*ptr++];
            *pi->y = yprev + *(FS_TINY *)ptr++;
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

            *pi->x = xprev;
            *pi->y = yprev + *(FS_TINY *)ptr++;
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;


        }
        if ( (op & 0xf0) == 0x70) {
            *pi->etype++ = FS_CUBETO;
            outl->num++;

            *pi->x = xprev;
            *pi->y = yprev + *(FS_TINY *)ptr++;
            xprev = *pi->x;
            /*yprev = *pi->y;*/

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

            *pi->x = xprev + *(FS_TINY *)ptr++;
            *pi->y = pi->Yorus[*ptr++];
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

            *pi->x = xprev + *(FS_TINY *)ptr++;
            *pi->y = yprev;
            xprev = *pi->x;
            yprev = *pi->y;

            tempx = *pi->x;
            tempy = *pi->y;

            *pi->x = si->f00 * tempx + si->f01 * tempy;
            *pi->y = si->f10 * tempx + si->f11 * tempy;
            *pi->x += xPos;
            *pi->y += yPos;

            if (*pi->x < outl->lo_x)
                outl->lo_x = *pi->x;
            if (*pi->y < outl->lo_y)
                outl->lo_y = *pi->y;
            if (*pi->x > outl->hi_x)
                outl->hi_x = *pi->x;
            if (*pi->y > outl->hi_y)
                outl->hi_y = *pi->y;

            pi->x++;
            pi->y++;

        }
        op = *ptr++;
    }

    if (xprev != xloopstart || yprev != yloopstart) {
        *pi->etype++ = FS_LINETO;
        outl->num++;

        *pi->x++ = si->f00 * xloopstart + si->f01 * yloopstart + xPos;
        *pi->y++ = si->f10 * xloopstart + si->f11 * yloopstart + yPos;
    }


    for (i = 0; i < nXorus; i++) {

        pi->Xorus[i] = (pi->Xorus[i] /*+ xPos*/) * si->f00;
        pi->Xorus[i] += xPos;
    }

    for (i = 0; i < nYorus; i++) {

        pi->Yorus[i] = (pi->Yorus[i] /* + yPos*/) * si->f11;
        pi->Yorus[i] += yPos;
    }
    pi->Xorus += nXorus;
    pi->Yorus += nYorus;


}

static FS_VOID get_pfr_charsize_simple(FS_BYTE *ptr, PFR_GETSIZEINFO *si)
{
    FS_BYTE flags = *ptr++;
    FS_LONG i;
    FS_BYTE op;
    FS_SHORT nXorus = 0;
    FS_SHORT nYorus = 0;
    FS_SHORT nXSstrokes = 0;
    FS_SHORT nYSstrokes = 0;
    FS_SHORT nXSedges = 0;
    FS_SHORT nYSedges = 0;
    FS_BYTE twoByteCoord = (FS_BYTE)0;


    if (flags & 4) {
        nYorus = (*ptr) >> 4;
        nXorus = (*ptr) & 0xf;
        ptr++;
    } else {
        if (flags & 1)
            nXorus = *ptr++;
        if (flags & 2)
            nYorus = *ptr++;
    }


    for (i = 0; i < nXorus + nYorus; i++) {
        if ((i & 7) == 0) {
            twoByteCoord = *ptr++;
        }
        if (twoByteCoord & (1 << (i & 7))) {
            /* need to store orValues */
            ptr += 2;
        } else {
            ptr++;
        }
    }

    if (flags & 8) {
        FS_BYTE nExtraItems = *ptr++;
        for (i = 0; i < nExtraItems; i++) {
            FS_BYTE size = *ptr++;
            FS_BYTE type = *ptr++;
            FS_SHORT j;
            switch (type) {

            case 1:
                nXSstrokes = *ptr++;
                ptr += nXSstrokes * 4;
                nYSstrokes = *ptr++;
                ptr += nYSstrokes * 4;
                break;
            case 2:
                nXSedges = *ptr++;
                for (j = 0; j < nXSedges; j++) {
                    FS_BYTE flag;
                    flag = *ptr++;
                    if ((flag & 0x80) == 0)
                        continue;
                    if ( (flag & 0x40) == 0) /* threshflag */
                        ptr++;
                    flag = *ptr++;
                    if (flag == 0)      /* deltaOrus */
                        ptr += 2;

                }
                nYSedges = *ptr++;
                for (j = 0; j < nYSedges; j++) {
                    FS_BYTE flag;
                    flag = *ptr++;
                    if ((flag & 0x80) == 0)
                        continue;
                    if ( (flag & 0x40) == 0) /* threshflag */
                        ptr++;
                    flag = *ptr++;
                    if (flag == 0)      /* deltaOrus */
                        ptr += 2;
                }
                break;
            default:
                ptr += size;
            }
        }
    }

    op = *ptr++;
    while (op) {
        FS_BYTE yformat;
        FS_BYTE xformat;
        if ( (op & 0xe0) == 0x40) {
            si->numpoints++;
            si->numelements++;
            si->numcontours++;
            yformat = (op & 0xc) >> 2;
            xformat = op & 0x3;
            switch (xformat) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }

            switch (yformat) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }
        }
        if ( (op & 0xf0) == 0x10) {
            si->numelements++;
            si->numpoints++;
            yformat = (op & 0xc) >> 2;
            xformat = op & 0x3;
            switch (xformat) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }

            switch (yformat) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }
        }
        if ( (op & 0x80) == 0x80) {
            FS_BYTE yformat1;
            FS_BYTE xformat1;
            FS_BYTE yformat2;
            FS_BYTE xformat2;
            FS_BYTE yformat3;
            FS_BYTE xformat3;

            si->numelements++;
            si->numpoints += 3;
            yformat1 = (op & 0xc) >> 2;
            xformat1 = op & 0x3;
            switch (xformat1) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }

            switch (yformat1) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }
            yformat3 = ((*ptr) & 0xc0) >> 6;
            xformat3 = ((*ptr) & 0x30) >> 4;
            yformat2 = ((*ptr) & 0xc) >> 2;
            xformat2 = (*ptr) & 0x3;
            ptr++;

            switch (xformat2) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }

            switch (yformat2) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }
            switch (xformat3) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }

            switch (yformat3) {
            case 0:
                ptr++;
                break;
            case 1:
                ptr += 2;
                break;
            case 2:
                ptr++;
                break;
            default:
                break;
            }
        }
        if ( (op & 0xf0) == 0x20 || (op & 0xf0) == 0x30) {
            si->numelements++;
            si->numpoints++;
        }
        if ( (op & 0xf0) == 0x60 || (op & 0xf0) == 0x70) {
            si->numelements++;
            si->numpoints += 3;
            ptr += 4;
        }
        op = *ptr++;
    }

    si->numpoints += si->numcontours; /* add for loop close */
    si->numelements += si->numcontours;
    si->nXorus += nXorus;
    si->nYorus += nYorus;
    si->nXSstrokes += nXSstrokes;
    si->nYSstrokes += nYSstrokes;
    si->nXSedges += nXSedges;
    si->nYSedges += nYSedges;
}

static FS_VOID get_pfr_charsize(_DS_ FS_BYTE *ptr, PFR *pfr, PFR_GETSIZEINFO *si)
{
    FS_SHORT nElements;
    FS_BYTE isExtraElements;
    FS_SHORT i;
    FS_BYTE *chptr;


    if (!((*ptr) & 0x80))
        get_pfr_charsize_simple(ptr, si);
    else {
        nElements = (*ptr) & 0x3f;
        isExtraElements = (*ptr) & 0x40;
        ptr++;

        if (isExtraElements) {
            FS_BYTE num = *ptr++;
            for (i = 0; i < num; i++) {
                FS_BYTE size = *ptr++;
                ptr += size + 1;
            }
        }

        for (i = 0; i < nElements; i++) {
            FS_BYTE flags = *ptr++;
            FS_SHORT gpsSize;
            FS_LONG  gpsOffset;

            if (flags & 0x10) {
                ptr += 2;
            }
            if (flags & 0x20) {
                ptr += 2;
            }
            if ((flags & 0x3) == 1) {
                ptr += 2;
            } else if ((flags & 0x3) == 2) {
                ptr++;
            } else if ((flags & 0x3) == 3) {
                ;
            }

            if ((flags & 0xc) == 0x4) {
                ptr += 2;
            } else if ((flags & 0xc) == 0x8) {
                ptr++;
            } else if ((flags & 0x3) == 0xc) {
                ;
            }

            if (flags & 0x40) {
                gpsSize = GETSWAP16(ptr);
                ptr += 2;
            } else {
                gpsSize = (FS_SHORT)(*ptr++);
            }

            if (flags & 0x80) {
                gpsOffset = GETSWAP24(ptr);
                ptr += 3;
            } else {
                FS_SHORT temp = GETSWAP16(ptr);
                gpsOffset = (FS_LONG)(temp);
                ptr += 2;
            }


            chptr = pfr_read_buf(_PS_ pfr, gpsOffset + pfr->gpsSectionOffset, gpsSize);
            if (STATE.error || !chptr)
                return;


            get_pfr_charsize(_PS_ chptr, pfr, si);

            if (!pfr->memptr && pfr->fp)
                FSS_free(_PS_ chptr);
        }
    }
}

static FS_VOID get_pfr_chardata(_DS_ FS_BYTE *ptr, PFR *pfr, PFR_SCALEINFO *si, PFR_POINTERINFO *pi,
                                FS_FIXED xPosStart, FS_FIXED yPosStart, FS_OUTLINE *outl)

{
    FS_SHORT nElements;
    FS_BYTE isExtraElements;
    PFR_SCALEINFO elemsi;
    FS_SHORT xPosPrev = 0;
    FS_SHORT yPosPrev = 0;
    FS_SHORT i;
    FS_BYTE *chptr;

    if (!((*ptr) & 0x80))
        get_pfr_chardata_simple(ptr, si, pi, xPosStart, yPosStart, outl);
    else {
        nElements = (*ptr) & 0x3f;
        isExtraElements = (*ptr) & 0x40;
        ptr++;

        if (isExtraElements) {
            FS_BYTE num = *ptr++;
            for (i = 0; i < num; i++) {
                FS_BYTE size = *ptr++;
                ptr += size + 1; /* skip over size and type */
            }
        }


        xPosPrev = 0;
        yPosPrev = 0;
        for (i = 0; i < nElements; i++) {
            FS_BYTE flags = *ptr++;
            FS_SHORT xScale = 4096;
            FS_SHORT yScale = 4096;
            FS_SHORT xPos = 0;
            FS_SHORT yPos = 0;
            FS_FIXED xPosScaled;
            FS_FIXED yPosScaled;
            FS_SHORT gpsSize;
            FS_LONG  gpsOffset;

            if (flags & 0x10) {
                xScale = GETSWAP16(ptr);
                ptr += 2;
            }
            if (flags & 0x20) {
                yScale = GETSWAP16(ptr);
                ptr += 2;
            }
            if ((flags & 0x3) == 1) {
                xPos = GETSWAP16(ptr);
                ptr += 2;
            } else if ((flags & 0x3) == 2) {
                if (xPosPrev < 0)
                    xPos = xPosPrev + *ptr++;
                else
                    xPos = xPosPrev + *(FS_TINY *)ptr++;
            } else if ((flags & 0x3) == 0) {
                xPos = xPosPrev;
            }

            if ((flags & 0xc) == 0x4) {
                yPos = GETSWAP16(ptr);
                ptr += 2;
            } else if ((flags & 0xc) == 0x8) {
                if (yPosPrev < 0)
                    yPos = yPosPrev + *ptr++;
                else
                    yPos = yPosPrev + *(FS_TINY *)ptr++;
            } else if ((flags & 0xc) == 0x0) {
                yPos = yPosPrev;
            }

            if (flags & 0x40) {
                gpsSize = GETSWAP16(ptr);
                ptr += 2;
            } else {
                gpsSize = (FS_SHORT)(*ptr++);
            }

            if (flags & 0x80) {
                gpsOffset = GETSWAP24(ptr);
                ptr += 3;
            } else {
                FS_SHORT temp = GETSWAP16(ptr);
                gpsOffset = (FS_LONG)(temp);
                ptr += 2;
            }


            chptr = pfr_read_buf(_PS_ pfr, gpsOffset + pfr->gpsSectionOffset, gpsSize);
            if (STATE.error || !chptr)
                return;



            xPosScaled = xPos * si->f00 + yPos * si->f01;
            yPosScaled = xPos * si->f10 + yPos * si->f11;

            elemsi.f00 = FixMul(si->f00, (xScale << 4));
            elemsi.f10 = FixMul(si->f10, (xScale << 4));
            elemsi.f01 = FixMul(si->f01, (yScale << 4));
            elemsi.f11 = FixMul(si->f11, (yScale << 4));

            get_pfr_chardata(_PS_ chptr, pfr, &elemsi, pi, (xPosScaled + xPosStart), (yPosScaled + yPosStart), outl);

            if (!pfr->memptr && pfr->fp)
                FSS_free(_PS_ chptr);
            /*
                  Spec seems to be wrong and values are all absolute not relative
                  xPosPrev = xPos;
                  yPosPrev = yPos;
                  */
        }
    }

}
FS_VOID process_pfr_hints(PFR *pfr, PFR_SCALEINFO *si, PFR_GETSIZEINFO *gi, PFR_POINTERINFO *pi, FS_OUTLINE *outl)
{


    FS_FIXED *x = outl->x;
    FS_FIXED *y = outl->y;
    FS_BYTE *proc = pi->processed;


    FS_FIXED i, j;
    FS_FIXED toler = FIXED_ONEHALF;
    FS_SHORT num;
    FS_FIXED min, max;


    /*for(i=0; i<gi->numpoints; i++)
        FS_PRINTF(("%d (%5.2f,%5.2f)\n",i,x[i]/65536.,y[i]/65536.));*/

    SYS_MEMSET(proc, 0, gi->numpoints);

    for (i = 0; i < gi->nYorus; i++) {
        pi->newYorus[i] = -1;
    }
    for (i = 0; i < gi->nYSstrokes * 2; i++) {
        pi->newYSstroke[i] = -1;
    }


    for (i = 0; i < gi->nYSedges; i += 3) {
        if ((ABS(pi->YSedge[i] - pi->YSedge[i + 1]) << 4) <= pi->YSedge[i + 2]) {
            for (j = 0; j < gi->numpoints; j++) {
                if (y[j] == pi->YSedge[i + 1])
                    y[j] = pi->YSedge[i];
            }
        }
    }

    for (i = 0; i < gi->nXSedges; i += 3) {
        if ((ABS(pi->XSedge[i] - pi->XSedge[i + 1]) << 4) <= pi->XSedge[i + 2]) {
            for (j = 0; j < gi->numpoints; j++) {
                if (x[j] == pi->XSedge[i + 1])
                    x[j] = pi->XSedge[i];
            }
        }
    }

    num = 0;
    for (i = 0; i < pfr->nBlueValues; i += 2) {
        FS_FIXED stem;
        FS_FIXED round;
        FS_FIXED gastem;
        FS_FIXED garound;
        if (i == 0) {
            stem = si->blueValues[i + 1];
            round = si->blueValues[i];
            gastem = (stem + FIXED_ONEHALF) & 0xffff0000;
            garound = (round + FIXED_ONEHALF) & 0xffff0000;

            for (j = 0; j < gi->nYorus; j++) {
                if (round - si->blueFuzz <= pi->Yorus[j] && pi->Yorus[j] <= stem + si->blueFuzz) {
                    if (ABS(pi->Yorus[j] - stem) <= FIXED_ONEHALF)
                        pi->newYorus[j] = gastem;
                    else
                        pi->newYorus[j] = garound;
                }
            }

            for (j = 0; j < gi->numpoints; j++) {

                if (round - si->blueFuzz <= y[j] && y[j] <= stem + si->blueFuzz) {
                    if (ABS(y[j] - stem) <= FIXED_ONEHALF) {
                        y[j] = gastem;
                        add_pair(y[j], gastem, pi->oldv, pi->newv, &num);
                    } else {
                        y[j] = garound;
                        add_pair(y[j], garound, pi->oldv, pi->newv, &num);
                    }
                    proc[j] = 1;
                }

            }

        } else {
            stem = si->blueValues[i];
            round = si->blueValues[i + 1];

            gastem = (stem + FIXED_ONEHALF) & 0xffff0000;
            garound = (round + FIXED_ONEHALF) & 0xffff0000;

            for (j = 0; j < gi->nYorus; j++) {
                if (stem - si->blueFuzz <= pi->Yorus[j] && pi->Yorus[j] <= round + si->blueFuzz) {
                    if (ABS(pi->Yorus[j] - stem) <= FIXED_ONEHALF)
                        pi->newYorus[j] = gastem;
                    else
                        pi->newYorus[j] = garound;
                }
            }

            for (j = 0; j < gi->nYSstrokes; j++) {
                if (stem - si->blueFuzz <= pi->YSstroke[j] && pi->YSstroke[j] <= round + si->blueFuzz) {
                    if (ABS(pi->YSstroke[j] - stem) <= FIXED_ONEHALF)
                        pi->newYSstroke[j] = gastem;
                    else
                        pi->newYSstroke[j] = garound;
                }
            }

            for (j = 0; j < gi->numpoints; j++) {

                if (stem - si->blueFuzz <= y[j] && y[j] <= round + si->blueFuzz) {
                    if (ABS(y[j] - stem) <= FIXED_ONEHALF) {
                        y[j] = gastem;
                        add_pair(y[j], gastem, pi->oldv, pi->newv, &num);
                    } else {
                        y[j] = garound;
                        add_pair(y[j], garound, pi->oldv, pi->newv, &num);
                    }
                    proc[j] = 1;
                }

            }
        }

    }


    /* adjust the edges if one trapped to a blue value */
    for (j = 0; j < gi->nYorus; j += 2) {

        if (pi->newYorus[j] != -1 && pi->newYorus[j + 1] != -1) {

            /* two edges trap to blue values, decide which one to move for stem */
            FS_FIXED st;
            if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->Yorus[j + 1] - pi->Yorus[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }
            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYorus[j + 1] = pi->newYorus[j] + st;


        } else if (pi->newYorus[j] != -1) {
            FS_FIXED st;
            if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->Yorus[j + 1] - pi->Yorus[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }


            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;
            pi->newYorus[j + 1] = pi->newYorus[j] + st;


        } else if (pi->newYorus[j + 1] != -1) {
            FS_FIXED st;
            if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->Yorus[j + 1] - pi->Yorus[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }
            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYorus[j] = pi->newYorus[j + 1] - st;


        } else {
            FS_FIXED st;
            if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->Yorus[j + 1] - pi->Yorus[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->Yorus[j + 1] - pi->Yorus[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }

            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYorus[j] = (pi->Yorus[j] + FIXED_ONEHALF) & 0xffff0000;
            pi->newYorus[j + 1] = pi->newYorus[j] + st;


        }
    }


    /* adjust the secondary strokes if one trapped to a blue value */
    for (j = 0; j < gi->nYSstrokes * 2; j += 2) {

        if (pi->newYSstroke[j] != -1 && pi->newYSstroke[j + 1] != -1) {

            /* two edges trap to blue values, decide which one to move for stem */
            FS_FIXED st;
            if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->YSstroke[j + 1] - pi->YSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }
            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYSstroke[j + 1] = pi->newYSstroke[j] + st;


        } else if (pi->newYSstroke[j] != -1) {
            FS_FIXED st;
            if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->YSstroke[j + 1] - pi->YSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }


            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;
            pi->newYSstroke[j + 1] = pi->newYSstroke[j] + st;


        } else if (pi->newYSstroke[j + 1] != -1) {
            FS_FIXED st;
            if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->YSstroke[j + 1] - pi->YSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }
            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYSstroke[j] = pi->newYSstroke[j + 1] - st;


        } else {
            FS_FIXED st;
            if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->stdHW) <= toler) {
                st = si->stdHW;
            } else {
                st = (pi->YSstroke[j + 1] - pi->YSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
                for (i = 0; i < pfr->nHSnapValues; i++) {
                    if (ABS(pi->YSstroke[j + 1] - pi->YSstroke[j] - si->hSnapValues[i]) <= toler) {
                        st = si->hSnapValues[i];
                    }
                }
            }

            st = (st + FIXED_ONEHALF) & 0xffff0000;
            if (st == 0)
                st = FIXED_ONE;

            pi->newYSstroke[j] = (pi->YSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
            pi->newYSstroke[j + 1] = pi->newYSstroke[j] + st;


        }
    }



    /* now find points that match the original edges and strokes and set them to
        the new edges and strokes */
    for (j = 0; j < gi->numpoints; j++) {
        /*    FS_FIXED a,b,c; */

        if (proc[j])
            continue;

        for (i = 0; i < gi->nYorus; i++) {
            if (y[j] == pi->Yorus[i]) {

                add_pair(y[j], pi->newYorus[i], pi->oldv, pi->newv, &num);
                y[j] = pi->newYorus[i];
                proc[j] = 1;
            }
        }
        for (i = 0; i < gi->nYSstrokes * 2; i++) {
            if (y[j] == pi->YSstroke[i]) {

                add_pair(y[j], pi->newYSstroke[i], pi->oldv, pi->newv, &num);
                y[j] = pi->newYSstroke[i];
                proc[j] = 1;
            }
        }

    }


    /*for(i=0; i<gi->numpoints; i++)
        FS_PRINTF(("%d (%5.2f,%5.2f)\n",i,x[i]/65536.,y[i]/65536.));*/

    /* now interpolate all the unprocessed points */

    min = max = y[0];
    for (j = 1; j < gi->numpoints; j++) {
        if (y[j] < min)
            min = y[j];
        if (y[j] > max)
            max = y[j];
    }
    add_pair(min, (min + FIXED_ONEHALF) & 0xffff0000, pi->oldv, pi->newv, &num);
    add_pair(max, (max + FIXED_ONEHALF) & 0xffff0000, pi->oldv, pi->newv, &num);

    sort_hints(num, pi->oldv, pi->newv);

    for (j = 0; j < gi->numpoints; j++) {
        FS_FIXED a, b, c;

        if (proc[j])
            continue;

        /* find largest <i> such that old[i] <= x[j] */
        for (i = num - 1; num > 0 && pi->oldv[i] > y[j]; i--)
            ;

        if (y[j] == pi->oldv[i])
            y[j] = pi->newv[i];
        else {

            a = pi->newv[i + 1] - pi->newv[i];
            b = y[j] - pi->oldv[i];
            c = pi->oldv[i + 1] - pi->oldv[i];
            y[j] = pi->newv[i] + LongMulDiv(a, b, c);
        }

    }

    /*for(i=0; i<gi->numpoints; i++)
        FS_PRINTF(("%d (%5.2f,%5.2f)\n",i,x[i]/65536.,y[i]/65536.));*/

    /*  Now process X */
    num = 0;
    SYS_MEMSET(proc, 0, gi->numpoints);
    for (j = 0; j < gi->nXorus; j += 2) {
        FS_FIXED st;
        FS_FIXED new1, new2;
        if (ABS(pi->Xorus[j + 1] - pi->Xorus[j] - si->stdVW) <= toler) {
            st = si->stdVW;
        } else {
            st = (pi->Xorus[j + 1] - pi->Xorus[j] + FIXED_ONEHALF) & 0xffff0000;
            for (i = 0; i < pfr->nVSnapValues; i++) {
                if (ABS(pi->Xorus[j + 1] - pi->Xorus[j] - si->vSnapValues[i]) <= toler) {
                    st = si->vSnapValues[i];
                }
            }
        }

        st = (st + FIXED_ONEHALF) & 0xffff0000;
        if (st == 0)
            st = FIXED_ONE;

        new1 = (pi->Xorus[j] + FIXED_ONEHALF) & 0xffff0000;

        new2 = new1 + st;

        pi->newXorus[j] = new1;
        pi->newXorus[j + 1] = new2;
    }



    for (j = 0; j < gi->nXSstrokes * 2; j += 2) {
        FS_FIXED st;
        FS_FIXED new1, new2;
        if (ABS(pi->XSstroke[j + 1] - pi->XSstroke[j] - si->stdVW) <= toler) {
            st = si->stdVW;
        } else {
            st = (pi->XSstroke[j + 1] - pi->XSstroke[j] + FIXED_ONEHALF) & 0xffff0000;
            for (i = 0; i < pfr->nVSnapValues; i++) {
                if (ABS(pi->XSstroke[j + 1] - pi->XSstroke[j] - si->vSnapValues[i]) <= toler) {
                    st = si->vSnapValues[i];
                }
            }
        }
        st = (st + FIXED_ONEHALF) & 0xffff0000;
        if (st == 0)
            st = FIXED_ONE;

        new1 = (pi->XSstroke[j] + FIXED_ONEHALF) & 0xffff0000;

        new2 = new1 + st;
        pi->newXSstroke[j] = new1;
        pi->newXSstroke[j + 1] = new2;
    }


    /* now find points that match the original edges and strokes and set them to
      the new edges and strokes */
    for (j = 0; j < gi->numpoints; j++) {
        /*    FS_FIXED a,b,c; */

        if (proc[j])
            continue;

        for (i = 0; i < gi->nXorus; i++) {
            if (x[j] == pi->Xorus[i]) {

                add_pair(x[j], pi->newXorus[i], pi->oldv, pi->newv, &num);
                x[j] = pi->newXorus[i];
                proc[j] = 1;
            }
        }
        for (i = 0; i < gi->nXSstrokes * 2; i++) {
            if (x[j] == pi->XSstroke[i]) {

                add_pair(x[j], pi->newXSstroke[i], pi->oldv, pi->newv, &num);
                x[j] = pi->newXSstroke[i];
                proc[j] = 1;
            }
        }

    }


    /*for(i=0; i<gi->numpoints; i++)
        FS_PRINTF(("%d (%5.2f,%5.2f)\n",i,x[i]/65536.,y[i]/65536.));*/

    /* now interpolate all the unprocessed points */
    min = max = x[0];
    for (j = 1; j < gi->numpoints; j++) {
        if (x[j] < min)
            min = x[j];
        if (x[j] > max)
            max = x[j];
    }
    add_pair(min, (min + FIXED_ONEHALF) & 0xffff0000, pi->oldv, pi->newv, &num);
    add_pair(max, (max + FIXED_ONEHALF) & 0xffff0000, pi->oldv, pi->newv, &num);

    sort_hints(num, pi->oldv, pi->newv);

    for (j = 0; j < gi->numpoints; j++) {
        FS_FIXED a, b, c;

        if (proc[j])
            continue;

        /* find largest <i> such that old[i] <= x[j] */
        for (i = num - 1; num > 0 && pi->oldv[i] > x[j]; i--)
            ;

        if (x[j] == pi->oldv[i])
            x[j] = pi->newv[i];
        else {

            a = pi->newv[i + 1] - pi->newv[i];
            b = x[j] - pi->oldv[i];
            c = pi->oldv[i + 1] - pi->oldv[i];
            x[j] = pi->newv[i] + LongMulDiv(a, b, c);
        }

    }

    /*for(i=0; i<gi->numpoints; i++)
          FS_PRINTF(("%d (%5.2f,%5.2f)\n",i,x[i]/65536.,y[i]/65536.));*/

    outl->lo_x = outl->hi_x = x[0];
    outl->lo_y = outl->hi_y = y[0];
    for (j = 1; j < gi->numpoints; j++) {

        if (x[j] < outl->lo_x)
            outl->lo_x = x[j];
        if (x[j] > outl->hi_x)
            outl->hi_x = x[j];
        if (y[j] < outl->lo_y)
            outl->lo_y = y[j];
        if (y[j] > outl->hi_y)
            outl->hi_y = y[j];
    }

}

static FS_VOID add_pair(FS_FIXED o, FS_FIXED n, FS_FIXED *oldv, FS_FIXED *newv, FS_SHORT *num)
{

    int i;

    for (i = 0; i < *num; i++) {
        if (o == oldv[i])
            return;
    }
    oldv[*num] = o;
    newv[*num] = n;
    (*num)++;
}
/****************************************************************/
/* shell sort oldv[] and newv[] in ascending order by oldv[] */
static FS_VOID sort_hints(int n, FS_FIXED *oldv, FS_FIXED *newv)
{
    int gap, i, j;
    FS_FIXED temp;

    for (gap = n / 2; gap > 0; gap /= 2) {
        for (i = gap; i < n; i++) {
            for (j = i - gap; j >= 0 && oldv[j] > oldv[j + gap]; j -= gap) {
                temp = oldv[j];
                oldv[j] = oldv[j + gap];
                oldv[j + gap] = temp;
                temp = newv[j];
                newv[j] = newv[j + gap];
                newv[j + gap] = temp;
            }
        }
    }

}


FS_VOID unload_pfr(_DS_ FS_VOID *fnt)
{
    PFR *pfr = (PFR *)fnt;

    if (!pfr)
        return;

    if (pfr->fp)
        FS_close(_PS_ pfr->fp);

    FSS_free(_PS_ pfr->name);
    FSS_free(_PS_ pfr);
}
/****************************************************************/
FS_LONG pfr_font_metrics(_DS_ LFNT *lfnt, FONT_METRICS *fm)
{
    PFR *pfr = (PFR *)lfnt->fnt;

    if (!pfr)
        return STATE.error = ERR_BAD_LFNT;

    /* zero the font metrics structure */
    SYS_MEMSET(fm, 0, sizeof(FONT_METRICS));

    fm->numGlyphs = pfr->nCharacters;
    fm->unitsPerEm = pfr->outlineResolution;
    fm->metricsResolution = pfr->metricsResolution;
    fm->font_bbox.xMax = pfr->xMax;
    fm->font_bbox.xMin = pfr->xMin;
    fm->font_bbox.yMax = pfr->yMax;
    fm->font_bbox.yMin = pfr->yMin;

    fm->hhea_ascent  = pfr->ascent;
    fm->hhea_descent = pfr->descent;
    fm->hhea_leading = pfr->externalleading;


    fm->os2_win_ascent  = pfr->ascent;
    fm->os2_win_descent = pfr->descent;
    fm->os2_ascent = pfr->ascent;
    fm->os2_descent = pfr->descent;

    fm->os2_leading = pfr->externalleading;
    fm->embedding_bits = 0;

    fm->font_type |= FM_FLAGS_PFR;

    SYS_STRNCPY(fm->font_name, pfr->name, MAX_FONT_NAME_LEN - 1);
    fm->font_name[MAX_FONT_NAME_LEN - 1] = '\0';
    SYS_STRNCPY(fm->font_family_name, pfr->name, MAX_FONT_FAMILY_NAME_LEN - 1);
    fm->font_family_name[MAX_FONT_FAMILY_NAME_LEN - 1] = '\0';
    SYS_STRNCPY(fm->copyright, "", MAX_COPYRIGHT_LEN);

    fm->numIcons = 0;

    return STATE.error = SUCCESS;
}

#endif /* ifdef-FS_PFRR: conditionally compile entire module */


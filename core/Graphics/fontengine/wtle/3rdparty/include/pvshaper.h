/*****************************************************************************
 *
 *  pvshaper.h - Shaping Engine private interface
 *
 *  Copyright (C) 2002-2010, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVSHAPER_H
#define PVSHAPER_H

#include "tsport.h"
#include "tsdynarr.h"
#include "tsthaidi.h"
#include "tsshaper.h"
#include "tsshaperfont.h"
#include "tsshapertext.h"
#ifndef TS_NO_OPENTYPE
#include "otlayout.h"
#include "otwrdblk.h"
#endif
#include "pvshaperoptions.h"
#include "pvshapertext.h"
#include "pv_indic.h"
#include "tsscrdat.h"

TS_BEGIN_HEADER

#ifndef TS_IS_ODD
#define TS_IS_ODD(x) ((x & 0x01) != 0)
#endif

#ifndef TS_IS_EVEN
#define TS_IS_EVEN(x) ((x & 0x01) == 0)
#endif


struct TsShaperBidi_;
typedef struct TsShaperBidi_ TsShaperBidi;


struct TsShaper_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TsShaperOptions *options;

#ifndef TS_NO_BIDIRECTIONAL
    TsShaperBidi *bidi;
#endif

#ifndef TS_NO_INDIC
    TsIndicControl *indicControl;
#endif

};


#ifndef TS_NO_ARABIC

/*****************************************************************************
 *
 *  Shaping for Arabic script
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      openTypeTables    - [in] OpenType tables
 *      start             - [in] start index of range to shape
 *      end               - [in] end index of range to shape
 *      shaperFont        - [in] font style to use for this range
 *      bidiDisabled      - [in] TRUE if bidi is disabled
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      result code
 *
 */
#ifndef TS_NO_OPENTYPE
TsResult
TsShaper_shapeArabic(TsShaperText *shaperText, TS_CONST TsOtLayout *openTypeTables, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsBool bidiDisabled, TsInt32 *arrayGrowth);
#else
TsResult
TsShaper_shapeArabic(TsShaperText *shaperText, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsBool bidiDisabled, TsInt32 *arrayGrowth);
#endif

#endif /* TS_NO_ARABIC */

#ifndef TS_NO_NKO

/*****************************************************************************
 *
 *  Shaping for N'Ko script
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      openTypeTables    - [in] OpenType tables
 *      start             - [in] start index of range to shape
 *      end               - [in] end index of range to shape
 *      shaperFont        - [in] font style to use for this range
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      result code
 *
 */
#ifndef TS_NO_OPENTYPE
TsResult
TsShaper_shapeNko(TsShaperText *shaperText, TS_CONST TsOtLayout *openTypeTables, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsInt32 *arrayGrowth);
#else
TsResult
TsShaper_shapeNko(TsShaperText *shaperText, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsInt32 *arrayGrowth);
#endif

#endif /* TS_NO_NKO */

/*****************************************************************************
 *
 *  Shaping for Mongolian script
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      openTypeTables    - [in] OpenType tables
 *      start             - [in] start index of range to shape
 *      end               - [in] end index of range to shape
 *      shaperFont        - [in] font style to use for this range
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      result code
 *
 */
#ifndef TS_NO_OPENTYPE
TsResult
TsShaper_shapeMongolian(TsShaperText *shaperText,
    TS_CONST TsOtLayout *openTypeTables,
    TsInt32 start, TsInt32 end,
    TsShaperFont *shaperFont, TsInt32 *arrayGrowth);
#endif /* TS_NO_OPENTYPE */

#ifndef TS_NO_INDIC
/*****************************************************************************
 *
 *  Shaping support for Devanagari script (used in Hindi, Marathi, etc.)
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeDevanagari(TsIndicControl *indicObj, TsInt32 *arrayGrowth);


/*****************************************************************************
 *
 *  Shaping support for Gujarati script
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeGujarati(TsIndicControl *indicObj, TsInt32 *arrayGrowth);


/*****************************************************************************
 *
 *  Shaping support for Gurmukhi script (for the Punjabi language)
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeGurmukhi(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Kannada script (for the Kannada language)
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeKannada(TsIndicControl *indicObj, TsInt32 *arrayGrowth);


/*****************************************************************************
 *
 *  Shaping support for Oriya script (for the Oriya language)
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeOriya(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Bengali script (used in Bengali, Assamese, etc.)
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeBengali(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Telugu script
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeTelugu(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Tamil script
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeTamil(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Sinhala script
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeSinhala(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

/*****************************************************************************
 *
 *  Shaping support for Malayalam script
 *
 *  Parameters:
 *      indicObj          - [in] Indic control object
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      TsResult
 *
 */
TsResult
TsShaper_shapeMalayalam(TsIndicControl *indicObj, TsInt32 *arrayGrowth);

#endif /* TS_NO_INDIC */

#ifndef TS_NO_OPENTYPE
#ifndef TS_NO_INDIC
/*****************************************************************************
 *
 *  Shaping support for Khmer script (for the Khmer [Cambodian] language)
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      openTypeTables    - [in] OpenType tables
 *      startIndex        - [in] start index of range to shape
 *      endIndex          - [in] end index of range to shape
 *      shaperFont        - [in] font style to use for this range
 *      totalArrayGrowth  - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      result code
 *
 */
TsResult 
TsShaper_shapeKhmer( TsShaperText *shaperText, TS_CONST TsOtLayout *openTypeTables, TsInt32 startIndex, TsInt32 endIndex, TsShaperFont *shaperFont, TsInt32 *totalArrayGrowth);


/*****************************************************************************
 *
 *  Mark word boundaries in Khmer [actually just marks them on grapheme boundaries].
 *  (This routine also fixes Khmer grapheme boundaries.)
 *
 *  Parameters:
 *      textInfoArray     - [in] TsTextProcessInfo text information
 *      startIndex        - [in] start index of range to shape
 *      endIndex          - [in] end index of range to shape
 *
 *  Return value:
 *      N/A
 *
 */
void
TsShaper_markKhmerWordBoundaries(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex);

#endif /* TS_NO_INDIC */
#endif /* TS_NO_OPENTYPE */

/*****************************************************************************
 *
 *  Shaping for Thai script
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      openTypeTables    - [in] OpenType tables
 *      start             - [in] start index of range to shape
 *      end               - [in] end index of range to shape
 *      shaperFont        - [in] font style to use for this range
 *      arrayGrowth       - [out] number of chars by which TsShaperText grew
 *
 *  Return value:
 *      result code
 *
 */
#ifndef TS_NO_OPENTYPE
TsResult
TsShaper_shapeThai(TsShaperText *shaperText, TS_CONST TsOtLayout * openTypeTables, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsInt32 *arrayGrowth);
#else
TsResult
TsShaper_shapeThai(TsShaperText *shaperText, TsInt32 start,
            TsInt32 end, TsShaperFont *shaperFont, TsInt32 *arrayGrowth);
#endif


/*****************************************************************************
 *
 *  Normalize Thai text
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      startIndex        - [in] start index of range to shape
 *      endIndex          - [in] end index of range to shape
 *      arrayGrowth       - [out] number of chars by which text grew
 *
 *  Return value:
 *      result code
 *
 */
TsResult
TsShaper_normalizeThaiText(TsShaperText *shaperText, TsInt32 start, TsInt32 end, TsInt32 *arrayGrowth);


/*****************************************************************************
 *
 *  Mark grapheme boundaries -- mark all grapheme start/end boundaries in range.
 *
 *  Parameters:
 *      textInfoArray     - [in] TsTextProcessInfo text information
 *      startIndex        - [in] start index of range
 *      endIndex          - [in] end index of range
 *
 *  Return value:
 *      N/A
 *
 */
void
TsShaper_markGraphemeBoundaries(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex);

#ifndef TS_NO_OPENTYPE

/*****************************************************************************
 *
 *  Do OpenType processing
 *
 *  Parameters:
 *      shaperText        - [in] shaper text information
 *      startIndex        - [in] start index of range to shape
 *      endIndex          - [in] end index of range to shape
 *      layout            - [in] layout
 *      shaperFont        - [in] font style to use for this range
 *      arrayGrowth       - [in/out] incremented by number of characters by which text grew
 *
 *  Return value:
 *      result code
 *
 */
TsResult
TsShaper_doOpenTypeProcessing(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TS_CONST TsOtLayout *layout, TsShaperFont *shaperFont, TsInt32 *arrayGrowth);

#endif /* TS_NO_OPENTYPE */


/* #define TS_IS_THAI(c) (((c >= 0x0E00) && (c <= 0x0E7F)) || ((c >= 0xF700) && (c <= 0xF71A))) */
#define TS_IS_THAI(c) ((c >= 0x0E00) && (c <= 0x0E7F))

void TsShaper_markWordBoundaries(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex, TsBool thaiLineBreakingEnabled, TsThaiDict *thaiDict);
void TsShaper_markLineBreaks(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex, TsLineBreakModel lineBreakModel, TsBool treatSoftHyphenAsAL);
TsResult TsShaper_normalizeThai(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *totalArrayGrowth);

#ifndef TS_NO_MORX
TsResult morxShape(TsShaper *shaper, TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *arrayGrowth, void *morx);
#endif

#ifndef TS_NO_KERX
TsResult kerxKern(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TS_CONST TsShaperFont *shaperFont, void *kerx);
#endif

TsBool isStrongScriptTag(TsTag script);

#define DEFAULT_CACHED_SCRIPT &TsScriptRangesTable[0]

/* Setting Extend and Prepend properties to below Thai Characters. 
These characters have been moved from Extend and Prepend in Unicode 6.2 */
#define TS_IS_THAI_EXTEND(c) ( \
    ((c >= 0x0E30) && (c <= 0x0E3A)) || \
    (c == 0x0E45) || \
    ((c >= 0x0E47) && (c <= 0x0E4E)))

#define TS_IS_THAI_PREPEND(c) ((c >= 0x0E40) && (c <= 0x0E44))

TS_END_HEADER

#endif /* PVSHAPER_H */

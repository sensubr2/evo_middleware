/*****************************************************************************
 *
 *  pvlayout.h    - Defines private interface to TsLayout class.
 *
 *  Copyright (C) 2005, 2008, 2009, 2010 - 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVLAYOUT_H
#define PVLAYOUT_H

#include "tslayout.h"
#include "tslayopt.h"
#include "tstext.h"
#include "tsshapertext.h"
#include "tsdlist.h"
#include "tstextcn.h"
#include "tseudata.h"
#include "tsshaper.h"
#include "tsfs_mgr.h"

TS_BEGIN_HEADER

#ifndef TS_IS_ODD
#define TS_IS_ODD(x) ((x & 0x01) != 0)
#endif

#ifndef TS_IS_EVEN
#define TS_IS_EVEN(x) ((x & 0x01) == 0)
#endif


#define TsFixed_lastNonSignBit 0x40000000 /* used to check if we're running of out bits in a TsFixed (e.g. for width) */

#define TS_CHAR_MONOSPACE_PADDING           0x10FFFD    /* this character with a NOP glyph ID used for monospacing padding -- it
                                                           must not be whitespace character due to bidi reordering -- U+10FFFD
                                                           is the very last Private Use Area code in Unicode */

#define TS_DEFAULT_TAB_WIDTH 5242880    /* TsFixed_init(80) */

#define TS_INVALID_CARET_X TS_INT32_MIN


#define TS_IF_WIDTH_OUT_OF_RANGE_RETURN_ERR(width)                     \
    if ((width < 0x0000000) || (width > TS_MAXIMUM_COMPOSITION_WIDTH)) \
    {                                                                  \
        TS_PRINTF_DEBUG(("Width out of range\n"));                     \
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);                         \
    }

#define TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(lo)    \
    if ((lo)->mode == TS_LAYOUT_MODE_STRING_BASED)  \
        return (TS_ERR_INVALID_LAYOUT_MODE);


#define TS_IS_MANDATORY_LINE_BREAK_CHAR(c) \
    (((c <= 0x000D) && (c >= 0x000A)) || \
     (c == 0x0085) ||                    \
     ((c >= 0x2028) && (c <= 0x2029)))

#define TS_IS_INDIC(c) ((c >= 0x0900) && (c <= 0x0DFF))

/* Do not apply DPS to scripts that require OpenType or AAT shaping.
Note that WTLE can do "legacy" (a.k.a. "Unicode-to-Unicode") shaping of
Arabic and Thai, so it is OK to apply DPS to those scripts as long as
positioning has not already been applied by OpenType or AAT. */
#define TS_EXCLUDE_FROM_DPS(c) \
    (((c >= 0x0900) && (c <= 0x0DFF)) || \
     ((c >= 0x0E81) && (c <= 0x109F)) || \
     ((c >= 0x1700) && (c <= 0x1734)) || \
     ((c >= 0x1740) && (c <= 0x18AA)) || \
     ((c >= 0x1900) && (c <= 0x1C4F)) || \
     ((c >= 0x1CC0) && (c <= 0x1CF6)) || \
     ((c >= 0xA800) && (c <= 0xA95F)) || \
     ((c >= 0xA980) && (c <= 0xAAF6)) || \
     ((c >= 0xABC0) && (c <= 0xABF9)) || \
     ((c >= 0x10A00) && (c <= 0x10A58)) || \
     ((c >= 0x11000) && (c <= 0x110C1)) || \
     ((c >= 0x11100) && (c <= 0x116C9)))

#define TS_CHAR_SOFT_HYPHEN_FLAGS_TO_PRESERVE (TS_RTL_GLYPH | TS_GPOS_OR_KERX_PROCESSED | TS_SHAPING_BOUNDARY)

typedef struct TsRange_
{
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsRange;

typedef struct TsFixedWithRange_
{
    TsFixed value;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsFixedWithRange;

typedef struct TsUInt8WithRange_
{
    TsUInt8 value;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsUInt8WithRange;

typedef struct TsFontStyleWithRange_
{
    TsFontStyle *pointer;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsFontStyleWithRange;

typedef struct TsLineSpacingWithRange_
{
    TsLineSpacing value;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsLineSpacingWithRange;

typedef struct TsInlineImageMetricsWithRange_
{
    TsInlineImageMetrics imageMetrics;
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsBool isValid;
} TsInlineImageMetricsWithRange;

typedef struct TsInlineImageData_
{
    TsInt32 index;
    TsInt32 imageID;
    TsUInt32 imageHandle;
} TsInlineImageData;

typedef struct TsTagWithRange_
{
    TsTag value;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsTagWithRange;

typedef struct TsCaret_
{
    TsIndex lineNumber;   /* display list line index... */
    TsIndex glyphIndex;   /* display list index in line... */
    TsInt32 x_lead;       /* caret position x coordinate - before */
    TsInt32 x_lag;        /* caret position x coordinate - after */
    TsIndex sourceIndex;  /* original text index... */
} TsCaret;

typedef struct TsFontStyleParams_
{
    TsFixed ascender;
    TsFixed descender;
    TsFixed leading;
    TsFixed xBLOff;
    TsFixed yBLOff;
    TsInt32 startIndex;
    TsInt32 endIndex;
} TsFontStyleParams;

typedef struct TsAttribCache_
{
    TsUInt8WithRange bidiOverride;
    TsFontStyleParams fontStyleParams;
    TsTagWithRange language;
} TsAttribCache;

typedef struct TsTextContainerMap_
{
    TsTextContainer *container;
    TsInt32         containerID;
    TsPoint         containerOrigin;
} TsTextContainerMap;

typedef enum
{
    TS_LAYOUT_MODE_NONE,
    TS_LAYOUT_MODE_STRING_BASED,
    TS_LAYOUT_MODE_LINE_BASED,
    TS_LAYOUT_MODE_BLOCK_BASED,
    TS_LAYOUT_MODE_CONTAINER_BASED
} TsLayoutMode;

typedef enum
{
    TS_LAYOUT_SUBMODE_NONE,
    TS_LAYOUT_SUBMODE_GET_WIDTH_ONLY,
    TS_LAYOUT_SUBMODE_SINGLE_LINE_TRUNCATION
} TsLayoutSubMode;

typedef struct TsLayoutParagraph_
{
    TsInt32 sourceStartIndex; /* index into source */
    TsInt32 sourceLength;

    TsInt32 tiaStartIndex; /* index into textInfoArray */
    TsInt32 tiaLength;

    TsBool  bidiNeededForPara;
    TsUInt8 bidiBaseLevel;
} TsLayoutParagraph;

typedef struct TsLineCompState_
{
    TsInt32 startIndex;
    TsInt32 lineSegmentNumber;
    TsInt32 numLines;
    TsInt32 lineOriginY;
    TsInt32 minLogicalOrder;
    TsInt32 maxLogicalOrder;
    TsInt32 maxSourceIndex;
} TsLineCompState;

/* defines to indicate which component (and the sign) of the glyph advance should be used when accumulating the current line length */
#define TS_GLYPH_ADVANCE_X_POS 0x00   /* the line length is calculated using the glyph.xAdvance in the positive (right) direction */
#define TS_GLYPH_ADVANCE_X_NEG 0x01   /* the line length is calculated using the glyph.xAdvance in the negative (left) direction */
#define TS_GLYPH_ADVANCE_Y_POS 0x02   /* the line length is calculated using the glyph.yAdvance in the positive (down) direction */
#define TS_GLYPH_ADVANCE_Y_NEG 0x04   /* the line length is calculated using the glyph.yAdvance in the negative (up) direction */

typedef struct TsLineCompParams_
{
    TsInt32 lineSegmentNumber;
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsInt32 width;
    TsInt32 ascenderLimit;
    TsInt32 descenderLimit;
    TsPoint lineOrigin;
    TsBool preview;
    TsInt32 containerIndex;
    TsBool isLastLine;
    TsInt32 lineHeight;             /* based on preview mode, used for text container getRect */

    TsBool  isHyphenNeeded;
    TsBool  isEllipsisNeeded;       /* is truncation character needed */

    TsRange charsToHideSourceIndex;  /* used to hide wrapped space, (TS_INT32_MAX, TS_INT32_MIN) if unused */

    TsTextProcessInfo hyphen;
    TsTextProcessInfo ellipsis;     /* truncation character */

    TsBool  isPrevLineStartValid;
    TsLineCompState prevLineStart;
    TsLineCompState currLineStart;

    TsByte accumulateDirection;     /* direction in which the glyph advance are accumlated, depends on baseline angle */
    TsBool xAdvanceIsNegative;      /* if true, the current position increases to the left */
    TsInt8 truncationCode;          /* reason for truncation; applicable only for string base layout */
    TsPoint advance;                /* x,y advance (fixed point) of line */

    TsBool okToInsertBlankLine;     /* OK to insert blank line at end of layout */
} TsLineCompParams;

typedef struct TsContainerParams_
{
    TsTextContainer *pointer;
    TsInt32 index; /* container's index in layout */
    TsInt32 sizeX;
    TsInt32 sizeY;
    TsInt32 maxLines;
    TsInt32 lineNumber; /* current line (as opposed to line segment) */
    TsInt32 numLines;
    TsBool  isFull;
    TsBool  couldNotFit;
} TsContainerParams;

typedef struct TsLineSpacingInfo_
{
    TsFixed ascender;
    TsFixed descenderLeading; /* descender + leading */
    TsFixed lineSpacing;
} TsLineSpacingInfo;

typedef struct TsLinePadding_
{
    TsFixedWithRange before; /* padding before line */
    TsFixedWithRange after;  /* padding after line */
} TsLinePadding;

typedef struct PositionData_
{
    TsFixed x;          /* glyph x position */
    TsFixed y;          /* glyph y position */
} PositionData;

typedef struct TsBDLParams_
{
    TsTextProcessInfo *currCharTextData;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *currCharDispData;
    PositionData currPos;
    TsFixed savedY; /* y position to restore after glyphs with vertical advances */ 
} TsBDLParams;

typedef struct TsBuildDisplayLineParams_
{
    TsInt32 lastRTLSpace;
    TsLinePadding padding;
    TsFixedWithRange lineSpacingAmount;
    TsFixedWithRange lineSpacingBaseline;
    TsLineSpacingWithRange lineSpacing;
    TsLineSpacingInfo lineSpacingInfo;
    struct  {
        TsBool limitBoundingBoxToCompWidth;
        TsBool includeWhiteSpaceInBoundingBox;
        TsBool pastWhiteSpace;
        TsBool wrapWhiteSpace;
        TsBool isBlankLine;
        TsBool isFirstLineOfParagraph;
        TsBool isLastLineOfParagraph;
    } flags;
} TsBuildDisplayLineParams;


typedef enum
{
    TS_SHAPE_NONE,                /* do not shape anything                                    */
    TS_SHAPE_ALL,                 /* shape everything                                         */
    TS_SHAPE_AFTER_INSERT,        /* reshape only paragraphs affected by an insert            */
    TS_SHAPE_AFTER_REMOVAL,       /* reshape only paragraphs affected by a removal            */
    TS_SHAPE_AFTER_ATTRIB_CHANGE, /* reshape only paragraphs affected by an attribute change  */
    TS_LAYOUT_AFTER_ATTRIB_CHANGE /* relayout only paragraphs affected by an attribute change */
} TsShapeBehavior;


/* structures used in line layout functions */
typedef struct TsLineBreakParameters_
{
    TsBool   isJustified;
    TsBool   limitBoundingBoxToCompWidth;

    TsBool   isFirstLineOfParagraph;

    TsBool   hyphenate;
    TsUInt32 hyphenCharacter;

    TsFixed  compositionWidth;
    TsUInt32 lineBreakModel;

    TsUInt32 truncationCharacter;
    TsUInt8  truncCharInsertionOptions;
    TsBool   truncateOnTab;

    TsBool   needToUpdateTruncationGlyph;
    TsBool   needToUpdateHyphenGlyph;
} TsLineBreakParameters;

typedef struct TsLineMetrics_
{
    TsFixed ascender;
    TsFixed minAscender;
    TsInt32 ascenderLimit;
    TsFixed maxDescender;
    TsInt32 descenderLimit;
    TsFixed baselineOffset;
    TsFixed nonWhiteLineLength;
    TsFixed trailingWhiteSpaceLength;
    TsInt32 indexOfLastNonWhiteChar;
    TsFixed advanceOfLastNonWhiteChar;
    TsFixedWithRange lineLength;
    TsFixedWithRange charSpacing;
    TsFixedWithRange wordSpacing;
    TsLinePadding linePadding;
    TsFixed paraSpaceBefore;

    TsTextProcessInfo hyphen;
    TsTextProcessInfo ellipsis;
} TsLineMetrics;

typedef struct TsLineBreakPoint_
{
    TsInt32 index;
    TsInt32 lastIndexTruncCharWouldFitAfter;
    TsInt32 newlineIndex;
    TsFixed nonWhiteLineLength;
    TsBool  isValid;
    TsBool  isLegalBreak;
    TsBool  isGraphemeBreak;
    TsBool  isSoftHyphenBreak;

    TsTextProcessInfo hyphen;
    TsTextProcessInfo ellipsis;
} TsLineBreakPoint;

typedef struct TsLineLengthInfo_
{
    TsFixed prevCharAdvance;
    TsFixed leftMostX1Extent;
    TsFixed rightMostX2Extent;
    TsBool  noRTLYet;
    TsBool  noLTRYet;
    TsUInt8 bidiLevel;
} TsLineLengthInfo;

typedef struct TsLineLayoutParams_
{
    TsLineBreakParameters breakParams;
    TsLineMetrics         metrics;
    TsLineBreakPoint      breakPoint;
    TsLineLengthInfo      lengthInfo;
} TsLineLayoutParams;


typedef struct TsDrawLineParams_
{
    TsText *source;
    TsFontStyle *fontStyle;
    TsDC *dc;
    TsPen pen;

    TsInt8 state;
    TsBool isSubscript;
    TsInt32 start;
    TsInt32 end;
    TsInt32 startColor;
    TsInt32 endColor;
    TsInt32 position;
    TsPoint p0;
} TsDrawLineParams;


typedef struct TsDrawGlyphParamsRanges_
{
    TsRange textColor;      /* color used to fill main part of text */
    TsRange edgeColor;      /* color used for glyph edges */
    TsRange shadowColor;    /* reserved for future use */
    TsRange backgroundColor;/* color used for background layer */
} TsDrawGlyphParamsRanges;

#ifdef TS_ENABLE_LAYOUT_MARKS
typedef struct TsInlineMarks_
{
    TsLayout *layout;
    TsDisplayListLineEntry *lineEntry;
    TsDC *dc;
    TsInt32 x;
    TsInt32 y;
    TsBool drawTextDirection;
    TsBool drawPotentialLineBreaks;
    TsBool drawWordBoundaries;
    TsBool drawShapingBoundaries;
    TsBool drawInlineMarks; /* TRUE if any of the above "draw" booleans is TRUE */
} TsInlineMarks;
#endif /* TS_ENABLE_LAYOUT_MARKS */

typedef struct TsDisplayParams_
{
    TsRect interRect;   /* Used in several places to indicate intersection of clip rect and objectRect */
    TsFontStyleWithRange fontStyle;
#ifdef TS_ENABLE_LAYOUT_MARKS
    TsInlineMarks inlineMarks;
#endif
} TsDisplayParams;

typedef struct TsDisplayRun_
{
    TsInt32 numGlyphs;
    TsDisplayListEntry *startGlyph;
    TsColor color;
    TsFontStyle *fontStyle;
    TsGlyphLayer layer;
} TsDisplayRun;

typedef struct TsDisplayListBackup_
{
    TsDisplayListLineEntry *displayListLines;
    TsLength displayListLinesAllocated;
    TsLength numLines;

    TsDisplayListEntry *displayList;
    TsLength displayListLength;
    TsLength displayListAllocated;
    
    TsBool restoredBackedupLines;
} TsDisplayListBackup;

struct TsLayout_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsRefCount refCount;
    TsRefCount observerCount;

    TsMemMgr *memMgr; /* memory manager object, or NULL */

    TsText *source; /* the original text */

    TsShaperText fullText; /* the shaped text for the full document */
    TsShaperText chunkOfText; /* a chunk of text to be shaped, etc. for merging into fullText */
    TsShaperText bufferForNFD; /* buffer used for NFD stage of normalization to NFC */

    TsDynamicArray /* <TsLayoutParagraph> */ paragraphs;


    TsBool isShaped; /* layout->text has been shaped (though could be dirty) */
    TsBool isDirty;  /* i.e. need to reshape text */

    TsDisplayListLineEntry *displayListLines; /* lines that index into the glyph list */
    TsLength displayListLinesAllocated;
    TsLength numLines;

    TsLength numCharsComposed;

    TsDisplayListEntry *displayList; /* the actual glyph list */
    TsLength displayListLength;
    TsLength displayListAllocated;

    TsLineCompParams lineCompParams; /* line composition parameters for the current line */
    TsContainerParams containerParams; /* container composition parameters for the current container */

    TsLayoutOptions *options;
    TsLayoutControl *control;
    TsShaper *shaper;
    TsShaperFont *shaperFont;
    TsFontStyleMgr *internalFontStyleMgr;

#ifndef TS_NO_BIDIRECTIONAL
    TsBool bidiNeededForLayout;
#endif

    TsShapeBehavior shapeBehavior;      /* e.g. shape all, shape none, reshape some after event */
    TsTextMessageData shapeMessageData; /* insert/removal/attrib change source text start index and length */

    TsBool needToUpdateShaperOptions;  /* TRUE when shaper options are out-of-sync with layout options */

    TsCaret mark;
    TsCaret point;
    TsCaret cache;

    TsInt32 selectionMinSourceIndex;
    TsInt32 selectionMaxSourceIndex;

    TsIndex minLogicalOrder;
    TsIndex maxLogicalOrder;
    TsIndex maxSourceIndex; /* max source index directly associated with a displayed glyph */
    TsIndex maxSourceIndexUsed; /* max source index including non-displayed grapheme cluster components, etc. */

    TsDynamicArray /* <TsTextContainerMap> */ containers;

    TsLayoutMode mode;
    TsLayoutSubMode subMode;

    TsAttribCache attribCache;

    TsDynamicArray /* <TsObserverInfo> */ observers;

    TsInlineImageCallbacks inlineImageCallbacks;
    TsDynamicArray /* <TsInlineImageRecord> */ inlineImages;
    TsDynamicArray /* <TsInlineImageData> */ inlineImageData;

    TsUInt32 properties;                /* bitfield that indicates properties of the text object and layout */

    TsLineLayoutParams line;            /* scratch space for line layout algorithms */
    TsBuildDisplayLineParams bdl;       /* scratch space for build display line functions */
    TsDisplayParams dis;                /* scratch space for display (tslaydis.c) functions */
    TsInlineImageMetricsWithRange iim;  /* scratch space for inline image information */
    TsGlyphMetrics metrics;             /* scratch space for use in tslaysgm.c */
    
    TsBool isLaidOut;                   /* TRUE if displayList has been constructed and its data can be reused in conjunction with relayoutRange */
    TsRange relayoutRange;              /* range of textInfoArray indices for which to recalculate linebreaks */
    TsInt32 tiaIndexDelta;              /* amount to adjust textInfoArry indices in display list after the relayout range */
    TsInt32 sourceIndexDelta;           /* amount to adjust source indices in display list after the relayout range */
    TsInt32 prevNumLines;               /* number of lines in display list from previous compose */
    TsInt32 prevDisplayListLength;      /* number of glyphs in display list from previous compose */
    TsDisplayListBackup dListBackup;    /* copy of post-change display list data */ 

#ifndef TS_NDEBUG
    void *userData;
    shapingInfoCBFunc debugShapingInfoFunc;
#endif
    TsTextProcessInfo scratch;          /* used internally */
};

typedef struct TsFallbackData_
{
    TsFont *baseFont;                       /* Base font for current run */
    TsFont *currFont;                       /* Current font determined */
    TsTag language;                         /* current language */
    TsInt32 growth;                         /* growth in case character is decomposed */
    TsInt32 tiaFirstCommonCharIndex;        /* index of first common character in consecutive common characters */
    TsBool needsFallback;                   /* Is fallback required */
    TsBool isBaseFontResolved;              /* Is base font for CFR resolved */
    TsBool wasPrevCharCommon;               /* was last character common char */
}TsFallbackData;

/* Defines that are bitfield flags which indicate that the layout has certain properties.
   These are assigned into the properties member of the TsLayout object. These flags
   are used to optimize performance by keying off them to bypass algorithms that are not
   applicable to the layout.

   The 'properties' member of the TsLayout object has the following bit assignment.
   Bits  0-16 are reserved for TsString properties
   Bits 17-23 are reserved for TsText properties
   Bits 24-31 are reserved for TsLayout properties
*/
#define TS_LAYOUT_TEXT_NEEDS_BIDI           TS_TEXT_NEEDS_BIDI
#define TS_LAYOUT_TEXT_NEEDS_DPS            TS_TEXT_NEEDS_DPS
#define TS_LAYOUT_NEEDS_NFC                 TS_TEXT_NEEDS_NFC
#define TS_LAYOUT_NEEDS_SHAPING             TS_TEXT_NEEDS_SHAPING
#define TS_LAYOUT_HAS_TAB                   TS_TEXT_HAS_TAB
#define TS_LAYOUT_HAS_MANDATORY_LINE_BREAK  TS_TEXT_HAS_MANDATORY_LINE_BREAK
#define TS_LAYOUT_HAS_PARAGRAPH_SEPARATOR   TS_TEXT_HAS_PARAGRAPH_SEPARATOR
#define TS_LAYOUT_HAS_THAI                  TS_TEXT_HAS_THAI
#define TS_LAYOUT_HAS_DIACRITICS            TS_TEXT_HAS_DIACRITICS
#define TS_LAYOUT_IS_COPIED                 TS_TEXT_IS_COPIED
#define TS_LAYOUT_DO_DECODE                 TS_TEXT_DO_DECODE
#define TS_LAYOUT_HAS_CFR_FONTSTYLE         TS_TEXT_HAS_CFR_FONTSTYLE
#define TS_LAYOUT_TRUNCATING                (0x01000000)    /* Truncation is enabled (i.e. composition width < TS_MAXIMUM_COMPOSITION_WIDTH). Used in TS_LAYOUT_MODE_STRING_BASED only. */
#define TS_LAYOUT_IS_ROTATED                (0x02000000)    /* Baseline is rotated. Used in TS_LAYOUT_MODE_STRING_BASED only. */
#define TS_LAYOUT_TRUNC_CHAR_ON_NL          (0x04000000)    /* Layout option to insert truncation character upon newline is enabled. Used in TS_LAYOUT_MODE_STRING_BASED only. */
#define TS_LAYOUT_NEEDS_BIDI                (0x08000000)    /* Bidi algorithms must be executed. Used in all layout modes. */
#define TS_LAYOUT_NEEDS_DPS                 (0x10000000)    /* DPS must be performed on layout. Will be same as TS_LAYOUT_TEXT_NEEDS_DPS unless text is rotated or TS_DISABLE_DIACRITICS_POSITIONING is enabled */
#define TS_LAYOUT_HAS_SUBSTITUTIONS         (0x20000000)    /* Layout contains substitutions */
#define TS_LAYOUT_FLAGS_MASK                (0xFF000000)    /* Mask off the layout properties bits */

void
TsFixedWithRange_set(TsFixedWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsFixed value);

void
TsLineSpacingWithRange_set(TsLineSpacingWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsLineSpacing value);

void
TsFontStyleWithRange_set(TsFontStyleWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsFontStyle *pointer);

void
TsInlineImageMetricsWithRange_set(TsInlineImageMetricsWithRange *item, TsInt32 startIndex, TsInt32 endIndex);

void
TsUInt8WithRange_set(TsUInt8WithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 value);

void
TsTagWithRange_set(TsTagWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsTag value);

void
TsCaret_setInvalidCaret(TsCaret *caret);

void
TsCaret_setInvalidCaretPreserveSourceIndex(TsCaret *caret);

void
TsCaret_setInvalidCaretXcoords(TsCaret *caret);

TsResult
TsLayout_setCaretLogical(TS_CONST TsLayout *layout, TsCaret *caret);

void
TsLayout_zeroOutDiacriticsAdvanceWidths(TS_CONST TsLayout * layout);

TsResult
TsLayout_positionDiacritics(TS_CONST TsLayout * layout);

TsResult
TsLayout_storeGlyphMetrics(TsLayout *layout);

TsResult
TsLayout_layoutLine(TsLayout *layout);

TsResult
TsLayout_getLineEntry(TsLayout *layout, TsInt32 lineNumber, TsDisplayListLineEntry **lineEntry);

TsResult
TsLayout_buildDisplayLine(TsLayout *layout);

void
TsLayout_updateCharSpacing(TS_CONST TsText *source, TsInt32 sourceIndex, TsFixedWithRange *charSpacing);

void
TsLayout_updateWordSpacing(TS_CONST TsText *source, TsInt32 sourceIndex, TsFixedWithRange *wordSpacing);

void
TsLayout_initAttribCache(TsLayout *layout);

TsBool
TsLayout_updateFontStyleParams(TsLayout *layout, TsInt32 sourceIndex);

TsResult
TsLayout_growDisplayListMemory(TsLayout *layout, TsInt32 increment);

TsResult
TsLayout_verticallyAlignLineSegments(TsLayout *layout, TsInt32 startLineSegmentNumber, TsInt32 endLineSegmentNumber, TsInt32 *maxAdvanceBoxY2);

TsBool
TsLayout_updateLineSpacing(TsLayout *layout, TsInt32 sourceIndex);

void
calculateLineSpacingForInlineImage(TsLayout *layout);

void
calculateLineSpacingForFontStyle(TsLayout *layout, TS_CONST TsTextProcessInfo *currCharTextData, TsBool lineSpacingChanged, TsBool fontStyleChanged);

void
TsLayout_updateLinePadding(TS_CONST TsText *source, TsInt32 sourceIndex, TsLinePadding *linePadding);

void
TsLayout_updateInlineImage(TsLayout *layout, TsInt32 sourceIndex);

TsBool
isMatchInDict(TsLayout *layout, TS_CONST TsSubstDict *dict, TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *matchLength, TsTag sourceTag);

TsResult
TsLayout_setInlineImageMetrics(TsLayout *layout, TsUInt32 imageHandle, TS_CONST TsInlineImageMetrics *imageMetrics);

TsResult
TsCaret_setXCoordBasedOnGlyphIndex(TS_CONST TsLayout *layout, TsCaret *caret);

void
TsCaret_setSourceIndexBasedOnGlyphIndex(TS_CONST TsLayout *layout, TsCaret *caret);

TsResult
TsCaret_setToNextLogicalGlyph(TS_CONST TsLayout *layout, TsCaret *caret);

TsLayoutParagraph *
TsLayout_findParagraphForTIAIndex(TS_CONST TsLayout *layout, TsInt32 tiaIndex);

TsResult
TsLayout_getWidthOfLineBreakSequence(TsLayout *layout, TsInt32 *width, TsInt32 *startSourceIndex, TsInt32 *endSourceIndex, TsBool getNext);

TsResult
TsLayout_getWidthOfString(TsLayout *layout, TsInt32 *width);

TsResult
TsLayout_addContainerToLayout(TsLayout *layout, TsTextContainer *container, TsInt32 containerID, TsPoint containerOrigin);

TsResult
TsLayout_setInlineImageHandle(TsLayout *layout, TsInt32 sourceIndex, TsInt32 length, TsUInt32 imageID, TsTag sourceTag);

TsResult
TsLayout_getInlineImageHandle(TS_CONST TsLayout *layout, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsUInt32 *handle);

TsBool
TsLayout_okToInsertBlankLine(TsLayout *layout);

TsResult
TsLayout_markBoundariesAndShape(TsLayout *layout, TsInt32 sourceParaEndIndex);

TsUInt8
TsLayout_getParaBaseLevelByIndex(TS_CONST TsLayout *layout, TsLength tiaIndex);

/*****************************************************************************
 *
 *  Intialize and return internal fontstyle with first component of a CFR font.
 *
 *  Description:
 *   This is an internal method to set internal font style for CFR font
 *
 *  Parameters:
 *      layout      - [in] this
 *      fontStyle   - [in] CFR fontstyle
 *
 *  Return value:
 *      TsFontStyle
 */
TsFontStyle* 
TsLayout_getInitialCFRFontStyle(TS_CONST TsLayout *layout, TS_CONST TsFontStyle *fontStyle, TsTag Language);

TS_END_HEADER

#endif /* PVLAYOUT_H */


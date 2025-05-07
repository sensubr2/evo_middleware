/*****************************************************************************
 *
 *  tsshp_morx.c - WTLE morx (AAT) shaping code
 *
 *  Copyright (C) 2010-2011, 2012, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvshaper_aat.h"

#ifndef TS_NO_MORX

#include "tseudata.h"
#include "tsunicde.h"
#include "pvshaper.h"
#include "otscript.h"
#include "tsshaperbidi.h"

/*
    Useful URLs:
        http://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6morx.html
        http://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6mort.html
        http://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6Tables.html
*/

/* Coverage Flags
    0x80000000 If set, this subtable will only be applied to vertical text. If clear, this subtable will only be applied to horizontal text.
    0x40000000 If set, this subtable will process glyphs in descending order. If clear, it will process the glyphs in ascending order.
    0x20000000 If set, this subtable will be applied to both horizontal and vertical text (i.e. the state of bit 0x80000000 is ignored).
    0x1FFFFF00 Reserved, set to zero.
    0x000000FF Subtable type; see following table.
*/
#define TS_MORX_COVERAGE_FLAG_SUBTABLE_TYPE 0x000000FF
#define TS_MORX_COVERAGE_FLAG_RESERVED 0x1FFFFF00
#define TS_MORX_COVERAGE_FLAG_REVERSED 0x40000000

/* #define TS_FEATURE_ALL_TYPOGRAPHIC_FEATURES_TYPE  0
#define TS_FEATURE_CHARACTER_ALTERNATIVES_TYPE   17
#define TS_FEATURE_NUMBER_CASE_TYPE 21
*/

#define TS_MORX_SUBTABLE_TYPE_REARRANGEMENT 0x00
#define TS_MORX_SUBTABLE_TYPE_CONTEXTUAL    0x01
#define TS_MORX_SUBTABLE_TYPE_LIGATURE      0x02
#define TS_MORX_SUBTABLE_TYPE_NONCONTEXTUAL 0x04
#define TS_MORX_SUBTABLE_TYPE_INSERTION     0x05

#define TS_MORX_LIGATURE_FLAG_SET_COMPONENT  0x8000 /* Push this glyph onto the component stack for eventual processing. */
#define TS_MORX_LIGATURE_FLAG_DONT_ADVANCE   0x4000 /* Leave the glyph pointer at this glyph for the next iteration. */
#define TS_MORX_LIGATURE_FLAG_PERFORM_ACTION 0x2000 /* use the ligActionIndex to process a ligature group. Note this flag is new; it was not present in the old-style 'mort' table's ligature subtable */
/* #define TS_MORX_LIGATURE_FLAG_RESERVED       0x1FFF */ /* (Spec says 0x3FFF) Reserved; set to zero. Note this interpretation is different too; the byte offset which used to be here has been replaced with a full UInt16 index, the ligActionIndex */


#define TS_MORX_LIGATURE_ACTION_LAST   0x80000000 /* This is the last action in the list. This also implies storage. */
#define TS_MORX_LIGATURE_ACTION_STORE  0x40000000 /* Store the ligature at the current cumulated index in the ligature table in place of the marked (i.e. currently-popped) glyph. */
#define TS_MORX_LIGATURE_ACTION_OFFSET 0x3FFFFFFF /* A 30-bit value which is sign-extended to 32-bits and added to the glyph ID, resulting in an index into the component table. */
#define TS_MORX_LIGATURE_ACTION_OFFSET_SIGN_BIT    0x20000000 /* if this bit is set, then it's meant to be a negative number */
#define TS_MORX_LIGATURE_ACTION_OFFSET_SIGN_EXTEND 0xC0000000 /* OR the offset with this value to sign extend it to 32 bits  */


#define TS_MORX_REARRANGEMENT_ACTION_MARK_FIRST    0x8000 /* markFirst -- If set, make the current glyph the first glyph to be rearranged. */
#define TS_MORX_REARRANGEMENT_ACTION_DONT_ADVANCE  0x4000 /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
#define TS_MORX_REARRANGEMENT_ACTION_MARK_LAST     0x2000 /* markLast -- If set, make the current glyph the last glyph to be rearranged. */
#define TS_MORX_REARRANGEMENT_ACTION_RESERVED      0x1FF0 /* reserved -- These bits are reserved and should be set to 0. */
#define TS_MORX_REARRANGEMENT_ACTION_VERB          0x000F /* verb -- The type of rearrangement specified. */

#define TS_MORX_CONTEXTUAL_FLAG_SET_MARK     0x8000 /* If set, make the current glyph the marked glyph. */
#define TS_MORX_CONTEXTUAL_FLAG_DONT_ADVANCE 0x4000 /* If set, don't advance to the next glyph before going to the new state. */
/* #define TS_MORX_CONTEXTUAL_FLAG_RESERVED     0x3FFF */ /* These bits are reserved and should be set to 0. */
#define TS_MORX_CONTEXTUAL_DONT_USE_INDEX    0xFFFF /* they have been renamed to markIndex and currentIndex. If no substitution is to be done, use the value -1. */

#define TS_MORX_INSERTION_FLAG_SET_MARK                0x8000 /* If set, mark the current glyph. */
#define TS_MORX_INSERTION_FLAG_DONT_ADVANCE            0x4000 /* If set, don't advance to the next glyph before going to the new state. */
/* #define TS_MORX_INSERTION_FLAG_CURRENT_IS_KASHIDA_LIKE 0x2000 */ /* If set, and the currentInsertList is nonzero, then the specified glyph list will be inserted as a kashida-like insertion, either before or after the current glyph (depending on the state of the currentInsertBefore flag). If clear, and the currentInsertList is nonzero, then the specified glyph list will be inserted as a split-vowel-like insertion, either before or after the current glyph (depending on the state of the currentInsertBefore flag). */
/* #define TS_MORX_INSERTION_FLAG_MARKED_IS_KASHIDA_LIKE  0x1000 */ /* If set, and the markedInsertList is nonzero, then the specified glyph list will be inserted as a kashida-like insertion, either before or after the marked glyph (depending on the state of the markedInsertBefore flag). If clear, and the markedInsertList is nonzero, then the specified glyph list will be inserted as a split-vowel-like insertion, either before or after the marked glyph (depending on the state of the markedInsertBefore flag). */
#define TS_MORX_INSERTION_FLAG_CURRENT_INSERT_BEFORE   0x0800 /* If set, specifies that insertions are to be made to the left of the current glyph. If clear, they're made to the right of the current glyph. */
#define TS_MORX_INSERTION_FLAG_MARKED_INSERT_BEFORE    0x0400 /* If set, specifies that insertions are to be made to the left of the marked glyph. If clear, they're made to the right of the marked glyph. */
#define TS_MORX_INSERTION_FLAG_CURRENT_INSERT_COUNT    0x03E0 /* This 5-bit field is treated as a count of the number of glyphs to insert at the current position. Since zero means no insertions, the largest number of insertions at any given current location is 31 glyphs. */
#define TS_MORX_INSERTION_FLAG_MARKED_INSERT_COUNT     0x001F /* This 5-bit field is treated as a count of the number of glyphs to insert at the marked position. Since zero means no insertions, the largest number of insertions at any given marked location is 31 glyphs. */
#define TS_MORX_INSERTION_DONT_USE_INDEX               0xFFFF /* what used to be the markInsertList and currentInsertList fields are now zero-based indices into the insertion glyph table. A value of -1 means no insert list is used. */

#define TS_MORX_DELETED_GLYPH 0xFFFF

#define TS_MORX_COMPONENT_STACK_DEPTH 16

/* using scratch memory in the shaperText object in order to reduce stack usage */
#define charA shaperText->scratch[0]
#define charC shaperText->scratch[0]
#define charB shaperText->scratch[1]
#define charD shaperText->scratch[1]

typedef struct TsAATInsertionEntry_
{
    TsUInt16 nextState;
    TsUInt16 flags;
    TsUInt16 markInsertion;
    TsUInt16 currentInsertion;
} TsAATInsertionEntry;

typedef struct TsAATContextualEntry_
{
    TsUInt16 nextState;
    TsUInt16 flags;
    TsUInt16 markSubstitution;
    TsUInt16 currentSubstitution;
} TsAATContextualEntry;

typedef struct TsAATRearrangementEntry_
{
    TsUInt16 nextState;
    TsUInt16 actions;
} TsAATRearrangementEntry;

typedef struct TsAATLigatureEntry_
{
    TsUInt16 nextStateIndex;
    TsUInt16 entryFlags;
    TsUInt16 ligActionIndex;
} TsAATLigatureEntry;


static TsResult
getInsertionEntry(void *morx, TsUInt16 mClass, TsUInt16 currentState, TsAATInsertionEntry *entry, TsInt32 offsetToTables)
{
    TsUInt8  *bytes;
    TsUInt32 nClasses;
    TsUInt32 offsetToStateArray;
    TsUInt32 offsetToEntryTable;
    TsInt32 indexIntoStateArray;
    TsInt32 indexIntoEntryTable;
    TsResult result = TS_OK;

    bytes = (TsUInt8 *)morx;

    nClasses               = AAT_UINT32(offsetToTables);
    offsetToStateArray     = AAT_UINT32(offsetToTables + 8); /* (2 * 4 ) */
    offsetToEntryTable     = AAT_UINT32(offsetToTables + 12); /* (3 * 4) */

    indexIntoStateArray = offsetToTables + offsetToStateArray + ((currentState * nClasses) << 1) + (mClass << 1);
    indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);

    indexIntoEntryTable = offsetToTables + offsetToEntryTable + (indexIntoEntryTable * 8);
    entry->nextState           = AAT_UINT16(indexIntoEntryTable);
    entry->flags               = AAT_UINT16(indexIntoEntryTable + 2); /* (1 * 2) */
    entry->currentInsertion    = AAT_UINT16(indexIntoEntryTable + 4); /* (2 * 2) */
    entry->markInsertion       = AAT_UINT16(indexIntoEntryTable + 6); /* (3 * 2) */

    return result;
}

static TsResult
applyPerGlyphLookup(void *morx, TS_CONST TsShaperText *shaperText, TsInt32 lookupIndex, TsInt32 textIndex, TsUInt32 offsetToTables, TsUInt32 tableLength)
{
    TsUInt8  *bytes;
    TsUInt32 offsetToPerGlyphHeader;
    TsUInt32 offsetToPerGlyphTable;
    TsUInt16 lookupFormat;
    TsUInt32 offsetToLookup;
    TsResult result = TS_OK;
    Ts_AAT_Lookup lookupFunc = NULL;
    TsUInt16 outputGlyph = TsGlyphID_NOP;
    TsUInt16 glyphIndex;

    if(lookupIndex == TS_MORX_CONTEXTUAL_DONT_USE_INDEX)
        return result;
    if(textIndex == -1)
        return result;

    glyphIndex = shaperText->textInfoArray[textIndex].glyphID;

    if(glyphIndex == TsGlyphID_NOP)
        return result;

    bytes = (TsUInt8 *)morx;
    offsetToPerGlyphHeader = AAT_UINT32(offsetToTables + 16); /* (4 * 4) */
    offsetToPerGlyphTable  = AAT_UINT32(offsetToTables + offsetToPerGlyphHeader + (lookupIndex * 4));

    offsetToLookup = offsetToTables + offsetToPerGlyphHeader + offsetToPerGlyphTable;

    lookupFormat  = AAT_UINT16(offsetToLookup);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    result = lookupFunc(morx, glyphIndex, offsetToLookup, tableLength - (offsetToLookup - offsetToTables), &outputGlyph);
    TS_CHECK_AAT_RESULT(result);

    if(outputGlyph != TsGlyphID_NOP)
    {
        if(outputGlyph == TS_MORX_DELETED_GLYPH)
        {
            outputGlyph = TsGlyphID_NOP;
        }
        shaperText->textInfoArray[textIndex].glyphID = outputGlyph;
    }

    return result;
}

static TsResult
applyAppend(void *morx, TsShaperText *shaperText, TsUInt16 insertionOffset, TsInt32 textIndex, TsBool isRTL, TsUInt32 offsetToTables, TsUInt32 count, TsInt32 *arrayGrowth)
{
    TsUInt8  *bytes;
    TsUInt32 offsetToInsertionGlyphTable;
    TsUInt32 offsetToInsertionGlyph;
    TsUInt16 insertionGlyph;
    TsResult result = TS_OK;
    TsUInt32 i, start, end, x = 0;
    TsInt8 indexIncrement;

    if((insertionOffset == TS_MORX_INSERTION_DONT_USE_INDEX) || (textIndex == -1))
        return result;

    bytes = (TsUInt8 *)morx;
    offsetToInsertionGlyphTable = AAT_UINT32(offsetToTables + 16); /* (4 * 4) */
    offsetToInsertionGlyph = offsetToTables + offsetToInsertionGlyphTable + (insertionOffset << 1);
    TS_CHECK_AAT_RESULT(result);

    result = TsShaperText_append(shaperText, textIndex, count);
    TS_CHECK_RESULT(result);

    if(isRTL)
    {
        start = count;
        end = 1;
        indexIncrement = -1;
    }
    else
    {
        start = 1;
        end = count;
        indexIncrement = 1;
    }
    for(i=start; i!= end + indexIncrement; i+= indexIncrement)
    {
        insertionGlyph  = AAT_UINT16(offsetToInsertionGlyph + x);
        TS_CHECK_AAT_RESULT(result);

        shaperText->textInfoArray[textIndex + i].glyphID = insertionGlyph;
        shaperText->textInfoArray[textIndex + i].character = TsUnicode_NOP;
        x += 2;
    }
    *arrayGrowth += count;
    return result;
}

static TsResult
applyInsertion(void *morx, TsShaperText *shaperText, TsUInt16 insertionOffset, TsInt32 textIndex, TsBool isRTL, TsUInt32 offsetToTables, TsUInt32 count, TsInt32 *arrayGrowth)
{
    TsUInt8  *bytes;
    TsUInt32 offsetToInsertionGlyphTable;
    TsUInt32 offsetToInsertionGlyph;
    TsUInt16 insertionGlyph;
    TsResult result = TS_OK;
    TsUInt32 i, start, end, x = 0;
    TsInt8 indexIncrement;

    if((insertionOffset == TS_MORX_INSERTION_DONT_USE_INDEX) || (textIndex == -1))
        return result;

    bytes = (TsUInt8 *)morx;
    offsetToInsertionGlyphTable = AAT_UINT32(offsetToTables + 16); /* (4 * 4) */
    offsetToInsertionGlyph = offsetToTables + offsetToInsertionGlyphTable + (insertionOffset << 1);
    TS_CHECK_AAT_RESULT(result);

    result = TsShaperText_insert(shaperText, textIndex, count);
    TS_CHECK_RESULT(result);

    if(isRTL)
    {
        start = count-1;
        end = 0;
        indexIncrement = -1;
    }
    else
    {
        start = 0;
        end = count-1;
        indexIncrement = 1;
    }
    for(i=start; i!= end + indexIncrement; i+= indexIncrement)
    {
        insertionGlyph  = AAT_UINT16(offsetToInsertionGlyph + x);
        TS_CHECK_AAT_RESULT(result);
        shaperText->textInfoArray[textIndex + i].glyphID = insertionGlyph;
        shaperText->textInfoArray[textIndex + i].character = TsUnicode_NOP;
        x += 2;
    }
    *arrayGrowth += count;
    return result;
}

static TsResult
applyLigatureActionTable(void *morx, TS_CONST TsShaperText *shaperText, TsInt32 offsetToTables, TS_CONST TsUInt32 *componentStack, TsInt32 *componentStackDepth, TsUInt16 ligActionIndex, TsInt32 indexIncrement)
{
    TsUInt8 *bytes;
    TsUInt32 offsetToLigActionTable;
    TsUInt32 ligAction;
    TsUInt32 offset;
    TsUInt32 mGlyph;
    TsUInt16 ligatureGlyph;
    TsBool endGlyph;
    TsUInt32 offsetToComponentTable;
    TsUInt32 offsetToLigatureTable;
    TsUInt32 componentIndex, maxComponentIndex;
    TsUInt32 ligatureIndex;
    TsInt32 depth, ligatureSize;
    TsResult result = TS_OK;
    TsUInt16 startFlag = TS_GRAPHEME_START;
    TsUInt16 endFlag = TS_GRAPHEME_END;

    bytes = (TsUInt8 *)morx;

    ligatureIndex = 0;
    offsetToLigActionTable  = AAT_UINT32(offsetToTables + 16); /* (4 * 4) */
    offsetToComponentTable  = AAT_UINT32(offsetToTables + 20); /* (5 * 4) */
    offsetToLigatureTable   = AAT_UINT32(offsetToTables + 24); /* (6 * 4) */
    TS_CHECK_AAT_RESULT(result);

    endGlyph = TRUE;
    depth = *componentStackDepth;
    ligatureSize = 0;
    maxComponentIndex = (offsetToLigatureTable - offsetToComponentTable)>>1;

    if(indexIncrement < 0)
    {
        startFlag = TS_GRAPHEME_END;
        endFlag = TS_GRAPHEME_START;
    }

    while(ligatureSize < TS_MORX_COMPONENT_STACK_DEPTH)
    {
        depth--;
        if (depth < 0)
        {
            depth = TS_MORX_COMPONENT_STACK_DEPTH - 1;
        }
        ligAction = AAT_UINT32(offsetToTables + offsetToLigActionTable + (ligActionIndex * 4));
        offset = ligAction & TS_MORX_LIGATURE_ACTION_OFFSET; /* A 30-bit value which is sign-extended to 32-bits and added to the glyph ID, resulting in an index into the component table. */
        if((offset & TS_MORX_LIGATURE_ACTION_OFFSET_SIGN_BIT) != 0)
        {
            /* sign extend the number */
            offset |= TS_MORX_LIGATURE_ACTION_OFFSET_SIGN_EXTEND;
        }
        mGlyph = shaperText->textInfoArray[componentStack[depth]].glyphID;
        shaperText->textInfoArray[componentStack[depth]].glyphID = TsGlyphID_NOP;
        shaperText->textInfoArray[componentStack[depth]].boundaryFlags &= ~(TS_GRAPHEME_START|TS_GRAPHEME_END);
        if(endGlyph)
        {
            shaperText->textInfoArray[componentStack[depth]].boundaryFlags |= endFlag;
            endGlyph = FALSE;
        }

        componentIndex = mGlyph + offset;
        if(componentIndex>=maxComponentIndex)
        {
            return TS_ERR_MORX_LIGATURE_NOT_DEFINED;
        }
        ligatureIndex += AAT_UINT16(offsetToTables + offsetToComponentTable + (componentIndex << 1));

        if((ligAction & TS_MORX_LIGATURE_ACTION_LAST) != 0)
        {
            /* This is the last action in the list. This also implies storage. */
            ligatureGlyph = AAT_UINT16(offsetToTables + offsetToLigatureTable + (ligatureIndex << 1));
            shaperText->textInfoArray[componentStack[depth]].glyphID = ligatureGlyph;
            shaperText->textInfoArray[componentStack[depth]].boundaryFlags |= startFlag;
            depth++;
            break; /* all done */
        }
        if((ligAction & TS_MORX_LIGATURE_ACTION_STORE) != 0)
        {
            /* Store the ligature at the current cumulated index in the ligature table in place of the marked (i.e. currently-popped) glyph. */
            /* TS_PRINTF_DEBUG(("    store\n"));*/
            TS_ASSERT(0); /* TODO */
        }

        TS_CHECK_AAT_RESULT(result);

        ligActionIndex++;
        ligatureSize++;
    }
    if (ligatureSize == TS_MORX_COMPONENT_STACK_DEPTH)
    {
        return TS_ERR_MORX_COMPONENT_STACK_OVERFLOW;
    }
    *componentStackDepth = depth;
    return result;
}

static void
moveCharacters_Ax_xA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charA = shaperText->textInfoArray[index1];
    for(index = index1; index != index2; index+=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index ].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index + indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }
    sourceIndex = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 ].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_xD_Dx(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charD = shaperText->textInfoArray[index2];
    for(index = index2; index != index1; index-=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index ].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index - indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = charD;
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_AxD_DxA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;

    TS_UNUSED_PARAMETER(indexIncrement);

    charA = shaperText->textInfoArray[index1];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1]  = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1].sourceIndex   = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABx_xAB(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];
    for(index = index1; index != (index2 - indexIncrement); index+=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index + (2 * indexIncrement)];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charA;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charB;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABx_xBA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];
    for(index = index1; index != (index2 - indexIncrement); index+=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index + (2 * indexIncrement)];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charB;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_xCD_CDx(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charC = shaperText->textInfoArray[index2 - indexIncrement];
    charD = shaperText->textInfoArray[index2    ];
    for(index = index2; index != (index1 + indexIncrement); index-=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index - (2 * indexIncrement)];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex    = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags  = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = charC;
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = charD;
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_xCD_DCx(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charC = shaperText->textInfoArray[index2 - indexIncrement];
    charD = shaperText->textInfoArray[index2    ];
    for(index = index2; index != (index1 + indexIncrement); index-=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index - (2 * indexIncrement)];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex    = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags  = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = charD;
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = charC;
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;
}
static void
moveCharacters_AxCD_CDxA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charC = shaperText->textInfoArray[index2 - indexIncrement];
    charD = shaperText->textInfoArray[index2    ];

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = shaperText->textInfoArray[index1];
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;

    for(index = (index2 - indexIncrement); index != (index1 + indexIncrement); index-=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index-indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = charC;
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = charD;
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_AxCD_DCxA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charC = shaperText->textInfoArray[index2 - indexIncrement];
    charD = shaperText->textInfoArray[index2    ];

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = shaperText->textInfoArray[index1];
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;

    for(index = (index2 - indexIncrement); index != (index1 + indexIncrement); index-=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index-indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = charD;
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = charC;
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABxD_DxAB(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;


    for(index = (index1 + indexIncrement); index != (index2-indexIncrement); index+=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index + indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charA;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charB;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;

}

static void
moveCharacters_ABxD_DxBA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */


    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;
    TsInt32 index;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;


    for(index = (index1 + indexIncrement); index != (index2-indexIncrement); index+=indexIncrement)
    {
        /* save source indices and boundary flags */
        sourceIndex = shaperText->textInfoArray[index].sourceIndex;
        boundaryFlags = shaperText->textInfoArray[index].boundaryFlags;

        /* move all data */
        shaperText->textInfoArray[index] = shaperText->textInfoArray[index + indexIncrement];

        /* restore source indices and boundary flags */
        shaperText->textInfoArray[index].sourceIndex = sourceIndex;
        shaperText->textInfoArray[index].boundaryFlags = boundaryFlags;
    }

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charB;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABxCD_CDxAB(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */


    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2 - indexIncrement];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charA;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charB;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABxCD_CDxBA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */


    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2 - indexIncrement];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charB;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABxCD_DCxAB(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */


    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = shaperText->textInfoArray[index2 - indexIncrement];
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charA;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charB;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}

static void
moveCharacters_ABxCD_DCxBA(TsShaperText *shaperText, TsInt32 index1, TsInt32 index2, TsInt32 indexIncrement)
{
    /* Note: this code is based on TsShaperText_swapCharacters() and the comments below come from that... need to determine if this is the best way to handle it. */

    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */


    TsIndex sourceIndex;
    TsUInt16 boundaryFlags;

    charA = shaperText->textInfoArray[index1    ];
    charB = shaperText->textInfoArray[index1 + indexIncrement];

    sourceIndex   = shaperText->textInfoArray[index1].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1].boundaryFlags;
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index1 + indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index1 + indexIncrement] = shaperText->textInfoArray[index2 - indexIncrement];
    shaperText->textInfoArray[index1 + indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index1 + indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2 - indexIncrement].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags;
    shaperText->textInfoArray[index2 - indexIncrement] = charB;
    shaperText->textInfoArray[index2 - indexIncrement].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2 - indexIncrement].boundaryFlags = boundaryFlags;

    sourceIndex   = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags = shaperText->textInfoArray[index2].boundaryFlags;
    shaperText->textInfoArray[index2] = charA;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags;
}
/* ********************************************************************** */

static TsResult
applySubtableTypeRearrangement(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, void *morx, TsUInt32 offsetToTables)
{
    TsInt32 textIndex;
    TsInt32 markFirstIndex;
    TsInt32 markLastIndex;
    TsUInt16 state;
    TsUInt16 mClass;
    TsUInt16 verb;
    TsAATRearrangementEntry entry;
    TsUInt32 offsetToClassTable, offset;
    TsUInt16 lookupFormat;
    TsUInt8  *bytes;
    TsResult result = TS_OK;

    TsUInt32 nClasses;
    TsUInt32 offsetToStateArray;
    TsUInt32 offsetToEntryTable;
    TsInt32 indexIntoStateArray;
    TsInt32 indexIntoEntryTable;
    TsUInt32 classTableLength;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */
    Ts_AAT_Lookup lookupFunc;
    TsUInt16 glyphIndex;

    bytes = (TsUInt8 *)morx;

    nClasses               = AAT_UINT32(offsetToTables);
    offsetToStateArray     = AAT_UINT32(offsetToTables + 8); /* (2 * 4) */
    offsetToEntryTable     = AAT_UINT32(offsetToTables + 12); /* (3 * 4) */

    offsetToClassTable     = AAT_UINT32(offsetToTables + 4); /* (1 * 4) */
    lookupFormat           = AAT_UINT16(offsetToTables + offsetToClassTable);
    TS_CHECK_AAT_RESULT(result);

    classTableLength = offsetToStateArray - offsetToClassTable;

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    offset  = offsetToTables + offsetToClassTable;
    state = 0;
    markFirstIndex = -1;
    markLastIndex = -1;

    textIndex = startIndex;
    while(textIndex != (endIndex + indexIncrement))
    {
        glyphIndex = shaperText->textInfoArray[textIndex].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(morx, glyphIndex, offset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }

        indexIntoStateArray = offsetToTables + offsetToStateArray + ((state * nClasses) << 1) + (mClass << 1);
        indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);
        indexIntoEntryTable = offsetToTables + offsetToEntryTable + (indexIntoEntryTable * 4);
        entry.nextState           = AAT_UINT16(indexIntoEntryTable);
        entry.actions             = AAT_UINT16(indexIntoEntryTable + 2); /* (1 * 2) */
        TS_CHECK_AAT_RESULT(result);

        state = entry.nextState;

        if((entry.actions & TS_MORX_REARRANGEMENT_ACTION_MARK_FIRST) != 0) /* markFirst -- If set, make the current glyph the first glyph to be rearranged. */
        {
            markFirstIndex = textIndex;
        }
        if((entry.actions & TS_MORX_REARRANGEMENT_ACTION_MARK_LAST) != 0) /* markLast -- If set, make the current glyph the last glyph to be rearranged. */
        {
            markLastIndex = textIndex;
        }
        if((entry.actions & TS_MORX_REARRANGEMENT_ACTION_RESERVED) != 0) /* reserved -- These bits are reserved and should be set to 0. */
        {
            TS_ASSERT(0);
        }

        verb = entry.actions & TS_MORX_REARRANGEMENT_ACTION_VERB; /* The type of rearrangement specified. */

        switch(verb)
        {
            case 0:  /*  no change */
                break;
            case 1:  /*    Ax => xA */
                moveCharacters_Ax_xA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 2:  /*    xD => Dx */
                moveCharacters_xD_Dx(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 3:  /*   AxD => DxA */
                moveCharacters_AxD_DxA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 4:  /*   ABx => xAB */
                moveCharacters_ABx_xAB(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 5:  /*   ABx => xBA */
                moveCharacters_ABx_xBA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 6:  /*   xCD => CDx */
                moveCharacters_xCD_CDx(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 7:  /*   xCD => DCx */
                moveCharacters_xCD_DCx(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 8:  /*  AxCD => CDxA */
                moveCharacters_AxCD_CDxA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 9:  /*  AxCD => DCxA */
                moveCharacters_AxCD_DCxA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 10: /*  ABxD => DxAB */
                moveCharacters_ABxD_DxAB(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 11: /*  ABxD => DxBA */
                moveCharacters_ABxD_DxBA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 12: /* ABxCD => CDxAB */
                moveCharacters_ABxCD_CDxAB(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 13: /* ABxCD => CDxBA */
                moveCharacters_ABxCD_CDxBA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 14: /* ABxCD => DCxAB */
                moveCharacters_ABxCD_DCxAB(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            case 15: /* ABxCD => DCxBA */
                moveCharacters_ABxCD_DCxBA(shaperText, markFirstIndex, markLastIndex, indexIncrement);
                break;
            default:
                return TS_ERR_MORX_INVALID_REARRANGEMENT_VERB; /* should not be possible to get here */
        }

        if((entry.actions & TS_MORX_REARRANGEMENT_ACTION_DONT_ADVANCE) == 0) /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        {
            if ((textIndex != endIndex) || (endofText))
            {
                textIndex += indexIncrement;
            }
            else
            {
                endofText = TRUE;
            }
        }
    }

    return result;
}

static TsResult
applySubtableTypeContextual(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, void *morx, TsUInt32 offsetToTables, TsUInt32 tableLength)
{
    TsUInt16 state;
    TsInt32 markIndex;
    TsInt32 index;
    TsUInt16 mClass;
    TsAATContextualEntry entry;
    TsUInt8 *bytes;
    TsResult result = TS_OK;

    TsUInt32 offsetToClassTable, offset;
    TsUInt16 lookupFormat;
    TsUInt32 nClasses;
    TsUInt32 offsetToStateArray;
    TsUInt32 offsetToEntryTable;
    TsInt32 indexIntoStateArray;
    TsInt32 indexIntoEntryTable;
    TsUInt32 classTableLength;
    Ts_AAT_Lookup lookupFunc;
    TsUInt16 glyphIndex;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */

    bytes = (TsUInt8 *)morx;

    nClasses               = AAT_UINT32(offsetToTables);
    offsetToStateArray     = AAT_UINT32(offsetToTables + 8);/* (2 * 4) */
    offsetToEntryTable     = AAT_UINT32(offsetToTables + 12);/* (3 * 4) */

    offsetToClassTable     = AAT_UINT32(offsetToTables + 4);/* (1 * 4) */
    classTableLength       = offsetToStateArray - offsetToClassTable;

    lookupFormat  = AAT_UINT16(offsetToTables + offsetToClassTable);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    offset = offsetToTables + offsetToClassTable;

    state = 0;
    markIndex = -1;
    index = startIndex;
    while(index != (endIndex + indexIncrement))
    {
        glyphIndex = shaperText->textInfoArray[index].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(morx, glyphIndex, offset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }

        indexIntoStateArray = offsetToTables + offsetToStateArray + ((state * nClasses) << 1) + (mClass << 1);
        indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);
        indexIntoEntryTable = offsetToTables + offsetToEntryTable + (indexIntoEntryTable * 8);
        entry.nextState           = AAT_UINT16(indexIntoEntryTable);
        entry.flags               = AAT_UINT16(indexIntoEntryTable + 2); /* (1 * 2) */
        entry.markSubstitution    = AAT_UINT16(indexIntoEntryTable + 4); /* (2 * 2) */
        entry.currentSubstitution = AAT_UINT16(indexIntoEntryTable + 6); /* (3 * 2) */
        TS_CHECK_AAT_RESULT(result);

        state = entry.nextState;

        if((entry.markSubstitution != TS_MORX_CONTEXTUAL_DONT_USE_INDEX) && (markIndex != -1))
        {
            result = applyPerGlyphLookup(morx, shaperText, entry.markSubstitution, markIndex, offsetToTables, tableLength);
            TS_CHECK_RESULT(result);
        }
        if(entry.currentSubstitution != TS_MORX_CONTEXTUAL_DONT_USE_INDEX)
        {
            result = applyPerGlyphLookup(morx, shaperText, entry.currentSubstitution, index, offsetToTables, tableLength);
            TS_CHECK_RESULT(result);
        }
        if((entry.flags & TS_MORX_CONTEXTUAL_FLAG_SET_MARK) != 0)
        {
            markIndex = index;
        }

        if ((entry.flags & TS_MORX_CONTEXTUAL_FLAG_DONT_ADVANCE) == 0) /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        {
            if ((index != endIndex) || (endofText))
            {
                index += indexIncrement;
            }
            else
            {
                endofText = TRUE;
            }
        }
    }
    return result;
}

static TsResult
applySubtableTypeLigature(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, void *morx, TsUInt32 offsetToTables)
{
    TsUInt16 state;
    TsInt32 index;
    TsUInt16 mClass;
    TsAATLigatureEntry entry;
    TsUInt32 *componentStack = shaperText->scratch1; /* using scratch memory in the shaperText object in order to reduce stack usage */
    TsInt32 componentStackDepth;
    TsUInt8 *bytes;
    TsResult result = TS_OK;

    TsUInt32 offsetToClassTable, offset;
    TsUInt16 lookupFormat;

    TsUInt32 nClasses;
    TsUInt32 offsetToStateArray;
    TsUInt32 offsetToEntryTable;
    TsInt32 indexIntoStateArray;
    TsInt32 indexIntoEntryTable;
    TsUInt32 classTableLength;
    Ts_AAT_Lookup lookupFunc;
    TsUInt16 glyphIndex;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */

    bytes = (TsUInt8 *)morx;

    componentStackDepth = 0;
    state = 0;
    index = startIndex;

    TS_MEMSET(componentStack,0,(TS_MORX_COMPONENT_STACK_DEPTH*sizeof(TsUInt32)));

    offsetToClassTable     = AAT_UINT32(offsetToTables + 4); /* (1 * 4) */
    lookupFormat           = AAT_UINT16(offsetToTables + offsetToClassTable);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    offset = offsetToTables + offsetToClassTable;

    nClasses               = AAT_UINT32(offsetToTables);
    offsetToStateArray     = AAT_UINT32(offsetToTables + 8); /* (2 * 4) */
    offsetToEntryTable     = AAT_UINT32(offsetToTables + 12); /* (3 * 4) */
    classTableLength       = offsetToStateArray - offsetToClassTable;
    TS_CHECK_AAT_RESULT(result);

    while(index != (endIndex + indexIncrement))
    {
        glyphIndex = shaperText->textInfoArray[index].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(morx, glyphIndex, offset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }

        indexIntoStateArray = offsetToTables + offsetToStateArray + ((state * nClasses) << 1) + (mClass << 1);
        indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);
        indexIntoEntryTable = offsetToTables + offsetToEntryTable + (indexIntoEntryTable * 6);
        entry.nextStateIndex = AAT_UINT16(indexIntoEntryTable);
        entry.entryFlags     = AAT_UINT16(indexIntoEntryTable + 2); /* (1 * 2) */
        TS_CHECK_AAT_RESULT(result);
        /* moved entry.ligActionIndex further down, only unpack it if needed */

        if((entry.entryFlags & TS_MORX_LIGATURE_FLAG_SET_COMPONENT) != 0)
        {
            /* Push this glyph onto the component stack for eventual processing. */
            if(componentStackDepth == TS_MORX_COMPONENT_STACK_DEPTH)
                componentStackDepth = 0;
            componentStack[componentStackDepth] = index;
            componentStackDepth += 1;
        }
        if((entry.entryFlags & TS_MORX_LIGATURE_FLAG_PERFORM_ACTION) != 0)
        {
            entry.ligActionIndex = AAT_UINT16(indexIntoEntryTable + 4); /* (2 * 2) */

            /* use the ligActionIndex to process a ligature group. Note this flag is new; it was not present in the old-style 'mort' table's ligature subtable */
            result = applyLigatureActionTable(morx, shaperText, offsetToTables, componentStack, &componentStackDepth, entry.ligActionIndex, indexIncrement);
            TS_CHECK_RESULT(result);
        }
        state = entry.nextStateIndex;

        if ((entry.entryFlags & TS_MORX_LIGATURE_FLAG_DONT_ADVANCE) == 0) /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        {
            if ((index != endIndex) || (endofText))
            {
                index+=indexIncrement;
            }
            else
            {
                endofText = TRUE;
            }
        }
    }
    return result;
}

static TsResult
applySubtableTypeNoncontextual(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, void *morx, TsUInt32 offsetToTables, TsUInt32 tableLength)
{
    TsUInt16 lookupFormat;
    TsUInt8 *bytes;
    TsResult result = TS_OK;
    Ts_AAT_Lookup lookupFunc = NULL;
    TsUInt16 outputGlyph;
    TsUInt16 glyphIndex;
    TsInt32 textIndex;

    bytes = (TsUInt8 *)morx;

    lookupFormat  = AAT_UINT16(offsetToTables);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    for(textIndex = startIndex; textIndex != (endIndex + indexIncrement); textIndex += indexIncrement)
    {
        glyphIndex = shaperText->textInfoArray[textIndex].glyphID;

        if(glyphIndex != TsGlyphID_NOP)
        {
            outputGlyph = TsGlyphID_NOP;
            result = lookupFunc(morx, glyphIndex, offsetToTables, tableLength, &outputGlyph);
            TS_CHECK_AAT_RESULT(result);

            if(outputGlyph != TsGlyphID_NOP)
            {
                if(outputGlyph == TS_MORX_DELETED_GLYPH)
                {
                    outputGlyph = TsGlyphID_NOP;
                }
                shaperText->textInfoArray[textIndex].glyphID = outputGlyph;
            }
        }
    }

    return result;
}

static TsResult
applySubtableTypeInsertion(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, void *morx, TsUInt32 offsetToTables, TsInt32 *arrayGrowth)
{
    TsUInt16 mClass;
    TsAATInsertionEntry entry;
    TsUInt16 state;
    TsInt32 index, tempArrayGrowth;
    TsInt32 markIndex;
    TsUInt32 markinsCnt;            /* Number of insertions at the marked glyph */
    TsUInt32 markInsCntToBeAdded;   /* Total number of insertions at the marked glyph, due to don't advance */
    TsUInt32 currInsCnt;            /* Number of insertions at the current glyph */
    TsUInt32 currInsCntToBeAdded;   /* Total number of insertions at the current glyph, due to don't advance */
    TsResult result = TS_OK;

    TsUInt32 offsetToClassTable,offset;
    TsUInt32 classTableLength;
    TsUInt16 lookupFormat;
    TsUInt8 *bytes;
    Ts_AAT_Lookup lookupFunc;
    TsUInt16 glyphIndex;
    TsUInt8 bidiLevel;
    TsBool isRTL;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */

    bytes = (TsUInt8 *)morx;
    offsetToClassTable  = AAT_UINT32(offsetToTables + 4);/*(1 * 4)*/
    classTableLength    = AAT_UINT32(offsetToTables + 8) - offsetToClassTable;
    lookupFormat        = AAT_UINT16(offsetToTables + offsetToClassTable);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    offset = offsetToTables + offsetToClassTable;

    state = 0;
    markIndex = -1;
    currInsCntToBeAdded = 0;
    markInsCntToBeAdded = 0;
    index = startIndex;

    tempArrayGrowth = 0;

    bidiLevel = shaperText->textInfoArray[index].bidiLevel;
    isRTL = TS_IS_ODD(bidiLevel);

    while(index != (endIndex + indexIncrement))
    {
        glyphIndex = shaperText->textInfoArray[index].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(morx, glyphIndex, offset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }

        result = getInsertionEntry(morx, mClass, state, &entry, offsetToTables);
        TS_CHECK_RESULT(result);

        state = entry.nextState;
        if((entry.flags & TS_MORX_INSERTION_FLAG_SET_MARK) != 0)
        {
            markIndex = index;
        }

        /* for current AAT implementation we are considering kashida like and split vowel insertion same*/
        /* ToDo: use TS_MORX_INSERTION_FLAG_CURRENT_IS_KASHIDA_LIKE */
        /* ToDo: use TS_MORX_INSERTION_FLAG_MARKED_IS_KASHIDA_LIKE  */

        markinsCnt = entry.flags & TS_MORX_INSERTION_FLAG_MARKED_INSERT_COUNT;
        currInsCnt = (entry.flags & TS_MORX_INSERTION_FLAG_CURRENT_INSERT_COUNT)>>5;

        if(indexIncrement > 0)
        {
            /* if the text direction is RTL then we need to reverse the meaning of TS_MORX_INSERTION_FLAG_CURRENT_INSERT_BEFORE flag 
             * i.e. if the flag is set and the text direction is RTL then the glyphs will be appended otherwise inserted.
            */
            if((TsByte)((entry.flags & TS_MORX_INSERTION_FLAG_CURRENT_INSERT_BEFORE) != 0) == (TsByte)(!isRTL))
            {
                result = applyInsertion( morx, shaperText, entry.currentInsertion, index, isRTL, offsetToTables, currInsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);
                index+= currInsCnt;
                endIndex += currInsCnt;
                if(markIndex == index)
                {
                    markIndex += currInsCnt;
                }
            }
            else
            {
                result = applyAppend( morx, shaperText, entry.currentInsertion, index, isRTL, offsetToTables, currInsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);
                currInsCntToBeAdded += currInsCnt;
            }

            if((TsByte)((entry.flags & TS_MORX_INSERTION_FLAG_MARKED_INSERT_BEFORE) != 0) == (TsByte)(!isRTL))
            {
                result = applyInsertion( morx, shaperText, entry.markInsertion, markIndex, isRTL, offsetToTables, markinsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);
                index+= markinsCnt;
                endIndex += markinsCnt;
                markIndex += markinsCnt;
            }
            else
            {
                result = applyAppend( morx, shaperText, entry.markInsertion, markIndex, isRTL, offsetToTables, markinsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);

                if(markIndex != index)
                {
                    index += markinsCnt;
                    endIndex += markinsCnt;
                }
                else
                {
                    markInsCntToBeAdded += markinsCnt;
                }
            }
        }
        else
        {
            /* if the text direction is RTL then we need to reverse the meaning of TS_MORX_INSERTION_FLAG_CURRENT_INSERT_BEFORE flag 
             * i.e. if the flag is set and the text direction is RTL then the glyphs will be appended otherwise inserted.
            */
            if((TsByte)((entry.flags & TS_MORX_INSERTION_FLAG_CURRENT_INSERT_BEFORE) != 0) == (TsByte)(!isRTL))
            {
                result = applyInsertion( morx, shaperText, entry.currentInsertion, index, isRTL, offsetToTables, currInsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);

                index+= currInsCnt;
                currInsCntToBeAdded += currInsCnt;
                markIndex += currInsCnt;
            }
            else
            {
                result = applyAppend( morx, shaperText, entry.currentInsertion, index, isRTL, offsetToTables, currInsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);

                if(markIndex != index)
                {
                    markIndex += currInsCnt;
                }
            }

            if((TsByte)((entry.flags & TS_MORX_INSERTION_FLAG_MARKED_INSERT_BEFORE) != 0) == (TsByte)(!isRTL))
            {
                result = applyInsertion( morx, shaperText, entry.markInsertion, markIndex, isRTL, offsetToTables, markinsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);
                if(markIndex == index)
                {
                    /* we are going in reverse direction and if current and mark are at same place,
                    * we need to update the current position */
                    index += markinsCnt;
                    markInsCntToBeAdded += markinsCnt;
                }
                markIndex += markinsCnt;
            }
            else
            {
                result = applyAppend( morx, shaperText, entry.markInsertion, markIndex, isRTL, offsetToTables, markinsCnt, &tempArrayGrowth);
                TS_CHECK_RESULT(result);
                /* if we are going in reverse direction then we do not need to take care of glyphs appended
                 * the position will always be correct */
            }
        }


        /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        if ((entry.flags & TS_MORX_INSERTION_FLAG_DONT_ADVANCE) == 0)
        {
            if ((index != endIndex) || (endofText))
            {
                index+= ((markInsCntToBeAdded + currInsCntToBeAdded + 1) * indexIncrement);
                if(indexIncrement > 0)
                {
                    endIndex += (markInsCntToBeAdded + currInsCntToBeAdded);
                }

                currInsCntToBeAdded = 0;
                markInsCntToBeAdded = 0;

                if(endofText)
                {
                    *arrayGrowth += tempArrayGrowth;
                    break;
                }
            }
            else
            {
                endofText = TRUE;
                if(indexIncrement < 0)
                {
                    index+= (markInsCntToBeAdded + currInsCntToBeAdded);
                }
            }
        }

        *arrayGrowth += tempArrayGrowth;
        tempArrayGrowth = 0;
    }

    return result;
}

/* ********************************************************************** */

TsResult
morxShape(TsShaper *shaper, TsShaperText *shaperText, TsInt32 startIndex,
      TsInt32 endIndex, TsInt32 *arrayGrowth, void *morx)
{
    TsResult result = TS_OK;
    /* TsUInt32 featureIndex; */
    TsUInt8  *bytes;
    TsUInt32 offset;
    TsUInt32 offsetOfSubtables;
    TsUInt32 version;
    TsUInt32 nChains;
    TsUInt32 defaultFlags;
    TsUInt32 flags;
    TsUInt32 chainLength;
    TsUInt32 nFeatureEntries;
    TsUInt32 nSubtables;
    /* TsUInt16 featureType; */
    /* TsUInt16 featureSetting; */
    /* TsUInt32 enableFlags; */
    /* TsUInt32 disableFlags; */

    TsUInt32 length;
    TsUInt32 coverage;
    TsUInt32 subtableType;
    TsUInt32 subFeatureFlags;
    TsUInt32 offsetToTables;
    TsUInt32 subtableIndex;
    TsUInt32 subtableOffset;
    TsInt32 revStartIndex;
    TsInt32 revEndIndex;
    TsInt32 indexIncrement;
    TsUInt8 bidiLevel;
    TsUInt32 isSubtableReversed;

    TS_UNUSED_PARAMETER(shaper);

    /* TS_PRINTF_DEBUG(("in morxShapeRun\n")); */

    TS_ASSERT(endIndex >= startIndex);
    *arrayGrowth = 0;

    bytes = (TsUInt8 *)morx;
    offset = 0;

    chainLength = ((TsUInt32)bytes[12] << 24) | (bytes[13] << 16) | (bytes[14] << 8) | (bytes[15]);

    SET_AAT_RANGE(0, chainLength)

    version = AAT_UINT32(offset);
    if((version < 0x00020000) || (version > 0x00030000))
    {
        return TS_ERR_MORX_UNSUPPORTED_VERSION;
    }

    offset += 4;

    nChains = AAT_UINT32(offset);
    if(nChains != 1)
    {
        return TS_ERR_MORX_INVALID_CHAINS;
    }

    offset += 4;

    defaultFlags = AAT_UINT32(offset);
    offset += 4;

    /* chainLength */
    offset += 4;

    nFeatureEntries = AAT_UINT32(offset);
    offset += 4;

    nSubtables = AAT_UINT32(offset);
    offset += 4;

    offsetOfSubtables = offset + (nFeatureEntries * 12);

    flags = defaultFlags;

    /* Since we are not supporting feature control for now, so commenting out the below code */
#if 0
    for(featureIndex = 0; featureIndex < nFeatureEntries; featureIndex++)
    {
        featureType    = AAT_UINT16(offset);
        offset += 2;
        /* featureSetting = AAT_UINT16(offset); */
        offset += 2;
        enableFlags    = AAT_UINT32(offset);
        offset += 4;
        disableFlags   = AAT_UINT32(offset);
        offset += 4;

        if(!((featureIndex < (nFeatureEntries - 1)) || ((disableFlags == 0) && (enableFlags == 0))))
        {
            return TS_ERR_AAT_CORRUPT_FONT;
        }

        /* TS_PRINTF_DEBUG(("featureType: %d\n", featureType)); */
        if((featureType == TS_FEATURE_CHARACTER_ALTERNATIVES_TYPE) || /* skip all glyph variants */
           (featureType == TS_FEATURE_ALL_TYPOGRAPHIC_FEATURES_TYPE) ||
           (featureType == TS_FEATURE_NUMBER_CASE_TYPE))
            continue;
        flags &= disableFlags;
        flags |= enableFlags;
        /* TS_PRINTF_DEBUG(("feature #%3d, flags: %08lx\n", featureIndex, flags)); */
    }
    flags = defaultFlags;
#endif

    subtableIndex = 0;
    subtableOffset = offsetOfSubtables;

    /* the following code excludes CR, LF, and CR + LF from shaping */
    if((shaperText->textInfoArray[endIndex].character == TS_CHAR_LF) && ((shaperText->textInfoArray[endIndex].boundaryFlags & TS_GRAPHEME_START) == 0))
    {
        endIndex -= 2; /* if the LF is not a grapheme start, it must be in a CR + LF pair, so consume both */
    }
    else if((shaperText->textInfoArray[endIndex].character == TS_CHAR_CR) || (shaperText->textInfoArray[endIndex].character == TS_CHAR_LF))
    {
        endIndex -= 1; /* isolated CR or LF, consume it */
    }

    /* check if there's anything left on the line to process */
    if (startIndex > endIndex)
    {
        return result;
    }

    while(subtableIndex < nSubtables)
    {
        SET_AAT_RANGE(0, chainLength)
        length          = AAT_UINT32(subtableOffset);
        SET_AAT_RANGE(subtableOffset, length)

        coverage        = AAT_UINT32(subtableOffset + 4); /* coverage and subtable type */
        if((coverage & TS_MORX_COVERAGE_FLAG_RESERVED) != 0)
        {
            return TS_ERR_AAT_CORRUPT_FONT;
        }

        isSubtableReversed = coverage & TS_MORX_COVERAGE_FLAG_REVERSED;
        bidiLevel = shaperText->textInfoArray[startIndex].bidiLevel;

        if((TsByte)(TS_IS_ODD(bidiLevel)) == (TsByte)(isSubtableReversed != 0))
        {
            /* text direction and table direction match, so use logical order */
            revStartIndex = startIndex;
            revEndIndex = endIndex + *arrayGrowth;
            indexIncrement = 1;
        }
        else
        {
            /* text direction and table direction do not match, so reverse order */
            revStartIndex = endIndex +  *arrayGrowth;
            revEndIndex = startIndex;
            indexIncrement = -1;
        }


        subtableType = coverage & TS_MORX_COVERAGE_FLAG_SUBTABLE_TYPE;
        subFeatureFlags = AAT_UINT32(subtableOffset + 8);
        offsetToTables = subtableOffset + 12;
        TS_CHECK_AAT_RESULT(result);

        if((subFeatureFlags & flags) != 0)
        {
            /* if((featureIndex == 24) && (subtableIndex == 24))
                TS_PRINTF_DEBUG(("got here\n")); */

            switch(subtableType)
            {
                case TS_MORX_SUBTABLE_TYPE_REARRANGEMENT:
                    result = applySubtableTypeRearrangement(shaperText, revStartIndex, revEndIndex, indexIncrement, morx, offsetToTables);
                    TS_CHECK_RESULT(result);
                    *arrayGrowth += 0; /* applySubtableTypeRearrangement returns 0 value in success condition*/
                    break;
                case TS_MORX_SUBTABLE_TYPE_CONTEXTUAL:
                    result = applySubtableTypeContextual(shaperText, revStartIndex, revEndIndex, indexIncrement, morx, offsetToTables, length - 12);
                    TS_CHECK_RESULT(result);
                    *arrayGrowth += 0; /* applySubtableTypeContextual returns 0 value in success condition*/
                    break;
                case TS_MORX_SUBTABLE_TYPE_LIGATURE:
                    result = applySubtableTypeLigature(shaperText, revStartIndex, revEndIndex, indexIncrement, morx, offsetToTables);
                    TS_CHECK_RESULT(result);
                    *arrayGrowth += 0; /* applySubtableTypeLigature returns 0 value in success condition*/
                    break;
                case TS_MORX_SUBTABLE_TYPE_NONCONTEXTUAL:
                    result = applySubtableTypeNoncontextual(shaperText, revStartIndex, revEndIndex, indexIncrement, morx, offsetToTables, length - 12);
                    TS_CHECK_RESULT(result);
                    *arrayGrowth += 0; /* applySubtableTypeNoncontextual returns 0 value in success condition*/
                    break;
                case TS_MORX_SUBTABLE_TYPE_INSERTION:
                    result = applySubtableTypeInsertion(shaperText, revStartIndex, revEndIndex, indexIncrement, morx, offsetToTables, arrayGrowth);
                    TS_CHECK_RESULT(result);
                    break;
                default:
                    return TS_ERR_AAT_CORRUPT_FONT;
            }
            /*
            {
                TsInt32 tempIndex;

                TS_PRINTF_DEBUG(("applied feature %3lu, subtable %3lu: ", featureIndex, subtableIndex));
                for(tempIndex = startIndex; tempIndex <= endIndex; tempIndex++)
                {
                    if(shaperText->textInfoArray[tempIndex].glyphID == TsGlyphID_NOP)
                    {
                        TS_PRINTF_DEBUG(("NOP "));
                    }
                    else
                    {
                        TS_PRINTF_DEBUG(("%3d ", shaperText->textInfoArray[tempIndex].glyphID));
                    }
                }
                TS_PRINTF_DEBUG(("\n"));
            }
            */
        }
        subtableOffset += length;
        subtableIndex += 1;
    }

    return result;
}

#endif /* TS_NO_MORX */

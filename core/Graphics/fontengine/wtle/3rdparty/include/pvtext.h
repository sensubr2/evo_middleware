/*****************************************************************************
 *
 *  pvtext.h  - Defines private interface for TsText class.
 *
 *  Copyright (C) 2002-2005, 2008, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVTEXT_H
#define PVTEXT_H

#include "tstypes.h"
#include "tsdynarr.h"
#include "tsstring.h"
#ifdef TS_USE_EXTERNAL_USERDATA
#include "tseudata.h"
#endif
#include "tsfallbacklist.h"

TS_BEGIN_HEADER


typedef struct TsObject_
{
    TsObjectInitFunc init;
    TsObjectCopyFunc copy;
    TsObjectCompareFunc compare;
    TsObjectDoneFunc done;
} TsObject;



/*****************************************************************************
 *
 *  The text object virtual function table.
 *
 *  Description:
 *      This structure provides the "virtual function" pointers that are
 *      necessary for the "abstract class" TsText. This structure must be
 *      properly initialized and passed the TsText constructor
 *      via TsText_newex.
 *
 *  <GROUP tstext-general>
 */
typedef struct TsTextFuncs_
{
    void (*deleteIt)(void *data);

    TsUInt32 (*getChar)(void *data, TsInt32 index);
    TsResult (*getString)(void *data, void **buf, TsInt32 *nUnits, TsEncoding *encoding, TsInt32 *length, TsUInt32 *properties);
    TsInt32  (*getLength)(void *data);
    void * (*getAttrib)(void *data,  TsTag attribTag, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib);
    TsResult (*setAttrib)(void *data, TsTag tag, TsSize size, TsObject *obj, TS_CONST void *value, TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib);
    TsUInt32 (*getProperties)(void *data);
    TsInt32  (*getParagraphCount)(void *data);
    TsResult (*getParagraphRange)(void *data, TsInt32 paragraph, TsInt32 *startIndex, TsInt32 *endIndex);
    TsInt32  (*getParagraph)(void *data, TsInt32 index);
} TsTextFuncs;


/* Attribute tags */
#define TS_ATTRIB_FONTSTYLE              1
#define TS_ATTRIB_TEXT_COLOR             2
#define TS_ATTRIB_EDGE_COLOR             3
#define TS_ATTRIB_ALIGNMENT              4
#define TS_ATTRIB_BIDI_OVERRIDE          5
#define TS_ATTRIB_CHAR_SPACING           6
#define TS_ATTRIB_INDENT                 7
#define TS_ATTRIB_LANGUAGE               8
#define TS_ATTRIB_LINE_SPACING           9
#define TS_ATTRIB_LINE_SPACING_AMOUNT   10
#define TS_ATTRIB_LEFT_INDENT           11
#define TS_ATTRIB_RIGHT_INDENT          12
#define TS_ATTRIB_OVERLINE              13
#define TS_ATTRIB_OVERLINE_COLOR        14
#define TS_ATTRIB_SHADOW_COLOR          15
#define TS_ATTRIB_SPACE_AFTER           16
#define TS_ATTRIB_SPACE_BEFORE          17
#define TS_ATTRIB_STRIKEOUT             18
#define TS_ATTRIB_STRIKEOUT_COLOR       19
#define TS_ATTRIB_TEXT_DIRECTION        20
#define TS_ATTRIB_UNDERLINE             21
#define TS_ATTRIB_UNDERLINE_COLOR       22
#define TS_ATTRIB_WORD_SPACING          23
#define TS_ATTRIB_JUSTIFICATION         24
#define TS_ATTRIB_LINE_PADDING_AFTER    25
#define TS_ATTRIB_LINE_PADDING_BEFORE   26
#define TS_ATTRIB_BACKGROUND_COLOR      27
#define TS_ATTRIB_CHAR_SUBSTITUTION     28
#define TS_ATTRIB_EXPLICIT_BASELINE     29
#define TS_ATTRIB_SUPPRESS_SUBSTITUTION 30
#define TS_ATTRIB_INTERNAL_FONTSTYLE    31

/* Attribute default values */
#define TS_DEFAULT_ALIGNMENT            TS_ALIGN_DYNAMIC
#define TS_DEFAULT_BIDI_OVERRIDE        TS_NEUTRAL_DIRECTION
#define TS_DEFAULT_CHAR_SPACING         0
#define TS_DEFAULT_EDGE_COLOR           TS_COLOR_BLACK
#define TS_DEFAULT_INDENT               0
#define TS_DEFAULT_LANGUAGE             0
#define TS_DEFAULT_LINE_SPACING         TS_SINGLE_LINE
#define TS_DEFAULT_LINE_SPACING_AMOUNT  0
#define TS_DEFAULT_LEFT_INDENT          0
#define TS_DEFAULT_RIGHT_INDENT         0
#define TS_DEFAULT_OVERLINE             TS_LINE_NONE
#define TS_DEFAULT_OVERLINE_COLOR       TS_COLOR_BLACK
#define TS_DEFAULT_SHADOW_COLOR         TS_COLOR_BLACK
#define TS_DEFAULT_SPACE_AFTER          0
#define TS_DEFAULT_SPACE_BEFORE         0
#define TS_DEFAULT_STRIKEOUT            TS_LINE_NONE
#define TS_DEFAULT_STRIKEOUT_COLOR      TS_COLOR_BLACK
#define TS_DEFAULT_TEXT_COLOR           TS_COLOR_BLACK
#define TS_DEFAULT_TEXT_DIRECTION       TS_NEUTRAL_DIRECTION
#define TS_DEFAULT_UNDERLINE            TS_LINE_NONE
#define TS_DEFAULT_UNDERLINE_COLOR      TS_COLOR_BLACK
#define TS_DEFAULT_WORD_SPACING         0
#define TS_DEFAULT_JUSTIFICATION        FALSE
#define TS_DEFAULT_LINE_PADDING_AFTER   0
#define TS_DEFAULT_LINE_PADDING_BEFORE  0
#define TS_DEFAULT_BACKGROUND_COLOR     TS_COLOR_TRANSPARENT
#define TS_DEFAULT_CHAR_SUBSTITUTION_IMAGE_ID  0
#define TS_DEFAULT_CHAR_SUBSTITUTION_OUTPUT_CHAR 0
#define TS_DEFAULT_EXPLICIT_BASELINE    0
#define TS_DEFAULT_SUPPRESS_SUBSTITUTION FALSE

/* Control flags */
#define TS_USE_TEXT_ATTRIBS_FOR_UNDERLINE   (0x00000001)    /* If TRUE then use text attribute, else get underline attribute from TsFontStyle */
#define TS_USE_TEXT_ATTRIBS_FOR_STRIKEOUT   (0x00000002)    /* If TRUE then use text attribute, else get strikeout attribute from TsFontStyle */
#define TS_USE_TEXT_ATTRIBS_FOR_OVERLINE    (0x00000004)    /* If TRUE then use text attribute, else get overline attribute from TsFontStyle */
#define TS_IS_LINE_SPACING_PARA_ATTRIB      (0x00000008)    /* If TRUE then line spacing attribs are treated as paragraph attrib */
                                                            /* If FALSE line spacing attribs are treated as character attribs */
#define TS_LINE_SPACING_ATTRIBS_CHANGED     (0x00000010)    /* TRUE if any of the line spacing attributes have been modified */
          /* which prevents switching the line spacing attribute mode */

/* Union to determine the maximum size needed to store any attribute */
typedef union  TsAttribValue_
{
    TsAlignType         alignType;
    TsBool              boolVal;
    TsColor             color;
    TsFixed             fixed;
    TsLineSpacing       lineSpacing;
    TsLineStyle         lineStyle;
    TsTag               tag;
    TsTextDirection     textDirection;
    TsUInt32            uintVal;
    TsFontStyle         *fontStyle;
    TsCharSubstitution  charSubstitution;
} TsAttribValue;


struct TsText_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsRefCount refCount;
    TsRefCount observerCount;
    TsUInt32 controlFlags;              /* bit field with bit set if control condition is TRUE */
    TsUInt32 properties;                /* properties derived from setting text attributes */
    TsMemMgr *memMgr;                   /* memory manager object, or NULL */

    TsDynamicArray observers;           /* <TsObserverInfo> */

    TS_CONST TsTextFuncs *funcs;           /* pointer to functions that implement this text object */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsTextFuncs funcTable;              /* function pointer table */
#endif

    TsFallbackList *fallbackList;

    void *data;                         /* pointer to private data needed by the derived class */

};

TsText *
TsText_newex(TsMemMgr *memMgr, TS_CONST TsTextFuncs *funcs, void *data);

void TsText_sendMessage(TS_CONST TsText *text, TsEvent event, TS_CONST TsTextMessageData *data);

/*****************************************************************************
 *
 *  Sets the internal font style attribute.
 *
 *  Description:
 *   This is an internal method to set internal font style. 
 *   Internal font styles are the result of fallback font + user's font style font params.
 *
 *  Parameters:
 *      t           - [in] this
 *      value       - [in] attribute value
 *      startIndex  - [in] index of first character in range
 *      endIndex    - [in] index of last character in range
 *
 *  Return value:
 *      TsResult
 */
TsResult TsText_setInternalFontStyle(TS_CONST TsText *t, TS_CONST TsFontStyle *value, TsInt32 startIndex, TsInt32 endIndex);

TsResult TsRichText_initStringBasedMode(TsText *t, void *string, TsInt32 nUnits, TsEncoding encoding,
                  TS_CONST TsFontStyle *fontStyle, TS_CONST TsStringParams *params);

TS_END_HEADER

#endif /* PVTEXT_H */

/*****************************************************************************
 *
 *  pvshaperoptions.h - TsShaperOptions object private interface
 *
 *  Copyright (C) 2010, 2011, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef PVSHAPEROPTIONS_H
#define PVSHAPEROPTIONS_H

#include "tseudata.h"

TS_BEGIN_HEADER

typedef TsUInt32 TsShaperOptionsFlagType;

struct TsShaperOptions_
{
    TsMemMgr *memMgr;
    TsRefCount refCount;

    TsShaperOptionsFlagType layoutFlags;    /* layout-related flags stored as bit field */
    TsUInt32 baseChar;                      /* character used as base character for isolated diacritics */
    TsLineBreakModel lineBreakModel;        /* line break algorithm variants */
    TsTag language;                         /* default language that is assumed */
    TsTag defaultScript;                    /* default script */
};


/*****************************************************************************
 *
 *  A shaper options object.
 *
 *  Description:
 *      Internal object to track the options for a TsShaper to use.
 *
 *  <GROUP shaperoptions>
 */
typedef struct TsShaperOptions_ TsShaperOptions;


#define TS_SET_SHAPER_OPTION(flags, tag)   TS_SET_FLAG(flags, (TsUInt32)(1U << (TsUInt32)tag))
#define TS_GET_SHAPER_OPTION(flags, tag)   TS_GET_FLAG(flags, (TsUInt32)(1U << (TsUInt32)tag))
#define TS_CLEAR_SHAPER_OPTION(flags, tag) TS_CLEAR_FLAG(flags, (TsUInt32)(1U << (TsUInt32)tag))



/*****************************************************************************
 *
 *  Creates a new memory managed TsShaperOptions object.
 *
 *  Description:
 *      Allocates space for and sets default values in a new memory managed
 *      TsShaperOptions object.
 *
 *  Parameters:
 *      memMgr      - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      Pointer to new TsShaperOptions object or NULL upon error.
 *
 *  <GROUP shaperoptions>
 */
TsShaperOptions *
TsShaperOptions_new(TsMemMgr *memMgr);


/*****************************************************************************
 *
 *  Frees a TsShaperOptions object.
 *
 *  Parameters:
 *      ShaperOptions      - [in] this
 *
 *  Return value:
 *      none
 *
 *  <GROUP shaperoptions>
 */
void
TsShaperOptions_delete(TsShaperOptions *shaperOptions);


/*****************************************************************************
 *
 *  Increments the reference counter of the TsShaperOptions object and
 *  returns the pointer to the same object.
 *
 *  Description:
 *      This function ensures proper reference counting so that the copy
 *      can be safely assigned.  Each call to this function must be matched
 *      with a subsequent call to TsShaperOptions_releaseHandle.
 *
 *  Parameters:
 *      ShaperOptions      - [in] this
 *
 *  Return value:
 *      Pointer to a ShaperOptions object.
 *
 *  <GROUP shaperoptions>
 */
TsShaperOptions *
TsShaperOptions_copyHandle(TsShaperOptions *shaperOptions);


/*****************************************************************************
 *
 *  Decrements the reference counter of the TsShaperOptions object.
 *
 *  Description:
 *      This function reverses the action of TsShaperOptions_copyHandle.
 *
 *  Parameters:
 *      ShaperOptions     - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP shaperoptions>
 */
void
TsShaperOptions_releaseHandle(TsShaperOptions *options);


/*****************************************************************************
 *
 *  Sets the value of a single option with TsBool type.
 *
 *  Description:
 *      Use this function to set any of the options that have boolean type.
 *      See TsShaperOptionsTag for a description of tags that
 *      can be used with this function. Unsupported tags are ignored.
 *
 *  Parameters:
 *      options     - [in] this
 *      tag         - [in] tag that indicates which option is being set
 *      value       - [in] value of option
 *
 *  Return value:
 *      none
 *
 *  <GROUP shaperoptions>
 */
TsResult
TsShaperOptions_set(TsShaperOptions *options, TsShaperOptionsTag tag, TsBool value);


/*****************************************************************************
 *
 *  Sets the base character for isolated diacritics.
 *
 *  Description:
 *      Sets the base character that will be inserted for any isolated
 *      diacritics that appear in the text.
 *
 *      The default is TS_CHAR_NO_BREAK_SPACE (U+00A0).
 *
 *  Parameters:
 *      options         - [in] this
 *      baseChar        - [in] the Unicode value of the character to be
 *                             inserted as a base character for isolated
 *                             diacritics
 *
 *  Return value:
 *      TsResult    - TS_ERR_ARGUMENT_IS_NULL_PTR if options is NULL;
 *                  TS_OK otherwise.
 *
 *  Notes:
 *      Passing U+0000 for baseChar, will result in the base character being
 *      set to the default value (U+00A0).
 *
 *  <GROUP shaperoptions>
 */
TsResult
TsShaperOptions_setBaseChar(TsShaperOptions *options, TsUInt32 baseChar);


/*****************************************************************************
 *
 *  Sets the line break model.
 *
 *  Description:
 *      This option exposes control over how lines will break.
 *
 *      The 'model' parameter is treated as a bitfield. Construct the bitfield
 *      by logically ORing from the choices in the table below:
 *
 *      <TABLE>
 *      <B> </B>                                            <B> </B>
 *      TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE      try to line break at legal (per Unicode) line break points
 *      TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME           OK to break at grapheme boundaries if not able (or not allowed) to break at legal line break points
 *      TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH              OK to break at glyphs if not able (or not allowed) to break at legal points or grapheme boundaries
 *      TS_LINE_BREAK_BIT_KOREAN_USES_EAST_ASIAN_STYLE      East Asian style = OK to break within a word, default is Western style (break after spaces, etc.)
 *      TS_LINE_BREAK_BIT_WRAP_WHITESPACE                   wrap trailing whitespace at end of line to next line if the whitespace exceeds composition width
 *      TS_LINE_BREAK_BIT_HIDE_INITIAL_WRAPPED_WHITESPACE   hide the first trailing whitespace if it would otherwise have wrapped
 *      TS_LINE_BREAK_BIT_HIDE_ALL_WRAPPED_WHITESPACE       hide all trailing whitespace that would otherwise have wrapped
 *      </TABLE>
 *
 *      The default line break model = (TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE | TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME)
 *
 *  Parameters:
 *      options     - [in] this
 *      model       - [in] the line break model to be set
 *
 *  Return value:
 *      TsResult    - TS_ERR_ARGUMENT_IS_NULL_PTR if options is NULL;
 *                  TS_OK otherwise.
 *
 *  <GROUP shaperoptions>
 */
TsResult
TsShaperOptions_setLineBreakModel(TsShaperOptions *options, TsLineBreakModel model);


/*****************************************************************************
 *
 *  Sets the default script.
 *
 *  Description:
 *      Sets the default script tag.
 *
 *  Parameters:
 *      options     - [in] this
 *      script      - [in] the script TsTag value to set
 *
 *  Return value:
 *      TsResult    - TS_ERR_ARGUMENT_IS_NULL_PTR if options is NULL;
 *                  TS_OK otherwise.
 *
 *  <GROUP shaperoptions>
 */
TsResult
TsShaperOptions_setDefaultScript(TsShaperOptions *options, TsTag script);


/*****************************************************************************
 *
 *  Sets the language.
 *
 *  Description:
 *      Sets the language.
 *
 *  Parameters:
 *      options     - [in] this
 *      script      - [in] the language TsTag value to set
 *
 *  Return value:
 *      TsResult    - TS_ERR_ARGUMENT_IS_NULL_PTR if options is NULL;
 *                  TS_OK otherwise.
 *
 *  <GROUP shaperoptions>
 */
TsResult
TsShaperOptions_setLanguage(TsShaperOptions *options, TsTag language);


/*****************************************************************************
 *
 *  Gets the value of a single option with TsBool type.
 *
 *  Description:
 *      Returns the value of a single option having a TsBool type.
 *      See TsShaperOptionsTag for a description of tags that
 *      can be used with this function. If the tag is unsupported
 *      the function returns FALSE.
 *
 *  Parameters:
 *      options         - [in] this
 *      tag             - [in] tag that indicates which option to get
 *
 *  Return value:
 *      Option value
 *
 *  <GROUP shaperoptions>
 */
TsBool
TsShaperOptions_get(TS_CONST TsShaperOptions *options, TsShaperOptionsTag tag);


/*****************************************************************************
 *
 *  Gets the base character for isolated diacritics.
 *
 *  Parameters:
 *      options         - [in] this
 *
 *  Return value:
 *      The Unicode value of the character used as the base character when
 *      isolated diacritics appears in the text.
 *
 *  <GROUP shaperoptions>
 */
TsUInt32
TsShaperOptions_getBaseChar(TS_CONST TsShaperOptions *options);


/*****************************************************************************
 *
 *  Gets the line breaking model.
 *
 *  Description:
 *      Returns the value of the line break model.
 *      See TsShaperOptions_setLineBreak model for a description of the
 *      line break model bitfield entries.
 *
 *  Parameters:
 *      options         - [in] this
 *
 *  Return value:
 *      The line break model.
 *
 *  <GROUP shaperoptions>
 */
TsLineBreakModel
TsShaperOptions_getLineBreakModel(TS_CONST TsShaperOptions *options);


/*****************************************************************************
 *
 *  Gets the default script.
 *
 *  Description:
 *      Returns the default script tag.
 *
 *  Parameters:
 *      options         - [in] this
 *
 *  Return value:
 *      The default script.
 *
 *  <GROUP shaperoptions>
 */
TsTag
TsShaperOptions_getDefaultScript(TS_CONST TsShaperOptions *options);


/*****************************************************************************
 *
 *  Gets the language.
 *
 *  Description:
 *      Returns the language tag.
 *
 *  Parameters:
 *      options         - [in] this
 *
 *  Return value:
 *      The language tag.
 *
 *  <GROUP shaperoptions>
 */
TsTag
TsShaperOptions_getLanguage(TS_CONST TsShaperOptions *options);



TS_END_HEADER

#endif /* PVSHAPEROPTIONS_H */

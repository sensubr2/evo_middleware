/*****************************************************************************
 *
 *  tsshaperoptions.c  - Implementation of TsShaperOptions interface
 *
 *  Copyright (C) 2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsbase.h"
#include "tsshaper.h"
#include "pvshaperoptions.h"
#include "otscript.h"
#include "tsunicde.h"

TsShaperOptions *
TsShaperOptions_new(TsMemMgr *memMgr)
{
    TsShaperOptions *options;

    TS_SET_MEMSTR(memMgr, "TsShaperOptions_new");
    options = TsMemMgr_malloc(memMgr, sizeof(TsShaperOptions));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(options);

    options->baseChar = TS_CHAR_NO_BREAK_SPACE;
    options->defaultScript = TsTag_DFLT;
    options->language = 0;
    options->lineBreakModel = TS_LINE_BREAK_LEGAL_ELSE_GRAPHEME;
    options->memMgr = TsMemMgr_copyHandle(memMgr);
    options->refCount = 0;
    options->layoutFlags = 0;

    return (TsShaperOptions_copyHandle(options));
}


void
TsShaperOptions_delete(TsShaperOptions *options)
{
    if (options != NULL)
    {
        if (options->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = options->memMgr;
            TS_SET_MEMSTR(memMgr, "TsShaperOptions_delete");
            TsMemMgr_free(memMgr, options);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            options->refCount--;
        }
    }
}


TsShaperOptions *
TsShaperOptions_copyHandle(TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(options);

    options->refCount++;

    return (options);
}


void
TsShaperOptions_releaseHandle(TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(options);

    if (options->refCount <= 1)
    {
        TsShaperOptions_delete(options);
    }
    else
    {
        options->refCount--;
    }
}

/*sets*/

TsResult
TsShaperOptions_set(TsShaperOptions *options, TsShaperOptionsTag tag, TsBool value)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    /* set the flag */
    if (value)
        TS_SET_SHAPER_OPTION(options->layoutFlags, tag);
    else
        TS_CLEAR_SHAPER_OPTION(options->layoutFlags, tag);

    /* check for cases where build options prevent certain flags
       from being unset */
#ifdef TS_NO_BIDIRECTIONAL
    if (tag == TS_SHAPER_DISABLE_BIDI)
    {
        TS_SET_SHAPER_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_OPENTYPE
    if (tag == TS_SHAPER_DISABLE_OPENTYPE_LAYOUT)
    {
        TS_SET_SHAPER_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_MORX
    if (tag == TS_SHAPER_DISABLE_MORX_LAYOUT)
    {
        TS_SET_SHAPER_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_KERX
    if (tag == TS_SHAPER_DISABLE_KERX_LAYOUT)
    {
        TS_SET_SHAPER_OPTION(options->layoutFlags, tag);
    }
#endif

    return (TS_OK);
}


TsResult
TsShaperOptions_setBaseChar(TsShaperOptions *options, TsUInt32 baseChar)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (baseChar == 0)
        baseChar = TS_CHAR_NO_BREAK_SPACE;

    options->baseChar = baseChar;

    return (TS_OK);
}


TsResult
TsShaperOptions_setLineBreakModel(TsShaperOptions *options, TsLineBreakModel model)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    options->lineBreakModel = model;

    return (TS_OK);
}


TsResult
TsShaperOptions_setDefaultScript(TsShaperOptions *options, TsTag script)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    options->defaultScript = script;

    return (TS_OK);
}


TsResult
TsShaperOptions_setLanguage(TsShaperOptions *options, TsTag language)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    options->language = language;

    return (TS_OK);
}


/*gets*/

TsBool
TsShaperOptions_get(TS_CONST TsShaperOptions *options, TsShaperOptionsTag tag)
{
    TsUInt32 a;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, FALSE);

    a = 1U << tag;
    return (((options->layoutFlags & a) == a) ? TRUE : FALSE);
}


TsUInt32
TsShaperOptions_getBaseChar(TS_CONST TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_CHAR_NO_BREAK_SPACE);

    return options->baseChar;
}


TsLineBreakModel
TsShaperOptions_getLineBreakModel(TS_CONST TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_LINE_BREAK_LEGAL_ELSE_GRAPHEME);

    return options->lineBreakModel;
}


TsTag
TsShaperOptions_getDefaultScript(TS_CONST TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TsTag_DFLT);

    return options->defaultScript;
}


TsTag
TsShaperOptions_getLanguage(TS_CONST TsShaperOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0);

    return options->language;
}

/*****************************************************************************
 *
 *  tslayopt.c  - Layout options object interface implementation.
 *
 *  Copyright (C) 2005-2007, 2009, 2010, 2012, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayopt.h"
#include "tsmem.h"
#include "tssubsdi.h"
#include "tsunicde.h"
#include "otscript.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues */

static
void TsLayoutOptions_sendMessage(TS_CONST TsLayoutOptions *options, TsEvent event)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(options)

    if (options->observerCount > 0)
    {
        TsLength len = TsDynamicArray_length(&options->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&options->observers, i);

            if ((oi != NULL) && (oi->callback != NULL))
            {
                oi->callback(oi->observer, options, event, NULL);
            }
        }
    }
}

static void
optionsChanged(TS_CONST TsLayoutOptions *options, TsEvent event)
{
    if (event != TS_EVENT_LAYOUT_OPTIONS)
        TsLayoutOptions_sendMessage(options, event);
}

static TsInt32
TsTabStop_compare(void *object1, void *object2)
{
    TsTabStop *ts1;
    TsTabStop *ts2;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(object1, -1)
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(object2, -1)

    ts1 = (TsTabStop *)object1;
    ts2 = (TsTabStop *)object2;

    if (ts1->position == ts2->position)
        return (0);
    else
        return (-1);
}

TsLayoutOptions *
TsLayoutOptions_newex(TsMemMgr *memMgr)
{
    TsLayoutOptions *options;
    TsResult result;

    TS_SET_MEMSTR(memMgr, "TsLayoutOptions_newex");
    options = TsMemMgr_malloc(memMgr, sizeof(TsLayoutOptions));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(options);

    options->refCount = 0;
    options->observerCount = 0;
    options->memMgr = TsMemMgr_copyHandle(memMgr);
    options->substDictA = NULL;
    options->substDictB = NULL;

    TsLayoutOptions_defaults(options);

    result = TsDynamicArray_initex(&options->observers, memMgr, sizeof(TsObserverInfo),
                                NULL, NULL, NULL, NULL);
    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&options->observers, 10);
    }

    if (result == TS_OK)
    {
        result = TsDynamicArray_initex(&options->tabStops, memMgr, sizeof(TsTabStop),
                                NULL, NULL, TsTabStop_compare, NULL);
    }
    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&options->tabStops, 5);
    }

    if (TS_OK != result)
    {
        /* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_setGrowthElemCount
           currently always returns TS_OK) */
        TsLayoutOptions_delete(options);
        return (NULL);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    options->externalUserData.deleteIt = NULL;
    options->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsLayoutOptions, (void*)options, &options->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsLayoutOptions_delete(options);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsLayoutOptions_copyHandle(options));
}

TsLayoutOptions *
TsLayoutOptions_new()
{
    return (TsLayoutOptions_newex(NULL));
}

void
TsLayoutOptions_delete(TsLayoutOptions *options)
{
    if (options != NULL)
    {
        if (options->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = options->memMgr;

            TS_DELETE_EXTERNAL_USERDATA(options);

            TsSubstitutionDict_delete(options->substDictA);
            TsSubstitutionDict_delete(options->substDictB);

            TS_SET_MEMSTR(memMgr, "TsLayoutOptions_delete (tabStops)");
            TsDynamicArray_done(&options->tabStops);
            TS_SET_MEMSTR(memMgr, "TsLayoutOptions_delete (observers)");
            TsDynamicArray_done(&options->observers);

            TS_SET_MEMSTR(memMgr, "TsLayoutOptions_delete");
            TsMemMgr_free(memMgr, options);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            options->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(options);
        }
    }
}

TsResult
TsLayoutOptions_registerObserver(TsLayoutOptions *options, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    options->observerCount++;

    TS_SET_MEMSTR(options->memMgr, "TsLayoutOptions_registerObserver (growing observers array)");
    if (-1 == TsDynamicArray_append(&options->observers, &oi))
    {
        return (TS_ERR);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_unregisterObserver(TsLayoutOptions *options, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&options->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&options->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            options->observerCount--;

            TsDynamicArray_remove(&options->observers, i);

            return (TS_OK);
        }
    }

    /* Did not find matching observer */
    return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
}

void
TsLayoutOptions_defaults(TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(options);

    options->layoutFlags = 0;
    options->layoutFlags2 = 0;

#ifdef TS_NO_BIDIRECTIONAL
    TS_SET_OPTION(options->layoutFlags, TS_DISABLE_BIDI);
#endif
#ifdef TS_NO_NORMALIZATION
    TS_SET_OPTION(options->layoutFlags, TS_DISABLE_NORMALIZATION);
#endif
#ifdef TS_NO_OPENTYPE
    TS_SET_OPTION(options->layoutFlags, TS_DISABLE_OPENTYPE_LAYOUT);
#endif
#ifdef TS_NO_MORX
    TS_SET_OPTION2(options->layoutFlags2, TS_DISABLE_MORX_LAYOUT);
#endif
#ifdef TS_NO_KERX
    TS_SET_OPTION2(options->layoutFlags2, TS_DISABLE_KERX_LAYOUT);
#endif

    options->sltMode = TS_SINGLE_LINE_TRUNCATION_NONE;
    options->cursorModel = TS_CURSOR_BOTH_LEADING;
    options->lineBreakModel = TS_LINE_BREAK_LEGAL_ELSE_GRAPHEME;
    options->truncationChar = 0;
    options->hyphenChar = 0;
    options->tabStopPositionDefault = 0;
    options->highlightMode = TS_HIGHLIGHT_REVERSE_VIDEO_MODE;
    options->highlightBackgroundColor = TS_COLOR_WHITE;
    options->highlightTextColor = TS_COLOR_BLACK;
    options->monospaceMinWidth = 0;
    options->monospaceMinPadding = TsFixed_init(1);
    options->baseChar = TS_CHAR_NO_BREAK_SPACE;
    options->defaultScript = TsTag_DFLT;

    TsLayoutOptions_sendMessage(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
}

TsLayoutOptions *
TsLayoutOptions_copyHandle(TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(options);

    options->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(options);

    return (options);
}

void
TsLayoutOptions_releaseHandle(TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(options);

    if (options->refCount <= 1)
    {
        TsLayoutOptions_delete(options);
    }
    else
    {
        options->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(options);
    }
}

TsResult
TsLayoutOptions_set(TsLayoutOptions *options, TsLayoutOptionsTag tag, TsBool value)
{
    TsBool originalValue;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (tag > TS_LAST_OPTION)
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    if (tag >= TS_OPTIONS_FLAGS2_START)
    {
        originalValue = TS_GET_OPTION2(options->layoutFlags2, tag);

        /* set the flag */
        if (value)
            TS_SET_OPTION2(options->layoutFlags2, tag);
        else
            TS_CLEAR_OPTION2(options->layoutFlags2, tag);
    }
    else
    {
        originalValue = TS_GET_OPTION(options->layoutFlags, tag);

        /* set the flag */
        if (value)
            TS_SET_OPTION(options->layoutFlags, tag);
        else
            TS_CLEAR_OPTION(options->layoutFlags, tag);
    }


    /* check for cases where build options prevent certain flags
       from being unset */
#ifdef TS_NO_BIDIRECTIONAL
    if (tag == TS_DISABLE_BIDI)
    {
        TS_SET_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_NORMALIZATION
    if (tag == TS_DISABLE_NORMALIZATION)
    {
        TS_SET_OPTION(options->layoutFlags, tag);
    }
    if (tag == TS_FORCE_NFC)
    {
        TS_CLEAR_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_OPENTYPE
    if (tag == TS_DISABLE_OPENTYPE_LAYOUT)
    {
        TS_SET_OPTION(options->layoutFlags, tag);
    }
#endif
#ifdef TS_NO_MORX
    if (tag == TS_DISABLE_MORX_LAYOUT)
    {
        TS_SET_OPTION2(options->layoutFlags2, tag);
    }
#endif
#ifdef TS_NO_KERX
    if (tag == TS_DISABLE_KERX_LAYOUT)
    {
        TS_SET_OPTION2(options->layoutFlags2, tag);
    }
#endif

    /* set derived flag */
    if ((TS_GET_OPTION(options->layoutFlags, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH) ||
        (TS_GET_OPTION(options->layoutFlags, TS_ENABLE_FORCED_MONOSPACE)) ||
        (TS_GET_OPTION(options->layoutFlags, TS_ENABLE_EXACT_BOUNDING_BOX))))
    {
        TS_SET_OPTION2(options->layoutFlags2, TS_EXACT_BOUNDING_BOX_REQUIRED);
    }
    else
        TS_CLEAR_OPTION2(options->layoutFlags2, TS_EXACT_BOUNDING_BOX_REQUIRED);

    /* send message if needed */
    if ((value && !originalValue) || (!value && originalValue))
    {
        if (IS_DRAW_FLAG(tag))
            optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED);
        else
            optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setCursorModel(TsLayoutOptions *options, TsCursorModel model)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->cursorModel != model)
    {
        options->cursorModel = model;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setLineBreakModel(TsLayoutOptions *options, TsLineBreakModel model)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->lineBreakModel != model)
    {
        options->lineBreakModel = model;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setTabStopPositionDefault(TsLayoutOptions *options, TsFixed pos)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (pos < 0)
    {
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    if (options->tabStopPositionDefault != pos)
    {
        options->tabStopPositionDefault = pos;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setHyphenChar(TsLayoutOptions *options, TsUInt32 hyphenChar)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->hyphenChar != hyphenChar)
    {
        options->hyphenChar = hyphenChar;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setTruncationChar(TsLayoutOptions *options, TsUInt32 truncationChar)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->truncationChar != truncationChar)
    {
        options->truncationChar = truncationChar;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setSingleLineTruncation(TsLayoutOptions *options, TsSingleLineTruncation truncationMode)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->sltMode != truncationMode)
    {
        options->sltMode = truncationMode;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setBaseChar(TsLayoutOptions *options, TsUInt32 baseChar)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (baseChar == 0)
        baseChar = TS_CHAR_NO_BREAK_SPACE;

    if (options->baseChar != baseChar)
    {
        options->baseChar = baseChar;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setMonospaceMinPadding(TsLayoutOptions *options, TsFixed minPadding)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->monospaceMinPadding != minPadding)
    {
        options->monospaceMinPadding = minPadding;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setMonospaceMinWidth(TsLayoutOptions *options, TsFixed minWidth)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->monospaceMinWidth != minWidth)
    {
        options->monospaceMinWidth = minWidth;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setHighlightMode(TsLayoutOptions *options, TsHighlightMode mode)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->highlightMode != mode)
    {
        options->highlightMode = mode;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setHighlightBackgroundColor(TsLayoutOptions *options, TsColor value)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->highlightBackgroundColor != value)
    {
        options->highlightBackgroundColor = value;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setHighlightTextColor(TsLayoutOptions *options, TsColor value)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->highlightTextColor != value)
    {
        options->highlightTextColor = value;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED);
    }

    return (TS_OK);
}

TsResult
TsLayoutOptions_setDefaultScript(TsLayoutOptions *options, TsTag value)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (options->defaultScript != value)
    {
        options->defaultScript = value;
        optionsChanged(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return (TS_OK);
}

TsBool
TsLayoutOptions_get(TS_CONST TsLayoutOptions *options, TsLayoutOptionsTag tag)
{
    TsUInt32 a;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, FALSE);

    if (tag >= TS_OPTIONS_FLAGS2_START)
    {
        a = 1U << (tag - (TsUInt32)TS_OPTIONS_FLAGS2_START);
        return (((options->layoutFlags2 & a) == a) ? TRUE : FALSE);
    }
    else
    {
        a = 1U << tag;
        return (((options->layoutFlags & a) == a) ? TRUE : FALSE);
    }
}

TsCursorModel
TsLayoutOptions_getCursorModel(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_CURSOR_BOTH_LEADING)

    return options->cursorModel;
}

TsLineBreakModel
TsLayoutOptions_getLineBreakModel(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_LINE_BREAK_LEGAL_ELSE_GRAPHEME)

    return options->lineBreakModel;
}

TsFixed
TsLayoutOptions_getTabStopPositionDefault(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0)

    return options->tabStopPositionDefault;
}

TsUInt32
TsLayoutOptions_getHyphenChar(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0)

    return options->hyphenChar;
}

TsUInt32
TsLayoutOptions_getTruncationChar(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0)

    return options->truncationChar;
}

TsSingleLineTruncation
TsLayoutOptions_getSingleLineTruncation(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_SINGLE_LINE_TRUNCATION_NONE)

    return options->sltMode;
}

TsUInt32
TsLayoutOptions_getBaseChar(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TS_CHAR_NO_BREAK_SPACE)

    return options->baseChar;
}

TsFixed
TsLayoutOptions_getMonospaceMinPadding(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0)

    return options->monospaceMinPadding;
}

TsFixed
TsLayoutOptions_getMonospaceMinWidth(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, 0)

    return options->monospaceMinWidth;
}

TsHighlightMode
TsLayoutOptions_getHighlightMode(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options,TS_HIGHLIGHT_REVERSE_VIDEO_MODE)

    return options->highlightMode;
}

TsColor
TsLayoutOptions_getHighlightBackgroundColor(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, (TsColor)0)

    return options->highlightBackgroundColor;
}

TsColor
TsLayoutOptions_getHighlightTextColor(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, (TsColor)0)

    return options->highlightTextColor;
}

TsTag
TsLayoutOptions_getDefaultScript(TS_CONST TsLayoutOptions *options)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(options, TsTag_DFLT)

    return options->defaultScript;
}


TsResult
TsLayoutOptions_addDictionary(TsLayoutOptions *options, TsTag tag, TS_CONST TsResource *resource)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (tag == TsTag_WsdA)
    {
        TsSubstDict *newDict;
        newDict = TsSubstitutionDict_newex(options->memMgr, resource, &result);
        if (newDict != NULL)
        {
            TsSubstitutionDict_delete(options->substDictA);
            options->substDictA = newDict;
        }
    }
    else if (tag == TsTag_WsdB)
    {
        TsSubstDict *newDict;
        newDict = TsSubstitutionDict_newex(options->memMgr, resource, &result);
        if (newDict != NULL)
        {
            TsSubstitutionDict_delete(options->substDictB);
            options->substDictB = newDict;
        }
    }
    else
    {
        result = TS_ERR_INVALID_TAG_ARGUMENT;
    }

    if (TS_OK == result)
    {
        TsLayoutOptions_sendMessage(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return result;
}

TsResult
TsLayoutOptions_removeDictionary(TsLayoutOptions *options, TsTag tag)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (tag == TsTag_WsdA)
    {
        TsSubstitutionDict_delete(options->substDictA);
        options->substDictA = NULL;
        result = TS_OK;
    }
    else if (tag == TsTag_WsdB)
    {
        TsSubstitutionDict_delete(options->substDictB);
        options->substDictB = NULL;
        result = TS_OK;
    }
    else
        result = TS_ERR_INVALID_TAG_ARGUMENT;

    if (TS_OK == result)
    {
        TsLayoutOptions_sendMessage(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return result;
}

TsResult
TsLayoutOptions_setTabStop(TsLayoutOptions *options, TsFixed position, TsUInt8 alignment, TsUInt16 leader)
{
    TsResult result;
    TsTabStop ts;
    TsIndex i, insertIndex;
    TsLength len;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (position < 0)
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    if ((alignment != TS_TABSTOP_ALIGNMENT_LEFT) &&
        (alignment != TS_TABSTOP_ALIGNMENT_RIGHT) &&
        (alignment != TS_TABSTOP_ALIGNMENT_CENTER))
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    result = TS_OK;

    ts.alignment = alignment;
    ts.leader = leader;
    ts.position = position;

    i = TsDynamicArray_findIndex(&options->tabStops, &ts);
    if (i != -1)
    {
        result = TsLayoutOptions_clearTabStop(options, (TsUInt8)i);
        TS_CHECK_RESULT(result)
    }

    len = TsDynamicArray_length(&options->tabStops);

    if (len >= TS_MAX_TABSTOP_COUNT)
        return (TS_ERR);

    insertIndex = len;

    for (i = 0; i < len; i++)
    {
        TsTabStop *pts;

        pts = TsDynamicArray_element(&options->tabStops, i);
        if (pts == NULL)
            return (TS_ERR);

        if (position < pts->position)
        {
            insertIndex = i;
            break;
        }
    }

    if (insertIndex >= len)
    {
        i = TsDynamicArray_append(&options->tabStops, &ts);
        if (i == -1)
            result = TS_ERR_MALLOC_FAIL;
    }
    else
    {
        i = TsDynamicArray_insertBefore(&options->tabStops, &ts, insertIndex);
        if (i == -1)
            result = TS_ERR_MALLOC_FAIL;
    }

    if (TS_OK == result)
    {
        TsLayoutOptions_sendMessage(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);
    }

    return result;
}

TsResult
TsLayoutOptions_getTabStop(TS_CONST TsLayoutOptions *options, TsUInt8 index, TsFixed *position, TsUInt8 *alignment, TsUInt16 *leader)
{
    TsResult result;
    TsTabStop *ts;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(position);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(alignment);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(leader);

    result = TS_OK;

    if (index >= TsDynamicArray_length(&options->tabStops))
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    ts = TsDynamicArray_element(&options->tabStops, index);

    if (ts != NULL)
    {
        *position = ts->position;
        *alignment = ts->alignment;
        *leader = ts->leader;
    }
    else
        result = TS_ERR;

    return result;
}

TsResult
TsLayoutOptions_clearTabStop(TsLayoutOptions *options, TsUInt8 index)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (index >= TsDynamicArray_length(&options->tabStops))
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    TsDynamicArray_remove(&options->tabStops, index);

    TsLayoutOptions_sendMessage(options, TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED);

    return (TS_OK);
}

TsExternalUserData *
TsLayoutOptions_getExternalUserdata(TsLayoutOptions *options)
{
    TS_RETURN_EXTERNAL_USERDATA(options);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

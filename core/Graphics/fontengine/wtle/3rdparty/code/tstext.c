/*****************************************************************************
 *
 *  tstext.c - Implements TsText class.
 *
 *  Copyright (C) 2002-2008, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tstag.h"
#include "tsdynarr.h"
#include "tsresult.h"
#include "tstext.h"
#include "pvtext.h"
#include "tsfontst.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues */

/*****************************************************************************/
/* VTable functions and constructors */

void
TsText_delete(TsText *t)
{
    if (t != NULL)
    {
        if (t->refCount <= 1)
        {
            TsMemMgr *memMgr;
            memMgr = t->memMgr;

            TS_DELETE_EXTERNAL_USERDATA(t);

            /* funcs could be NULL if TsText_delete is called due to an error during
             * construction (before funcs is assigned. In that case -
             * the derived class constructor will delete itself, so don't do it here.
             */
            if (t->funcs != NULL)
                t->funcs->deleteIt(t->data);

            TS_SET_MEMSTR(memMgr, "TsText_delete (observers)");
            TsDynamicArray_done(&t->observers);

            TS_SET_MEMSTR(memMgr, "TsText_delete (fallbackList)");
            TsText_removeFallbackList(t);

            TS_SET_MEMSTR(memMgr, "TsText_delete");
            TsMemMgr_free(memMgr, t);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            t->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(t);
        }
    }
}

TsInt32
TsText_length(TS_CONST TsText *t)
{
    TS_ASSERT(t != NULL);
    if (t == NULL) return -1;

    return(t->funcs->getLength(t->data));
}

TsUInt32
TsText_getChar(TS_CONST TsText *t, TsInt32 index)
{
    TS_ASSERT(t != NULL);
    if (t == NULL) return(0xFFFF);

    return(t->funcs->getChar(t->data, index));
}

TsResult
TsText_getString(TS_CONST TsText *t, void **buf, TsInt32 *nUnits, TsEncoding *encoding, TsInt32 *length, TsUInt32 *properties)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(buf);

    return(t->funcs->getString(t->data, buf, nUnits, encoding, length, properties));
}

TsUInt32
TsText_getProperties(TS_CONST TsText *t)
{
    TS_ASSERT(t != NULL);
    if (t == NULL) return(0);

    return(t->funcs->getProperties(t->data) | t->properties);
}

static void *
TsText_getAttrib(TS_CONST TsText *t, TsTag attribTag, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(t);

    return(t->funcs->getAttrib(t->data, attribTag, index, startIndex, endIndex, isParaAttrib));
}

static TsResult
TsText_setAttrib(TS_CONST TsText *t, TsTag attribTag, TsSize size, TsObject *obj, TS_CONST void *value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    return(t->funcs->setAttrib(t->data, attribTag, size, obj, value, startIndex, endIndex, isParaAttrib));
}

TsInt32
TsText_getParagraphCount(TS_CONST TsText *t)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(t->funcs->getParagraphCount(t->data));
}

TsResult
TsText_getParagraphRange(TS_CONST TsText *t, TsInt32 paragraph, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    return(t->funcs->getParagraphRange(t->data, paragraph, startIndex, endIndex));
}


TsInt32
TsText_getParagraph(TS_CONST TsText *t, TsInt32 index)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(t->funcs->getParagraph(t->data, index));
}



static TsText*
cleanupUponError(TsText *t)
{
    TsText_delete(t);
    return(NULL);
}

TsText *
TsText_newex(TsMemMgr *memMgr, TS_CONST TsTextFuncs *funcs, void *data)
{
    TsText *t;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);

    TS_SET_MEMSTR(memMgr, "TsText_newex");
    t = TsMemMgr_calloc(memMgr, 1, sizeof(TsText));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(t);

    t->memMgr = TsMemMgr_copyHandle(memMgr);
    t->data = data;

    if (TsDynamicArray_initex(&t->observers, memMgr, sizeof(TsObserverInfo),
                        NULL,
                        NULL,
                        NULL,
                        NULL)!= TS_OK)
        return(cleanupUponError(t)); /* Klocwork reports 'unreachable code' here since TsDynamicArray_initex always returns TS_OK. */

    if (TsDynamicArray_setGrowthElemCount(&t->observers, 2) != TS_OK)
        return(cleanupUponError(t)); /* Klocwork reports 'unreachable code' here since TsDynamicArray_setGrowthElemCount always returns TS_OK. */

    TS_SET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB);
    TS_CLEAR_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

#ifdef TS_USE_EXTERNAL_USERDATA
    if (TsExternalUserData_init(TsObjectId_TsText, (void*)t, &t->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        return(cleanupUponError(t));
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    /* Assign the derived class function table last - now that all allocations have succeeded */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    t->funcTable = *funcs;
    t->funcs = &t->funcTable;
#else
    t->funcs = funcs;
#endif

    t->fallbackList = NULL;

    return(TsText_copyHandle(t));
}

/*****************************************************************************/
/* General and admin functions */

TsExternalUserData *
TsText_getExternalUserdata(TsText *text)
{
    TS_RETURN_EXTERNAL_USERDATA(text);
}

TsText *
TsText_copyHandle(TsText *text)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(text);

    text->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(text);

    return(text);
}

void
TsText_releaseHandle(TsText *text)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(text);

    if (text->refCount <= 1)
    {
        TsText_delete(text);
    }
    else
    {
        text->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(text);
    }
}

TsResult
TsText_setLineSpacingAttributeMode(TsText *t, TsBool isParaAttrib)
{
    TsBool orig;
    TsBool isLineSpacing;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    orig =  TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB);

    if (TS_GET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED) && ((!isParaAttrib && orig) || (isParaAttrib && !orig)))
    {
        return (TS_ERR_LINE_SPACING_ATTRIBUTES_CHANGED);
    }

    if (isParaAttrib != FALSE)
    {
        TS_SET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB);
    }
    else
    {
        TS_CLEAR_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB);
    }

    isLineSpacing = TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB);
    if ((!isLineSpacing && orig) || (isLineSpacing && !orig))
        TsText_sendMessage(t, TS_EVENT_TEXT_ATTRIBUTE_LAYOUT_NEEDED, NULL);

    return(TS_OK);
}

TsBool
TsText_getLineSpacingAttributeMode(TS_CONST TsText *t)
{
    TS_ASSERT(t != NULL);
    if (t == NULL)
        return(TRUE);

    return(TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB));
}


void TsText_sendMessage(TS_CONST TsText *text, TsEvent event, TS_CONST TsTextMessageData *data)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(text);

    if (text->observerCount > 0)
    {
        TsLength len = TsDynamicArray_length(&text->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&text->observers, i);

            if ((oi != NULL) && (oi->callback != NULL))
            {
                oi->callback(oi->observer, text, event, (void *)data);
            }
        }
    }
}

TsResult
TsText_registerObserver(TsText *text, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(text);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    text->observerCount++;

    TS_SET_MEMSTR(text->memMgr, "TsText_registerObserver (growing observers array)");
    if (-1 == TsDynamicArray_append(&text->observers, &oi))
    {
        return(TS_ERR);
    }

    return(TS_OK);
}

TsResult
TsText_unregisterObserver(TsText *text, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(text);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&text->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&text->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            TsBool removed;

            text->observerCount--;

            removed = TsDynamicArray_remove(&text->observers, i);

            return((removed) ? (TS_OK) : (TS_ERR_ARGUMENT_OUT_OF_RANGE));
        }
    }

    /* Did not find matching observer */
    return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
}



/*****************************************************************************/
/* Internal utility functions */


static TsResult copyFontStylePtr(void *destStyle, void *srcStyle)
{
    TsFontStyle **src;
    TsFontStyle **dest;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(destStyle);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(srcStyle);

    src = (TsFontStyle **)srcStyle;
    dest = (TsFontStyle **) destStyle;

    *dest = TsFontStyle_copyHandle(*src);

    return(TS_OK);
}

static void releaseFontStylePtr(void * style)
{
    TsFontStyle **src;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(style);

    src = (TsFontStyle **) style;
    TsFontStyle_releaseHandle(*src);
}

static TsFixed
getTsFixedAttrib(TS_CONST TsText *t, TsTag tag, TsFixed defaultVal, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsFixed value;
    void *p;

    p = TsText_getAttrib(t, tag, index, startIndex, endIndex, isParaAttrib);
    if (p != NULL)
        value = *((TsFixed *)p);
    else
        value = defaultVal;

    return(value);
}

static TsColor
getTsColorAttrib(TS_CONST TsText *t, TsTag tag, TsColor defaultVal, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsColor value;
    void *p;

    p = TsText_getAttrib(t, tag, index, startIndex, endIndex, isParaAttrib);
    if (p != NULL)
        value = *((TsColor *)p);
    else
        value = defaultVal;

    return(value);
}

static TsInt8
getTsInt8Attrib(TS_CONST TsText *t, TsTag tag, TsInt8 defaultVal, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsInt8 value;
    void *p;

    p = TsText_getAttrib(t, tag, index, startIndex, endIndex, isParaAttrib);
    if (p != NULL)
        value = *((TsInt8 *)p);
    else
        value = defaultVal;

    return(value);
}

static TsBool
getTsBoolAttrib(TS_CONST TsText *t, TsTag tag, TsBool defaultVal, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsBool value;
    void *p;

    p = TsText_getAttrib(t, tag, index, startIndex, endIndex, isParaAttrib);
    if (p != NULL)
        value = *((TsBool *)p);
    else
        value = defaultVal;

    return(value);
}

static TsResult
setTsFixedAttrib(TS_CONST TsText *t, TsTag tag, TsFixed defaultValue, TsFixed value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    void *pValue;

    if (value == defaultValue)
        pValue = NULL;
    else
        pValue = &value;

    return(TsText_setAttrib(t, tag, sizeof(TsFixed), NULL, pValue, startIndex, endIndex, isParaAttrib));
}

static TsResult
setTsColorAttrib(TS_CONST TsText *t, TsTag tag, TsColor defaultValue, TsColor value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    void *pValue;

    if (value == defaultValue)
        pValue = NULL;
    else
        pValue = &value;

    return(TsText_setAttrib(t, tag, sizeof(TsColor), NULL, pValue, startIndex, endIndex, isParaAttrib));
}

static TsResult
setTsInt8Attrib(TS_CONST TsText *t, TsTag tag, TsInt8 defaultValue, TsInt8 value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    void *pValue;

    if (value == defaultValue)
        pValue = NULL;
    else
        pValue = &value;

    return(TsText_setAttrib(t, tag, sizeof(TsInt8), NULL, pValue, startIndex, endIndex, isParaAttrib));
}

static TsResult
setTsBoolAttrib(TS_CONST TsText *t, TsTag tag, TsBool defaultValue, TsBool value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    void *pValue;

    if ((value && defaultValue) || (!value && !defaultValue))
        pValue = NULL;
    else
        pValue = &value;

    return(TsText_setAttrib(t, tag, sizeof(TsBool), NULL, pValue, startIndex, endIndex, isParaAttrib));
}


/*****************************************************************************/
/* Attribute-specific set functions */

TsResult
TsText_setAlignment(TS_CONST TsText *t, TsAlignType value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsInt8Attrib(t, TS_ATTRIB_ALIGNMENT, TS_DEFAULT_ALIGNMENT,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setBackgroundColor(TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    if (value != TS_COLOR_TRANSPARENT)
        TS_SET_FLAG(t->properties, TS_TEXT_HAS_BACKGROUND_LAYER);
    else
    {
        if (startIndex == TS_START_OF_TEXT && endIndex == TS_END_OF_TEXT)
        {
            TS_CLEAR_FLAG(t->properties, TS_TEXT_HAS_BACKGROUND_LAYER);
        }
    }

    return(setTsColorAttrib(t, TS_ATTRIB_BACKGROUND_COLOR, TS_DEFAULT_BACKGROUND_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setBiDiOverride(TS_CONST TsText *t, TsTextDirection value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsInt8Attrib(t, TS_ATTRIB_BIDI_OVERRIDE, TS_DEFAULT_BIDI_OVERRIDE,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setCharSpacing(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_CHAR_SPACING, TS_DEFAULT_CHAR_SPACING,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setCharSubstitution(TS_CONST TsText *t, TsCharSubstitution value, TsInt32 startIndex, TsInt32 endIndex)
{
    void *pValue;

    if (  value.imageID == TS_DEFAULT_CHAR_SUBSTITUTION_IMAGE_ID &&
          value.outputChar == TS_DEFAULT_CHAR_SUBSTITUTION_OUTPUT_CHAR)
        pValue = NULL;
    else
        pValue = &value;
    return(TsText_setAttrib(t, TS_ATTRIB_CHAR_SUBSTITUTION, sizeof(TsCharSubstitution), NULL, pValue, startIndex, endIndex, FALSE));
}

TsResult
TsText_setEdgeColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_EDGE_COLOR, TS_DEFAULT_EDGE_COLOR,
                value, startIndex, endIndex, FALSE));
}


TsResult
TsText_setFontStyle(TS_CONST TsText *t, TS_CONST TsFontStyle *value, TsInt32 startIndex, TsInt32 endIndex)
{
    TsObject obj;

    obj.init = NULL;
    obj.copy = copyFontStylePtr;
    obj.compare = NULL;
    obj.done = releaseFontStylePtr;

    return (TsText_setAttrib(t, TS_ATTRIB_FONTSTYLE, sizeof(TsFontStyle *), &obj,
                &value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setIndent(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_INDENT, TS_DEFAULT_INDENT,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setInlineImageID(TS_CONST TsText *t, TsUInt32 value, TsInt32 startIndex, TsInt32 endIndex)
{
    TsCharSubstitution charSubst;

    charSubst.outputChar = 0;
    charSubst.imageID = value;
    charSubst.callback.remove = NULL;
    charSubst.callback.view = NULL;

    return(TsText_setCharSubstitution(t, charSubst, startIndex, endIndex));
}

TsResult
TsText_setJustification(TS_CONST TsText *t, TsBool value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsBoolAttrib(t, TS_ATTRIB_JUSTIFICATION, TS_DEFAULT_JUSTIFICATION,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setLanguage(TS_CONST TsText *t, TsTag value, TsInt32 startIndex, TsInt32 endIndex)
{
    void *pValue;

    if (value == TS_DEFAULT_LANGUAGE)
        pValue = NULL;
    else
        pValue = &value;

    return(TsText_setAttrib(t, TS_ATTRIB_LANGUAGE, sizeof(TsTag), NULL,
                pValue, startIndex, endIndex, FALSE));
}

TsResult
TsText_setLinePaddingAfter(TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT(t != NULL);
    if (t == NULL)
        return(TS_ERR_ARGUMENT_IS_NULL_PTR);

    TS_SET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

    return(setTsFixedAttrib(t, TS_ATTRIB_LINE_PADDING_AFTER, TS_DEFAULT_LINE_PADDING_AFTER,
                value, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsResult
TsText_setLinePaddingBefore(TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT(t != NULL);
    if (t == NULL)
        return(TS_ERR_ARGUMENT_IS_NULL_PTR);

    TS_SET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

    return(setTsFixedAttrib(t, TS_ATTRIB_LINE_PADDING_BEFORE, TS_DEFAULT_LINE_PADDING_BEFORE,
                value, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsResult
TsText_setLineSpacing(TsText *t, TsLineSpacing value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t)

    TS_SET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

    return(setTsInt8Attrib(t, TS_ATTRIB_LINE_SPACING, TS_DEFAULT_LINE_SPACING,
                value, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsResult
TsText_setLineSpacingAmount(TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t)

    TS_SET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

    return(setTsFixedAttrib(t, TS_ATTRIB_LINE_SPACING_AMOUNT, TS_DEFAULT_LINE_SPACING_AMOUNT,
                value, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsResult
TsText_setLineSpacingBaseline(TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t)

    TS_SET_FLAG(t->controlFlags, TS_LINE_SPACING_ATTRIBS_CHANGED);

    return(setTsFixedAttrib(t, TS_ATTRIB_EXPLICIT_BASELINE, TS_DEFAULT_EXPLICIT_BASELINE,
                value, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsResult
TsText_setLeftIndent(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_LEFT_INDENT, TS_DEFAULT_LEFT_INDENT,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setOverline(TS_CONST TsText *t, TsLineStyle value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    return(setTsInt8Attrib(t, TS_ATTRIB_OVERLINE, TS_DEFAULT_OVERLINE,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setOverlineColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_OVERLINE_COLOR, TS_DEFAULT_OVERLINE_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setRightIndent(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_RIGHT_INDENT, TS_DEFAULT_RIGHT_INDENT,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setShadowColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_SHADOW_COLOR, TS_DEFAULT_SHADOW_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setSpaceAfter(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_SPACE_AFTER, TS_DEFAULT_SPACE_AFTER,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setSpaceBefore(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_SPACE_BEFORE, TS_DEFAULT_SPACE_BEFORE,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setStrikeout(TS_CONST TsText *t, TsLineStyle value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    return(setTsInt8Attrib(t, TS_ATTRIB_STRIKEOUT, TS_DEFAULT_STRIKEOUT,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setStrikeoutColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_STRIKEOUT_COLOR, TS_DEFAULT_STRIKEOUT_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setTextColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_TEXT_COLOR, TS_DEFAULT_TEXT_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setTextDirection(TS_CONST TsText *t, TsTextDirection value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsInt8Attrib(t, TS_ATTRIB_TEXT_DIRECTION, TS_DEFAULT_TEXT_DIRECTION,
                value, startIndex, endIndex, TRUE));
}

TsResult
TsText_setUnderline(TS_CONST TsText *t, TsLineStyle value, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    return(setTsInt8Attrib(t, TS_ATTRIB_UNDERLINE, TS_DEFAULT_UNDERLINE,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setUnderlineColor(TS_CONST TsText *t, TsColor value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsColorAttrib(t, TS_ATTRIB_UNDERLINE_COLOR, TS_DEFAULT_UNDERLINE_COLOR,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setWordSpacing(TS_CONST TsText *t, TsFixed value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsFixedAttrib(t, TS_ATTRIB_WORD_SPACING, TS_DEFAULT_WORD_SPACING,
                value, startIndex, endIndex, FALSE));
}

TsResult
TsText_setSubstitutionSuppression(TS_CONST TsText *t, TsBool value, TsInt32 startIndex, TsInt32 endIndex)
{
    return(setTsBoolAttrib(t, TS_ATTRIB_SUPPRESS_SUBSTITUTION, TS_DEFAULT_SUPPRESS_SUBSTITUTION,
                value, startIndex, endIndex, FALSE));
}

/*****************************************************************************/
/* Attribute-specific set functions */

TsAlignType
TsText_getAlignment(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsInt8Attrib(t, TS_ATTRIB_ALIGNMENT, TS_DEFAULT_ALIGNMENT,
                index, startIndex, endIndex, TRUE));
}

TsColor
TsText_getBackgroundColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsColorAttrib(t, TS_ATTRIB_BACKGROUND_COLOR, TS_DEFAULT_BACKGROUND_COLOR,
                index, startIndex, endIndex, FALSE));
}

TsTextDirection
TsText_getBiDiOverride(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsInt8Attrib(t, TS_ATTRIB_BIDI_OVERRIDE, TS_DEFAULT_BIDI_OVERRIDE,
                index, startIndex, endIndex, FALSE));
}

TsFixed
TsText_getCharSpacing(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_CHAR_SPACING, TS_DEFAULT_CHAR_SPACING,
                index, startIndex, endIndex, FALSE));
}

TsColor
TsText_getEdgeColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsColorAttrib(t, TS_ATTRIB_EDGE_COLOR, TS_DEFAULT_EDGE_COLOR,
                index, startIndex, endIndex, FALSE));
}

TsFontStyle *
TsText_getFontStyle(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    void *ptr;

    ptr = TsText_getAttrib(t, TS_ATTRIB_FONTSTYLE, index, startIndex, endIndex, FALSE);
    if (ptr != NULL)
        return(TsFontStyle_copyHandle((*(TsFontStyle **)ptr)));
    else
        return(NULL);
}

TsCharSubstitution
TsText_getCharSubstitution(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsCharSubstitution value;
    void *p;

    p = TsText_getAttrib(t, TS_ATTRIB_CHAR_SUBSTITUTION, index, startIndex, endIndex, FALSE);
    if (p != NULL)
        value = *((TsCharSubstitution *)p);
    else
    {
        value.imageID = TS_DEFAULT_CHAR_SUBSTITUTION_IMAGE_ID;
        value.outputChar = TS_DEFAULT_CHAR_SUBSTITUTION_OUTPUT_CHAR;
        value.callback.remove = NULL;
        value.callback.view = NULL;
    }

    return(value);
}


TsUInt32
TsText_getInlineImageID(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsCharSubstitution value;

    value = TsText_getCharSubstitution(t, index, startIndex, endIndex);

    return(value.imageID);
}

TsFixed
TsText_getIndent(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_INDENT, TS_DEFAULT_INDENT,
                index, startIndex, endIndex, TRUE));
}

TsBool
TsText_getJustification(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsBoolAttrib(t, TS_ATTRIB_JUSTIFICATION, TS_DEFAULT_JUSTIFICATION,
                index, startIndex, endIndex, TRUE));
}

TsTag
TsText_getLanguage(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsTag value;
    void *p;

    p = TsText_getAttrib(t, TS_ATTRIB_LANGUAGE, index, startIndex, endIndex, FALSE);
    if (p != NULL)
        value = *((TsTag *)p);
    else
        value = TS_DEFAULT_LANGUAGE;

    return(value);
}

TsFixed
TsText_getLeftIndent(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_LEFT_INDENT, TS_DEFAULT_LEFT_INDENT,
                index, startIndex, endIndex, TRUE));
}

TsFixed
TsText_getLinePaddingAfter(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(getTsFixedAttrib(t, TS_ATTRIB_LINE_PADDING_AFTER, TS_DEFAULT_LINE_PADDING_AFTER,
                index, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsFixed
TsText_getLinePaddingBefore(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(getTsFixedAttrib(t, TS_ATTRIB_LINE_PADDING_BEFORE, TS_DEFAULT_LINE_PADDING_BEFORE,
                index, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsLineSpacing
TsText_getLineSpacing(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(getTsInt8Attrib(t, TS_ATTRIB_LINE_SPACING, TS_DEFAULT_LINE_SPACING,
                index, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsFixed
TsText_getLineSpacingAmount(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(getTsFixedAttrib(t, TS_ATTRIB_LINE_SPACING_AMOUNT, TS_DEFAULT_LINE_SPACING_AMOUNT,
                index, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsFixed
TsText_getLineSpacingBaseline(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, 0);

    return(getTsFixedAttrib(t, TS_ATTRIB_EXPLICIT_BASELINE, TS_DEFAULT_EXPLICIT_BASELINE,
                index, startIndex, endIndex, TS_GET_FLAG(t->controlFlags, TS_IS_LINE_SPACING_PARA_ATTRIB)));
}

TsLineStyle
TsText_getOverline(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_DEFAULT_OVERLINE);

    return(getTsInt8Attrib(t, TS_ATTRIB_OVERLINE, TS_DEFAULT_OVERLINE,
            index, startIndex, endIndex, FALSE));
}

TsColor
TsText_getOverlineColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_DEFAULT_OVERLINE_COLOR);

    return(getTsColorAttrib(t, TS_ATTRIB_OVERLINE_COLOR, TS_DEFAULT_OVERLINE_COLOR,
            index, startIndex, endIndex, FALSE));
}

TsFixed
TsText_getRightIndent(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_RIGHT_INDENT, TS_DEFAULT_RIGHT_INDENT,
                index, startIndex, endIndex, TRUE));
}

TsColor
TsText_getShadowColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsColorAttrib(t, TS_ATTRIB_SHADOW_COLOR, TS_DEFAULT_SHADOW_COLOR,
                index, startIndex, endIndex, FALSE));
}

TsFixed
TsText_getSpaceAfter(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_SPACE_AFTER, TS_DEFAULT_SPACE_AFTER,
                index, startIndex, endIndex, TRUE));
}

TsFixed
TsText_getSpaceBefore(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_SPACE_BEFORE, TS_DEFAULT_SPACE_BEFORE,
                index, startIndex, endIndex, TRUE));
}

TsLineStyle
TsText_getStrikeout(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_DEFAULT_STRIKEOUT);

    return(getTsInt8Attrib(t, TS_ATTRIB_STRIKEOUT, TS_DEFAULT_STRIKEOUT,
            index, startIndex, endIndex, FALSE));

}

TsColor
TsText_getStrikeoutColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_DEFAULT_STRIKEOUT_COLOR);

    return(getTsColorAttrib(t, TS_ATTRIB_STRIKEOUT_COLOR, TS_DEFAULT_STRIKEOUT_COLOR,
            index, startIndex, endIndex, FALSE));
}

TsColor
TsText_getTextColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsColorAttrib(t, TS_ATTRIB_TEXT_COLOR, TS_DEFAULT_TEXT_COLOR,
                index, startIndex, endIndex, FALSE));
}

TsTextDirection
TsText_getTextDirection(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsInt8Attrib(t, TS_ATTRIB_TEXT_DIRECTION, TS_DEFAULT_TEXT_DIRECTION,
                index, startIndex, endIndex, TRUE));
}

TsLineStyle
TsText_getUnderline(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_LINE_NONE);

    return(getTsInt8Attrib(t, TS_ATTRIB_UNDERLINE, TS_DEFAULT_UNDERLINE,
            index, startIndex, endIndex, FALSE));
}

TsColor
TsText_getUnderlineColor(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(t, TS_DEFAULT_UNDERLINE_COLOR);

    return(getTsColorAttrib(t, TS_ATTRIB_UNDERLINE_COLOR, TS_DEFAULT_UNDERLINE_COLOR,
            index, startIndex, endIndex, FALSE));
}

TsFixed
TsText_getWordSpacing(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsFixedAttrib(t, TS_ATTRIB_WORD_SPACING, TS_DEFAULT_WORD_SPACING,
                index, startIndex, endIndex, FALSE));
}

TsBool
TsText_getSubstitutionSuppression(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    return(getTsBoolAttrib(t, TS_ATTRIB_SUPPRESS_SUBSTITUTION, TS_DEFAULT_SUPPRESS_SUBSTITUTION,
                index, startIndex, endIndex, FALSE));
}

static void
TsText_eventHandler(TS_CONST void *textObj, TS_CONST void *sender, TsEvent event, TS_CONST void *data)
{
    TsText *t;

    if ((NULL == textObj) || (NULL == sender))
    {
        return;
    }

    TS_UNUSED_PARAMETER(data);

    t  = (TsText *)textObj;

    switch (event)
    {
    case TS_EVENT_FALLBACKLIST_UPDATED:
        TsText_sendMessage(t, TS_EVENT_TEXT_ATTRIBUTE_SHAPING_NEEDED, NULL);
        break;

    default:
        break;
    }
}



TsResult
TsText_setInternalFontStyle(TS_CONST TsText *t, TS_CONST TsFontStyle *value, TsInt32 startIndex, TsInt32 endIndex)
{
    TsObject obj;

    obj.init = NULL;
    obj.copy = copyFontStylePtr;
    obj.compare = NULL;
    obj.done = releaseFontStylePtr;

    return(TsText_setAttrib(t, TS_ATTRIB_INTERNAL_FONTSTYLE, sizeof(TsFontStyle *), &obj,
                &value, startIndex, endIndex, FALSE));
}

TsFontStyle *
TsText_getInternalFontStyle(TS_CONST TsText *t, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    void *ptr;
    TsBool needInternalFontStyle,isCFRPresent;
    TsFontStyle *fontStyle = NULL;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(t);

    if(TsText_length(t) == 0)
    {
        return TsText_getFontStyle(t, index, startIndex, endIndex);
    }

    needInternalFontStyle = (((t->fallbackList != NULL) && (TsFallbackList_getCount(t->fallbackList) != 0))) ? TRUE : FALSE;

    isCFRPresent = TS_GET_FLAG(t->properties, TS_TEXT_HAS_CFR_FONTSTYLE);

    if(isCFRPresent && !needInternalFontStyle)
    {
        fontStyle = TsText_getFontStyle(t, index, startIndex, endIndex);

        if(fontStyle == NULL)
            return NULL;

        if(TsFontStyle_isCFRfontStyle(fontStyle))
        {
            needInternalFontStyle = TRUE;
        }

        TsFontStyle_releaseHandle(fontStyle);
    }

    if(needInternalFontStyle)
    {
        ptr = TsText_getAttrib(t, TS_ATTRIB_INTERNAL_FONTSTYLE, index, startIndex, endIndex, FALSE);
        if (ptr != NULL)
        {
            return(TsFontStyle_copyHandle((*(TsFontStyle **)ptr)));
        }
    }

    if(isCFRPresent && !needInternalFontStyle)
    {
        return TsFontStyle_copyHandle(fontStyle);
    }
    else
    {
        return TsText_getFontStyle(t, index, startIndex, endIndex);
    }
}

TsResult
TsText_setFallbackList(TsText *t,  TsFallbackList *fallbackList)
{
    TsResult result;

    TS_RETURN_ERROR_IF_NULL(t, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_RETURN_ERROR_IF_NULL(fallbackList, TS_ERR_ARGUMENT_IS_NULL_PTR);

    if(t->fallbackList != NULL)
    {
        result = TsText_removeFallbackList(t);
        TS_CHECK_RESULT(result);
    }

    t->fallbackList = TsFallbackList_copyHandle(fallbackList);
    TsFallbackList_registerObserver(fallbackList, t, TsText_eventHandler);
    return TS_OK;
}

TsResult
TsText_removeFallbackList(TsText *t)
{
    TS_RETURN_ERROR_IF_NULL(t, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_RETURN_ERROR_IF_NULL(t->fallbackList, TS_ERR_FALLBACKLIST_NOT_SET);

    TsFallbackList_unregisterObserver(t->fallbackList, t);
    TsFallbackList_releaseHandle(t->fallbackList);

    t->fallbackList = NULL;

    return TS_OK;
}

TsFallbackList*
TsText_getFallbackList(TS_CONST TsText *t)
{
    TS_RETURN_NULL_IF_NULL(t);
    TS_RETURN_NULL_IF_NULL(t->fallbackList);

    return TsFallbackList_copyHandle(t->fallbackList);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */


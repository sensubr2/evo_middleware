/*****************************************************************************
 *
 *  tssimpletext.c - Implements TsSimpleText class derived from TsText.
 *
 *  Copyright (C) 2008, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tsresult.h"
#include "tstag.h"
#include "tstext.h"
#include "pvtext.h"
#include "tsstring.h"
#include "tsfontst.h"

#define TS_SIMPLE_TEXT_MODE            TsMakeTag('s', 't', 'c', 'm')


struct TsSimpleText_
{
    TsTag mode; /* Keep this first */
    TsInt32 length;
    TsFontStyle *fontStyle;
    TsString string;
    TsStringParams stringParams;
    TsMemMgr *memMgr;
    TsText *text;
};


static void
TsSimpleText_delete(void *data)
{
    TsMemMgr *memMgr;
    TsSimpleText *t;
    t = (TsSimpleText*)data;
    memMgr = t->memMgr;

    TsString_done(&(t->string));

    if (t->fontStyle != NULL)
        TsFontStyle_releaseHandle(t->fontStyle);

    TS_SET_MEMSTR(memMgr, "TsSimpleText_delete");
    TsMemMgr_free(memMgr, t);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}


static TsInt32
TsSimpleText_length(void *data)
{
    TsSimpleText *t;
    t = (TsSimpleText*)data;

    return(TsString_length(&(t->string)));
}


static TsUInt32
TsSimpleText_getChar(void *data, TsInt32 index)
{
    TsSimpleText *t;
    t = (TsSimpleText*)data;

    return(TsString_getChar(&(t->string), index));
}

TsResult
TsSimpleText_getString(void *data, void **buf, TsInt32 *nUnits, TsEncoding *encoding, TsInt32 *length, TsUInt32 *properties)
{
    TsSimpleText *t;

    t = (TsSimpleText *)data;

    return(TsString_getData(&t->string, buf, nUnits, encoding, length, properties));
}


static void *
TsSimpleText_getAttrib(void *data,  TsTag attribTag, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsSimpleText *t;
    t = (TsSimpleText*)data;

    /* Silence lint warnings */
    TS_UNUSED_PARAMETER(isParaAttrib);
    TS_UNUSED_PARAMETER(index);

    /* Attributes for simple strings always span the whole text */
    if (startIndex != NULL) *startIndex = TS_START_OF_TEXT;
    if (endIndex != NULL)   *endIndex = TS_END_OF_TEXT;

    switch(attribTag)
    {
    case TS_ATTRIB_ALIGNMENT:
        return(TS_ALIGN_LEFT);
    case TS_ATTRIB_FONTSTYLE:
    case TS_ATTRIB_INTERNAL_FONTSTYLE:
        return(&(t->fontStyle));
    case TS_ATTRIB_LANGUAGE:
        return(&(t->stringParams.language));
    case TS_ATTRIB_TEXT_DIRECTION:
        return(&(t->stringParams.direction));

    default:
        return(NULL);
    }
}


static TsResult
TsSimpleText_setAttrib(void *data, TsTag attribTag, TsSize size, TsObject *obj,
                       TS_CONST void *value, TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    /* Silence lint warnings */
    TS_UNUSED_PARAMETER(data);
    TS_UNUSED_PARAMETER(attribTag);
    TS_UNUSED_PARAMETER(size);
    TS_UNUSED_PARAMETER(obj);
    TS_UNUSED_PARAMETER(value);
    TS_UNUSED_PARAMETER(startIndex);
    TS_UNUSED_PARAMETER(endIndex);
    TS_UNUSED_PARAMETER(isParaAttrib);

    return(TS_ERR_FUNCTION_NOT_SUPPORTED);
}


static TsUInt32
TsSimpleText_getProperties(void *data)
{
    TsSimpleText *t;
    t = (TsSimpleText*)data;

    return(TsString_getProperties(&t->string));
}


static TsInt32
TsSimpleText_getParagraphCount(void *data)
{
    TS_UNUSED_PARAMETER(data); /* Silence lint warnings */
    return(1);
}


static TsResult
TsSimpleText_getParagraphRange(void *data, TsInt32 paragraph, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsSimpleText *t;
    t = (TsSimpleText*)data;

    if (paragraph > 1)
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    *startIndex = 0;
    *endIndex = t->length - 1;
    return(TS_OK);
}


static TsInt32
TsSimpleText_getParagraph(void *data, TsInt32 index)
{
    /* Silence lint warnings */
    TS_UNUSED_PARAMETER(data);
    TS_UNUSED_PARAMETER(index);

    return(0);
}



#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
void initSimpleTextFuncs(TsTextFuncs *tf)
{
    tf->deleteIt = TsSimpleText_delete;
    tf->getChar = TsSimpleText_getChar;
    tf->getString = TsSimpleText_getString;
    tf->getLength = TsSimpleText_length;
    tf->getAttrib =  TsSimpleText_getAttrib;
    tf->setAttrib = TsSimpleText_setAttrib;
    tf->getProperties = TsSimpleText_getProperties;
    tf->getParagraphCount = TsSimpleText_getParagraphCount;
    tf->getParagraphRange = TsSimpleText_getParagraphRange;
    tf->getParagraph = TsSimpleText_getParagraph;
}
#else
TS_CONST TsTextFuncs simpleTextFuncs =
{
    TsSimpleText_delete,
    TsSimpleText_getChar,
    TsSimpleText_getString,
    TsSimpleText_length,
    TsSimpleText_getAttrib,
    TsSimpleText_setAttrib,
    TsSimpleText_getProperties,
    TsSimpleText_getParagraphCount,
    TsSimpleText_getParagraphRange,
    TsSimpleText_getParagraph
};
#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES  */




/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */



TsResult
TsSimpleText_init(TS_CONST TsText *t, void *string, TsInt32 nUnits, TsEncoding encoding,
                  TsFontStyle *fontStyle, TS_CONST TsStringParams *stringParams)
{
    TsResult result;
    TsSimpleText *st;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(string);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle);

    st = (TsSimpleText*)t->data;
    if (st->mode != TS_SIMPLE_TEXT_MODE)
        return(TS_ERR_INVALID_MODE);

    result = TsString_set(&st->string, string, nUnits, encoding);
    if (result != TS_OK)
        return(result);

    st->length = TsString_length(&st->string);

    if (st->fontStyle != NULL)
        TsFontStyle_releaseHandle(st->fontStyle);

    st->fontStyle = TsFontStyle_copyHandle(fontStyle);
    if (stringParams == NULL)
    {
        st->stringParams.direction = TS_DEFAULT_TEXT_DIRECTION;
        st->stringParams.language = TS_DEFAULT_LANGUAGE;
    }
    else
    {
        st->stringParams = *stringParams;
    }

    return(TS_OK);
}


TsText *
TsSimpleText_new(TsMemMgr *memMgr)
{
    TsResult result;
    TS_CONST TsTextFuncs *funcs;
    TsSimpleText *t;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsTextFuncs funcTable;    /* function pointer table */
    initSimpleTextFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &simpleTextFuncs;
#endif

    TS_SET_MEMSTR(memMgr, "TsSimpleText_new");
    t = TsMemMgr_calloc(memMgr, 1, sizeof(TsSimpleText));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(t);

    t->memMgr = TsMemMgr_copyHandle(memMgr);
    result = TsString_initByCopy(&t->string, t->memMgr, NULL, 0, TS_UTF16);
    if (result != TS_OK)
    {
        TsSimpleText_delete(t); /* Klocwork reports 'unreachable code' here since TsString_initByCopy always returns TS_OK. */
        return(NULL);
    }

    /* Construct the base class and keep a pointer here for inheritance */
    t->text = TsText_newex(memMgr, funcs, t);
    if (t->text == NULL)
    {
        TsSimpleText_delete(t);
        return(NULL);
    }
    t->mode = TS_SIMPLE_TEXT_MODE;

    return(t->text);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

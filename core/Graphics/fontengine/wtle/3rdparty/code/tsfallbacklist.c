/*****************************************************************************
 *
 *  tsff_mgr.c - Implementation of TsFallbackList class.
 *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfallbacklist.h"
#include "pvfallbacklist.h"
#include "tsglypos.h"

static void removeFont(TS_CONST void *font_ref)
{
    TsFont *font;

    TS_RETURN_VOID_IF_NULL(font_ref);

    font = (TsFont *)*((TsFont **)font_ref);
    TsFont_releaseHandle(font);
}

TsFallbackList *
TsFallbackList_new(TsMemMgr *memMgr)
{
    TsFallbackList *fallbackList;

    TS_SET_MEMSTR(memMgr, "TsFallbackList_newex");
    fallbackList = TsMemMgr_malloc(memMgr, sizeof(TsFallbackList));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(fallbackList);

    fallbackList->memMgr = TsMemMgr_copyHandle(memMgr);
    fallbackList->refCount = 0;
    fallbackList->observerCount = 0;

    if(TsDynamicArray_initex(&fallbackList->observers, memMgr, sizeof(TsObserverInfo),
                        NULL,
                        NULL,
                        NULL,
                        NULL) != TS_OK)
    {
        TsFallbackList_delete(fallbackList);
        return NULL;
    }

    if(TsDynamicArray_initex(&fallbackList->fallbackFonts, memMgr, sizeof(TsFont *),
                                    NULL,
                                    NULL,
                                    NULL,
                                    (void (*)(void *)) removeFont) != TS_OK)
    {
        TsFallbackList_delete(fallbackList);
        return NULL;
    }

    return(TsFallbackList_copyHandle(fallbackList));
}

void
TsFallbackList_delete(TsFallbackList *fallbackList)
{
    TS_RETURN_VOID_IF_NULL(fallbackList);

    if(fallbackList->refCount <= 1)
    {
        TsMemMgr *memMgr;
        memMgr = fallbackList->memMgr;

        TS_SET_MEMSTR(memMgr, "TsFallbackList_delete (observers)");
        TsDynamicArray_done(&fallbackList->observers);
        TS_SET_MEMSTR(memMgr, "TsFallbackList_delete (fallbackFonts)");
        TsDynamicArray_done(&fallbackList->fallbackFonts);

        TS_SET_MEMSTR(memMgr, "TsFallbackList_delete");
        TsMemMgr_free(memMgr, fallbackList);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        fallbackList->refCount--;
    }
}

TsFallbackList *
TsFallbackList_copyHandle(TsFallbackList * fallbackList)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackList);

    fallbackList->refCount++;

    return(fallbackList);
}

void
TsFallbackList_releaseHandle(TsFallbackList * fallbackList)
{
    TsFallbackList_delete(fallbackList);
}

TsResult
TsFallbackList_registerObserver(TsFallbackList * fallbackList, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fallbackList);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    fallbackList->observerCount++;

    TS_SET_MEMSTR(fallbackList->memMgr, "TsFallbackList_registerObserver (growing observers array)");
    if (-1 == TsDynamicArray_append(&fallbackList->observers, &oi))
    {
        return(TS_ERR);
    }

    return(TS_OK);
}

TsResult
TsFallbackList_unregisterObserver(TsFallbackList *fallbackList, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fallbackList);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&fallbackList->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&fallbackList->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            TsBool removed;

            fallbackList->observerCount--;

            removed = TsDynamicArray_remove(&fallbackList->observers, i);

            return((removed) ? (TS_OK) : (TS_ERR_ARGUMENT_OUT_OF_RANGE));
        }
    }

    /* Did not find matching observer */
    return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
}

TsResult
TsFallbackList_addFont(TsFallbackList *fallbackList, TsInt32 index, TsFont *font)
{
    TsInt32 length;
    TsFallbackMessageData data;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fallbackList);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(font);

    if(TsDynamicArray_find(&fallbackList->fallbackFonts, &font) == NULL)
    {
        length = TsDynamicArray_length(&fallbackList->fallbackFonts);

        if ((index < 0) || (index > length))
            return TS_ERR_ARGUMENT_OUT_OF_RANGE;
        else if (index < length)
            TsDynamicArray_insertBefore(&fallbackList->fallbackFonts, &font, index);
        else
            TsDynamicArray_append(&fallbackList->fallbackFonts, &font);

        TsFont_copyHandle(font);

        data.index = index;
        data.length = fallbackList->fallbackFonts.length;

        TsFallbackList_sendMessage(fallbackList, TS_EVENT_FALLBACKLIST_UPDATED, &data);

        return TS_OK;
    }
    else
    {
        return TS_ERR_FALLBACKLIST_DUPLICATE_FONT;
    }
}

TsFont*
TsFallbackList_getFont(TS_CONST TsFallbackList *fallbackList, TsInt32 index)
{
    TsFont *font;
    TsFont **element;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackList);

    element = TsDynamicArray_element(&fallbackList->fallbackFonts, index);
    TS_RETURN_NULL_IF_NULL(element);

    font = (TsFont *)*element;
    return TsFont_copyHandle(font);
}

TsResult
TsFallbackList_removeFont(TsFallbackList *fallbackList, TsInt32 index)
{
    TsFallbackMessageData data;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fallbackList);

    if(TsDynamicArray_remove(&fallbackList->fallbackFonts, index))
    {
        data.index = index;
        data.length = fallbackList->fallbackFonts.length;

        TsFallbackList_sendMessage(fallbackList, TS_EVENT_FALLBACKLIST_UPDATED, &data);
        return TS_OK;
    }

    return TS_ERR_FALLBACKLIST_FONT_NOT_FOUND;
}

TsResult
TsFallbackList_removeAll(TsFallbackList *fallbackList)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fallbackList);

    TsDynamicArray_done(&fallbackList->fallbackFonts);

    TsFallbackList_sendMessage(fallbackList, TS_EVENT_FALLBACKLIST_UPDATED, NULL);
    return TS_OK;
}

TsInt32
TsFallbackList_getCount(TS_CONST TsFallbackList *fallbackList)
{
    if(fallbackList == NULL)
        return -1;

    return TsDynamicArray_length(&fallbackList->fallbackFonts);
}

void
TsFallbackList_sendMessage(TS_CONST TsFallbackList *fallbackList, TsEvent event, TS_CONST TsFallbackMessageData *data)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fallbackList);

    if (fallbackList->observerCount > 0)
    {
        TsLength len = TsDynamicArray_length(&fallbackList->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&fallbackList->observers, i);

            if ((oi != NULL) && (oi->callback != NULL))
            {
                oi->callback(oi->observer, fallbackList, event, (void *)data);
            }
        }
    }
}

TsFont*
TsFallbackList_mapCharVariant(TS_CONST TsFallbackList *fallbackList, TsInt32 charID, TsInt32 varSelector, TsTag language, TsInt32 *glyphID)
{
    TsInt32 glyph;
    TsInt32 i;
    TsFont *fallBackFont;
    TsInt32 fb_count;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackList);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyphID);

    *glyphID = TsGlyphID_MissingGlyph;

    fb_count = fallbackList->fallbackFonts.length;

    for(i = 0; i < fb_count; i++)
    {
        fallBackFont = TsFallbackList_getFont(fallbackList, i);
        if(fallBackFont != NULL)
        {
            TsFont *fallbackCfrFont;
            fallbackCfrFont = TsFont_mapCharVariantExtended(fallBackFont, charID, varSelector, language, &glyph);

            TsFont_releaseHandle(fallBackFont);

            if(fallbackCfrFont != NULL)
            {
                if(!TS_IS_MISSING_GLYPH(glyph))
                {
                    *glyphID = glyph;
                    return fallbackCfrFont;
                }
                TsFont_releaseHandle(fallbackCfrFont);
            }
        }
    }

    return NULL;
}

TsFont*
TsFallbackList_mapChar(TS_CONST TsFallbackList *fallbackList, TsInt32 charID, TsTag language, TsInt32 *glyphID)
{
    TsInt32 glyph;
    TsInt32 i;
    TsFont *fallBackFont;
    TsInt32 fb_count;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackList);
    TS_RETURN_NULL_IF_NULL(glyphID);

    *glyphID = TsGlyphID_MissingGlyph;

    fb_count = fallbackList->fallbackFonts.length;

    for(i = 0; i < fb_count; i++)
    {
        fallBackFont = TsFallbackList_getFont(fallbackList, i);
        if(fallBackFont != NULL)
        {
            TsFont *fallbackCfrFont;
            fallbackCfrFont = TsFont_mapCharExtended(fallBackFont, charID, language , &glyph);
            TsFont_releaseHandle(fallBackFont);

            if(fallbackCfrFont != NULL)
            {
                if(!TS_IS_MISSING_GLYPH(glyph))
                {
                    *glyphID = glyph;
                    return fallbackCfrFont;
                }
                TsFont_releaseHandle(fallbackCfrFont);
            }
        }
    }

    return NULL;
}

TsFont*
TsFallbackList_mapChars(TS_CONST TsFallbackList *fallbackList, TsInt32 *charIDs, TsTag language, TsInt32 numChars, TsInt32 *glyphIDs, TsInt32 *maxNumMatched)
{
    TsInt32 i;
    TsFont *fallBackFont;
    TsInt32 fb_count;
    TsFont *matchedFont;
    TsInt32 numMatched;
    TsInt32 *matchedGlyphIds;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackList);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(charIDs);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyphIDs);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(maxNumMatched);

    matchedGlyphIds = TsMemMgr_calloc(fallbackList->memMgr, numChars, sizeof(TsInt32));
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(matchedGlyphIds);

    *maxNumMatched = 0;
    matchedFont = NULL;
    fb_count = fallbackList->fallbackFonts.length;

    for(i = 0; i < fb_count; i++)
    {
        fallBackFont = TsFallbackList_getFont(fallbackList, i);
        if(fallBackFont != NULL)
        {
            TsFont *fallbackCfrFont;
            numMatched = 0;

            fallbackCfrFont = TsFont_mapChars(fallBackFont, charIDs, language, numChars, matchedGlyphIds, &numMatched);
            TsFont_releaseHandle(fallBackFont);

            if(fallbackCfrFont != NULL)
            {
                if(numMatched > *maxNumMatched)
                {
                    TS_MEMCPY(glyphIDs, matchedGlyphIds, numChars * sizeof(TsInt32));

                    if(matchedFont != NULL)
                    {
                        TsFont_releaseHandle(matchedFont);
                    }

                    matchedFont = TsFont_copyHandle(fallbackCfrFont);
                    *maxNumMatched = numMatched;
                    if(*maxNumMatched == numChars)
                    {
                        TsFont_releaseHandle(fallbackCfrFont);
                        break;
                    }
                }
                TsFont_releaseHandle(fallbackCfrFont);
            }
        }
    }

    TsMemMgr_free(fallbackList->memMgr, matchedGlyphIds);
    return matchedFont;
}

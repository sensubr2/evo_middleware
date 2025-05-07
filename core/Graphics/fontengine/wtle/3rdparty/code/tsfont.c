/*****************************************************************************
 *
 *  tsfont.c - Implementation of TsFont class.
 *
 *  Copyright (C) 2003-2005, 2011, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfont.h"
#include "tsfntref.h"
#include "pvfont.h"
#include "tsglypos.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

typedef struct
{
    TsTag language;
    TsFont *font;
} TsLangFM;

static TsInt32
TsLangFM_compare(void *v1, void *v2)
{
    TsLangFM *objectOne, *objectTwo;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(v1, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(v2, -1);

    objectOne = (TsLangFM *)v1;
    objectTwo = (TsLangFM *)v2;
    return(objectOne->language != objectTwo->language);
}

static void
TsLangFM_done(void *v)
{
    TsLangFM *object;

    TS_RETURN_VOID_IF_NULL(v);
    object = (TsLangFM *)v;

    if(object->font!=NULL)
    {
        TsFont_releaseHandle(object->font);
    }
}

TsFont *
TsFont_newex(TsMemMgr *memMgr, TS_CONST TsFontFuncs *funcs, void *data)
{
    TsFont *font;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);

    TS_SET_MEMSTR(memMgr, "TsFont_newex");
    font = TsMemMgr_calloc(memMgr, 1, sizeof(TsFont));
    TS_CLEAR_MEMSTR(memMgr);
    if (font == NULL)
        funcs->deleteIt(data);
    TS_RETURN_NULL_IF_NULL(font);

    font->memMgr = TsMemMgr_copyHandle(memMgr);
    font->data = data;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    font->funcTable = *funcs;
    font->funcs = &font->funcTable;
#else
    font->funcs = funcs;
#endif

#ifndef TS_NO_OPENTYPE
    font->layoutManager = TsOtLayoutManager_new(memMgr);
    if (font->layoutManager == NULL)
    {
        TsFont_delete(font);
        return (NULL);
    }
#endif /* TS_NO_OPENTYPE */

#ifdef TS_USE_EXTERNAL_USERDATA
    font->externalUserData.deleteIt = NULL;
    font->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsFont, (void*)font, &font->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsFont_delete(font);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsFont_copyHandle(font));
}

TsFont *
TsFont_new(TS_CONST TsFontFuncs *funcs, void *data)
{
    return(TsFont_newex(NULL, funcs, data));
}



#ifndef TS_NO_OPENTYPE

static TsBool
compare_equal(void *v1, void *v2)
{
    TS_UNUSED_PARAMETER(v1);
    TS_UNUSED_PARAMETER(v2);
    return TRUE;
}

static TsFont *
TsFont_doNothingCopyHandle(TsFont *font)
{
    return (font);
}

static void
TsFont_doNothingReleaseHandle(TsFont *font)
{
    TS_UNUSED_PARAMETER(font);
}

TsOtLayout *
TsFont_findOtLayout(TsFont *font, TsTag script, TsTag langSys)
{
    TsOtFont otFont;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);

    if(font->cfrFonts != NULL)
    {
        return NULL;
    }

    otFont.fontData = font;
    otFont.holdHandle = (void (*)(void *))TsFont_doNothingCopyHandle;
    otFont.releaseHandle = (void (*)(void *))TsFont_doNothingReleaseHandle;
    otFont.compare = (TsBool (*)(void *, void *))compare_equal;
    otFont.getTable = (void *(*)(void *, TsUInt32))TsFont_getTable;
    otFont.releaseTable = (TsResult (*)(void *, void *))TsFont_releaseTable;
    return(TsOtLayoutManager_findOtLayout(font->layoutManager,
                                          &otFont, script, langSys));
}

#endif /* TS_NO_OPENTYPE */

TsFontStyle *
TsFont_createFontStyle(TsFont *font, TS_CONST TsFontParam *param)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(param);

    return(font->funcs->createFontStyle(font->data, param, font));
}

void
TsFont_delete(TsFont *font)
{
    TsUInt32 componentIndex;
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(font);

    if (font->refCount <= 1)
    {
        TsMemMgr *memMgr;

        memMgr = font->memMgr;
        TS_DELETE_EXTERNAL_USERDATA(font);

        TS_STORE_MEMSTR(memMgr);

#ifndef TS_NO_OPENTYPE
        if (font->layoutManager != NULL)
        {
            font->refCount++;   /* just so TsFont_releaseTable will not delete */
            TsOtLayoutManager_deleteAll(font->layoutManager);
            font->refCount--;   /* undo my slippery increment from above */
            TsOtLayoutManager_delete(font->layoutManager);
        }
#endif /* TS_NO_OPENTYPE */

        if(font->cfrFonts != NULL)
        {
            for(componentIndex = 0; componentIndex < font->cfcCount; componentIndex++)
            {
                if(font->cfrFonts[componentIndex] != NULL)
                    TsDynamicArray_delete(font->cfrFonts[componentIndex]);
            }
            TS_SET_MEMSTR(memMgr, "TsFont_delete (cfrFonts)");
            TsMemMgr_free(memMgr, font->cfrFonts);
        }

        font->funcs->deleteIt(font->data);
        TS_SET_MEMSTR(memMgr, "TsFont_delete");
        TsMemMgr_free(memMgr, font);
        TS_RESTORE_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        font->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(font);
    }
}

TsFont *
TsFont_copyHandle(TsFont *font)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);

    font->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(font);

    return (font);
}

void
TsFont_releaseHandle(TsFont *font)
{
    TsFont_delete(font);
}

TsBool
TsFont_isCFRFont(TS_CONST TsFont *font)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(font, FALSE);

    return ((font->cfrFonts != NULL)? TRUE:FALSE);
}

TsFont *
TsFont_getCfeElement(TS_CONST TsFont *font, TsIndex componentIndex, TsTag language)
{
    TsDynamicArray *cfcArray;
    TsLangFM langFM, *plangFM;
    TsChar *plang;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font->cfrFonts);

    langFM.language = language;
    cfcArray = font->cfrFonts[componentIndex];

    if(cfcArray != NULL)
    {
        plangFM = TsDynamicArray_find(cfcArray, &langFM);
        if(plangFM != NULL)
            return(TsFont_copyHandle(plangFM->font));
    }
    else
    {
    /* If the dynamic array of component fonts is not found then create it */
        cfcArray = TsDynamicArray_new(font->memMgr, sizeof(TsLangFM),
                        NULL,
                        NULL,
                        TsLangFM_compare,
                        TsLangFM_done);
        font->cfrFonts[componentIndex] = cfcArray;
    }

    plang = TsTag_langToBCP47(language);
    langFM.font = font->funcs->getCfeElement(font->data, componentIndex, plang);

    if(langFM.font == NULL)
        return NULL;

    TsDynamicArray_append(cfcArray, &langFM);

    return TsFont_copyHandle(langFM.font);
}

TsSize TsFont_getNameLength(TS_CONST TsFont *font)
{
    TS_ASSERT(font != NULL);
    if (font == NULL)
        return 0;

    return(font->funcs->getName(font->data, 0, NULL));
}

TsSize
TsFont_getName(TS_CONST TsFont *font, TsSize capacity, TsChar *buffer)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(font, 0);

    return(font->funcs->getName(font->data, capacity, buffer));
}


TsSize TsFont_getFamilyNameLength(TS_CONST TsFont *font)
{
    TS_ASSERT(font != NULL);
    if (font == NULL)
        return 0;

    return(font->funcs->getName(font->data, 0, NULL));
}

TsSize
TsFont_getFamilyName(TS_CONST TsFont *font, TsSize capacity, TsChar *buffer)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(font, 0);

    return(font->funcs->getFamilyName(font->data, capacity, buffer));
}

TsSize
TsFont_getNumEmbeddedFonts(TS_CONST TsFont *font)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(font, 0);

    return(font->funcs->getNumEmbeddedFonts(font->data));
}

TsBool
TsFontSpec_isEqual(TS_CONST TsFontSpec *spec1, TS_CONST TsFontSpec *spec2)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(spec1, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(spec2, FALSE);

    return (TsBool)(TsResource_isEqual(&spec1->resource, &spec2->resource) &&
                    (spec1->index == spec2->index));
}

void *
TsFont_getTable(TsFont *font, TsTag tag)
{
    TsTableList *entry;
    void *table;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);

    if(font->cfrFonts != NULL)
    {
        return NULL;
    }

    entry = font->tables;
    while (entry != NULL)
    {
        if (entry->tag == tag)
        {
            entry->refCount++;
            return (entry->table);
        }
        entry = entry->next;
    }

    table = font->funcs->getTable(font->data, tag);

    if (table != NULL)
    {
        TsTableList *newEntry;

        TS_SET_MEMSTR(font->memMgr, "TsFont_getTable");
        newEntry = TsMemMgr_malloc(font->memMgr, sizeof(*newEntry));
        TS_CLEAR_MEMSTR(font->memMgr);

        if (newEntry == NULL)
        {
            TS_PRINTF_DEBUG(("TsFont_getTable: Cannot allocate new entry .\n"));
            (void)font->funcs->releaseTable(font->data, table);
            table = NULL;
        }
        else
        {
            newEntry->next = font->tables;
            newEntry->refCount = 1;
            newEntry->tag = tag;
            newEntry->table = table;
            font->tables = newEntry;
        }
    }
    return (table);
}

TsResult
TsFont_releaseTable(TsFont *font, TS_CONST void *table)
{
    TsTableList *entry;
    TsTableList *prev;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(font);

    if(font->cfrFonts != NULL)
    {
        return TS_ERR_FUNCTION_NOT_SUPPORTED;
    }

    result = TS_OK;

    entry = font->tables;
    prev = NULL;

    while (entry != NULL)
    {
        if (entry->table == table)
        {
            entry->refCount--;
            break;
        }
        prev = entry;
        entry = entry->next;
    }
    if (entry == NULL)
    {
        TS_PRINTF_DEBUG(("TsFont_releaseTable: Cannot find table to release .\n"));
        return (TS_ERR);
    }
    if (entry->refCount < 1)
    {
        if (prev == NULL)
        {
            font->tables = entry->next;
        }
        else
        {
            prev->next = entry->next;
        }
        result = font->funcs->releaseTable(font->data, entry->table);
        TS_SET_MEMSTR(font->memMgr, "TsFont_releaseTable");
        TsMemMgr_free(font->memMgr, entry);
        TS_CLEAR_MEMSTR(font->memMgr);
    }

    return (result);
}


TsFont *
TsFont_mapCharExtended(TsFont *font, TsInt32 charID, TsTag language, TsInt32 *glyphID)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyphID);

    if(font->cfrFonts != NULL)
    {
        TsInt32 componentIndex;
        TsChar *langP;

        langP = TsTag_langToBCP47(language);

        result = font->funcs->mapCharCFR(font->data, charID, langP, glyphID, &componentIndex);
        TS_RETURN_NULL_IF_ERROR(result);

        return TsFont_getCfeElement(font, componentIndex, language);
    }
    else        /* Call TsFont_mapChar in case of normal fonts */
    {
        result = TsFont_mapChar(font, charID, glyphID);
        TS_RETURN_NULL_IF_ERROR(result);

        return TsFont_copyHandle(font);
    }
}

TsFont *
TsFont_mapCharVariantExtended(TsFont *font, TsInt32 charID, TsInt32 varSelector, TsTag language, TsInt32 *glyphID)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyphID);

    if(font->cfrFonts != NULL)
    {
        TsInt32 componentIndex;
        TsChar *langP;

        langP = TsTag_langToBCP47(language);

        result = font->funcs->mapCharVariantCFR(font->data, charID, varSelector, langP, glyphID, &componentIndex);
        TS_RETURN_NULL_IF_ERROR(result);

        return (TsFont_getCfeElement(font, componentIndex, language));
    }
    else        /* Call TsFont_mapCharVariant in case of normal fonts */
    {
        result = TsFont_mapCharVariant(font, charID, varSelector, glyphID);
        TS_RETURN_NULL_IF_ERROR(result);

        return TsFont_copyHandle(font);
    }
}

static TsInt32
mapChars(TsFont *font, TS_CONST TsInt32 *charIDs, TsInt32 numChars, TsInt32 *glyphIDs)
{
    TsResult result;
    TsInt32 glyphID;
    TsInt32 i;
    TsInt32 charID;
    TsInt32 numMatched = 0;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(charIDs, -1);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(glyphIDs, -1);

    for(i= 0; i < numChars; i++)
    {
        charID = charIDs[i];
        glyphID = TsGlyphID_NOP;

        if(charID != 0)
        {
            result = TsFont_mapChar(font, charID, &glyphID);
            if(TS_IS_ERROR(result))
                return 0;

            if(!TS_IS_MISSING_GLYPH(glyphID))
            {
                if(i == 0)      /* Matching base character given more preference */
                    numMatched += 11;
                else
                    numMatched++;
            }
        }

        glyphIDs[i] = glyphID;
    }

    return numMatched;
}

#define MAX_DECOMPOSITION 4

TsFont*
TsFont_mapChars(TsFont *font, TsInt32 *charIDs, TsTag language, TsInt32 numChars, TsInt32 *glyphIDs, TsInt32 *maxNumMatched)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(charIDs);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyphIDs);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(maxNumMatched);

    if(font->cfrFonts != NULL)
    {
        TsInt32 componentIndex;
        TsResult result;
        TsFont *cfeFont;
        TsChar *langP;
        TsUInt16 pGlyphIDs[MAX_DECOMPOSITION];

        langP = TsTag_langToBCP47(language);

        TS_MEMSET(pGlyphIDs, 0, sizeof(TsUInt16) * MAX_DECOMPOSITION);

        result = font->funcs->mapCharsCFR(font->data, charIDs, langP, pGlyphIDs, &componentIndex);
        TS_RETURN_NULL_IF_ERROR(result);

        cfeFont = TsFont_getCfeElement(font, componentIndex, language);
        TS_ASSERT_AND_RETURN_NULL_IF_NULL(cfeFont);

        while(--numChars >= 0)
        {
            glyphIDs[numChars] = (TsInt32)pGlyphIDs[numChars];
            if(!TS_IS_MISSING_GLYPH(glyphIDs[numChars]))
            {
                if(numChars == 0) /* Matching base character given more preference (+10) */
                    *maxNumMatched += 11;
                else
                    *maxNumMatched += 1;
            }
        }
        return cfeFont;
    }
    else
    {
        *maxNumMatched = mapChars(font, charIDs, numChars, glyphIDs);
        return TsFont_copyHandle(font);
    }
}

TsResult
TsFont_mapChar(TsFont *font, TsInt32 charID, TsInt32 *glyphID)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(font);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    if(font->cfrFonts != NULL)
    {
        *glyphID = 0;
        return TS_ERR_FUNCTION_NOT_SUPPORTED;
    }

#ifdef TS_USE_CMAP_CACHE
    /* Check cache for a match */
    if (charID > 0 && charID <= 0xFFFF)
    {
        TsCmapEntry *entry;
        TsResult result;

        result = TS_OK;

        entry = &font->cmapCache[charID & 0x00FF];
        if (entry->charID == charID)
        {
            *glyphID = entry->glyphID;
        }
        else
        {
            /* Not a match so map the character */
            result = font->funcs->mapChar(font->data, charID, glyphID);

            /* If this value can be cached then do it */
            if (result == TS_OK && *glyphID >=0 && *glyphID <= 0xFFFF)
            {
                entry->charID = (TsUInt16)charID;
                entry->glyphID = (TsUInt16)*glyphID;
            }
        }

        return(result);
    }
    else
#endif /* TS_USE_CMAP_CACHE */
    {
        return(font->funcs->mapChar(font->data, charID, glyphID));
    }
}

TsResult
TsFont_mapCharVariant(TS_CONST TsFont *font, TsInt32 charID, TsInt32 varSelector, TsInt32 *glyphID)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(font);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    if(font->cfrFonts != NULL)
    {
        *glyphID = 0;
        return TS_ERR_FUNCTION_NOT_SUPPORTED;
    }

    return font->funcs->mapCharVariant(font->data, charID, varSelector, glyphID);
}

TsBool
TsFont_getBoolMetric(TS_CONST TsFont *font, TsFontDesignMetric metric)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(font, FALSE);

    return(font->funcs->getBoolMetric(font->data, metric));
}

TsExternalUserData *
TsFont_getExternalUserdata(TsFont *font)
{
    TS_RETURN_EXTERNAL_USERDATA(font);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

/* ------------------------------------------------------------------------- */
/*
   this is needed for Sun builds and is used just to cause certain undefined
   references which will pull objects from archive libraries into dynamically
   linked library
*/
void
TsFont_DontEverCallThisFunction(void)
{
    /*lint -fsp Turn off specific walks (which will generate several messages about using NULL pointers). */
    TsOtOS_2_init(NULL, NULL, NULL);
    TsOtHhea_init(NULL, NULL, NULL);
    /*lint +fsp */
}

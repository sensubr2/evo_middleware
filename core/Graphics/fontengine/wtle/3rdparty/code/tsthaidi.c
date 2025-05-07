/*****************************************************************************
 *
 *  tsthaidi.c - Thai dictionary support
 *
 *  Copyright (C) 2004-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

#include "tsdynarr.h"
#include "tsmem.h"
#include "tsrsrc.h"
#include "tsshapertext.h"
#include "tsthaidi.h"
#include "tsmmap.h"

/**************************************************************************
   Defining the following macro will cause problems with the cursor test.
   This is logged as WTL-265.
   It is just a testing issue and has nothing to do with functionality.
 **************************************************************************/
#undef TS_MEMORY_MAP_THAI_DICTIONARY_FILE_DEBUG /* just a local debug print statement */

#define TS_GET_UINT32(a)  \
           ( ((TsUInt32) *(TsByte *)(a) << 24)     |  \
             ((TsUInt32) *((TsByte *)(a)+1) << 16) |  \
             ((TsUInt32) *((TsByte *)(a)+2) << 8)  |  \
              (TsUInt32) *((TsByte *)(a)+3) )


/*#define CHECK_SORT*/
/*#define CHECK_SORT_2*/
/*#define DEBUG_MATCH*/
/*#define DICT_DEBUG*/
/*#define DUMP_SORT*/

/* ------------------------------------------------------------------------- */
/*                       Dictionary processing                               */
/* ------------------------------------------------------------------------- */

/*
    This maps Unicode U+0E01 through Unicode U+0E5B to
    TIS620 0xA1 through TIS620 0xFB, respectively.

    The Thai range of TIS620 is defined by 0xA1 through 0xFB with four
    missing character codes, the undefined 0xDB, 0xDC, 0xDD, 0xDE.  Actually,
    the end of the range could be considered 0xFF with four other missing
    character codes, the undefined 0xFC, 0xFD, 0xFE, 0xFF.

    The Unicode Thai range is defined by U+0E00 through U+0E7F with the
    following missing or undefined character codes:
    U+0E00
    U+0E3B, U+0E3C, U+0E3D, U+0E3E (correspond to TIS620 0xDB -> 0xDE)
    U+0E5C, U+0E5D, U+0E5E, U+0E5F (correspond to TIS620 0xFC -> 0xFF)
    U+0E60 through U+0E7F  **(NOTE: these are outside TIS620 conversion range)
 */

/* #define Unicode_Thai_to_TIS620(c) (TsByte)(((c) - 0x0d60) & 0x00ff) */
#define Unicode_Thai_to_TIS620(c) (((0x0E00 <= c) && (c <= 0x0E7f)) ? (TsByte)(((c) - 0x0d60) & 0x00ff) : (TsByte)(c))

/* #define TIS620_to_Unicode_Thai(c) ((TsUInt32)(c) + 0x0d60) */

TsThaiDict *
TsThaiDict_new(TsMemMgr *memMgr, TS_CONST TsResource *resource)
{
    TsThaiDict *dict;

    TS_SET_MEMSTR(memMgr, "TsThaiDict_new");
    dict = TsMemMgr_malloc(memMgr, sizeof(TsThaiDict));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(dict);
    TS_MEMSET(dict, 0, sizeof(TsThaiDict));

    dict->memMgr = TsMemMgr_copyHandle(memMgr);

    if (TsThaiDict_init(dict, resource) != TS_OK)
    {
        TsMemMgr_releaseHandle(memMgr);
        TS_SET_MEMSTR(memMgr, "TsThaiDict_new");
        TsMemMgr_free(memMgr, dict);
        TS_CLEAR_MEMSTR(memMgr);
        dict = NULL;
    }

    return(dict);
}

void
TsThaiDict_delete(TsThaiDict *dict)
{
    TsMemMgr *memMgr;

    TS_RETURN_VOID_IF_NULL(dict);

    memMgr = dict->memMgr;

    TsThaiDict_done(dict);

    TS_SET_MEMSTR(memMgr, "TsThaiDict_delete");
    TsMemMgr_free(memMgr, dict);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

TsResult TsThaiDict_init(TsThaiDict *dict, TS_CONST TsResource *resource)
{
    TS_RETURN_ERROR_IF_NULL(dict, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_RETURN_ERROR_IF_NULL(resource, TS_ERR_ARGUMENT_IS_NULL_PTR);

    if (dict->resource != NULL)
    {
        if (TsResource_isEqual(dict->resource, resource))
            return(TS_OK);
    }

    TsThaiDict_done(dict);

    TS_SET_MEMSTR(dict->memMgr, "TsThaiDict_init");
    dict->resource = TsMemMgr_malloc(dict->memMgr, sizeof(TsResource));
    TS_CLEAR_MEMSTR(dict->memMgr);
    if (dict->resource == NULL)
    {
        TsThaiDict_done(dict);
        return(TS_ERR_MALLOC_FAIL);
    }
    else
    {
        TsResult result;
        result = TsResource_copy(dict->resource, resource);
        if (TS_OK != result)
        {
            TsMemMgr_free(dict->memMgr, dict->resource);
            dict->resource = NULL;
        }

        return result;
    }
}

void
TsThaiDict_done(TsThaiDict *dict)
{
#ifndef TS_MEMORY_MAP_THAI_DICTIONARY_FILE
    TsBool freeDictFile = FALSE;
#endif

    TS_RETURN_VOID_IF_NULL(dict);

    if (dict->resource != NULL)
    {
#ifndef TS_MEMORY_MAP_THAI_DICTIONARY_FILE
        if (dict->resource->type != TS_RESOURCETYPE_MEMORY)
            freeDictFile = TRUE;
#endif

        TsResource_done(dict->resource);

        TS_SET_MEMSTR(dict->memMgr, "TsThaiDict_done");
        TsMemMgr_free(dict->memMgr, dict->resource);
        dict->resource = NULL;
        TS_CLEAR_MEMSTR(dict->memMgr);
    }

    TS_RETURN_VOID_IF_NULL(dict->dictFile);

#ifndef TS_MEMORY_MAP_THAI_DICTIONARY_FILE
    if (freeDictFile)
    {
        /* WTLE allocated the memory */
        TS_SET_MEMSTR(dict->memMgr, "TsThaiDict_done");
        TsMemMgr_free(dict->memMgr, dict->dictFile);
        TS_CLEAR_MEMSTR(dict->memMgr);
        dict->dictFile = NULL;
    }
#else
    TsMappedFile_delete((TsMappedFile *)dict->dictFile);
#endif
}

#if !defined(TS_MEMORY_MAP_THAI_DICTIONARY_FILE) || defined(TESTING_THAI_FILE_IN_MEMORY)
/*lint -e{715} suppress "fileMgr not referenced" for this declaration (in case the macros do not use it) */
#ifndef TESTING_THAI_FILE_IN_MEMORY
static
#endif
void *
TsThaiDict_loadDictIntoMemory(TsMemMgr *memMgr, TsChar *path, TsLength *length_p, void *fileMgr)
{
    FILE *fp;

    *length_p = 0; /* initialize output */

    TS_UNUSED_PARAMETER(fileMgr);

    fp = TS_FOPEN(path, "rb", fileMgr);
    if (fp == NULL)
    {
        TS_PRINTF_DEBUG(("could not open file %s\n", path));
        return(NULL);
    }
    else
    {
        void *memLoc;
        TsLength length;

        TS_FSEEK(fp, 0, SEEK_END, fileMgr);
        length = TS_FTELL(fp, fileMgr);
        if (length == -1)
        {
            TS_FCLOSE(fp, NULL);
            return(NULL);
        }
        TS_REWIND(fp, fileMgr);

        TS_SET_MEMSTR(memMgr, "TsThaiDict_loadDictIntoMemory");
        memLoc = TsMemMgr_malloc(memMgr, (TsUInt32)length);
        TS_CLEAR_MEMSTR(memMgr);
        if (memLoc == NULL)
        {
            TS_PRINTF_DEBUG(("could not allocate memory for file %s\n", path));
        }
        else
        {
            TsSize numRead;
            numRead = TS_FREAD(memLoc, 1, (TsUInt32)length, fp, fileMgr);
            if (numRead != (TsSize)length)
            {
                TS_PRINTF_DEBUG(("file read error\n"));
                TsMemMgr_free(memMgr, memLoc);
                memLoc = NULL;
            }
            else
                *length_p = length;
        }
        TS_FCLOSE(fp, fileMgr);

        return(memLoc);
    }
}
#endif

static TsResult
verifyChecksum(TS_CONST TsByte *data, TsInt32 lengthIn32BitWords)
{
    TsUInt32 sum;
    TsInt32 i;

    sum = 0;
    for(i = 0; i < lengthIn32BitWords; i++)
    {
        sum += TS_GET_UINT32(&data[i * 4]);
    }

    /* confirm result */
    if(sum != 0)
        return (TS_ERR_BAD_CHECKSUM);
    else
        return (TS_OK);
}

static TsResult
parseHeader(TsThaiDict *dict, TsByte *dictFile, TsInt32 fileSize)
{
    TsResult result;
    TsInt32 lengthIn32BitWords;

    /* set default values here in case there is a problem */
    dict->trie = NULL;
    dict->idTag = 0;
    dict->version = 0;
    dict->offsetToTrieRecords = 0;
    dict->numTrieRecords = 0;
    dict->edgesInRootNode = 0;
    dict->longestWordLength = 0;

    /* confirm that the file is made up of 32 bit words */
    if((fileSize % 4) != 0)
        return (TS_ERR_BAD_CHECKSUM);

    /* check sum of 32 bit words */
    lengthIn32BitWords = fileSize / 4;

    result = verifyChecksum(dictFile, lengthIn32BitWords);
    TS_CHECK_RESULT(result);

    if (lengthIn32BitWords < 6)
        return (TS_ERR_INVALID_RESOURCE);

    dict->idTag               = TS_GET_UINT32(&dictFile[0 * 4]);
    dict->version             = TS_GET_UINT32(&dictFile[1 * 4]);
    dict->offsetToTrieRecords = TS_GET_UINT32(&dictFile[2 * 4]);
    dict->numTrieRecords      = TS_GET_UINT32(&dictFile[3 * 4]);
    dict->edgesInRootNode     = TS_GET_UINT32(&dictFile[4 * 4]);
    dict->longestWordLength   = TS_GET_UINT32(&dictFile[5 * 4]);

    if (dict->idTag !=  TsTag_Wtdd)
        return (TS_ERR_INVALID_RESOURCE);

    if (dict->version != TS_THAI_DICT_VERSION)
        return (TS_ERR_INVALID_RESOURCE);

    if ((dict->offsetToTrieRecords + dict->numTrieRecords + 1 /* 1 for checksum */) != (TsUInt32)lengthIn32BitWords)
        return (TS_ERR_INVALID_RESOURCE);

    dict->trie = &dictFile[(dict->offsetToTrieRecords * 4)];

    return (TS_OK);

}

TsBool
TsThaiDict_build(TsThaiDict *dict)
{
    TsResource *resource;

    TS_RETURN_VALUE_IF_NULL(dict, FALSE);

    if (dict->dictFile != NULL)
    {
        if (dict->trie != NULL)
            return(TRUE);
        else
            return(FALSE);
    }

    resource = dict->resource;
    TS_RETURN_VALUE_IF_NULL(resource, FALSE);

    dict->trie = NULL;

#ifdef TS_MEMORY_MAP_THAI_DICTIONARY_FILE
    dict->dictFile = TsMappedFile_new(dict->memMgr, resource->file.spec.path);
    if (dict->dictFile == NULL)
    {
        TS_PRINTF_DEBUG(("could not map file %s\n", resource->file.spec.path));
    }
    else
    {
#ifdef TS_MEMORY_MAP_THAI_DICTIONARY_FILE_DEBUG
        TS_PRINTF_DEBUG(("buildThaiTrie mmap @ addr 0x%x\n", (unsigned int)(((TsMappedFile *)dict->dictFile)->memptr)));
#endif
        parseHeader(dict, ((TsMappedFile *)dict->dictFile)->memptr, ((TsMappedFile *)dict->dictFile)->length);
    }
#else
    if (resource->type == TS_RESOURCETYPE_PATH)
    {
        void *memLoc;
        TsLength length;

        memLoc = TsThaiDict_loadDictIntoMemory(dict->memMgr, resource->file.spec.path, &length, resource->file.spec.fileMgr);

        TS_RETURN_VALUE_IF_NULL(memLoc, FALSE);

        dict->dictFile = memLoc;

        parseHeader(dict, dict->dictFile, (TsUInt32)length);
    }
    else
    {
        dict->dictFile = resource->file.mem.address;

        parseHeader(dict, dict->dictFile, (TsUInt32)resource->file.mem.length);
    }
#endif
    TS_RETURN_VALUE_IF_NULL(dict->dictFile, FALSE);
    TS_RETURN_VALUE_IF_NULL(dict->trie, FALSE);

    return(TRUE);
}


static TsInt32
findMatchingLength(TsThaiDict *dict, TsTextProcessInfo *info, TsUInt16 trieIndex, TsUInt16 textIndex, TsInt32 textLength, TsBool findShortestMatch)
{
    TsUInt16 i;
    TsUInt32 edge;
    TsByte flags;
    TsBool isEndOfWord, isLastSibling;
    TsUInt16 childIndex;
    TsUInt32 trieCharacter; /* TIS620 encoded */
    TsUInt32 infoCharacter; /* TIS620 encoded */
    TsInt32 wordLength;
    TsInt32 maxLength;

    i = trieIndex;
    maxLength = 0;
    do
    {
        edge = TS_GET_UINT32(&dict->trie[i * 4]);
        trieCharacter = edge & 0xFF;
        flags = (TsByte)((edge >> 8) & 0xFF);

        infoCharacter = Unicode_Thai_to_TIS620(info[textIndex].character);
        if (trieCharacter == infoCharacter)
        {
            isEndOfWord = flags & 0x01;
            childIndex = (TsUInt16)(edge >> 16);
            if (isEndOfWord)
            {
                maxLength = (textIndex + 1);
                if ((findShortestMatch) || (childIndex == 0))
                    return maxLength;
            }

            if((childIndex != 0) && ((textIndex + 1) < textLength))
            {
                wordLength = findMatchingLength(dict, info, childIndex, (TsUInt16)(textIndex + 1), textLength, findShortestMatch);
                maxLength = MAX(wordLength, maxLength);
                return maxLength;
            }
            return maxLength; /* if we got this far, we've done all we can do here (probably out of text) */
        } else if(trieCharacter > infoCharacter)
        {
            return maxLength; /* no chance of finding a match now */
        }
        isLastSibling = flags & 0x02;
        i++;
    } while(!isLastSibling);

    return maxLength;
}


static TsInt32
lengthOfShortestMatchingWord(TsThaiDict *dict,
                             TsTextProcessInfo *info, TsLength length)
{
    return findMatchingLength(dict, info, 1, 0, length, TRUE);
}

static TsInt32
lengthOfLongestMatchingWord(TsThaiDict *dict,
                            TsTextProcessInfo *info, TsLength length)
{
    return findMatchingLength(dict, info, 1, 0, length, FALSE);
}

typedef struct
{
    TsInt32 s;
    TsLength l;
} Ts_SL;

static TsInt32 Ts_SL_comp(void *objectOne, void *objectTwo)
{
    Ts_SL *one;
    Ts_SL *two;
    one = (Ts_SL *)objectOne;
    two = (Ts_SL *)objectTwo;
    return(one->s - two->s);
}

TsLength
TsThaiDict_markWordBoundaries(TsThaiDict *dict,
                   TsTextProcessInfo *info, TsLength start, TsLength length)
{
    TsResult result;
    TsLength saveStart, saveLength;
    TsLength min;
    TsBool restore;

    TS_RETURN_VALUE_IF_NULL(dict, 0);
    TS_RETURN_VALUE_IF_NULL(dict->dictFile, 0);

    saveStart = start;
    saveLength = length;
    min = length;
    result = TsDynamicArray_initex(&dict->best, dict->memMgr,  sizeof(TsInt32), NULL, NULL, NULL, NULL);
    if (TS_IS_ERROR(result))
        return 0;
    result = TsDynamicArray_initex(&dict->all, dict->memMgr, sizeof(Ts_SL), NULL, NULL, Ts_SL_comp, NULL);
    if (TS_IS_ERROR(result))
    {
        TsDynamicArray_done(&dict->best); /* Klocwork reports 'unreachable code' here since TsDynamicArray_initex always returns TS_OK. */
        return 0;
    }

    restore = TRUE;

    while (restore) /* note: this was while(TRUE), but we've changed it to make lint happy */
    {
        while (length > 0)
        {
            TsLength wordlen;
            Ts_SL *slp;
            {
                Ts_SL sl;
                sl.s = start;
                slp = (Ts_SL *)TsDynamicArray_find(&dict->all, &sl);
            }
            /* have we tried this boundary before ? */
            if (slp == NULL) /* No */
            {
                Ts_SL sl;
                TsIndex i;
                sl.s = start;
                sl.l = length;
                i = TsDynamicArray_insert(&dict->all, &sl);
                slp = (Ts_SL *)TsDynamicArray_element(&dict->all, i);
                if (slp == NULL)
                    break; /* error */
            }
            wordlen = lengthOfLongestMatchingWord(dict, info + start, slp->l);
            if (wordlen <= 0)
            {
                TsLength s, l;
                for (s = start + 1, l = slp->l - 1; l > 0; s++, l--)
                {
                    TsLength w;
                    w = lengthOfShortestMatchingWord(dict, info + s, l);
                    if (w > 0)
                    {
                        wordlen = s - start;
                        break;
                    }
                }
                slp->l = 0;

                if (wordlen <= 0) break;
            }
            else slp->l = wordlen - 1;

            /* make sure end-of-word corresponds to end-of-grapheme */
            while(((info[start+wordlen-1].boundaryFlags & TS_GRAPHEME_END) == 0) && (wordlen < length))
            {
                wordlen++;
            }

            start += wordlen;
            length -= wordlen;

            info[start - 1].boundaryFlags |= TS_WORD_END;
        }
        if (length > 0)
        {
            /* if best solution, save boundary flags */
            if (length < min)
            {
                TsLength s, l;
                TsDynamicArray_clear(&dict->best);
                for (s = saveStart, l = saveLength; l > 0; s++, l--)
                {
                    if ((info[s].boundaryFlags & TS_WORD_END) != 0)
                    {
                        if (-1 == TsDynamicArray_append(&dict->best, &s))
                            break; /* memory error */
                    }
                }
                min = length;
            }
            /* let's try another solution */
            /* go to previous start point with new limit */
            {
                Ts_SL sl;
                TsIndex i;
                sl.s = start;
                i = TsDynamicArray_findIndex(&dict->all, &sl);
                for (--i; i >= 0; i--)
                {
                    Ts_SL *slp;
                    slp = TsDynamicArray_element(&dict->all, i);
                    if ((slp != NULL) && (slp->l > 0))
                    {
                        start = slp->s;
                        length = saveLength - (start - saveStart);
                        break;
                    }
                }
                if (i < 0) break;
            }
            /* clear boundary flags beyond "previous start point" */
            {
                TsLength s, l;
                for (s = start, l = length; l > 0; s++, l--)
                {
                    if ((info[s].boundaryFlags & TS_WORD_END) != 0)
                    {
                        info[s].boundaryFlags &= ~TS_WORD_END;
                    }
                }
            }
        }
        else
        {
            restore = FALSE;
            break; /* this is a "total" solution, so we're done */
        }
    }
    if (restore)    /* restore saved boundary flags */
    {
        TsIndex i;
        TsLength s, l;
        TsInt32 v;
        for (i = 0, s = saveStart, l = saveLength, v = -1; l > 0; s++, l--)
        {
            TsBool isSet, shouldBeSet;

            isSet = ((info[s].boundaryFlags & TS_WORD_END) != 0) ? TRUE : FALSE;

            if (v < s)
            {
                void *vp;
                if (i < TsDynamicArray_length(&dict->best))
                    vp = TsDynamicArray_element(&dict->best, i++);
                else vp = NULL;
                if (vp != NULL) v = *(TsInt32 *)vp;
                else    v = saveStart + saveLength;
            }
            shouldBeSet = (v == s) ? TRUE : FALSE;

            if (isSet && !shouldBeSet)
            {
                info[s].boundaryFlags &= ~TS_WORD_END;
            }
            else if (!isSet && shouldBeSet)
            {
                info[s].boundaryFlags |= TS_WORD_END;
            }
        }
        length = min;
    }
    TsDynamicArray_done(&dict->all);
    TsDynamicArray_done(&dict->best);

    /* mark word starts */
    {
        TsLength s, l;

        for(s=saveStart, l = (saveLength - 1); l>0; s++, l--)
        {
            if((info[s].boundaryFlags & TS_WORD_END) != 0)
                info[s+1].boundaryFlags |= TS_WORD_START;
        }
    }

    return(saveLength - length);
}

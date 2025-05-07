/*****************************************************************************
 *
 *  tssubsdi.c - Substitution dictionary support
 *
 *  Copyright (C) 2006, 2007, 2012, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tsrsrc.h"
#include "tssubsdi.h"
#include "pvlayout.h"


#define TsTag_Wsdd TsMakeTag('W','s','d','d') /* Substitution dictionary tag (this is in the actual dictionary files) */

#define TS_SUBST_DICT_VERSION_0_0004 0x00000004 /* i.e. 0000.0004 */
#define TS_SUBST_DICT_VERSION_0_0005 0x00000005 /* i.e. 0000.0005 */

#define TS_GET_UINT16(a)  \
           ( ((TsUInt16) *(TsByte *)(a) << 8) |      \
              (TsUInt16) *((TsByte *)(a)+1) )

#define TS_GET_UINT32(a)  \
           ( ((TsUInt32) *(TsByte *)(a) << 24)     |  \
             ((TsUInt32) *((TsByte *)(a)+1) << 16) |  \
             ((TsUInt32) *((TsByte *)(a)+2) << 8)  |  \
              (TsUInt32) *((TsByte *)(a)+3) )

#define TS_GET_TAG(a) TS_GET_UINT32(a)


typedef struct TsSubstDictHeader_   /* header */
{
    TsTag     idTag;
    TsUInt32  version;
    TsUInt16  offsetToTrie;         /* in bytes from start of file */
    TsUInt16  numNodes;
    TsUInt16  numRootNodes;
    TsUInt16  offsetToValues;       /* in bytes from start of file */
    TsUInt16  numValues;
} TsSubstDictHeader;


typedef struct TsSubstDictEntry_    /* trie entries */
{
    TsUInt32 keyChar;
    TsUInt16 offsetToChildren;      /* offset in node units */
    TsUInt16 numChildren;
    TsUInt16 valueEntry;            /* value entry in value units, relative to start of value table */
} TsSubstDictEntry;


typedef struct TsSubstDictValue_    /* value record */
{
    TsUInt32 outputChar;
    TsUInt32 imageID;
} TsSubstDictValue;


struct TsSubstDict_
{
    TsMemMgr *memMgr;
    TsSubstDictHeader header;
    TsSubstDictEntry *entry;
    TsSubstDictValue *value;
};


typedef struct TsSubsDictValueData_ {

    TsUInt16 index;
    TsInt32 refNum;
    TsInt32 numRefs;

} TsSubsDictValueData;

static TsResult
getStringForValueEntry(TS_CONST TsSubstDict *dict, TsUInt16 indexOfValueEntry, TsInt32 refNum, TsString *resString);


static TsResult
parseHeader(TsSubstDict *dict, TsByte *headerAddress, TsSize length)
{
    TsByte *buf;

    if ((dict == NULL) || (headerAddress == NULL))
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    if (length < sizeof(TsSubstDictHeader))
        return TS_ERR_INVALID_RESOURCE;

    buf = headerAddress;

    dict->header.idTag = TS_GET_TAG(buf); buf +=4;
    dict->header.version = TS_GET_UINT32(buf); buf +=4;
    dict->header.offsetToTrie = TS_GET_UINT16(buf); buf +=2;
    dict->header.numNodes = TS_GET_UINT16(buf); buf +=2;
    dict->header.numRootNodes = TS_GET_UINT16(buf); buf +=2;
    dict->header.offsetToValues = TS_GET_UINT16(buf); buf +=2;
    dict->header.numValues = TS_GET_UINT16(buf);

    if (dict->header.idTag !=  TsTag_Wsdd)
        return TS_ERR_INVALID_RESOURCE;

    if ((dict->header.version != TS_SUBST_DICT_VERSION_0_0004) &&
        (dict->header.version != TS_SUBST_DICT_VERSION_0_0005))
        return TS_ERR_INVALID_RESOURCE;

    if (dict->header.offsetToValues + sizeof(TsSubstDictValue) * dict->header.numValues + 4 > length)
        return TS_ERR_INVALID_RESOURCE;

    return TS_OK;
}

static TsResult
parseTrieEntries(TS_CONST TsSubstDict *dict, TsByte *entryAddress)
{
    TsUInt16 i;
    TsByte *buf;
    TsSubstDictEntry *entry;
    TsBool has32BitKey;

    if ((dict == NULL) || (entryAddress == NULL))
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    buf = entryAddress;
    entry = dict->entry;
    has32BitKey = (dict->header.version == TS_SUBST_DICT_VERSION_0_0005);

    for (i=0; i<dict->header.numNodes; i++, entry++)
    {
        if(has32BitKey) {
            entry->keyChar = TS_GET_UINT32(buf); buf +=4;
        } else {
            entry->keyChar = TS_GET_UINT16(buf); buf +=2;
        }
        entry->offsetToChildren = TS_GET_UINT16(buf); buf +=2;
        entry->numChildren = TS_GET_UINT16(buf); buf +=2;
        entry->valueEntry = TS_GET_UINT16(buf); buf +=2;
    }

    return TS_OK;
}


static TsResult
parseValues(TS_CONST TsSubstDict *dict, TsByte *valueAddress)
{
    TsUInt16 i;
    TsByte *buf;
    TsSubstDictValue *value;

    if ((dict == NULL) || (valueAddress == NULL))
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    buf = valueAddress;
    value = dict->value;

    for (i=0; i<dict->header.numValues; i++, value++)
    {
        value->outputChar = TS_GET_UINT32(buf); buf +=4;
        value->imageID = TS_GET_UINT32(buf); buf +=4;
    }

    return TS_OK;
}


static void
performTextSubstitution(TsUInt32 outputChar, TsTextProcessInfo *textInfoArray, TsInt32 matchEndIndex)
{
    TsInt32 index;

    textInfoArray[0].character = outputChar;

    index = 1;
    while(index <= matchEndIndex)
    {
        textInfoArray[index].character = TsUnicode_NOP;
        index += 1;
    }
}

TsBool
isMatchInDict(TsLayout *layout, TS_CONST TsSubstDict *dict, TsTextProcessInfo *textInfoArray,
              TsInt32 startIndex,TsInt32 endIndex, TsInt32 *matchLength, TsTag sourceTag)
{
    TsInt16 numSiblings;
    TsSubstDictEntry * currRecord;
    TsSubstDictValue * value;
    TsInt32 textIndex;
    TsInt32 matchEndIndex;
    TsInt32 lower, middle, upper;

    if((dict == NULL) || (textInfoArray == NULL))
        return FALSE;

    textIndex = 0;
    matchEndIndex = 0;
    numSiblings = dict->header.numRootNodes;
    currRecord = dict->entry;
    value = NULL;
    *matchLength = 0;

    while(textIndex <= endIndex)
    {
        /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
        lower = -1;
        upper = numSiblings;

        if ((textInfoArray[textIndex].character < currRecord[0].keyChar) || (textInfoArray[textIndex].character > currRecord[numSiblings-1].keyChar))
        {
            /* no match */
            break;
        }

        while(lower+1 != upper)
        {
            middle = TS_INT32_DIV2(lower + upper);
            if(currRecord[middle].keyChar < textInfoArray[textIndex].character)
                lower = middle;
            else
                upper = middle;
        }
        if((upper < numSiblings) && (currRecord[upper].keyChar == textInfoArray[textIndex].character))
        {
            /* found match */
            currRecord = &currRecord[upper];
            if(currRecord->valueEntry != 0)
            {
                /* this is an acceptor node, remember it */
                matchEndIndex = textIndex;
                value = &dict->value[currRecord->valueEntry];
            }
            if(currRecord->numChildren != 0)
            {
                numSiblings = currRecord->numChildren;
                currRecord = currRecord + currRecord->offsetToChildren;

                {
                    TsBool isNonDigit = TRUE, isNonLetter = TRUE;

                    if(startIndex > 0)
                    {
                        if (TsUnicode_isDigit((textInfoArray - 1)->character))
                        {
                            isNonDigit = FALSE;
                        }
                        else if (TsUnicode_isLetter((textInfoArray - 1)->character))
                        {
                            isNonLetter = FALSE;
                        }
                    }

                    /*  There is no need to search the PUA character in the dictionary beacuse PUA characters range is the last range in Unicode. So, it is always at the last position.
                        If both TS_CHAR_NON_DIGIT and TS_CHAR_NON_LETTER are present in the dictionary then TS_CHAR_NON_DIGIT is at second last position beacuse TS_CHAR_NON_LETTER is greater than TS_CHAR_NON_DIGIT.
                        And Substitution is also done on the basis of preceded character property. If the character is comman to both rules then preference is given to TS_CHAR_NON_DIGIT.*/
                    if ((numSiblings >= 2) 
                        && (currRecord[numSiblings - 2].keyChar == TS_CHAR_NON_DIGIT)
                        && isNonDigit)
                    {
                        matchEndIndex = textIndex;
                        value = &dict->value[currRecord[numSiblings - 2].valueEntry];
                    }
                    else if (((currRecord[numSiblings - 1].keyChar == TS_CHAR_NON_DIGIT) && isNonDigit)
                        || ((currRecord[numSiblings - 1].keyChar == TS_CHAR_NON_LETTER) && isNonLetter))
                    {
                        matchEndIndex = textIndex;
                        value = &dict->value[currRecord[numSiblings - 1].valueEntry];
                    }
                }
            }
            else
            {
                break;  /* if no more children, then we're done searching */
            }
            textIndex += 1;
        }
        else
        {
            /* no match */
            break;
        }
    }
    if(value != 0)
    {
        TsResult result;

        result = TS_OK;

        /* if the substitution has an associated image, add the image to the layout's list */
        if(value->imageID != 0)
        {
            result = TsLayout_setInlineImageHandle(layout, textInfoArray->sourceIndex,
                                                   matchEndIndex+1, value->imageID, sourceTag);
            if(result == TS_OK)
            {
                TS_SET_FLAG(layout->properties, TS_LAYOUT_HAS_SUBSTITUTIONS);
                textInfoArray[0].boundaryFlags |= TS_INLINE_IMAGE;
            }
        }

        /* if we found a match and the output char is 0xffff, this means that we do not want to do a substitution */
        if((result == TS_OK) || (FALSE == TsLayoutOptions_get1(layout->options, TS_NO_CHAR_SUBSTITUTION_IF_INLINE_IMAGE_LOAD_FAILS)))
        {
            if(value->outputChar==0xffff)
            {
                *matchLength = matchEndIndex;
            }
            else
            {
                performTextSubstitution(value->outputChar, textInfoArray, matchEndIndex);
            }
        }
        else
        {
            value = 0; /* we can't add the image for this substitution */
        }

    }

    return (TsBool)(value != 0);
}


static TsResult
verifyChecksum(void *address, TsSize length)
{
    TsUInt32 sum;
    TsUInt32 *data;
    TsUInt32 i;
    TsSize lengthInWords;

    sum = 0;
    data = address;
    lengthInWords = length >> 2;

    for(i = 0; i < lengthInWords; i++)
    {
        sum += TS_GET_UINT32(data);
        data++;
    }

    if(sum != 0)
        return TS_ERR_BAD_CHECKSUM;
    else
        return TS_OK;
}

/*
 * Non-public Substitution Dictionary functions
 */

static void
TsSubstitutionDict_done(TsSubstDict *dict)
{
    if(dict == NULL)
        return;

    TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_done (entries)");
    TsMemMgr_free(dict->memMgr, dict->entry);
    TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_done (values)");
    TsMemMgr_free(dict->memMgr, dict->value);
    TS_CLEAR_MEMSTR(dict->memMgr);

    dict->entry = NULL;
    TS_MEMSET(&dict->header, 0, sizeof(TsSubstDictHeader));
    dict->value = NULL;
}


static TsResult
TsSubstitutionDict_init(TsSubstDict *dict, TS_CONST TsResource *resource)
{
    TsResult result;
    TsSize length;
    TsInt32 fileLength;
    void *address;
    FILE *fp;

    if ((dict == NULL) || (resource == NULL))
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    if (resource->type == TS_RESOURCETYPE_PATH)
    {
        fp = TS_FOPEN(resource->file.spec.path, "rb", NULL);
        if (NULL == fp)
            return TS_ERR_INVALID_RESOURCE;

        TS_FSEEK(fp, 0, SEEK_END, NULL);
        fileLength = TS_FTELL(fp, NULL);
        if (fileLength == -1)
        {
            TS_FCLOSE(fp, NULL);
            return TS_ERR_ON_FILE_SEEK;
        }
        TS_REWIND(fp, NULL);

        length = (TsSize)fileLength;
        if (length <= sizeof(TsSubstDictHeader))
        {
            TS_FCLOSE(fp, NULL);
            return TS_ERR_DATA_SIZE_INVALID;
        }

        TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_init");
        address = TsMemMgr_malloc(dict->memMgr, length);
        if (NULL == address)
        {
            TS_FCLOSE(fp, NULL);
            return TS_ERR_MALLOC_FAIL;
        }

        if (TS_FREAD(address, 1, length, fp, NULL) != length)
        {
            TS_FCLOSE(fp, NULL);
            TsMemMgr_free(dict->memMgr, address);
            TS_CLEAR_MEMSTR(dict->memMgr);
            return TS_ERR_ON_FILE_CLOSE;
        }

        TS_FCLOSE(fp, NULL);
    }
    else if (resource->type == TS_RESOURCETYPE_MEMORY)
    {
        address = resource->file.mem.address;
        if (address == NULL)
            return TS_ERR_INVALID_RESOURCE;

        length = resource->file.mem.length;

        if (length <= sizeof(TsSubstDictHeader))
            return TS_ERR_DATA_SIZE_INVALID;
    }
    else
    {
        return TS_ERR_INVALID_RESOURCE_TYPE;
    }

    result = verifyChecksum(address, length);
    if (!TS_IS_ERROR(result))
    {
        result = parseHeader(dict, address, length);
    }

    dict->entry = NULL;
    dict->value = NULL;

    if (!TS_IS_ERROR(result))
    {
        TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_init (entries)");
        dict->entry = TsMemMgr_malloc(dict->memMgr, dict->header.numNodes * sizeof(TsSubstDictEntry));
        TS_CLEAR_MEMSTR(dict->memMgr);
        if (dict->entry == NULL)
            result = TS_ERR_MALLOC_FAIL;
    }

    if (!TS_IS_ERROR(result))
    {
        TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_init (values)");
        dict->value = TsMemMgr_malloc(dict->memMgr, dict->header.numValues * sizeof(TsSubstDictValue));
        TS_CLEAR_MEMSTR(dict->memMgr);
        if (dict->value == NULL)
            result = TS_ERR_MALLOC_FAIL;
    }

    if (!TS_IS_ERROR(result))
    {
        result = parseTrieEntries(dict, ((TsByte*)address) + dict->header.offsetToTrie);
    }

    if (!TS_IS_ERROR(result))
    {
        result = parseValues(dict, ((TsByte*)address) + dict->header.offsetToValues);
    }

    if (resource->type == TS_RESOURCETYPE_PATH)
    {
        TS_SET_MEMSTR(dict->memMgr, "TsSubstitutionDict_init");
        TsMemMgr_free(dict->memMgr, address);
        TS_CLEAR_MEMSTR(dict->memMgr);
    }

    if (TS_IS_ERROR(result))
    {
        TsSubstitutionDict_done(dict);
    }

    return result;
}


/*
 * Given a substitution dictionary and an index into it's value array, count
 * how many nodes point to this index
 */
static TsInt32
countReferencesToValueEntry(TS_CONST TsSubstDict *dict, TsUInt16 indexOfValueEntry)
{
    TsSubstDictEntry *node, *lastNode;
    TsInt32 refCount;

    if (dict == NULL)
        return 0;

    if (indexOfValueEntry > dict->header.numValues)
        return 0;

    refCount = 0;

    lastNode = dict->entry + (dict->header.numNodes - 1);

    for (node = lastNode; node > dict->entry; node--)
    {
        if (node->valueEntry == indexOfValueEntry)
            refCount++;
    }

    return refCount;
}


/*
 * Given a substitution dictionary and a string that is in it, find the
 * corresponding substitution character, imageID, and the index of the string
 * within the dictionary's value array. Also determine how many nodes point
 * to this value array index, and which one string is (going from beginning to
 * end of nodes).
 *
 * Returns TRUE if a matching string was found, FALSE otherwise
 */
static TsBool
getValueEntryForString(TS_CONST TsSubstDict *dict, TsString *str, TsSubsDictValueData *entry, TsUInt32 *subChar, TsUInt32 *imageID)
{
    TsBool foundIt;
    TsInt16 numSiblings;
    TsSubstDictEntry *currRecord;
    TsSubstDictValue *value;
    TsInt32 i, length;
    TsInt32 lower, middle, upper;
    TsUInt32 currChar;

    entry->index =  0;
    entry->numRefs = 0;
    entry->refNum = 0;

    currRecord = dict->entry;
    numSiblings = dict->header.numRootNodes;
    i = 0;
    foundIt = FALSE;
    length = TsString_length(str);

    while(i < length)
    {
        /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
        lower = -1;
        upper = numSiblings;

        currChar = TsString_getChar(str, i);

        if ((currChar < currRecord[0].keyChar) || (currChar > currRecord[numSiblings-1].keyChar))
        {
            /* no match */
            break;
        }

        while(lower+1 != upper)
        {
            middle = TS_INT32_DIV2(lower + upper);
            if(currRecord[middle].keyChar < currChar)
                lower = middle;
            else
                upper = middle;
        }
        if((upper < numSiblings) && (currRecord[upper].keyChar == currChar))
        {
            /* found match */
            currRecord = &currRecord[upper];
            if((currRecord->valueEntry != 0) && (i == length-1))
            {
                /* we found it!! */
                value = &dict->value[currRecord->valueEntry];
                *subChar = value->outputChar;
                *imageID = value->imageID;
                entry->index = currRecord->valueEntry;
                foundIt = TRUE;
                break;
            }
            if(currRecord->numChildren != 0)
            {
                numSiblings = currRecord->numChildren;
                currRecord = currRecord + currRecord->offsetToChildren;
            }
            else
            {
                break;  /* if no more children, then we're done searching */
            }
            i += 1;
        }
        else
        {
            /* no match */
            break;
        }
    }

    if(foundIt)
    {
        entry->numRefs = countReferencesToValueEntry(dict, entry->index);
        if(entry->numRefs == 1)
        {
            entry->refNum = 1;
        }
        else
        {
            for(i = 1; i < entry->numRefs; i++)
            {
                TsString *s;
                s = TsString_newex(dict->memMgr);
                if(s == NULL)
                    return FALSE;

                getStringForValueEntry(dict, entry->index, i, s);
                if(0 == TsString_comp(s, str))
                {
                    entry->refNum = i;
                    TsString_delete(s);
                    break;
                }
                TsString_delete(s);
            }
            if(i == entry->numRefs)
                entry->refNum = entry->numRefs;
        }

        return TRUE;
    }

    return FALSE;
}


/*
 * Given a substitution dictionary, and a handle to a current node,
 * find the node's parent and set the handle to it. Set isRoot to TRUE
 * if the found parent is also a root node (which means we found the beginning of the string).
 */
static void
findParentNode(TS_CONST TsSubstDict *dict, TsSubstDictEntry **currNode, TsBool *isRoot)
{
    TsInt32 i, indexOfCurrNode;
    TsSubstDictEntry *node, *nodePtr;

    node = dict->entry;

    /* find index of current node */
    for (i = 0; i < dict->header.numNodes; i++, node++)
    {
        if (node == *currNode)
            break;
    }

    indexOfCurrNode = i;

    if (indexOfCurrNode < dict->header.numRootNodes)
    {
        *isRoot = TRUE;
        return;
    }

    /* loop backwards from the currNode's index, look for a node whose offset to children
     * and number of children will land us at currNode */
    nodePtr = *currNode-1;
    for (i = indexOfCurrNode-1; nodePtr >= dict->entry; i--, nodePtr--)
    {
        if (nodePtr->numChildren > 0)
        {
            if ((i + nodePtr->offsetToChildren <= indexOfCurrNode) &&
                (indexOfCurrNode <= i + nodePtr->offsetToChildren + (nodePtr->numChildren - 1)))
            {
                /* nodePtr is the parent of currNode */
                *currNode = nodePtr;
                if (i < dict->header.numRootNodes)
                    *isRoot = TRUE;
                break;
            }
        }
    }
}


/*
 * Given a substitution dictionary and an index into its value array, retrieve the
 * string sequence that corresponds to that index
 */
static TsResult
getStringForValueEntry(TS_CONST TsSubstDict *dict, TsUInt16 indexOfValueEntry, TsInt32 refNum, TsString *resString)
{
    TsBool done, isRoot;
    TsSubstDictEntry *node, *lastNode;
    TsString *strRev, *strTemp;
    TsInt32 i, len, numRefs;

    if (dict == NULL)
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    done = FALSE;

    strRev = TsString_newex(dict->memMgr);
    if (strRev == NULL)
        return TS_ERR_MALLOC_FAIL;

    strTemp = TsString_newex(dict->memMgr);
    if (strTemp == NULL)
    {
        TsString_delete(strRev);
        return TS_ERR_MALLOC_FAIL;
    }

    numRefs = countReferencesToValueEntry(dict, indexOfValueEntry);

    /* loop backwards from the end of the node list and find the node that points to the desired index */
    lastNode = dict->entry + (dict->header.numNodes - 1);

    for (node = lastNode; node > dict->entry; node--)
    {
        if (node->valueEntry == indexOfValueEntry)
        {
            if (refNum == numRefs)
                break;
            else
                numRefs--;
        }
    }

    TsString_initByCopy(strRev, dict->memMgr, &node->keyChar, 1, TS_UTF32);

    if (node > dict->entry + (dict->header.numRootNodes-1))
    {
        while (!done)
        {
            isRoot = FALSE;

            findParentNode(dict, &node, &isRoot);
            if (isRoot)
            {
                done = TRUE;
            }
            TsString_initByCopy(strTemp, dict->memMgr, &node->keyChar, 1, TS_UTF32);
            TsString_insertString(strRev, strTemp, TS_END_OF_STRING);
            TsString_done(strTemp);
        }
    }

    len = TsString_length(strRev);

    for (i = len-1; i >= 0; i--)
    {
        TsUInt32 c;
        c = TsString_getChar(strRev, i);

        TsString_initByCopy(strTemp, dict->memMgr, &c, 1, TS_UTF32);
        if (i == len-1)
            TsString_initByCopy(resString, dict->memMgr, &c, 1, TS_UTF32);
        else
            TsString_insertString(resString, strTemp, TS_END_OF_STRING);
        TsString_done(strTemp);
    }

    TsString_delete(strTemp);
    TsString_delete(strRev);

    return TS_OK;
}


/*
 * Exported Substitution Dictionary functions
 */

/* lint +fpn */ /* be sure to check for NULL pointer issues in exported functions  */

TsSubstDict *
TsSubstitutionDict_newex(TsMemMgr *memMgr, TS_CONST TsResource *resource, TsResult *result)
{
    TsSubstDict *dict;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(result)

    TS_SET_MEMSTR(memMgr, "TsSubstitutionDict_newex");
    dict = TsMemMgr_malloc(memMgr, sizeof(TsSubstDict));
    TS_CLEAR_MEMSTR(memMgr);
    if (dict == NULL)
    {
        *result = TS_ERR_MALLOC_FAIL;
    }
    else
    {
        dict->memMgr = TsMemMgr_copyHandle(memMgr);

        *result = TsSubstitutionDict_init(dict, resource);
        if (*result != TS_OK)
        {
            TsMemMgr_releaseHandle(dict->memMgr);
            TS_SET_MEMSTR(memMgr, "TsSubstitutionDict_newex");
            TsMemMgr_free(memMgr, dict);
            TS_CLEAR_MEMSTR(memMgr);
            dict = NULL;
        }
    }

    return(dict);
}


TsSubstDict *
TsSubstitutionDict_new(TS_CONST TsResource *resource, TsResult *result)
{
    return (TsSubstitutionDict_newex(NULL, resource, result));
}


void
TsSubstitutionDict_delete(TsSubstDict *dict)
{
    TsMemMgr *memMgr;

    if (dict == NULL)
        return;

    memMgr = dict->memMgr;
    TsSubstitutionDict_done(dict);

    TS_SET_MEMSTR(memMgr, "TsSubstitutionDict_delete");
    TsMemMgr_free(memMgr, dict);
    TS_CLEAR_MEMSTR(memMgr);

    TsMemMgr_releaseHandle(memMgr);
}



TsResult
TsSubstitutionDict_readEntry(TS_CONST TsSubstDict *dict, TsString *str, TsUInt32 *subChar, TsUInt32 *imageID)
{
    TsBool firstEntry;
    TsResult result;
    TsSubsDictValueData entry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dict)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(str)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(subChar)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(imageID)

    /* initialize output */
    *subChar = 0;
    *imageID = 0;

    result = TS_OK;

    firstEntry = (0 == TsString_length(str)) ? TRUE : FALSE;

    if (firstEntry)
    {
        /* empty string: user wants the first thing in the dictionary */
        result = getStringForValueEntry(dict, 1, 1, str); /* the 0th is the root node */
    }

    if (result == TS_OK)
    {
        /* get the info for the string */
        if (getValueEntryForString(dict, str, &entry, subChar, imageID))
        {
            if (!firstEntry)
            {
                TsString_done(str);

                if (entry.refNum == entry.numRefs)
                {
                    entry.index++;
                    entry.refNum = 1;
                }
                else
                    entry.refNum++;

                if (entry.index < dict->header.numValues)
                {
                    /* get the string for the next thing in the array */
                    result = getStringForValueEntry(dict, entry.index, entry.refNum, str);
                }
            }
        }
        else
        {
            result = TS_ERR_ARGUMENT_OUT_OF_RANGE;
        }
    }

    return result;
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

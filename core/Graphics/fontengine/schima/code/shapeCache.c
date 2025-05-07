/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       shapecache
 * Author          :       Sindhura
 * Creation Date   :       23/12/2014
 * Description     :       cache logic
 *                          
 *
 ************************************************************************** */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davincifm.h"
#include "schimatextlayoutengine.h"
#include "shapeCache.h"

static ShapeItem  shapeCacheEntries[SCHIMA_SHAPE_CACHE_MAX_SIZE];
static ShapeItem *shapeCacheHead;
static ShapeItem *shapeCacheTail;
static ShapeItem *shapeCacheFreeNode;
static int32_t numofEntries = 0;
static int32_t freeFirstElementInShapeCache(void);

/*if item properties matches with the cache item properties,then copy the glyph info to the item. else return false.*/
int32_t Schima_FindItemInShapeCache(int32_t pointsize,TextItem *item)
{
    int32_t cacheindex=0,stringIndex=0,startIndex = 0;
    ShapeItem *head = shapeCacheHead;
    int32_t ret = ERR_DAVINCI_OK;
    if(item == NULL || pointsize <= 0)
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, "findItemInShapeCache: input params not valid"));
        return ret;
    }
    startIndex = item->startIndex;
    for(cacheindex=0;cacheindex < SCHIMA_SHAPE_CACHE_MAX_SIZE;cacheindex++)
    {
        if(head == NULL)
        {
            ret = ERR_DAVINCI_BADPARAM;
            DBG((CVR_ERR, MOD_FON, "findItemInShapeCache: head node is null"));
            return ret;
        }
        if(head->itemLen != 0)
        {
            if((head->itemLen == item->itemLen) && (head->pointsize == pointsize )&& (head->fontId == item->glyphIndexData.fontId))
            {
                while(head->string[stringIndex] != NULL)
                {
                    if(head->string[stringIndex] == item->string[stringIndex+startIndex] )
                    {
                        stringIndex++;
                    }
                    else
                    {
                        head = head->next;
                        stringIndex=0;
                        break;
                    }
                }
                /*check if cache item string length and item string length is matched*/
                if(stringIndex == item->itemLen)
                {
                    item->glyphIndexData.glyphCount = head->glyphCount;
                    memcpy(item->glyphIndexData.glyphInfo,head->glyphInfo,(sizeof(GlyphInfo)*item->glyphIndexData.glyphCount));
                    DBG((CVR_FRQ, MOD_FON, "findItemInShapeCache: item found in cache"));
                    return ret;
                }

            }
                else
                {
                    head = head->next;   
                }
        }
        else
        {
            DBG((CVR_FRQ, MOD_FON, "findItemInShapeCache: item not found in filed cache"));
            ret = ERR_DAVINCI_FAILED;
            return ret;

        }
    }
    DBG((CVR_FRQ, MOD_FON, "findItemInShapeCache: item not found in full cache list"));
    ret = ERR_DAVINCI_FAILED;
    return ret;
}
int32_t Schima_AddToShapeCache(TextItem *item,int32_t pointsize)
{
    int32_t cacheIndex=0,ret = ERR_DAVINCI_OK;
    ShapeItem *head = shapeCacheFreeNode;
    if(item->itemLen > SCHIMA_SHAPE_CACHE_MAX_STRING_LENGTH-1)
    {
        DBG((CVR_MJR, MOD_FON, "addToShapeCache: str length is more than 150"));
        return ERR_DAVINCI_FAILED;
    }
    if(numofEntries >= SCHIMA_SHAPE_CACHE_MAX_SIZE)
    {
        DBG((CVR_FRQ, MOD_FON, "addToShapeCache: cache is full so freeing the first element"));
        ret = freeFirstElementInShapeCache();
        head = shapeCacheFreeNode;
    }
    if(ret != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "addToShapeCache: failed to free the first element"));
        return ret;
    }
    if(head != NULL)
    {
        /*item length is zero when the cache entry is free*/
        if(head->itemLen == 0)
        {
            memcpy(&head->string[0],&item->string[item->startIndex],(item->itemLen)*2);
            /*assigning null character at the end*/
            head->string[item->itemLen+1]=0;
            head->glyphInfo = daVinciHEAP_allocate(sizeof(GlyphInfo)*item->glyphIndexData.glyphCount,DAVINCI_HEAP_USER_FONT_MANAGER);
            if(head->glyphInfo != NULL)
            {
                memcpy(head->glyphInfo,item->glyphIndexData.glyphInfo,(sizeof(GlyphInfo)*item->glyphIndexData.glyphCount));
            }
            else
            {
                DBG((CVR_ERR, MOD_FON, "addToShapeCache: no memory to cache"));
                return ERR_DAVINCI_NOMEM;
            }
            head->itemLen = item->itemLen;
            head->glyphCount = item->glyphIndexData.glyphCount;
            head->pointsize = pointsize;
            head->fontId = item->glyphIndexData.fontId;
            numofEntries++;
        }
        shapeCacheFreeNode=head->next;
    }
    return ERR_DAVINCI_OK;
}
static int32_t freeFirstElementInShapeCache(void)
{
    ShapeItem *head = shapeCacheHead;

    /*freeing first element and adding to last(tail)*/
    if(head->itemLen != NULL)
    {
        head->itemLen = 0;
        if(head->glyphInfo != NULL)
            daVinciHEAP_free(head->glyphInfo);
        head->glyphInfo = NULL;
        shapeCacheHead = head->next;
        shapeCacheTail->next = head;
        shapeCacheTail = head;
        shapeCacheTail->next = NULL;
        shapeCacheFreeNode = shapeCacheTail;
        numofEntries--;
        return ERR_DAVINCI_OK;
    }
    /*item is not freed*/
    return ERR_DAVINCI_FAILED;
}

void Schima_PurgeShapeCache(void)
{
    ShapeItem *head = shapeCacheHead;
    shapeCacheFreeNode = shapeCacheHead;
    int32_t cacheIndex=0;
    for(cacheIndex=0;cacheIndex<SCHIMA_SHAPE_CACHE_MAX_SIZE;cacheIndex++)
    {
        /*freeing first element and adding to last(tail)*/
        if(head->itemLen != NULL)
        {
            head->itemLen = 0;
            if(head->glyphInfo != NULL)
            daVinciHEAP_free(head->glyphInfo);
            head->glyphInfo = NULL;
            numofEntries--;
        }
        head = head->next;
    }
}

void Schima_InitShapeCacheList(void)
{
	int32_t i=0;
	/*making static array as linked list*/
	shapeCacheHead = &shapeCacheEntries[0];
	shapeCacheFreeNode = shapeCacheHead;
	for(i = 0; i < SCHIMA_SHAPE_CACHE_MAX_SIZE - 1; i++)
	{
	  shapeCacheEntries[i].itemLen= 0;
	  shapeCacheEntries[i].next = &shapeCacheEntries[i+1];
	}
	shapeCacheEntries[i].itemLen = 0;
	shapeCacheTail = &shapeCacheEntries[SCHIMA_SHAPE_CACHE_MAX_SIZE-1];
}



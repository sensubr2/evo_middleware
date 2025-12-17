/* *************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci Canvas Cache
*  File Name           :  davincicachemanager.c
*  Description         :  Davinci Internal Functions related to Canvas Cache.
*                         This is for performance of EPG Screens.
*  Author              :
*  Originated          :
*
***************************************************************************************/
#include <string.h>
#include "davinci2d.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "davinciconfig.h"
#include "davincidebug.h"
#include "davinci_canvascache.h"
#include "inline.h"
#include "ucos.h"
#include "davinciglob.h"

#ifdef GRAPHICS_CANVAS_DUMP
#include "canvasdump.h"
#endif

#define FLUSH_LRU (1)
#define FLUSH_PRIORITY (2)
#define FLUSH_PRIORITY_LRU (3)
#define FLUSH_ALGORITHM FLUSH_PRIORITY_LRU
#define INT_MAX (0x7FFFFFFF)

typedef struct tagDavinciCacheEntry
{
    uint32_t cachePartitionID; /* NOT USED - The partition ID of cache from which memory is consumed */
    uint32_t cacheID;/* Unique ID representing an entry in the cache table corresponding to the resource */
    DavinciCanvas *canvas;  /* Davinci Canvas to be cached    */
    uint32_t referenceCount; /*The number of canvas objects that were created using the canvas in this entry and are currently being referenced by  Applications */
    uint32_t priority; /* Priority  for each canvas  consider while disposal*/
    uint32_t timeStamp;
    DavincicacheImageType imageType;
    uint8_t *imageName;
} DavinciCacheEntry;

typedef struct _CacheNode
{
    DavinciCacheEntry entry;
    struct _CacheNode *next;
}CacheNode;

/* Graphics Canvas cache context */
typedef struct _CanvasCacheCntx
{
    uint32_t totalCacheSize[GRAPHICS_MAX_CACHE_PARTITIONS];
    uint32_t consumedCacheSize[GRAPHICS_MAX_CACHE_PARTITIONS]; /* size of all the canvases in the cache */
    CacheNode *cacheList[GRAPHICS_MAX_CACHE_PARTITIONS];
    DAVINCI_MUTEX_WRAP lock;
}CanvasCacheCntx;

/* Semaphore protected Global structure */
static CanvasCacheCntx f_CanvasCacheCntx = {0};


static int32_t addToCache(DavinciCacheEntry *entry, uint32_t entrySize, uint32_t cachePartitionID);
static void surrenderCanvas(DavinciCacheEntry *entry);
static uint32_t getAvailableCacheSizeLimit(uint32_t cachePartitionID);
static int32_t reduceCache(uint32_t requestedFreeSize, uint32_t cachePartitionID);
static int32_t deleteEntryFromList(CacheNode *node, CacheNode *prev, uint32_t cachePartitionID);
static int32_t deleteAllEntries(DavinciCacheImageList *cacheImageList) ;
static int32_t DavinciCanvasCache_purgeCanvasCacheIdBased(DavinciCacheImageList *cacheImageList);
static int32_t DavinciCanvasCache_purgeCanvasCacheNameBased(DavinciCacheImageList *cacheImageList);

#if (FLUSH_ALGORITHM == FLUSH_LRU)
static int32_t deleteLRUEntry(uint32_t cachePartitionID);
#endif

#if (FLUSH_ALGORITHM == FLUSH_PRIORITY)
static int32_t deleteLowPriorityEntry(uint32_t cachePartitionID);
#endif

#if (FLUSH_ALGORITHM == FLUSH_PRIORITY_LRU)
static int32_t deleteLowPriorityLRUEntry(uint32_t cachePartitionID);
#endif

static int32_t deleteLeastImportantEntry(uint32_t cachePartitionID);
static void* getCanvasReference(DavinciCacheEntry *entry);
static uint32_t getCurrentRelativeTime(void);
static uint32_t getMaxSizeforPartition(uint32_t partitionId);

static uint32_t getCurrentRelativeTime(void)
{
    static uint32_t currentRelativeTime = 1;
    currentRelativeTime ++;
    return currentRelativeTime;
}

static void surrenderCanvas(DavinciCacheEntry *entry)
{
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
    entry->timeStamp = getCurrentRelativeTime();
    if (entry->referenceCount > 0)
    {
        entry->referenceCount--;
    }
    else
    {
        DBG((CVR_ERR, MOD_CHE, "dropReferenceCount: ERROR: Reference Count already ZERO\n"));
    }
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
}

static int32_t deleteEntryFromList(CacheNode *node, CacheNode *prev, uint32_t cachePartitionID)
{
    DBG((CVR_FRQ, MOD_CHE, "deleteEntryFromList Enter"));
    if (node == NULL || node->entry.referenceCount != 0)
    {
        if (node != NULL)
        {
            DBG((CVR_ERR, MOD_CHE, "Reference Count:%d\n", node->entry.referenceCount));
        }
        return ERR_DAVINCI_FAILED;
    }

    if (prev == NULL) /* deleting the first node */
    {
        f_CanvasCacheCntx.cacheList[cachePartitionID] = node->next;
    }
    else
    {
        prev->next = node->next;
    }

    f_CanvasCacheCntx.consumedCacheSize[cachePartitionID] -= daVinci2D_GetCanvasSizeInBytes(node->entry.canvas);
    destroyPurgedCanvas(&node->entry.canvas);
    switch(node->entry.imageType)
    {
        case DAVINCI_CACHE_IMAGE_TYPE_STRING:
        {
            DBG((CVR_FRQ, MOD_CHE,"node->entry.imageName = %s ",node->entry.imageName));
            daVinciHEAP_free(node->entry.imageName);
            break;
        }
        case DAVINCI_CACHE_IMAGE_TYPE_ID:
        {
            DBG((CVR_FRQ, MOD_CHE,"node->entry.cacheID = %d ",node->entry.cacheID));
            break;
        }
        case DAVINCI_CACHE_IMAGE_TYPE_MAX:
        {
            DBG((CVR_FRQ, MOD_CHE,"No supported IMAGE_TYPE"));
            break;
        }
    }
    daVinciHEAP_free(node);

    DBG((CVR_FRQ, MOD_CHE, "deleteEntryFromList Exit"));
    return ERR_DAVINCI_OK;
}

#if (FLUSH_ALGORITHM == FLUSH_LRU)
static int32_t deleteLRUEntry(uint32_t cachePartitionID)
{
    CacheNode *list = NULL;
    uint32_t timeStampLRU = INT_MAX;
    CacheNode *candidate = NULL, *candidatePrevNode = NULL, *prevNode = NULL;
    int32_t status = ERR_DAVINCI_OK;

    list = f_CanvasCacheCntx.cacheList[cachePartitionID];
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
    while (list != NULL)
    {
        if (list->entry.referenceCount == 0 && list->entry.timeStamp < timeStampLRU)
        {
            timeStampLRU = list->entry.timeStamp;
            candidatePrevNode = prevNode;
            candidate = list;
        }
        prevNode = list;
        list = list->next;
    }
    status = deleteEntryFromList(candidate, candidatePrevNode, cachePartitionID);
    return status;
}
#endif

#if 0
/* TODO: This is incomplete code. CORRECT this function, before enabling */
static CacheNode * getBalancedLowPriorityLRUEntry()
{
    int32_t rc = ERR_DAVINCI_FAILED;
    CacheNode *current = NULL;
    uint32_t timeStamp = INT_MAX;
    uint32_t priority = 0; /* Least priority */
    CacheNode *candidate = NULL;
    current = f_CanvasCacheCntx.cacheList;

    while (current != NULL)
    {
        if ((current->entry.referenceCount == 0) &&
            ((current->entry.priority + current->entry.timeStamp> priorityBalance) ||
             ((current->entry.priority == priority) && (current->entry.timeStamp < timeStamp))))
        {
            timeStamp = current->entry.timeStamp;
            priority = current->entry.priority;
            candidate = current;
        }
        current = current->next;
    }
    return candidate;
}
#endif

#if (FLUSH_ALGORITHM == FLUSH_PRIORITY_LRU)
static int32_t deleteLowPriorityLRUEntry(uint32_t cachePartitionID)
{
    CacheNode *current = NULL, *prevNode = NULL, *prevTempNode = NULL;
    uint32_t timeStamp = INT_MAX;
    uint32_t priority = INT_MAX;
    CacheNode *candidate = NULL;
    int32_t status = ERR_DAVINCI_OK;

    current = f_CanvasCacheCntx.cacheList[cachePartitionID];
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
    if (current == NULL)
    {
        DBG((CVR_ERR, MOD_CHE, "NO ELEMENTS in CACHE to free\n"));
        return ERR_DAVINCI_FAILED;
    }

    while (current != NULL)
    {

        if ((current->entry.referenceCount == 0) &&
            ((current->entry.priority < priority) ||
             ((current->entry.priority == priority) && (current->entry.timeStamp < timeStamp))))
        {
            timeStamp = current->entry.timeStamp;
            priority = current->entry.priority;
            prevNode = prevTempNode;
            candidate = current;

            DBG((CVR_FRQ, MOD_CHE, " Canvas - %p - referenceCount:%d, priority = %d , timeStamp:%d\n",
            current->entry.canvas, current->entry.referenceCount, current->entry.priority,
            current->entry.timeStamp));
        }

        prevTempNode = current;
        current = current->next;
    }

    status = deleteEntryFromList(candidate, prevNode, cachePartitionID);
    return status;
}
#endif

#if (FLUSH_ALGORITHM == FLUSH_PRIORITY)
static int32_t deleteLowPriorityEntry(uint32_t cachePartitionID)
{
    CacheNode *list = NULL, *prevNode = NULL, *prevTempNode = NULL;
    uint32_t priority = INT_MAX; /* Highest priority */
    CacheNode *candidate = NULL;
    int32_t status = ERR_DAVINCI_OK;

    list = f_CanvasCacheCntx.cacheList[cachePartitionID];
    while (list != NULL)
    {
        if (list->entry.referenceCount == 0 && list->entry.priority <= priority)
        {
            priority = list->entry.priority;
            prevNode = prevTempNode;
            candidate = list;
        }
        prevTempNode = list;
        list = list->next;
    }
    status = deleteEntryFromList(candidate, prevNode, cachePartitionID);
    return status;
}
#endif

static int32_t deleteLeastImportantEntry(uint32_t cachePartitionID)
{
    return
#if (FLUSH_ALGORITHM == FLUSH_LRU)
    deleteLRUEntry(cachePartitionID);
#elif (FLUSH_ALGORITHM == FLUSH_PRIORITY_LRU)
    deleteLowPriorityLRUEntry(cachePartitionID);
#elif (FLUSH_ALGORITHM == FLUSH_PRIORITY)
    deleteLowPriorityEntry(cachePartitionID);
#endif
}

/*
    Delete the cache items (if any) untill the requestedFreeSize is recovered.
    Do not try to reduceCache if we are still with-in the cacheSizeLimit after such
    an alloation; In any case, this function ensures that at least requestedFreeSize memory
    is available in Graphics CMM Partition.
*/
static int32_t reduceCache(uint32_t requestedFreeSize, uint32_t cachePartitionID)
{
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_WRN, MOD_CHE, ">>BEFORE reduceCache(%d) bytes - available:%d bytes",requestedFreeSize, getAvailableCacheSizeLimit(cachePartitionID)));
    while ((getAvailableCacheSizeLimit(cachePartitionID) < requestedFreeSize) && (rc == ERR_DAVINCI_OK))
    {
        rc = deleteLeastImportantEntry(cachePartitionID);
    }

    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_CHE, "DV3 - MEM - ERROR Could not free-up memory\n"));
    }
    DBG((CVR_WRN, MOD_CHE, "<< AFTER reduceCache(%d) bytes - available:%d bytes",requestedFreeSize, getAvailableCacheSizeLimit(cachePartitionID)));
    return rc;
}

static uint32_t getAvailableCacheSizeLimit(uint32_t cachePartitionID)
{
    return (f_CanvasCacheCntx.totalCacheSize[cachePartitionID] - f_CanvasCacheCntx.consumedCacheSize[cachePartitionID]);
}

static int32_t addToCache(DavinciCacheEntry *entry, uint32_t entrySize, uint32_t cachePartitionID)
{
    CacheNode *node = NULL;
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
    node = daVinciHEAP_allocate(sizeof(*node), DAVINCI_HEAP_USER_CACHE_MANAGER);
    if (node == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, __FUNCTION__));
        return ERR_DAVINCI_NOMEM;
    }
    memset(node, 0, sizeof(*node));
    node->entry = *entry;
    node->entry.timeStamp = getCurrentRelativeTime();
    node->entry.referenceCount = 1;
    node->next = f_CanvasCacheCntx.cacheList[cachePartitionID];
    f_CanvasCacheCntx.cacheList[cachePartitionID] = node;
    f_CanvasCacheCntx.consumedCacheSize[cachePartitionID] += entrySize;
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));
    return ERR_DAVINCI_OK;
}

static void* getCanvasReference(DavinciCacheEntry *entry)
{
    entry->referenceCount++;
    return entry->canvas;
}

static int32_t deleteAllEntries(DavinciCacheImageList *cacheImageList)
{
    CacheNode *thisNode = NULL, *prevNode = NULL, *nextNode = NULL;
    int32_t rc = ERR_DAVINCI_OK;
    int32_t deleteStatus = ERR_DAVINCI_OK;

    thisNode = f_CanvasCacheCntx.cacheList[cacheImageList->partitionId];
    DBG((CVR_FRQ, MOD_DV3, __FUNCTION__));
    while (thisNode != NULL)
    {
        nextNode = thisNode->next;
        deleteStatus = deleteEntryFromList(thisNode, prevNode, cacheImageList->partitionId);
        if (deleteStatus != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_CHE, "FAILED - resource: not freed becasue %d references\n",  thisNode->entry.referenceCount));
            rc = ERR_DAVINCI_FAILED;
            prevNode = thisNode; /* this node not deleted, so retain it */
        }
        thisNode = nextNode;
    }
    DBG((CVR_FRQ, MOD_DV3, "deleteAllEntries: status: %x",rc));
    return rc;
}

/**
 * Request Graphics to remove some or all the cached entries
 * Canvases that are being referred to shall NOT be purged.
 *
 *
 * @return  A status code.  OK if all the canvases requested have been purged or the function returns ERROR
 *
 * @status  Implemented.
 */
static int32_t DavinciCanvasCache_purgeCanvasCacheIdBased(DavinciCacheImageList *cacheImageList)
{
    CacheNode *thisNode = NULL, *prevNode = NULL;
    uint32_t i = 0;
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));

    for (i = 0; i < cacheImageList->imageListSize; i++)
    {
        thisNode = f_CanvasCacheCntx.cacheList[cacheImageList->partitionId];
        prevNode = NULL;
        while (thisNode != NULL)
        {
            if (cacheImageList->imageList[i] == thisNode->entry.cacheID)
            {
                DBG((CVR_FRQ, MOD_CHE, "deleted thisNode->entry.cacheID = %d",thisNode->entry.cacheID));
                rc |= deleteEntryFromList(thisNode, prevNode, cacheImageList->partitionId);
                break;
            }
            prevNode = thisNode;
            thisNode = thisNode->next;
        }
    }

    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCacheIdBased rc = %d ",rc));
    return rc;
}


static int32_t DavinciCanvasCache_purgeCanvasCacheNameBased(DavinciCacheImageList *cacheImageList)
{
    CacheNode *thisNode = NULL, *prevNode = NULL;
    uint32_t i = 0;
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_FRQ, MOD_CHE, __FUNCTION__));

    for (i = 0; i < cacheImageList->imageListSize; i++)
    {
        thisNode = f_CanvasCacheCntx.cacheList[cacheImageList->partitionId];
        prevNode = NULL;
        while (thisNode != NULL)
        {
            if (( thisNode->entry.imageName != NULL) && !strcmp( (char*)cacheImageList->imageList[i] , (char*)thisNode->entry.imageName))
            {
                rc |= deleteEntryFromList(thisNode, prevNode, cacheImageList->partitionId);
                DBG((CVR_FRQ, MOD_CHE, "deleted thisNode->entry.imageName = %s",thisNode->entry.imageName));
                break;
            }
            prevNode = thisNode;
            thisNode = thisNode->next;
        }
    }

    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCacheNameBased rc = %d ",rc));
    return rc;
}

static uint32_t getMaxSizeforPartition(uint32_t partitionId)
{
    DBG((CVR_FRQ, MOD_DV3, __FUNCTION__));
    switch ( partitionId)
    {
        case 0:
        {
            #ifdef GRAPHICS_CACHE_PARTITION_0_SIZE
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_0_SIZE = %d \n ",GRAPHICS_CACHE_PARTITION_0_SIZE));
                return GRAPHICS_CACHE_PARTITION_0_SIZE;
            #else
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_0_SIZE = %d \n ",0));
                return 0;
            #endif
        }
        case 1:
        {
            #ifdef GRAPHICS_CACHE_PARTITION_1_SIZE
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_1_SIZE = %d \n ",GRAPHICS_CACHE_PARTITION_1_SIZE));
                return GRAPHICS_CACHE_PARTITION_1_SIZE;
            #else
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_1_SIZE = %d \n ",0));
                return 0;
            #endif
        }
        case 2:
        {
            #ifdef GRAPHICS_CACHE_PARTITION_2_SIZE
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_2_SIZE = %d \n ",GRAPHICS_CACHE_PARTITION_2_SIZE));
                return GRAPHICS_CACHE_PARTITION_2_SIZE;
            #else
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_2_SIZE = %d \n ",0));
                return 0;
            #endif
        }
        case 3:
        {
            #ifdef GRAPHICS_CACHE_PARTITION_3_SIZE
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_3_SIZE = %d \n ",GRAPHICS_CACHE_PARTITION_3_SIZE));
                return GRAPHICS_CACHE_PARTITION_3_SIZE;
            #else
                DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_3_SIZE = %d \n ",0));
                return 0;
            #endif
        }
        default:
            DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_DEFAULT_SIZE = %d \n ",0));
            return 0;

    }
    DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_CACHE_PARTITION_DEFAULT_SIZE = %d \n ",0));
}


int32_t  DavinciCanvasCache_dropCanvasReference(DavinciCanvas *canvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    CacheNode *list = NULL;
    uint32_t count = 0;
    DBG((CVR_API, MOD_CHE, __FUNCTION__));

    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);
    for (count = 0 ; count < GRAPHICS_MAX_CACHE_PARTITIONS ; count++)
    {
        list = f_CanvasCacheCntx.cacheList[count];
        while (list != NULL)
        {
            if (canvas == list->entry.canvas)
            {
                surrenderCanvas(&list->entry);
                DBG((CVR_FRQ, MOD_DV3, "Canvas Surrendered"));
                rc = ERR_DAVINCI_OK; /* do NOT throw error, when canvas is cached */
                break;
            }
            list = list->next;
        }
    }
    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));
    DBG((CVR_MJR, MOD_CHE, "%s Exit status rc=%d", __FUNCTION__, rc));

    return rc;
}

int32_t DavinciCanvasCache_getCanvasReference(DavinciCacheImageData *cacheImageData)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    CacheNode *list = NULL;
    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);
    list = f_CanvasCacheCntx.cacheList[cacheImageData->cachePartitionID];
    DBG((CVR_API, MOD_CHE, __FUNCTION__));
    switch (cacheImageData->imageType)
    {

        case DAVINCI_CACHE_IMAGE_TYPE_ID:
        {
            while (list != NULL)
            {
                if (cacheImageData->cacheID == list->entry.cacheID)
                {
                    DBG((CVR_FRQ, MOD_CHE, "%s Success - Canvas with cacheID - %d found",__FUNCTION__, cacheImageData->cacheID));
                    *(cacheImageData->returnResult) = getCanvasReference(&list->entry);
                    rc = ERR_DAVINCI_OK ;
                    break;
                }
                list = list->next;
            }
            break;
        }

        case DAVINCI_CACHE_IMAGE_TYPE_STRING:
        {
            while (list != NULL)
            {
                if ((list->entry.imageName != NULL) && !strcmp((char*)cacheImageData->imageName, (char*)list->entry.imageName))
                {
                    DBG((CVR_FRQ, MOD_CHE, "%s Success - Canvas with imageName - %s found",__FUNCTION__, cacheImageData->imageName));
                    *(cacheImageData->returnResult) = getCanvasReference(&list->entry);
                    rc = ERR_DAVINCI_OK ;
                }
                list = list->next;
            }
            break;
        }
        case DAVINCI_CACHE_IMAGE_TYPE_MAX:
        {
            DBG((CVR_ERR, MOD_CHE,"No supported IMAGE_TYPE"));
            break;
        }
    }

    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));
    DBG((CVR_FRQ, MOD_CHE, "%s Exit status rc = %d", __FUNCTION__, rc));
    return rc;
}

int32_t  DavinciCanvasCache_addCanvas(DavinciCacheImageData *cacheImageData)
{
    uint32_t currentCanvasSize = 0 , imageNameLength = 0;
    int32_t rc = ERR_DAVINCI_OK;
    DavinciCacheEntry cacheEntry = { 0 };
    DBG((CVR_API, MOD_DV3, __FUNCTION__));

    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);

    currentCanvasSize = daVinci2D_GetCanvasSizeInBytes(*(cacheImageData->returnResult));
    if (currentCanvasSize > f_CanvasCacheCntx.totalCacheSize[cacheImageData->cachePartitionID])
    {
        DBG((CVR_ERR, MOD_DV3, "%s Canvas size is bigger than partition currentCanvasSize = %d \
        totalCacheSize[cacheImageData->cachePartitionID] =%d ",__FUNCTION__, currentCanvasSize, f_CanvasCacheCntx.totalCacheSize[cacheImageData->cachePartitionID]));

        rc = ERR_DAVINCI_NOMEM; /* Cache is not big enough to hold this canvas */
    }

    if ((rc == ERR_DAVINCI_OK) && (currentCanvasSize > getAvailableCacheSizeLimit(cacheImageData->cachePartitionID)))
    {
        rc = reduceCache(currentCanvasSize, cacheImageData->cachePartitionID);
    }

    if (rc == ERR_DAVINCI_OK)
    {

        switch( cacheImageData->imageType)
        {
            case DAVINCI_CACHE_IMAGE_TYPE_ID:
            {
                cacheEntry.cacheID = cacheImageData->cacheID;
                cacheEntry.imageType = DAVINCI_CACHE_IMAGE_TYPE_ID;
                DBG((CVR_FRQ, MOD_CHE," Add to cache cacheImageData->cacheID =%d ",cacheImageData->cacheID));
                break;
            }
            case DAVINCI_CACHE_IMAGE_TYPE_STRING:
            {
                imageNameLength = (strlen((char*)cacheImageData->imageName)+ 1);
                cacheEntry.imageName = (uint8_t *)daVinciHEAP_allocate(imageNameLength, DAVINCI_HEAP_USER_CACHE_MANAGER );
                memcpy( cacheEntry.imageName, cacheImageData->imageName , imageNameLength);
                cacheEntry.imageType = DAVINCI_CACHE_IMAGE_TYPE_STRING;
                DBG((CVR_FRQ, MOD_CHE," Add to cache cacheImageData->imageName =%s ",cacheImageData->imageName));
                break;
            }
            case DAVINCI_CACHE_IMAGE_TYPE_MAX:
            default:
            {
                DBG((CVR_ERR, MOD_CHE," Wrong Image type passed to cache "));
                rc = ERR_DAVINCI_BADPARAM;
                break;
            }
        }
        if(rc == ERR_DAVINCI_OK)
        {
            cacheEntry.canvas = (*(cacheImageData->returnResult));
            cacheEntry.priority = cacheImageData->cachePriority;
            rc = addToCache(&cacheEntry, currentCanvasSize, cacheImageData->cachePartitionID);
        }

    }
    else
    {

        DBG((CVR_CTN, MOD_CHE, "Cache full -Canvas could not be cached Cache-Consumed = %d \
        currentCanvasSize =%d \n",f_CanvasCacheCntx.consumedCacheSize[cacheImageData->cachePartitionID],currentCanvasSize));
        rc = ERR_DAVINCI_NOMEM;
    }

    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));
    DBG((CVR_API, MOD_CHE, "%s Exit status rc =%d ",__FUNCTION__, rc));
    return rc;
}


int32_t DavinciCanvasCache_purgeCanvasCache(DavinciCacheImageList *cacheImageList)
{
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_CHE, __FUNCTION__));

    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);

    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCache Type = %d ",cacheImageList->listType));
    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCache ImageList = %x ",cacheImageList->imageList));
    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCache  ImageList Size = %d",cacheImageList->imageListSize));
    DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeCanvasCache  PartitionId =%d ",cacheImageList->partitionId));
    switch(cacheImageList->listType)
    {
        case DAVINCI_CACHE_IMAGE_LIST_ID:
        {
            rc = DavinciCanvasCache_purgeCanvasCacheIdBased(cacheImageList);
            break;
        }
        case DAVINCI_CACHE_IMAGE_LIST_STRING:
        {
            rc = DavinciCanvasCache_purgeCanvasCacheNameBased(cacheImageList);
            break;
        }
        case DAVINCI_CACHE_IMAGE_LIST_PARTITION_ID:
        {
            rc = deleteAllEntries(cacheImageList);
            break;
        }
        case DAVINCI_CACHE_IMAGE_LIST_MAX:
        {
            DBG((CVR_ERR, MOD_CHE," Wrong Image list type passed to purge "));
            break;
        }
    }

    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));

    DBG((CVR_API, MOD_CHE, "%s Exit status rc =%d ",__FUNCTION__, rc));

    return rc;
}

int32_t DavinciCanvasCache_purgeUnused(uint32_t requestedFreeSize)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t count = 0;
    DBG((CVR_API, MOD_CHE, __FUNCTION__));
    DBG((CVR_FRQ, MOD_CHE, ">>BEFORE reduceCache(%d) bytes ",requestedFreeSize));

    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);

    for(count = 0; count < GRAPHICS_MAX_CACHE_PARTITIONS; count++)
    {
        rc = ERR_DAVINCI_OK;
        while(rc == ERR_DAVINCI_OK)
        {
            rc = deleteLeastImportantEntry(count);
            if (daVinciHEAP_availableMoveableBlock(requestedFreeSize) == TRUE)
            {
                /* Memroy available*/
                rc = ERR_DAVINCI_OK;
                DBG((CVR_FRQ, MOD_CHE, "Enough memory available break"));
                break;
            }

        }
        if (rc == ERR_DAVINCI_OK)
        {
            /* enough memory available */
            DBG((CVR_FRQ, MOD_CHE, "Enough memory available stop loop"));
            break;
        }
    }
    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_CHE, "DV3 - MEM - ERROR Could not free-up memory\n"));
    }

    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));

    DBG((CVR_API, MOD_CHE, "%s Exit status rc =%d ",__FUNCTION__, rc));

    return rc;
}

uint32_t DavinciCanvasCache_getTotalSize(uint32_t cachePartitionID)
{
    uint32_t rc = 0;
    DBG((CVR_API, MOD_CHE, __FUNCTION__));

    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), 0);

    DBG((CVR_FRQ, MOD_CHE, "cachePartitionID = %d  cacheTotalSize = %d \n ",cachePartitionID, f_CanvasCacheCntx.totalCacheSize[cachePartitionID]));

    rc = f_CanvasCacheCntx.totalCacheSize[cachePartitionID];

    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));

    DBG((CVR_API, MOD_CHE, "%s Exit status rc=%d", __FUNCTION__, rc));

    return rc;
}

void DavinciCanvasCache_initPartition(void)
{
    uint32_t count = 0;

    DBG((CVR_API, MOD_CHE, __FUNCTION__));
    DBG((CVR_FRQ, MOD_CHE, "GRAPHICS_MAX_CACHE_PARTITIONS = (%d) ",GRAPHICS_MAX_CACHE_PARTITIONS));
    f_CanvasCacheCntx.lock.sem = OSSemCreate(1);
    if(f_CanvasCacheCntx.lock.sem == NULL)
    {
        DBG((CVR_API, MOD_CHE, "f_CanvasCacheCntx.lock.sem OSSemCreate failed!!!"));
    }
    f_CanvasCacheCntx.lock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
    f_CanvasCacheCntx.lock.lockCount = 0;

    for(count = 0; count < GRAPHICS_MAX_CACHE_PARTITIONS; count++)
    {
        f_CanvasCacheCntx.totalCacheSize[count] = getMaxSizeforPartition(count);
        DBG((CVR_FRQ, MOD_CHE, " DV3 - DavinciCanvasCache_initPartition - totalCacheSize[%d] = %d, \
        count = %d\n",count, f_CanvasCacheCntx.totalCacheSize[count], count));
    }
#ifdef GRAPHICS_CANVAS_DUMP
    /* Initialize periodic canvas dump timer */
    CanvasDump_initPeriodicDumpTimer();
    CANVAS_DBG(("[CANVAS_CACHE] Periodic canvas dump timer initialization attempted"));
#endif
    DBG((CVR_API, MOD_CHE, "%s Exited", __FUNCTION__));
}
/******************************************************************************
 * Function:      DavinciCanvasCache_purgeAllCanvasCachePartition
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:  This function will iterate till MAX cache partions
 *               and purge all the cached canvases.
 *******************************************************************************/
void DavinciCanvasCache_purgeAllCanvasCachePartition(void)
{
    uint32_t count = 0;
    DavinciCacheImageList cacheImageList;

    memset(&cacheImageList, 0, sizeof(cacheImageList));
    cacheImageList.listType = DAVINCI_CACHE_IMAGE_LIST_PARTITION_ID;
    daVinciGLOB_OSWrapMutexSemWait(&(f_CanvasCacheCntx.lock), (uint16_t)0);
    for(count = 0; count < GRAPHICS_MAX_CACHE_PARTITIONS; count++)
    {
        cacheImageList.partitionId = count;
        DBG((CVR_FRQ, MOD_CHE, "DavinciCanvasCache_purgeAllCanvasCachePartition\
                totalCacheSize[%d] = %d\n",count,
                f_CanvasCacheCntx.totalCacheSize[count]));
        DavinciCanvasCache_purgeCanvasCache(&cacheImageList);
    }
    daVinciGLOB_OSWrapMutexSemSignal(&(f_CanvasCacheCntx.lock));

}

#ifdef GRAPHICS_CANVAS_DUMP
void* DavinciCanvasCache_getCanvasCacheCntxPtr(void)
{
    return &f_CanvasCacheCntx;
}
#endif


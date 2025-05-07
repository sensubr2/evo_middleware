/*****************************************************************************
 *
 *  tslayout.c  - Layout object implementation.
 *
 *  Copyright (C) 2005-2006, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayout.h"
#include "pvlayout.h"
#include "tsmem.h"
#include "otscript.h"

/* #define TS_PRINT_EVENTS(message) TS_PRINTF_DEBUG(message) */
#define TS_PRINT_EVENTS(message)

/* #define TS_DEBUG_INLINE_IMAGES */

static TsInt32
TsTextContainerMap_compare(void *v1, void *v2)
{
    TsTextContainerMap *m1, *m2;
    m1 = (TsTextContainerMap *)v1;
    m2 = (TsTextContainerMap *)v2;
    if (m1->containerID == m2->containerID)
        return  0;
    else
        return -1;
}

static void
TsTextContainerMap_done(void *v)
{
    TsTextContainerMap *m;
    m = (TsTextContainerMap *)v;
    TsTextContainer_releaseHandle(m->container);
}

static TsInt32
TsInlineImageData_compare(void *v1, void *v2)
{
    TsInlineImageData *d1, *d2;
    d1 = (TsInlineImageData *)v1;
    d2 = (TsInlineImageData *)v2;

    if (d1->index < d2->index)
        return -1;
    else if (d1->index == d2->index)
        return 0;
    else
        return 1;
}


static void
releaseAllInlineImages(TS_CONST TsLayout *layout)
{
    TsInt32 numRecords;
    TsInt32 i;
    TsInlineImageRecord *imageRecord;

    if(layout->inlineImageCallbacks.releaseInlineImage != NULL)
    {
        numRecords = TsDynamicArray_length(&layout->inlineImages);
        for (i = 0; i < numRecords; i++)
        {
            imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
            if(imageRecord == NULL)
                continue;
            while(imageRecord->handlesAvailable > 0)
            {
                (void)layout->inlineImageCallbacks.releaseInlineImage(layout->inlineImageCallbacks.view,imageRecord->imageHandle);
                imageRecord->handlesAvailable -= 1;
            }
        }
    }
}


static void
TsLayout_freeDisplayList(TsLayout *layout)
{
    if (layout != NULL)
    {
        if (layout->displayList != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeDisplayList (display list)");
            TsMemMgr_free(layout->memMgr, layout->displayList);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->displayList = 0;
            layout->displayListAllocated = 0;
            layout->displayListLength = 0;
        }

        if (layout->displayListLines != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeDisplayList (display list lines)");
            TsMemMgr_free(layout->memMgr, layout->displayListLines);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->displayListLines = 0;
            layout->displayListLinesAllocated = 0;
            layout->numLines = 0;
            layout->prevNumLines = 0;
        }

        if (layout->dListBackup.displayList != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeDisplayList (backup display list)");
            TsMemMgr_free(layout->memMgr, layout->dListBackup.displayList);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->dListBackup.displayList = 0;
            layout->dListBackup.displayListAllocated = 0;
            layout->dListBackup.displayListLength = 0;
            layout->prevDisplayListLength = 0;
        }

        if (layout->dListBackup.displayListLines != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeDisplayList (backup display list lines)");
            TsMemMgr_free(layout->memMgr, layout->dListBackup.displayListLines);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->dListBackup.displayListLines = 0;
            layout->dListBackup.displayListLinesAllocated = 0;
            layout->dListBackup.restoredBackedupLines = FALSE;
            layout->numLines = 0;
            layout->prevNumLines = 0;
        }
    }
}


static void
TsLayout_freeTextInfoArray(TsLayout *layout)
{
    if (layout != NULL)
    {
        if (layout->fullText.textInfoArray != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeTextInfoArray (textInfoArray)");
            TsMemMgr_free(layout->memMgr, layout->fullText.textInfoArray);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->fullText.textInfoArray = NULL;
        }
        if (layout->chunkOfText.textInfoArray != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeTextInfoArray (chunkOfText.textInfoArray)");
            TsMemMgr_free(layout->memMgr, layout->chunkOfText.textInfoArray);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->chunkOfText.textInfoArray = NULL;
            layout->chunkOfText.textInfoArrayLen = 0;
            layout->chunkOfText.capacity = 0;
        }
        if(layout->bufferForNFD.textInfoArray != NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeTextInfoArray (bufferForNFD.textInfoArray)");
            TsMemMgr_free(layout->memMgr, layout->bufferForNFD.textInfoArray);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->bufferForNFD.textInfoArray = NULL;
            layout->bufferForNFD.textInfoArrayLen = 0;
            layout->bufferForNFD.capacity = 0;
        }
    }
}


static void
initFontStyleParams(TsFontStyleParams *fontStyleParams)
{
    fontStyleParams->ascender = 0;
    fontStyleParams->descender = 0;
    fontStyleParams->leading = 0;
    fontStyleParams->xBLOff = 0;
    fontStyleParams->yBLOff = 0;
    fontStyleParams->startIndex = TS_INT32_MIN;
    fontStyleParams->endIndex = TS_INT32_MIN;
}


void
TsLayout_initAttribCache(TsLayout *layout)
{
    TsAttribCache *attribCache;
    attribCache = &layout->attribCache;
    TsUInt8WithRange_set(&attribCache->bidiOverride, TS_INT32_MIN, TS_INT32_MIN, 0);
    initFontStyleParams(&attribCache->fontStyleParams);
    TsTagWithRange_set(&attribCache->language, TS_INT32_MIN, TS_INT32_MIN, TsTag_DFLT);
}


static void
TsLayout_sendMessage(TS_CONST TsLayout *layout, TsEvent event)
{
    if (layout->observerCount > 0)
    {
        TsLength len = TsDynamicArray_length(&layout->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&layout->observers, i);

            if ((oi != NULL) && (oi->callback != NULL))
            {
                oi->callback(oi->observer, layout, event, NULL);
            }
        }
    }
}


static void
TsLayout_eventHandler(TS_CONST void *layoutObj, TS_CONST void *sender, TsEvent event, TS_CONST void *data)
{
    TsLayout *layout;
    TsBool needToShape, needToLayout, needToRedisplay;
    TsTextMessageData *md;

    if ((NULL == layoutObj) || (NULL == sender))
    {
        return;
    }

    needToShape = FALSE;
    needToLayout = FALSE;
    needToRedisplay = FALSE;

    layout = (TsLayout *)layoutObj;
    md = (TsTextMessageData *)data;

    switch (event)
    {

    case TS_EVENT_LAYOUT_CONTROL_RECOMPOSE_NEEDED:
        TS_PRINT_EVENTS(("Event: TS_EVENT_LAYOUT_CONTROL_RECOMPOSE_NEEDED.\n"));
        needToShape = TRUE;
        break;

    case TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED:
        TS_PRINT_EVENTS(("Event: TS_EVENT_LAYOUT_OPTIONS_RECOMPOSE_NEEDED.\n"));
        needToShape = TRUE;
        layout->needToUpdateShaperOptions = TRUE;
        break;
    case TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED:
        TS_PRINT_EVENTS(("Event: TS_EVENT_LAYOUT_OPTIONS_REDISPLAY_NEEDED.\n"));
        needToRedisplay = TRUE;
        break;

    case TS_EVENT_TEXT_INSERTION:
        {
            if (NULL != md)
            {
                TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_INSERTION\t(insert point: %d\tlength: %d)\n",
                            md->index, md->length));
                if(layout->shapeBehavior == TS_SHAPE_NONE)
                {
                    layout->shapeBehavior = TS_SHAPE_AFTER_INSERT;
                    layout->shapeMessageData = *md;
                } else
                {
                    layout->shapeBehavior = TS_SHAPE_ALL;
                }
            }
            needToShape = TRUE;
        }
        break;
    case TS_EVENT_TEXT_REMOVAL:
        {
            if (NULL != md)
            {
                TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_REMOVAL\t(remove point: %d\tlength: %d)\n",
                                        md->index, md->length));
                if(layout->shapeBehavior == TS_SHAPE_NONE)
                {
                    layout->shapeBehavior = TS_SHAPE_AFTER_REMOVAL;
                    layout->shapeMessageData = *md;
                } else
                {
                    layout->shapeBehavior = TS_SHAPE_ALL;
                }
            }
            needToShape = TRUE;
        }
        break;

    case TS_EVENT_TEXT_ATTRIBUTE_SHAPING_NEEDED:
        {
            if (NULL != md)
            {
                TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_ATTRIBUTE_SHAPING_NEEDED\t(index: %d\tlength: %d}\n",
                                    md->index, md->length));
                if(layout->shapeBehavior == TS_SHAPE_NONE)
                {
                    layout->shapeBehavior = TS_SHAPE_AFTER_ATTRIB_CHANGE;
                    layout->shapeMessageData = *md;
                } else if(layout->shapeBehavior == TS_SHAPE_AFTER_ATTRIB_CHANGE || layout->shapeBehavior == TS_LAYOUT_AFTER_ATTRIB_CHANGE) {
                    /* update range but leave shapeBehavior as is */
                    TsIndex start = layout->shapeMessageData.index;
                    TsIndex end = layout->shapeMessageData.index + layout->shapeMessageData.length;

                    start = MIN(start, md->index);
                    end = MAX(end, md->index + md->length);

                    layout->shapeMessageData.index = start;
                    layout->shapeMessageData.length = end - start;
                    /* upgrade to TS_SHAPE_AFTER_ATTRIB_CHANGE */
                    layout->shapeBehavior = TS_SHAPE_AFTER_ATTRIB_CHANGE;
                } else {
                    layout->shapeBehavior = TS_SHAPE_ALL;
                }
            }
            needToShape = TRUE;
        }
        break;

    case TS_EVENT_TEXT_ATTRIBUTE_LAYOUT_NEEDED:
        {
            if (NULL != md)
            {
                TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_ATTRIBUTE_LAYOUT_NEEDED\t(index: %d\tlength: %d}\n",
                                    md->index, md->length));
                if(layout->shapeBehavior == TS_SHAPE_NONE)
                {
                    layout->shapeBehavior = TS_LAYOUT_AFTER_ATTRIB_CHANGE;
                    layout->shapeMessageData = *md;
                } else if(layout->shapeBehavior == TS_LAYOUT_AFTER_ATTRIB_CHANGE || layout->shapeBehavior == TS_SHAPE_AFTER_ATTRIB_CHANGE) {
                    /* update range but leave shapeBehavior as is */
                    TsIndex start = layout->shapeMessageData.index;
                    TsIndex end = layout->shapeMessageData.index + layout->shapeMessageData.length;

                    start = MIN(start, md->index);
                    end = MAX(end, md->index + md->length);

                    layout->shapeMessageData.index = start;
                    layout->shapeMessageData.length = end - start;
                } else {
                    layout->shapeBehavior = TS_SHAPE_ALL;
                }
            }
            needToLayout = TRUE;
        }
        break;
    case TS_EVENT_TEXT_ATTRIBUTE_REDISPLAY_NEEDED:
        {
            if (NULL != md)
            {
                TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_ATTRIBUTE_REDISPLAY_NEEDED\t(index: %d\tlength: %d)\n",
                                md->index, md->length));
            }
            needToRedisplay = TRUE;
        }
        break;

    case TS_EVENT_TEXT_CONTAINER_SIZE:
        TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_CONTAINER_SIZE.\n"));
        needToLayout = TRUE;
        break;
    case TS_EVENT_TEXT_CONTAINER_MAX_LINES:
        TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_CONTAINER_MAX_LINES.\n"));
        needToLayout = TRUE;
        break;
    case TS_EVENT_TEXT_CONTAINER_ANCHORED_OBJECT:
        TS_PRINT_EVENTS(("Event: TS_EVENT_TEXT_CONTAINER_ANCHORED_OBJECT.\n"));
        needToLayout = TRUE;
        break;

    case TS_EVENT_CLIENT_INSERT_TEXT:
        TS_PRINT_EVENTS(("Event: TS_EVENT_CLIENT_INSERT_TEXT.\n"));
        needToShape = TRUE;
        break;
    case TS_EVENT_CLIENT_REMOVE_TEXT:
        TS_PRINT_EVENTS(("Event: TS_EVENT_CLIENT_REMOVE_TEXT.\n"));
        needToShape = TRUE;
        break;

    default:
        break;
    }

    if ((needToShape) || (needToLayout))
    {
        if(needToShape)
        {
            if(layout->shapeBehavior == TS_SHAPE_NONE)
                layout->shapeBehavior = TS_SHAPE_ALL;
        }
        if(needToLayout && layout->shapeBehavior == TS_SHAPE_NONE)
        {
            layout->isLaidOut = FALSE;
        }
        TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);
    }
    else if (needToRedisplay)
    {
        TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_REDISPLAY_NEEDED);
    }
}


TsResult
TsLayout_addContainerToLayout(TsLayout *layout, TsTextContainer *container,
                              TsInt32 containerID, TsPoint containerOrigin)
{
    TsResult result;
    TsTextContainerMap containerMap;

    containerMap.container = TsTextContainer_copyHandle(container);
    containerMap.containerID = containerID;
    containerMap.containerOrigin = containerOrigin;

    TS_SET_MEMSTR(layout->memMgr, "TsLayout_addTextContainer (growing containers array)");
    if (TsDynamicArray_append(&layout->containers, &containerMap) < 0)
    {
        TsTextContainer_releaseHandle(container);
        return (TS_ERR_MALLOC_FAIL);
    }

    result = TsTextContainer_registerObserver(container, (void *)layout, TsLayout_eventHandler);

    return result;
}


static TsBool
TsInlineImageCallbacks_isEqual(TS_CONST TsInlineImageCallbacks *a, TS_CONST TsInlineImageCallbacks *b)
{
    if (a->view != b->view) return FALSE;
    if (a->getInlineImage != b->getInlineImage) return FALSE;
    if (a->drawInlineImage != b->drawInlineImage) return FALSE;
    if (a->releaseInlineImage != b->releaseInlineImage) return FALSE;

    return TRUE;
}


#ifdef TS_DEBUG_INLINE_IMAGES
static void
printInlineImageHandleInfo(TsLayout *layout)
{
    TsInlineImageRecord *imageRecord;
    TsInt32 i;
    TsInt32 numRecords;

    numRecords = TsDynamicArray_length(&layout->inlineImages);
    for (i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        TS_PRINTF_DEBUG(("image handle: %3d, inUse: %3d, available: %3d\n", i, imageRecord->handlesInUse, imageRecord->handlesAvailable))
    }
}
#endif


TsResult
TsLayout_setInlineImageMetrics(TsLayout *layout, TsUInt32 imageHandle, TS_CONST TsInlineImageMetrics *imageMetrics)
{
    TsBool found;
    TsInlineImageRecord *imageRecord;
    TsInt32 i;
    TsInt32 numRecords;

    found = FALSE;
    numRecords = TsDynamicArray_length(&layout->inlineImages);
    for (i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        if(imageRecord->imageHandle == imageHandle)
        {
            TS_MEMCPY(&imageRecord->imageMetrics, imageMetrics, sizeof(TsInlineImageMetrics));
            imageRecord->handlesAvailable += 1;
            imageRecord->handlesInUse += 1;
            found = TRUE;
            break;
        }
    }
    if(found == FALSE)
    {
        TsInlineImageRecord newRecord;
        newRecord.imageHandle = imageHandle;
        newRecord.handlesAvailable = 1;
        newRecord.handlesInUse = 1;
        TS_MEMCPY(&newRecord.imageMetrics, imageMetrics, sizeof(TsInlineImageMetrics));
        if (-1 == TsDynamicArray_append(&layout->inlineImages, &newRecord))
            return (TS_ERR_REALLOC_FAIL);
    }
#ifdef TS_DEBUG_INLINE_IMAGES
    printInlineImageHandleInfo(layout);
#endif
    return (TS_OK);
}


static TsResult
retrieveBoundingBox(TS_CONST TsLayout *layout, TS_CONST TsDisplayListEntry *glyphEntry, TsGlyphInfo *info)
{
    TsResult result;
    
    result = TS_OK;
    
    if (glyphEntry->glyphID != TsGlyphID_NOP)
    {
        TsFontStyle *fontStyle;
        TsGlyphMetrics glyphMetrics;

        fontStyle = TsText_getInternalFontStyle(layout->source, glyphEntry->sourceIndex, NULL, NULL);

        if(fontStyle != NULL)
        {
            result = TsFontStyle_getGlyphMetrics(fontStyle, glyphEntry->glyphID, &glyphMetrics);

            if (result == TS_ERR_GLYPHMAP_NOT_FOUND)
            {
                result = TS_OK;
            }

            if(result == TS_OK)
            {
                info->boundingBox = glyphMetrics.boundingBox;
            }
            TsFontStyle_releaseHandle(fontStyle);
        }
    }
    else if((glyphEntry->boundaryFlags & TS_INLINE_IMAGE) != 0)
    {
        TsUInt32 imageHandle;
        TsInlineImageMetrics imageMetrics;

        /* Note: no need to propagate result of call to TsLayout_getInlineImageHandle() */  
        if(TS_OK == TsLayout_getInlineImageHandle(layout, glyphEntry->sourceIndex, NULL, NULL, &imageHandle))
        {
            TsLayout_getInlineImageMetrics(layout, imageHandle, &imageMetrics);
            info->boundingBox = imageMetrics.boundingBox;
        }
    }
    return result;
}



/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsLayout *
TsLayout_newex2(TsMemMgr *memMgr, TsText *text, TsLayoutControl *control, TsLayoutOptions *options, TsFontStyleMgr *fntStyleMgr)
{
    TsLayout *layout;
    TsResult result;

    TS_SET_MEMSTR(memMgr, "TsLayout_newex");
    layout = TsMemMgr_malloc(memMgr, sizeof(TsLayout));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(layout);
    TS_MEMSET(layout, 0, sizeof(TsLayout));

    layout->mode = TS_LAYOUT_MODE_NONE;
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;
    layout->memMgr = TsMemMgr_copyHandle(memMgr);

    /* Handle TsText argument */
    if (text == NULL)
    {
        /* If TsText is NULL then this layout object can only be used in
           string-based layout mode.The text object will be created later on 
           in composeString. No need to register as an observer.
         */
        layout->mode = TS_LAYOUT_MODE_STRING_BASED;
        layout->subMode = TS_LAYOUT_SUBMODE_NONE;
    }
    else
    {
        /* If TsText is not NULL then get a handle to it and register as an observer */
        layout->source = TsText_copyHandle(text);

        result = TsText_registerObserver(layout->source, (void *)layout, TsLayout_eventHandler);
        if (TS_OK != result)
        {
            TS_PRINTF_DEBUG(("Failed to register with text object.\n"));
        }
    }

    /* Handle TsLayoutControl argument */
    if (control == NULL)
    {
        /* If TsLayoutControl is NULL then construct it */
        layout->control = TsLayoutControl_newex(memMgr);
        if (layout->control == NULL)
        {
            TsLayout_delete(layout);
            return(NULL);
        }
    }
    else
    {
        /* If TsLayoutControl is not NULL then get a handle to it */
        layout->control = TsLayoutControl_copyHandle(control);
    }

   /* Register as observer of layout control object */
    result = TsLayoutControl_registerObserver(layout->control, (void *)layout, TsLayout_eventHandler);
    if (TS_OK != result)
    {
        TS_PRINTF_DEBUG(("Failed to register with layout control object.\n"));
    }

    /* Handle TsLayoutOptions argument */
    if (options == NULL)
    {
        /* If TsLayoutOptions is NULL then construct it */
        layout->options = TsLayoutOptions_newex(memMgr);

        if (layout->options == NULL)
        {
            TS_PRINTF_DEBUG(("Malloc error"));
            TsLayout_delete(layout);
            return (NULL);
        }
    }
    else
    {
        /* If TsLayoutOptions is not NULL then get a handle to it */
        layout->options = TsLayoutOptions_copyHandle(options);
    }

    /* Register as observer of layout options object */
    result = TsLayoutOptions_registerObserver(layout->options, (void *)layout, TsLayout_eventHandler);
    if (TS_OK != result)
    {
        TS_PRINTF_DEBUG(("Failed to register with layout options object.\n"));
    }

    /* Construct a shaper object */
    layout->shaper = TsShaper_new(memMgr);
    if (layout->shaper == NULL)
    {
        TS_PRINTF_DEBUG(("Malloc error"));
        TsLayout_delete(layout);
        return (NULL);
    }

    /* shaper font will be constructed when needed */
    layout->shaperFont = NULL;

    /* Construct bidi control object */
#ifndef TS_NO_BIDIRECTIONAL
    layout->bidiNeededForLayout = FALSE;
#endif

    layout->refCount = 0;
    layout->isShaped = FALSE;
    layout->shapeBehavior = TS_SHAPE_ALL;
    layout->isLaidOut = FALSE;
    layout->needToUpdateShaperOptions = TRUE;

    layout->fullText.memMgr = memMgr;
    layout->fullText.textInfoArray = NULL;
    layout->fullText.textInfoArrayLen = 0;

    layout->chunkOfText.memMgr = memMgr;
    layout->chunkOfText.textInfoArray = NULL;
    layout->chunkOfText.textInfoArrayLen = 0;
    layout->chunkOfText.capacity = 0;

    layout->bufferForNFD.memMgr = memMgr;
    layout->bufferForNFD.textInfoArray = NULL;
    layout->bufferForNFD.textInfoArrayLen = 0;
    layout->bufferForNFD.capacity = 0;

    layout->displayListLines = NULL;
    layout->numLines = 0;
    layout->prevNumLines = 0;
    layout->numCharsComposed = 0;
    layout->displayListLinesAllocated = 0;

    layout->displayList = NULL;
    layout->displayListLength = 0;
    layout->prevDisplayListLength = 0;
    layout->displayListAllocated = 0;

    layout->dListBackup.displayListLines = NULL;
    layout->dListBackup.numLines = 0;
    layout->dListBackup.displayListLinesAllocated = 0;
    layout->dListBackup.restoredBackedupLines = FALSE;

    layout->dListBackup.displayList = NULL;
    layout->dListBackup.displayListLength = 0;
    layout->dListBackup.displayListAllocated = 0;

    layout->minLogicalOrder = 0;
    layout->maxLogicalOrder = 0;
    layout->maxSourceIndex = 0;
    layout->maxSourceIndexUsed = 0;

    result = TsDynamicArray_initex(&layout->containers, memMgr, sizeof(TsTextContainerMap),
                        NULL,
                        NULL,
                        TsTextContainerMap_compare,
                        TsTextContainerMap_done);

    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&layout->containers, 2);
    }

    if (result == TS_OK)
    {
        result = TsDynamicArray_initex(&layout->paragraphs, memMgr, sizeof(TsLayoutParagraph),
                            NULL,
                            NULL,
                            NULL,
                            NULL);
    }

    if (result == TS_OK)
    {
        result = TsDynamicArray_initex(&layout->observers, memMgr, sizeof(TsObserverInfo),
                                    NULL, NULL, NULL, NULL);
    }
    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&layout->observers, 2);
    }

    if(result == TS_OK)
    {
        result = TsDynamicArray_initex(&layout->inlineImages, memMgr, sizeof(TsInlineImageRecord),
                                     NULL,
                                     NULL,
                                     NULL,
                                     NULL);
    }

    if(result == TS_OK)
    {
        result = TsDynamicArray_initex(&layout->inlineImageData, memMgr, sizeof(TsInlineImageData),
                                     NULL,
                                     NULL,
                                     TsInlineImageData_compare,
                                     NULL);
    }

    if (TS_OK != result)
    {
        TsLayout_delete(layout); /* Klocwork reports 'unreachable code' here (since the current implementation
                                    of TsDynamicArray_initex will always return TS_OK as called above). */
        return (NULL);
    }


#ifdef TS_USE_EXTERNAL_USERDATA
    layout->externalUserData.deleteIt = NULL;
    layout->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsLayout, (void*)layout, &layout->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsLayout_delete(layout);
        return (NULL);
    }
#endif


    layout->observerCount = 0;

    TsCaret_setInvalidCaret(&layout->mark);
    TsCaret_setInvalidCaret(&layout->point);
    TsCaret_setInvalidCaret(&layout->cache);

    TsLayout_initAttribCache(layout);

    if (fntStyleMgr != NULL)
        layout->internalFontStyleMgr = TsFontStyleMgr_copyHandle(fntStyleMgr);
    else
        layout->internalFontStyleMgr = TsFontStyleMgr_newex(memMgr);

    if(layout->internalFontStyleMgr == NULL)
    {
        TsLayout_delete(layout);
        return (NULL);
    }

    return (TsLayout_copyHandle(layout));

}

TsLayout *
TsLayout_newex(TsMemMgr *memMgr, TsText *text, TsLayoutControl *control, TsLayoutOptions *options)
{
    return TsLayout_newex2(memMgr, text, control, options, NULL);
}


TsLayout *
TsLayout_new(TsText *text, TsLayoutControl *control, TsLayoutOptions *options)
{
    return (TsLayout_newex(NULL, text, control, options));
}


void
TsLayout_delete(TsLayout *layout)
{
    if (layout != NULL)
    {
        if (layout->refCount <= 1)
        {
            TsMemMgr *memMgr;
            TsIndex i;
            TsLength len;
            TsTextContainerMap *containerMap;

            memMgr = layout->memMgr;

            TS_DELETE_EXTERNAL_USERDATA(layout);

            if (layout->options != NULL)
                TsLayoutOptions_unregisterObserver(layout->options, (void *)layout);
            if (layout->control != NULL)
                TsLayoutControl_unregisterObserver(layout->control, (void *)layout);
            if (layout->source != NULL)
                TsText_unregisterObserver(layout->source, (void *)layout);

            len = TsDynamicArray_length(&layout->containers);
            for (i = 0; i < len; i++)
            {
                containerMap = TsDynamicArray_element(&layout->containers, i);
                if (NULL != containerMap)
                {
                    TsTextContainer_unregisterObserver(containerMap->container, (void *)layout);
                }
            }

            TsLayout_freeDisplayList(layout);
            TsLayout_freeTextInfoArray(layout);
            TS_SET_MEMSTR(memMgr, "TsLayout_delete (containers)");
            TsDynamicArray_done(&layout->containers);
            TS_SET_MEMSTR(memMgr, "TsLayout_delete (paragraphs)");
            TsDynamicArray_done(&layout->paragraphs);
            releaseAllInlineImages(layout);
            TsDynamicArray_done(&layout->inlineImages);
            TsDynamicArray_done(&layout->inlineImageData);
            if (layout->options != NULL)
                TsLayoutOptions_releaseHandle(layout->options);
            if (layout->control != NULL)
                TsLayoutControl_releaseHandle(layout->control);
            if (layout->source != NULL)
                TsText_releaseHandle(layout->source);
            TsShaper_delete(layout->shaper);
            TsShaperFont_delete(layout->shaperFont);

            TS_SET_MEMSTR(memMgr, "TsLayout_delete (paragraphs)");
            TsDynamicArray_done(&layout->observers);

            TS_SET_MEMSTR(memMgr, "TsLayout_delete (internalFontStyleMgr)");
            TsFontStyleMgr_releaseHandle(layout->internalFontStyleMgr);

            TS_SET_MEMSTR(memMgr, "TsLayout_delete");
            TsMemMgr_free(memMgr, layout);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            layout->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(layout);
        }
    }
}


TsLayout *
TsLayout_copyHandle(TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(layout);

    layout->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(layout);

    return (layout);
}


void
TsLayout_releaseHandle(TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(layout);

    if (layout->refCount <= 1)
    {
        TsLayout_delete(layout);
    }
    else
    {
        layout->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(layout);
    }
}


TsResult
TsLayout_registerObserver(TsLayout *layout, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    layout->observerCount++;

    if (-1 == TsDynamicArray_append(&layout->observers, &oi))
    {
        return (TS_ERR);
    }

    return (TS_OK);
}


TsResult
TsLayout_unregisterObserver(TsLayout *layout, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&layout->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&layout->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            layout->observerCount--;

            TsDynamicArray_remove(&layout->observers, i);

            return (TS_OK);
        }
    }

    /* Did not find matching observer */
    return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
}


TsResult
TsLayout_setText(TsLayout *layout, TsText *text)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(text);

    if (layout->source != NULL)
    {
        result = TsText_unregisterObserver(layout->source, (void *)layout);
        if (TS_OK != result)
        {
            return result;
        }
        TsText_releaseHandle(layout->source);
    }

    layout->source = TsText_copyHandle(text);

    TsLayout_freeDisplayList(layout);
    TsLayout_freeTextInfoArray(layout);
    TsDynamicArray_clear(&layout->paragraphs);
    releaseAllInlineImages(layout);
    TsDynamicArray_clear(&layout->inlineImages);

    layout->isShaped = FALSE;
    layout->shapeBehavior = TS_SHAPE_ALL;
    layout->isLaidOut = FALSE;
    layout->numLines = 0;
    layout->prevNumLines = 0;
    layout->numCharsComposed = 0;

    /* register as observer of new text object */
    result = TsText_registerObserver(layout->source, (void *)layout, TsLayout_eventHandler);
    if (TS_OK != result)
    {
        TS_PRINTF_DEBUG(("Failed to register with text object.\n"));
    }

    TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);

    return (result);
}


TsText *
TsLayout_getText(TS_CONST TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(layout);

    return TsText_copyHandle(layout->source);
}


TsResult
TsLayout_setControl(TsLayout *layout, TsLayoutControl *control)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(control);

    if (layout->control != NULL)
    {
        result = TsLayoutControl_unregisterObserver(layout->control, (void *)layout);
        if (TS_OK != result)
        {
            return result;
        }
        TsLayoutControl_releaseHandle(layout->control);
    }

    layout->control = TsLayoutControl_copyHandle(control);

    /* register as observer of new layout control object */
    result = TsLayoutControl_registerObserver(layout->control, (void *)layout, TsLayout_eventHandler);
    if (TS_OK != result)
    {
        TS_PRINTF_DEBUG(("Failed to register with layout control object.\n"));
    }

    TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);

    return result;
}


TsLayoutControl *
TsLayout_getControl(TS_CONST TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(layout);

    return TsLayoutControl_copyHandle(layout->control);
}


TsResult
TsLayout_setOptions(TsLayout *layout, TsLayoutOptions *options)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(options);

    if (layout->options != NULL)
    {
        TsLayoutOptions_unregisterObserver(layout->options, (void *)layout);
        TsLayoutOptions_releaseHandle(layout->options);
    }

    layout->options = TsLayoutOptions_copyHandle(options);
    result = TsLayoutOptions_registerObserver(layout->options, (void *)layout, TsLayout_eventHandler);

    /* TODO: need to mark appropriate parts of this object dirty */

    layout->shapeBehavior = TS_SHAPE_ALL; 
    layout->needToUpdateShaperOptions = TRUE; 

    TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);

    return (result);
}


TsLayoutOptions *
TsLayout_getOptions(TS_CONST TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(layout);

    return TsLayoutOptions_copyHandle(layout->options);
}


TsResult
TsLayout_getLineInfo(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsLineInfo *info)
{
    TsDisplayListLineEntry *lineEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(info);

    if ((layout->numLines == 0) && (lineNumber == 0))
    {
        TS_MEMSET(info, 0, sizeof(TsLineInfo));
        return (TS_OK);
    }

    if ((lineNumber < 0) || (lineNumber >= layout->numLines))
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    lineEntry = layout->displayListLines + lineNumber;

    info->numGlyphs = lineEntry->lineLength;
    info->boundingBox = lineEntry->boundingBox;
    info->advanceBox = lineEntry->advanceBox;
    info->startIndex = lineEntry->minSourceIndex;
    info->endIndex = lineEntry->maxSourceIndex;

    info->lineOrigin.x = lineEntry->absLineOrigin.x;
    info->lineOrigin.y = lineEntry->absLineOrigin.y;

    info->lineFlags = lineEntry->lineFlags;
    info->bidiBaseLevel = lineEntry->bidiBaseLevel;
    info->baseline = TsFixed_round(lineEntry->baseline);
    info->top = lineEntry->top;
    info->bottom = lineEntry->bottom;
    info->alignment = lineEntry->alignment;

    return(TS_OK);
}


TsResult
TsLayout_getGlyphInfo(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 glyphIndex,
                      TsBool needBoundingBox, TsGlyphInfo *info)
{
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(info);

    TS_MEMSET(info, 0, sizeof(TsGlyphInfo));

    result = TS_OK;
    
    if ((lineNumber < 0) || (lineNumber >= layout->numLines))
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    lineEntry = layout->displayListLines + lineNumber;

    if ((glyphIndex < 0) || (glyphIndex >= lineEntry->lineLength))
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    glyphEntry = layout->displayList + lineEntry->glyphIndex + glyphIndex;

    info->sourceIndex = glyphEntry->sourceIndex;
    info->glyphID = glyphEntry->glyphID;
    info->x = TsFixed_round(glyphEntry->glyphX);
    info->y = TsFixed_round(glyphEntry->glyphY);
    info->caretX = TsFixed_round(glyphEntry->caretX);
    info->boundaryFlags = glyphEntry->boundaryFlags;
    info->boundingBox.x1 = 0;
    info->boundingBox.x2 = 0;
    info->boundingBox.y1 = 0;
    info->boundingBox.y2 = 0;

    if(needBoundingBox)
    {
        result = retrieveBoundingBox(layout, glyphEntry, info);
    }

    return result;
}


TsInt32
TsLayout_getNumberOfLines(TS_CONST TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(layout, -1);

    return layout->numLines;
}


TsResult
TsLayout_mapCharIndex(TS_CONST TsLayout *layout, TsInt32 index, TsInt32 *lineNumber, TsInt32 *glyphIndex)
{
    TsCaret caret;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(lineNumber);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphIndex);

    TsCaret_setInvalidCaret(&caret);
    caret.sourceIndex = index;

    result = TsLayout_setCaretLogical(layout, &caret);
    if(result == TS_OK)
    {
        *lineNumber = caret.lineNumber;
        *glyphIndex = caret.glyphIndex;
    }

    return result;
}


TsResult
TsLayout_addTextContainer(TsLayout *layout, TsTextContainer *container,
                          TsInt32 containerID, TsPoint containerOrigin)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(container);

    /* check layout mode */
    if ((layout->mode != TS_LAYOUT_MODE_NONE) && (layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED))
    {
        /* Do not allow string or line based mode.  Also do not allow switching from
           block-based to container based, since in block based mode, there is an
           internal container that is used (tha is already in the container list if the mode has been set). */
        return (TS_ERR_INVALID_LAYOUT_MODE);
    }

    result = TsLayout_addContainerToLayout(layout, container, containerID, containerOrigin);

    if (result == TS_OK)
        layout->mode = TS_LAYOUT_MODE_CONTAINER_BASED;

    return result;
}


TsResult
TsLayout_removeTextContainer(TsLayout *layout, TsInt32 containerID)
{
    TsResult result;
    TsIndex i;
    TsTextContainerMap containerMap, *cm;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    if (layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED)
        return (TS_ERR_INVALID_LAYOUT_MODE);

    result = TS_ERR_INVALID_CONTAINER_ID;

    containerMap.container = NULL;
    containerMap.containerID = containerID;

    i = TsDynamicArray_findIndex(&layout->containers, &containerMap);
    if (i != -1)
    {
        cm = TsDynamicArray_element(&layout->containers, i);
        if (NULL != cm)
        {
            result = TsTextContainer_unregisterObserver(cm->container, (void *)layout);
            if (result == TS_OK)
                result = (TsDynamicArray_remove(&layout->containers, i)) ? TS_OK : TS_ERR;
        }
        else
            result = TS_ERR;
    }

    return result;
}


TsResult
TsLayout_setInlineImageCallbacks(TsLayout *layout, TS_CONST TsInlineImageCallbacks *callbacks)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    layout->shapeBehavior = TS_SHAPE_ALL;

    if (callbacks == NULL)
    {
        TsInlineImageCallbacks nullCallbacks;
        TS_MEMSET(&nullCallbacks, 0, sizeof(TsInlineImageCallbacks));
        if (!TsInlineImageCallbacks_isEqual(&layout->inlineImageCallbacks, &nullCallbacks))
        {
            layout->inlineImageCallbacks = nullCallbacks;
            TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);
        }
    }
    else
    {
        if (!TsInlineImageCallbacks_isEqual(&layout->inlineImageCallbacks, callbacks))
        {
            layout->inlineImageCallbacks = *callbacks;
            TsLayout_sendMessage(layout, TS_EVENT_LAYOUT_RECOMPOSE_NEEDED);
        }
    }

    return (TS_OK);
}


TsResult
TsLayout_getInlineImageCallbacks(TS_CONST TsLayout *layout, TsInlineImageCallbacks *callbacks)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callbacks);

    *callbacks = layout->inlineImageCallbacks;

    return (TS_OK);
}


TsResult
TsLayout_getInlineImageMetrics(TS_CONST TsLayout *layout, TsUInt32 imageHandle,
                               TsInlineImageMetrics *imageMetrics)
{
    TsInlineImageRecord *imageRecord;
    TsInt32 i;
    TsBool found;
    TsInt32 numRecords;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(imageMetrics);

    found = FALSE;
    numRecords = TsDynamicArray_length(&layout->inlineImages);
    for (i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        if(imageRecord->imageHandle == imageHandle)
        {
            TS_MEMCPY(imageMetrics, &imageRecord->imageMetrics, sizeof(TsInlineImageMetrics));
            found = TRUE;
            break;
        }
    }
    if(found == FALSE)
    {
        TS_MEMSET(imageMetrics, 0, sizeof(TsInlineImageMetrics));
        return (TS_ERR_INVALID_INLINE_IMAGE_HANDLE);
    }
    return (TS_OK);
}


TsExternalUserData *
TsLayout_getExternalUserdata(TsLayout *layout)
{
    TS_RETURN_EXTERNAL_USERDATA(layout);
}

void
TsDrawGlyphParams_init(TsDrawGlyphParams *params)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(params);

    params->textColor = TS_COLOR_BLACK;
    params->edgeColor = TS_COLOR_BLACK;
    params->shadowColor = TS_COLOR_BLACK;
    params->backgroundColor = TS_COLOR_TRANSPARENT;
}

#ifndef TS_NDEBUG
void
TsLayout_debug_setShapingInfoCallback(TsLayout *layout, void *data, shapingInfoCBFunc func)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(layout);

    layout->userData = data;
    layout->debugShapingInfoFunc = func;
}
#endif


/*lint -fpn*/ /* turn off checking for NULL pointer issues */

/*****************************************************************************
 *
 *  tsrsrc.c - Implements functions that support the TsResource structure.
 *
 *  Copyright (C) 2003-2005, 2008, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsrsrc.h"
#include "tsmem.h"

static TsChar* copyPath(TS_CONST TsChar *path, TsMemMgr *memMgr)
{
    TsSize size;
    TsChar *copy;

    size = TS_STRLEN(path)+1;

    TS_SET_MEMSTR(memMgr, "TsResource: copyPath");
    copy = TsMemMgr_malloc(memMgr, size);
    TS_CLEAR_MEMSTR(memMgr);

    if (copy != NULL)
    {
        TS_STRNCPY(copy, path, size);
    }

    return(copy);
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsResource_initPath(TsResource *resource, TS_CONST TsChar *path)
{
    return(TsResource_initPathPlus(resource, NULL, path, 0, 0, NULL));
}

TsResult
TsResource_initPathPlus(TsResource *resource, TsMemMgr *memMgr, TS_CONST TsChar *path, TsSize offset,
                       TsSize length, void *fileMgr)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resource);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(path);

    resource->type = TS_RESOURCETYPE_PATH;
    resource->memMgr = TsMemMgr_copyHandle(memMgr);
    resource->file.spec.offset = offset;
    resource->file.spec.length = length;
    resource->file.spec.fileMgr = fileMgr;

    resource->file.spec.path = copyPath(path, memMgr);

    if (resource->file.spec.path == NULL)
    {
        TsMemMgr_releaseHandle(memMgr);
        return(TS_ERR_MALLOC_FAIL);
    }

    resource->fontResourceFromNameCallbacks.data = NULL;
    resource->fontResourceFromNameCallbacks.getFontResourceFromName = NULL;
    resource->fontResourceFromNameCallbacks.releaseFontResourceFromName = NULL;

    return(TS_OK);
}

TsResult
TsResource_initMem(TsResource *resource, void *address, TsSize length)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resource);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(address);

    TS_MEMSET(resource, 0, sizeof(TsResource));

    resource->type = TS_RESOURCETYPE_MEMORY;
    resource->file.mem.address = address;
    resource->file.mem.length = length;

    resource->fontResourceFromNameCallbacks.data = NULL;
    resource->fontResourceFromNameCallbacks.getFontResourceFromName = NULL;
    resource->fontResourceFromNameCallbacks.releaseFontResourceFromName = NULL;

    return(TS_OK);
}

void
TsResource_done(TsResource *resource)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(resource);

    if (resource->type == TS_RESOURCETYPE_PATH)
    {
        TS_SET_MEMSTR(resource->memMgr, "TsResource_done");
        TsMemMgr_free(resource->memMgr, resource->file.spec.path);
        resource->file.spec.path = NULL;
        TS_CLEAR_MEMSTR(resource->memMgr);
        TsMemMgr_releaseHandle(resource->memMgr);
    }

    if(resource->fontResourceFromNameCallbacks.releaseFontResourceFromName != NULL) 
    {
        resource->fontResourceFromNameCallbacks.releaseFontResourceFromName(resource->fontResourceFromNameCallbacks.data);
    }
}


static TsBool
TsFontResourceFromNameCallbacks_isEqual(TS_CONST TsFontResourceFromNameCallbacks *a, TS_CONST TsFontResourceFromNameCallbacks *b)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(a, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(b, FALSE);

    if (a->data != b->data) return FALSE;
    if (a->getFontResourceFromName != b->getFontResourceFromName) return FALSE;
    if (a->releaseFontResourceFromName != b->releaseFontResourceFromName) return FALSE;

    return TRUE;
}

TsBool
TsResource_isEqual(TS_CONST TsResource *r1, TS_CONST TsResource *r2)
{
    if (r1 == NULL && r2 == NULL)
        return(TRUE);
    else if (r1 == NULL || r2 == NULL)
        return(FALSE);

    if (r1->type == r2->type)
    {
        if (r1->type == TS_RESOURCETYPE_PATH)
        {
            if (r1->file.spec.offset  == r2->file.spec.offset       &&
                r1->file.spec.length  == r2->file.spec.length       &&
                r1->file.spec.fileMgr == r2->file.spec.fileMgr      &&
                r1->memMgr == r2->memMgr                            &&
                TS_STRCMP(r1->file.spec.path, r2->file.spec.path) == 0)
                return(TRUE);
        }
        else if (r1->type == TS_RESOURCETYPE_MEMORY)
        {
            return((TsBool)((r1->file.mem.address == r2->file.mem.address) &&
                            (r1->file.mem.length == r2->file.mem.length)));
        }
    }

    return(FALSE);
}

TsResult
TsResource_copy(TsResource *dest, TS_CONST TsResource *source)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dest)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(source)

    *dest = *source;
    if (source->type == TS_RESOURCETYPE_PATH)
    {
        if (source->file.spec.path == NULL)
            return(TS_ERR_INVALID_RESOURCE);
        dest->memMgr = TsMemMgr_copyHandle(source->memMgr);
        dest->file.spec.path = copyPath(source->file.spec.path, dest->memMgr);

        if (dest->file.spec.path == NULL)
        {
            TsMemMgr_releaseHandle(source->memMgr);
            dest->memMgr = NULL;
            return(TS_ERR_MALLOC_FAIL);
        }
    }

    return(TS_OK);
}

TsResult
TsResource_setFontResourceFromNameCallbacks(TsResource *resource, TS_CONST TsFontResourceFromNameCallbacks *callbacks)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resource);

    if (callbacks == NULL)
    {
        TsFontResourceFromNameCallbacks nullCallbacks;
        TS_MEMSET(&nullCallbacks, 0, sizeof(TsFontResourceFromNameCallbacks));
        if (!TsFontResourceFromNameCallbacks_isEqual(&resource->fontResourceFromNameCallbacks, &nullCallbacks))
        {
            resource->fontResourceFromNameCallbacks = nullCallbacks;
        }
    }
    else
    {
        if (!TsFontResourceFromNameCallbacks_isEqual(&resource->fontResourceFromNameCallbacks, callbacks))
        {
            resource->fontResourceFromNameCallbacks = *callbacks;
        }
    }

    return (TS_OK);
}

TsResult
TsResource_getFontResourceFromNameCallbacks(TS_CONST TsResource *resource, TsFontResourceFromNameCallbacks *callbacks)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resource);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callbacks);

    *callbacks = resource->fontResourceFromNameCallbacks;

    return (TS_OK);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

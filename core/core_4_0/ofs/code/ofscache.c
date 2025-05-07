/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsCache.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    Cache for dsmcc:\ and http:\ originated objects
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.18  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 14:52:48  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "coredbg.h"

/* Dont care priority */
#define OFS_OBJ_CACHING_PRIORITY_ALL    (0xFF)

#ifndef OFS_MAX_HIGH_CACHE_SIZE
#define OFS_MAX_HIGH_CACHE_SIZE         (0)
#endif /* !OFS_MAX_HIGH_CACHE_SIZE */

#if (OFS_MAX_HIGH_CACHE_SIZE > OFS_MAX_CACHE_CAPACITY)
#error OFS_MAX_HIGH_CACHE_SIZE exceeds OFS_MAX_CACHE_CAPACITY 
#endif 

/*Stores name of each file in cache*/
static OFS_CACHE f_ofs_cache[OFS_CACHE_LENGTH];
#ifdef HTTPC_USED
static OFS_HTTP_HEADER_CACHE f_ofs_http_header_cache[OFS_CACHE_LENGTH];
#endif
/*Chain head indices*/
static USHORT f_ofs_high_cache_head_index;
static USHORT f_ofs_norm_cache_head_index;
static USHORT f_ofs_cache_free_index;

/*Total size of high priority files cached*/
static ULONG f_ofs_high_cache_size;

/*Total size of all files cached*/
static ULONG f_ofs_cache_size;

/*Total size of cache used by USBFS */
static ULONG f_ofs_usb_cache_size;

/*Local functions*/
static STATUS CacheObject(MEMORY_TAG cachename_tag, USHORT namelen, OFS_OBJ_CACHE_REQUEST *p_cache_req);
static void OfsMakeRoomInHighCache(ULONG file_size);
static void OfsMakeRoomInCache(ULONG file_size);
static void PurgeCache(ULONG file_size, ULONG priority);
static void OfsCacheClearBySize(ULONG file_size);
static USHORT FindLeastRecentlyUsed(USHORT cache_q_head);
#ifdef HTTPC_USED
static STATUS OfsPopulateHttpHeaderCacheEntry(USHORT cache_index, OBJ_TAG object_tag, HTTP_HEADER_TYPE header_type, ULONG header_size, MEMORY_TAG header_tag);
#endif


/*******************************************************************************
 *
 *  Function Name : OfsCacheInit
 *  Description   : Initialise the OFS cache
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsCacheInit(void)
{
    USHORT obj_index;
    USHORT previous_index;

    memset((void*)f_ofs_cache, 0x00, sizeof(f_ofs_cache));
#ifdef HTTPC_USED
    memset((void*)f_ofs_http_header_cache, 0x00, sizeof(f_ofs_http_header_cache));
#endif
    /* Ensure first entry has invalid backwards link */
    previous_index = OFS_CACHE_INVALID_INDEX;

    for (obj_index = 0; obj_index < OFS_CACHE_LENGTH; ++obj_index)
    {
        f_ofs_cache[obj_index].previous_index = previous_index;
        f_ofs_cache[obj_index].next_index = obj_index + 1;
        previous_index = obj_index;
    }

#if (OFS_CACHE_INVALID_INDEX != OFS_CACHE_LENGTH)
  /* Ensure final entry has invalid forwards link */
    f_ofs_cache[OFS_CACHE_LENGTH - 1].next_index = OFS_CACHE_INVALID_INDEX;
#endif

    /* now put the whole lot on the free list */
    f_ofs_high_cache_head_index      = OFS_CACHE_INVALID_INDEX;
    f_ofs_norm_cache_head_index      = OFS_CACHE_INVALID_INDEX;

    f_ofs_cache_free_index = 0;

    f_ofs_cache_size = 0;
    f_ofs_high_cache_size   = 0;
    f_ofs_usb_cache_size = 0;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheObject
 *  Description   : create a file in the file cache (created as UP_TO_DATE - use
 *                  OfsCacheSetEntryStatus to change)
 *
 *  Parameters    : p_cache_req     pointer to object cache request structure.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheObject (OFS_OBJ_CACHE_REQUEST *p_cache_req)
{
    USHORT     namelen;
    MEMORY_TAG cachename_tag;
    UBYTE      *cache_filename;
    STATUS     status;

    p_cache_req->cache_index    = OFS_CACHE_INVALID_INDEX;  /* default return value */

    /* find the length of the name string */
    namelen = (USHORT)strlen((char*)p_cache_req->object_name);

    /* allocate memory for the cache filename */
    status = CMIMemoryRequest(&cachename_tag, 0, (size_t)(namelen + 1));

    /* if we got the memory */
    if (status == OK)
    {
        /* get the memory's address */
        status = CMIMemoryLock(cachename_tag, (void**)&cache_filename);

        /* if we also locked the memory */
        if (status == OK)
        {
            strcpy((char *)cache_filename, (char *)p_cache_req->object_name); /* Name passed in is already formatted properly */

            /* now unlock the filename memory (too bad if it fails!) */
            CMIMemoryUnlock(cachename_tag);

            status = CacheObject(cachename_tag,
                                    namelen,
                                    p_cache_req);

        }

        if (status != OK)
        {
            (void)CMIMemoryRelease(&cachename_tag);  /* ignore any error here */
        }
    }
    else
    {
        OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
        status = ERR_OFS_NO_INTERNAL_RESOURCE;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsMoveObjectToHighCache
 *  Description   : To move an existing object from normal priority cache to
 *                  high priority cache.
 *
 *  Parameters    : cache_index     cache index of the object
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsMoveObjectToHighCache(USHORT cache_index)
{
    USHORT  *p_cache_list_head;
    STATUS  status = NOT_OK;

    if (cache_index < OFS_CACHE_INVALID_INDEX
        && f_ofs_cache[cache_index].priority == OFS_OBJ_CACHING_PRIORITY_NORMAL)
    {
        /* Detach entry from cache... */
        /*    ...update forward links */
        if (f_ofs_cache[cache_index].previous_index == OFS_CACHE_INVALID_INDEX)
        {
            f_ofs_norm_cache_head_index  = f_ofs_cache[cache_index].next_index;
        }
        else
        {
            /* Not at head of cache, update previous entry */
            f_ofs_cache[f_ofs_cache[cache_index].previous_index].next_index = f_ofs_cache[cache_index].next_index;
        }

        /*    ...update backward links (if not at end of cache) */
        if (f_ofs_cache[cache_index].next_index != OFS_CACHE_INVALID_INDEX)
        {
            f_ofs_cache[f_ofs_cache[cache_index].next_index].previous_index = f_ofs_cache[cache_index].previous_index;
        }

        /* Make the obj to stand alone */
        f_ofs_cache[cache_index].next_index = f_ofs_cache[cache_index].previous_index   = OFS_CACHE_INVALID_INDEX;

        /* Make room for the new object in high priority cache */
        OfsMakeRoomInHighCache(f_ofs_cache[cache_index].size);

        if ((f_ofs_high_cache_size + f_ofs_cache[cache_index].size) > OFS_MAX_HIGH_CACHE_SIZE)
        {
            /* High cache is full so cant move it. Add it back to normal cache again. */
            p_cache_list_head   = &f_ofs_norm_cache_head_index;
        }
        else
        {
            /* Can be moved to high priority cache */
            f_ofs_cache[cache_index].priority     = OFS_OBJ_CACHING_PRIORITY_HIGH;

            f_ofs_high_cache_size   += f_ofs_cache[cache_index].size;
            p_cache_list_head       = &f_ofs_high_cache_head_index;
        }

        /* Add it to the head of the cache */
        if (*p_cache_list_head != OFS_CACHE_INVALID_INDEX)
        {
            /* Except when nothing in the cache, we need to set
                backwards link from existing chain */
            f_ofs_cache[*p_cache_list_head].previous_index = cache_index;
        }
        f_ofs_cache[cache_index].previous_index = OFS_CACHE_INVALID_INDEX;
        f_ofs_cache[cache_index].next_index = *p_cache_list_head;
        *p_cache_list_head = cache_index;

        status = OK;
    }

    return status;
}

#ifdef HTTPC_USED
/*******************************************************************************
 *
 *  Function Name : GetFreeHeaderCacheEntry
 *  Description   : Gets a free or the corressponding entry index
 *
 *  Parameters    :OBJ_TAG object_tag
 *
 *  Changes       :
 *  Returns       :cache index
 *
 ******************************************************************************/
static USHORT OfsGetHttpHeaderCacheEntry(OBJ_TAG object_tag)
{
    USHORT cache_index;

    for (cache_index = 0; cache_index < OFS_CACHE_LENGTH; ++cache_index)
    {
        if (f_ofs_http_header_cache[cache_index].obj_tag == object_tag)
        {
            break;
        }
    }

    if (OFS_CACHE_LENGTH == cache_index)
    {
        for (cache_index = 0; cache_index < OFS_CACHE_LENGTH; ++cache_index)
        {
            if (f_ofs_http_header_cache[cache_index].obj_tag == (OBJ_TAG)NULL)
            {
                f_ofs_http_header_cache[cache_index].obj_tag = object_tag;
                break;
            }
        }
    }

    if (OFS_CACHE_LENGTH == cache_index)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsGetHttpHeaderCacheEntry",
                "ERROR - No free header Cache entry "));
    }

    return cache_index;
}

/*******************************************************************************
 *
 *  Function Name : OfsPopulateHttpHeaderCacheEntry
 *  Description   : Updates the f_ofs_http_header_cache according to params supplied
 *
 *  Parameters    : USHORT cache_index
 *                  OBJ_TAG object_tag
 *                  HTTP_HEADER_TYPE header_type
 *                  ULONG header_size
 *                  MEMORY_TAG header_tag
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OfsPopulateHttpHeaderCacheEntry(USHORT cache_index, OBJ_TAG object_tag, HTTP_HEADER_TYPE header_type, ULONG header_size, MEMORY_TAG header_tag)
{
    STATUS status = ERROR;

    if (cache_index < OFS_CACHE_LENGTH)
    {
        /* Check whether obj_tag is already allocated an entry
           in the OFS HTTP Header Cache */
        if (f_ofs_http_header_cache[cache_index].obj_tag == object_tag)
        {
            if (HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP == header_type)
            {
                f_ofs_http_header_cache[cache_index].client_prop_http_hdr_tag  = header_tag;
                f_ofs_http_header_cache[cache_index].client_prop_http_hdr_size = header_size;
            }
            else /* HTTP_HEADER_TYPE_ENTRY_STD_HTTP or HTTP_HEADER_TYPE_FULL */
            {
                f_ofs_http_header_cache[cache_index].std_http_hdr_tag  = header_tag;
                f_ofs_http_header_cache[cache_index].std_http_hdr_size = header_size;
            }

            f_ofs_http_header_cache[cache_index].http_request_hdr_type = header_type;

            status = OK;
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "OfsPopulateHttpHeaderCacheEntry",
                     "ERROR - Invalid tag "));
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "OfsPopulateHttpHeaderCacheEntry",
                 "ERROR - cache_index >= OFS_CACHE_LENGTH "));
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : OfsGetHeaderInfoFromHttpHeaderCache
 *  Description   : Gets the info about the header
 *
 *  Parameters    : OBJ_TAG object_tag
 *                  HTTP_HEADER_TYPE header_type
 *                  ULONG *header_size
 *                  MEMORY_TAG *header_tag
 *
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS OfsGetHeaderInfoFromHttpHeaderCache(OBJ_TAG object_tag,
                                           HTTP_HEADER_TYPE header_type,
                                           ULONG *header_size,
                                           MEMORY_TAG *header_tag)
{
    USHORT cache_index;

    /* DANGER : Do not change this initial value.
       Otherwise http header formation will be incorrect in
       InitHTTPRequest() */
    STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;

    if ((header_size != NULL) && (header_tag != NULL))
    {
        for (cache_index = 0; cache_index < OFS_CACHE_LENGTH; ++cache_index)
        {
            if(f_ofs_http_header_cache[cache_index].obj_tag == object_tag)
            {
                if (HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP == header_type)
                {
                    *header_tag = f_ofs_http_header_cache[cache_index].client_prop_http_hdr_tag;
                    *header_size = f_ofs_http_header_cache[cache_index].client_prop_http_hdr_size;

                    if ((NULL != *header_tag) && (*header_size > 0))
                    {
                        status = OK;
                    }
                    break;
                }
                else if ((HTTP_HEADER_TYPE_ENTRY_STD_HTTP == header_type) &&
                         (HTTP_HEADER_TYPE_FULL != f_ofs_http_header_cache[cache_index].http_request_hdr_type))
                {
                    *header_tag = f_ofs_http_header_cache[cache_index].std_http_hdr_tag;
                    *header_size = f_ofs_http_header_cache[cache_index].std_http_hdr_size;

                    if ((NULL != *header_tag) && (*header_size > 0))
                    {
                        status = OK;
                    }
                    break;
                }
                else if ((HTTP_HEADER_TYPE_FULL == header_type) &&
                         (HTTP_HEADER_TYPE_FULL == f_ofs_http_header_cache[cache_index].http_request_hdr_type))
                {
                    *header_tag = f_ofs_http_header_cache[cache_index].std_http_hdr_tag;
                    *header_size = f_ofs_http_header_cache[cache_index].std_http_hdr_size;

                    if ((NULL != *header_tag) && (*header_size > 0))
                    {
                        status = OK;
                    }
                    break;
                }
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheAllocHttpHeaderMemory
 *  Description   : Allocates memory for header in cache
 *
 *  Parameters    : OBJ_TAG object_tag
 *                  HTTP_HEADER_TYPE header_type
 *                  ULONG header_size
 *                  ULONG header_size
 *                  MEMORY_TAG *header_tag
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsCacheAllocHttpHeaderMemory (OBJ_TAG object_tag,  HTTP_HEADER_TYPE header_type, ULONG header_size, MEMORY_TAG *header_tag)
{
    STATUS  status = ERR_OFS_UNSPECIFIED;
    USHORT cache_index = OFS_CACHE_LENGTH;

    if(object_tag != (OBJ_TAG)NULL)
    {
        cache_index = OfsGetHttpHeaderCacheEntry(object_tag);

        if ((cache_index < OFS_CACHE_LENGTH) && (header_tag != NULL))
        {
            /* Ensure cache has space for this file */
            PurgeCache(header_size, OFS_OBJ_CACHING_PRIORITY_ALL);

            if ((f_ofs_cache_size + header_size) <= OFS_MAX_CACHE_CAPACITY)
            {
                /* request a block of memory for the http header entry */
                status = CMIMemoryRequest(header_tag, 0, (size_t)(header_size));

                if (OK == status)
                {
                    f_ofs_cache_size += header_size; /* update total cache size */

                    OfsPopulateHttpHeaderCacheEntry(cache_index, object_tag, header_type, header_size, *header_tag);
                }
            }
        }
    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsCacheAllocHttpHeaderMemory",
                 "ERROR - status = %d ", status));
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheFreeHttpHeaderMemory
 *  Description   : Frees the cache memory allocated for the headers.
 *
 *  Parameters    : OBJ_TAG object_tag,
 *                  HTTP_HEADER_TYPE header_type
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsCacheFreeHttpHeaderMemory(OBJ_TAG object_tag, HTTP_HEADER_TYPE header_type)
{
    USHORT cache_index;
    STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;

    if (object_tag != (OBJ_TAG)NULL)
    {
        for (cache_index = 0; cache_index < OFS_CACHE_LENGTH; ++cache_index)
        {
            if (f_ofs_http_header_cache[cache_index].obj_tag == object_tag)
            {
                switch(header_type)
                {
                    case HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP:
                        if (f_ofs_http_header_cache[cache_index].client_prop_http_hdr_tag != NULL)
                        {
                            status = CMIMemoryRelease(&f_ofs_http_header_cache[cache_index].client_prop_http_hdr_tag);
                            f_ofs_cache_size -= f_ofs_http_header_cache[cache_index].client_prop_http_hdr_size;
                        }
                    break;

                    case HTTP_HEADER_TYPE_ENTRY_STD_HTTP:
                    case HTTP_HEADER_TYPE_FULL:
                        if (f_ofs_http_header_cache[cache_index].std_http_hdr_tag != NULL)
                        {
                            status = CMIMemoryRelease(&f_ofs_http_header_cache[cache_index].std_http_hdr_tag);
                            f_ofs_cache_size -= f_ofs_http_header_cache[cache_index].std_http_hdr_size;
                        }
                    break;

                    default:
                        status = NOT_OK;
                    break;
                }
                break;
            }
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OfsCacheFreeHttpHeaderEntry
 *  Description   : Frees the structure entry.
 *
 *  Parameters    : OBJ_TAG object_tag
 *
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS OfsCacheFreeHttpHeaderEntry(OBJ_TAG object_tag)
{
    USHORT cache_index;
    STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;
    if (object_tag != (OBJ_TAG)NULL)
    {
        for (cache_index = 0; cache_index < OFS_CACHE_LENGTH; ++cache_index)
        {
            if (f_ofs_http_header_cache[cache_index].obj_tag == object_tag)
            {
                f_ofs_http_header_cache[cache_index].obj_tag = (OBJ_TAG)NULL;
                f_ofs_http_header_cache[cache_index].client_prop_http_hdr_tag = NULL;
                f_ofs_http_header_cache[cache_index].client_prop_http_hdr_size = 0;
                f_ofs_http_header_cache[cache_index].std_http_hdr_tag = NULL;
                f_ofs_http_header_cache[cache_index].std_http_hdr_size = 0;
                f_ofs_http_header_cache[cache_index].http_request_hdr_type = HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP;
                status = OK;
                break;
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsAttachHttpHeaderInfoToObjectCache
 *  Description   : Attaches the header info to the cached object entry.
 *  Paramters     : ULONG cache_index,
 *                  ULONG header_size
 *                  MEMORY_TAG header_tag

 *
 *  Returns       : NIL
 *
 ******************************************************************************/
void OfsAttachHttpHeaderInfoToObjectCache (ULONG cache_index, ULONG header_size, MEMORY_TAG header_tag)
{
  f_ofs_cache[cache_index].http_response_hdr_size = header_size;
  f_ofs_cache[cache_index].http_response_hdr_tag = header_tag;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetHttpHeaderInfoFromObjectCache
 *  Description   : Gives the header related info
 *  Parameters    : USHORT cache_index
 *                  ULONG *header_size
 *                  MEMORY_TAG *header_tag
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsGetHttpHeaderInfoFromObjectCache (USHORT cache_index, ULONG *header_size, MEMORY_TAG *header_tag)
{
  STATUS  status = ERROR;

  if ((header_size != NULL) &&
      (header_tag != NULL))
  {
    *header_size = f_ofs_cache[cache_index].http_response_hdr_size;
    *header_tag = f_ofs_cache[cache_index].http_response_hdr_tag;

    if((*header_tag != NULL) && (*header_size > 0))
    {
        status = OK;
    }
  }

  if (status != OK)
  {
      OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
               "OfsGetHttpHeaderInfoFromObjectCache",
               "ERROR - Null paramters supplied "));
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsFreeAllHttpObjCacheHeadersForClient
 *  Description   : For all the objects opened for this client, Frees the
 *                  cache memory for http header and deletes the entry.
 *                  Also frees the tag for all the objects.
 *  Parameters    : OFSFNCLBK client_id
 *  Changes       :
 *  Returns       : NIL
 *
 ******************************************************************************/
void OfsFreeAllHttpObjCacheHeadersForClient(OFSFNCLBK client_id)
{
    USHORT obj_index;
    OBJ_TAG object_tag;


    for (obj_index = 0; obj_index < NO_OF_OBJECT_HANDLES; obj_index++)
    {
        /* CQ01146094 - scheme check is required to avoid further crash in OfsFreeObjectTag
           when we try to free the object tags */
        if ((g_ofs_data.object_tag_list[obj_index].send_event.send_event.client_callback_fn == client_id) &&
            (OFS_CACHE_INVALID_INDEX == g_ofs_data.object_tag_list[obj_index].cache_index) &&
            ((g_ofs_data.object_tag_list[obj_index].scheme == HTTP_SCHEME) ||
             (g_ofs_data.object_tag_list[obj_index].scheme == HTTPS_SCHEME)))
        {
            object_tag = OFS_INDEX_TO_TAG(obj_index);

            OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP);
            OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_STD_HTTP);

            OfsCacheFreeHttpHeaderEntry(object_tag);
            OfsFreeObjectTag(obj_index);

        }
    }
}

#endif
/*******************************************************************************
 *
 *  Function Name : OfsCacheLock
 *  Description   : Determine if object in cache, if so, lock entry
 *
 *  Parameters    : object_name     the cache filename of the object to find
 *                  index number    for any future reference to this object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheLock(const UBYTE *object_name, USHORT *p_index)
{
    UBYTE *cache_filename;
    USHORT cache_index;
    USHORT namelen;
    STATUS status = ERR_OFS_OBJ_NOT_FOUND;

    *p_index = OFS_CACHE_INVALID_INDEX;  /* default */

    namelen = (USHORT)strlen((char *)object_name);

    /* search in normal priority cache */
    for (cache_index = f_ofs_norm_cache_head_index;
        cache_index != OFS_CACHE_INVALID_INDEX;
        cache_index = f_ofs_cache[cache_index].next_index)
    {
            /* Http objects with last_modified == 0 are deemed non-cacheable.
            The cache is used merely to hold a pointer to the object for reading */
        if ((f_ofs_cache[cache_index].scheme != HTTP_SCHEME) ||
            (f_ofs_cache[cache_index].validity.http.last_modified != 0))
        {
            if (f_ofs_cache[cache_index].namelen == namelen) /* preliminary check on name lengths */
            {
                /* get the address of the filename */
                if (CMIMemoryLock(f_ofs_cache[cache_index].cachename_tag, (void**)&cache_filename) == OK)
                {
                    if (strcmp((char*)object_name, (char*)cache_filename) == 0)
                    {
                        status = OK;
                    }

                    /* Unlock the filename memory (ignore errors) */
                    (void)CMIMemoryUnlock(f_ofs_cache[cache_index].cachename_tag);

                    if (status == OK)
                    {
                        *p_index = cache_index;
                        ++f_ofs_cache[cache_index].locks;  /* lock it (again, if already locked) */
                        break;
                    }
                }
            }
        }
    }

    if (status == ERR_OFS_OBJ_NOT_FOUND)
    {
        /* Object not found in normal priority cache, search in high priority cache */
        for (cache_index = f_ofs_high_cache_head_index;
            cache_index != OFS_CACHE_INVALID_INDEX;
            cache_index = f_ofs_cache[cache_index].next_index)
        {
                /* Http objects with last_modified == 0 are deemed non-cacheable.
                The cache is used merely to hold a pointer to the object for reading */
            if ((f_ofs_cache[cache_index].scheme != HTTP_SCHEME) ||
                (f_ofs_cache[cache_index].validity.http.last_modified != 0))
            {
                if (f_ofs_cache[cache_index].namelen == namelen) /* preliminary check on name lengths */
                {
                    /* get the address of the filename */
                    if (CMIMemoryLock(f_ofs_cache[cache_index].cachename_tag, (void**)&cache_filename) == OK)
                    {
                        if (strcmp((char*)object_name, (char*)cache_filename) == 0)
                        {
                            status = OK;
                        }

                        /* Unlock the filename memory (ignore errors) */
                        (void)CMIMemoryUnlock(f_ofs_cache[cache_index].cachename_tag);

                        if (status == OK)
                        {
                            *p_index = cache_index;
                            ++f_ofs_cache[cache_index].locks;  /* lock it (again, if already locked) */
                            break;
                        }
                    }
                }
            }
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheUnlock
 *  Description   : Unlocks cache object (there may be more locks remaining)
 *
 *  Parameters    : cache_index     number returned by OfsCacheLock or OfsCacheObject
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheUnlock(USHORT cache_index)
{
    STATUS status = OK;
    NDS_TIME nds_time;

    if (!f_ofs_cache[cache_index].cachename_tag)
    {
        /* no name, so entry cannot be in use */
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    else if (f_ofs_cache[cache_index].locks)
    {
        if (GetUtcNdsCurrentTime(&nds_time) == OK)
        {
            f_ofs_cache[cache_index].last_accessed_time = ConvertNdsTimeToTimeStamp(&nds_time);
        }
        else
        {
            f_ofs_cache[cache_index].last_accessed_time = 0;
        }

        --f_ofs_cache[cache_index].locks;  /* unlock it (there may be more locks remaining) */
    }
    else
    {
        /* object wasn't locked */
        status = ERR_OFS_INVALID_REQ;
    }

    return status;
}

/********** CQ755370 *********/
/* This function is added to just decrement lock count if object exists in cache
   for OFS object request, validity of cached object expired and to avoid modifying
   last accessed time so that Purge cache will remove the expired object */
/*******************************************************************************
 *
 *  Function Name : OfsCacheDecrementLockCount
 *  Description   : decrements the lock count of associated cache object.
 *
 *  Parameters    : cache_index     number returned by OfsCacheLock or OfsCacheObject
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheDecrementLockCount(USHORT cache_index)
{
    STATUS status = OK;

    if (!f_ofs_cache[cache_index].cachename_tag)
    {
        /* no name, so entry cannot be in use */
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    else if (f_ofs_cache[cache_index].locks)
    {
        --f_ofs_cache[cache_index].locks;  /* unlock it (there may be more locks remaining) */
    }
    else
    {
        /* object wasn't locked */
        status = ERR_OFS_INVALID_REQ;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheRemoveObject
 *  Description   : Remove object from cache if present
 *
 *  Parameters    : cache_index     object index
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheRemoveObject(USHORT cache_index)
{
    STATUS status;
    UBYTE *cache_filename;

    if (!f_ofs_cache[cache_index].cachename_tag)
    {
        /* no name, so entry cannot be in use */
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    else if (f_ofs_cache[cache_index].locks != 0)
    {
        status = ERR_OFS_OBJ_IN_USE;
    }
    else
    {
        if (f_ofs_cache[cache_index].scheme == HTTP_SCHEME)
        {
            /* free the object memory */
            status = CMIMemoryRelease(&f_ofs_cache[cache_index].ram_tag);

            if (f_ofs_cache[cache_index].http_response_hdr_tag != NULL)
            {
                /* free the header memory */
                status = CMIMemoryRelease(&f_ofs_cache[cache_index].http_response_hdr_tag);
                f_ofs_cache[cache_index].http_response_hdr_tag = NULL;
                f_ofs_cache_size -= f_ofs_cache[cache_index].http_response_hdr_size;
                f_ofs_cache[cache_index].http_response_hdr_size = 0;
            }
        }
        else if (f_ofs_cache[cache_index].scheme == USBFS_SCHEME )
        {
            /* free the object memory */    
            status = CMIMemoryRelease(&f_ofs_cache[cache_index].ram_tag);
        }
        else
        {
            /* get the address of the filename */
            status = CMIMemoryLock(f_ofs_cache[cache_index].cachename_tag, (void**)&cache_filename);

            if(status == OK)
            {
                status = FMRemove(cache_filename);

                /* Unlock the filename memory (ignore errors) */
                (void)CMIMemoryUnlock(f_ofs_cache[cache_index].cachename_tag);
            }
        }

        if (status != ERR_FILE_FILE_IN_USE)
        {
            if (status != OK)
            {
                /*Problem, records do not refelect FM contents*/
                OfsError(OFS_CACHE_RECORD_ERROR);
                /* Carry on and delete the record from the cache */
            }

            f_ofs_cache_size -= f_ofs_cache[cache_index].size; /* update total cache size */

            if (f_ofs_cache[cache_index].priority == OFS_OBJ_CACHING_PRIORITY_HIGH)
            {
                f_ofs_high_cache_size -= f_ofs_cache[cache_index].size;
            }

            /* free the filename memory */
            status = CMIMemoryRelease(&f_ofs_cache[cache_index].cachename_tag);

            /* Detach entry from cache... */
            /*    ...update forward links */
            if (f_ofs_cache[cache_index].previous_index == OFS_CACHE_INVALID_INDEX)
            {
                /* At head of cache: update head pointer */
                if (f_ofs_cache[cache_index].priority == OFS_OBJ_CACHING_PRIORITY_HIGH)
                {
                    f_ofs_high_cache_head_index  = f_ofs_cache[cache_index].next_index;
                }
                else
                {
                    f_ofs_norm_cache_head_index  = f_ofs_cache[cache_index].next_index;
                }
            }
            else
            {
                /* Not at head of cache, update previous entry */
                f_ofs_cache[f_ofs_cache[cache_index].previous_index].next_index = f_ofs_cache[cache_index].next_index;
            }

            /*    ...update backward links (if not at end of cache) */
            if (f_ofs_cache[cache_index].next_index != OFS_CACHE_INVALID_INDEX)
            {
                f_ofs_cache[f_ofs_cache[cache_index].next_index].previous_index = f_ofs_cache[cache_index].previous_index;
            }

            /* Place entry at head of free list */
            /*    ...set forward link */
            f_ofs_cache[cache_index].next_index = f_ofs_cache_free_index;

            /*    ...update backward link(s) */
            f_ofs_cache[cache_index].previous_index = OFS_CACHE_INVALID_INDEX;

            if (f_ofs_cache_free_index != OFS_CACHE_INVALID_INDEX)
            {
                f_ofs_cache[f_ofs_cache_free_index].previous_index = cache_index;
            }

            /*    ...update free list head */
            f_ofs_cache_free_index = cache_index;
        }
        /*else object in use (open) therefore cannot remove yet*/
    }
    return (status);
}


/**************************************************************************************
 *
 *  Function Name : OfsActionCacheClear
 *  Description   : Event handler for the event OFS_EV_CACHE_CLEAR, is used to flush the
 *                    unused objects from OFS cache for the requested object source.
 * 
 *    Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Returns       : void
 *                
 **************************************************************************************/
void OfsActionCacheClear(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    STATUS  status = NOT_OK;
    OFS_PL_SYNC_RETURN return_payload;
    OFS_PL_CACHE_CLEAR *payload_cache_clear = (OFS_PL_CACHE_CLEAR*)payload;

    switch(payload_cache_clear->object_source)
    {
        case HTTP_SOURCE:
            {            
                (void)OfsCacheClear(HTTP_SCHEME);
                (void)OfsCacheClear(HTTPS_SCHEME);
                status = OK;
            }
            break;
            
        /* These cases are currently not supported */
        case FILE_SOURCE:
        case DSMCC_SOURCE:
        case USBFS_SOURCE:
        default:
            {
				status = FEATURE_NOT_SUPPORTED;
				
                OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OfsActionCacheClear", "FEATURE NOT SUPPORTED"));
            }                
    }

    return_payload.status = status;

    (void)OSSyncResponse(&return_payload,
                   sizeof(return_payload),
                   mailbox,
                   OFS_TASK,
                   0,
                   OFS_EV_SYNC_RETURN,
                   mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : OfsCacheClear
 *  Description   : Flush all unlocked files of the specified scheme from cache.
 *                  Files for other schemes are not affected.
 *
 *  Parameters    : scheme   DSMCC_SCHEME or HTTPC_SCHEME currently supported
 *  Changes       :
 *  Returns       : OK (always)
 *
 ******************************************************************************/
STATUS OfsCacheClear(UBYTE scheme)
{
    USHORT cache_index;
    USHORT next_index;

    /* Clear the high cache */
    cache_index = f_ofs_high_cache_head_index;

    while (cache_index != OFS_CACHE_INVALID_INDEX)
    {
        next_index = f_ofs_cache[cache_index].next_index;
        if (f_ofs_cache[cache_index].scheme == scheme)
        {
            (void)OfsCacheRemoveObject(cache_index);  /* may not succeed if file is open */
        }
        cache_index = next_index;
    }

    /* Clear the normal cache */
    cache_index = f_ofs_norm_cache_head_index;

    while (cache_index != OFS_CACHE_INVALID_INDEX)
    {
        next_index = f_ofs_cache[cache_index].next_index;
        if (f_ofs_cache[cache_index].scheme == scheme)
        {
            (void)OfsCacheRemoveObject(cache_index);  /* may not succeed if file is open */
        }
        cache_index = next_index;
    }

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheClearBySize
 *  Description   : Flush all unlocked files from cache to have free space of
 *                  specified size.
 *
 *  Parameters    : file_size   size required to be freed
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void OfsCacheClearBySize(ULONG file_size)
{
    USHORT  lru_cache_index;
    BOOLEAN clear_high_cache_obj;

    clear_high_cache_obj    = FALSE;

    while (f_ofs_norm_cache_head_index != OFS_CACHE_INVALID_INDEX
        && ((GetModuleMemoryUsage(OFS_DSMCC_MODULE) + GetModuleMemoryUsage(APP_AND_ENG_MODULE) +\
        file_size) > OFS_MAX_CACHE_CAPACITY))
    {
        lru_cache_index     = FindLeastRecentlyUsed(f_ofs_norm_cache_head_index);

        if (lru_cache_index == OFS_CACHE_INVALID_INDEX)
        {
            clear_high_cache_obj    = TRUE;
            break;
        }

        (void)OfsCacheRemoveObject(lru_cache_index);
    }

    if (clear_high_cache_obj == TRUE)
    {
        while (f_ofs_high_cache_head_index != OFS_CACHE_INVALID_INDEX
            && ((GetModuleMemoryUsage(OFS_DSMCC_MODULE) + GetModuleMemoryUsage(APP_AND_ENG_MODULE) +\
            file_size) > OFS_MAX_CACHE_CAPACITY))
        {
            lru_cache_index     = FindLeastRecentlyUsed(f_ofs_high_cache_head_index);

            if (lru_cache_index == OFS_CACHE_INVALID_INDEX)
            {
                break;
            }

            (void)OfsCacheRemoveObject(lru_cache_index);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheGetValidity
 *  Description   : Read validity info for this object
 *
 *  Parameters      cache_index   index in cache
 *                  p_validity   structure to receive a copy of the validity info
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS OfsCacheGetValidity(USHORT cache_index, OFS_CACHE_VALIDITY *p_validity)
{
    STATUS status;

    if (!f_ofs_cache[cache_index].cachename_tag)
    {
        /* no name, so entry cannot be in use */
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    else
    {
        memcpy(p_validity, &f_ofs_cache[cache_index].validity, sizeof(OFS_CACHE_VALIDITY));
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheSetValidity
 *  Description   : Assign new validity info to this object
 *
 *  Parameters      cache_index        index in cache
 *                  p_validity   new validity to be assigned
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS OfsCacheSetValidity(USHORT cache_index, OFS_CACHE_VALIDITY *p_validity)
{
  STATUS status;

  if (!f_ofs_cache[cache_index].cachename_tag)
  {
    /* no name, so entry cannot be in use */
    status = ERR_OFS_OBJ_NOT_FOUND;
  }
  else
  {
    memcpy(&f_ofs_cache[cache_index].validity, p_validity, sizeof(OFS_CACHE_VALIDITY));
    status = OK;
  }

  return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheGetLockCount
 *  Description   : Returns the current lock count
 *
 *  Parameters      cache_index        index in cache
 *  Changes       :
 *  Returns       : lock count
 *
 ******************************************************************************/
UBYTE OfsCacheGetLockCount(USHORT cache_index)
{
  return (f_ofs_cache[cache_index].locks);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheNoteDsmccUpdate
 *  Description   : Notifies the Ofs Cache that the DSMCC carousel has updated.
 *                  This means that every DSMCC originated object in cache is
 *                  potentially out of date. Flag this in the records.
 *
 *  Parameters
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
void OfsCacheNoteDsmccUpdate(void)
{
    USHORT cache_index;
    USHORT next_index;

    cache_index = f_ofs_norm_cache_head_index;

    while (cache_index != OFS_CACHE_INVALID_INDEX)
    {
        next_index = f_ofs_cache[cache_index].next_index;

        if (f_ofs_cache[cache_index].scheme == DSMCC_SCHEME)
        {
            /* Mark this item as requiring a version check! */
            f_ofs_cache[cache_index].validity.dsmcc.status &= ~OFS_CACHE_ENTRY_UP_TO_DATE;
        }

        cache_index = next_index;
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheNameBuild
 *  Description   : Builds the cache filename in a dynamically allocated
 *                  buffer from the object name supplied
 *                  This function may be called in ANY task context, since it
 *                  doesn't update the cache or file system lists.
 *
 *  Parameters
 *  input         : source_name       Pointer to the original object name
 *  output        : ppCache_filename  Address of pointer from which dynamically
 *                                    allocated buffer containing the name of
 *                                    the corresponding cache file is to be hung
 *                  p_scheme          Address of variable where scheme type is to
 *                                    be saved
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheNameBuild( const UBYTE *source_name,
                          UBYTE **ppCache_filename,
                          UBYTE *p_scheme)
{
    UBYTE        scheme_len;
    UBYTE        preload_len;
    UBYTE        *cache_filename;
    UBYTE        *tmp_filename = NULL;
    const UBYTE  *pSrc;
    UBYTE        *pDest;
    STATUS       status = ERR_OFS_UNSPECIFIED;
    PARSE_STATE  parseState = PARSE_INIT;
    BOOLEAN      stop_parse = FALSE;

    cache_filename = (UBYTE*)PseudoMalloc(MAX_PATH_LEN);   /* Will be used to create the file name */
                                                           /* to be catched*/
    if(NULL != cache_filename)   
    {
        memset(cache_filename, 0, MAX_PATH_LEN);
        OfsFindSchemeType(source_name, p_scheme, &scheme_len);

        if (*p_scheme != NO_SCHEME)
        {
            if(ARCHIVE_SCHEME == *p_scheme)
            {
                status = OK; /*No Caching is required for content in the archive*/         
            }
            else if (LINUX_FS_SCHEME == *p_scheme)
            {
                source_name = source_name + scheme_len;
                strcpy((char *)cache_filename, (char *)source_name);

                *ppCache_filename = (UBYTE*)APIPseudoMalloc(strlen((char *)cache_filename) + 1);

                if (*ppCache_filename != NULL)
                {
                    strcpy((char *)*ppCache_filename, (char *)cache_filename);
                    status = OK;
                }
                else
                {
                    OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
                    status = ERR_OFS_NO_INTERNAL_RESOURCE;
                }
            }       
            /* NOTE : may require strcat of "/default.xxx" to cache_filename, hence the -11*/
            else if (strlen((char*)source_name) < (MAX_PATH_LEN - DEFAULT_NAME_LEN))
            {
                for ( pSrc = source_name, pDest = cache_filename ;
                    (*pSrc != '\0')&&(stop_parse == FALSE) ;
                    pSrc++, pDest++
                    )
                {
                    switch(*pSrc)
                    {
                        /* convert \ to / in cached name */
                        case '\\':
#ifdef SAM_USED     
                            /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                            /*SAM expects \\ in the same format as it handles this conversion*/
                            if (*p_scheme == HDD_SCHEME)
                            {
                                /* character copied unchanged */
                                *pDest = *pSrc;
                            }
                            else
#endif    
                            {
                                *pDest = '/';                            
                            }
                            break;

                        /* dont care about the fragment therefore truncate here*/
                        case '#':
                            *pDest = '\0';
                            stop_parse = TRUE;
                            break;

                        case '?':
                            if (*p_scheme == HTTP_SCHEME || *p_scheme == HTTPS_SCHEME)
                            {
                                /* character copied unchanged */
                                *pDest = *pSrc;
                            }
                            else
                            {
                                /* dont care about the query therefore truncate here*/
                                *pDest = '\0';
                                stop_parse = TRUE;
                            }
                            break;

                        /* character copied unchanged */
                        default:
                            *pDest = *pSrc;
                            break;
                    }

                    /* Further transformations for HTTP */
                    if (*p_scheme == HTTP_SCHEME || *p_scheme == HTTPS_SCHEME)
                    {
                        switch (parseState)
                        {
                            case PARSE_INIT:
                                if (*pDest == '/')
                                {
                                    parseState = PARSE_ONE_SLASH;
                                }
                                break;

                            case PARSE_ONE_SLASH:
                                if (*pDest == '/')
                                {
                                    parseState = PARSE_IN_DOMAIN;
                                }
                                break;

                            case PARSE_IN_DOMAIN:
                                if (*pDest == '/')
                                {
                                    parseState = PARSE_DOMAIN_ENDED;
                                }
                                break;

                            case PARSE_DOMAIN_ENDED:
                                /* any further characters show the presence of a pathname */
                                parseState = PARSE_IN_PATHNAME;
                                break;

                            case PARSE_IN_PATHNAME:
                            default:
                                /* nothing more to do */
                                break;
                        }
                    }
                }/* end for */

                *pDest = '\0';  /* Null-termination */

                if ((*p_scheme == HTTP_SCHEME ||  *p_scheme == HTTPS_SCHEME)
                    && parseState != PARSE_IN_PATHNAME)
                {
                    if (parseState != PARSE_DOMAIN_ENDED)
                    {
                        /* domain isn't even ended - put in a closing slash */
                        *pDest++ = '/';
                        *pDest   = '\0';
                    }

                    /* no pathname - append a default */
                    strcat((char*)cache_filename, (char*)DEFAULT_NAME);
                }

                /* For DSMCC and HTTP: modify the scheme name */
                preload_len = (UBYTE)strlen(OFS_PRELOAD_DIR);
                if(*p_scheme != USBFS_SCHEME) 
                {
                    if(*p_scheme == FFS_SCHEME)
                    {
                        tmp_filename = (UBYTE *)cache_filename + FFS_SCHEME_TAG_LEN;     /*in case of FFS: FFS:// should 
                                                                                        be removed from the filename ...CQ 987869 */                    
                    }
#ifdef SAM_USED                    
                    /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                    else if(*p_scheme == HDD_SCHEME)
                    {
                        tmp_filename = (UBYTE *)cache_filename + HDD_SCHEME_TAG_LEN; /*in case of HDD: HDD:// should 
                                                                                        be removed from the filename  */ 
                    }
#endif                    
                    else
#ifdef BFS_USED
                    if(*p_scheme == BFS_SCHEME)
                    {
                        tmp_filename = (UBYTE *)cache_filename + BFS_SCHEME_TAG_LEN;     /*in case of BFS://b:// the 
                                                                                file name will be stored as b:// */                    
                    }
                    else
#endif /* #ifdef BFS_USED */
                    {
                        strncpy((char*)&cache_filename[scheme_len - preload_len], OFS_PRELOAD_DIR, preload_len);
                        tmp_filename = (UBYTE *)cache_filename;
                    }
                }
         
                /* Now allocate a buffer and copy the name into it */
                /* Will keep this until object is closed*/
                if(NULL != tmp_filename)
                {
                    *ppCache_filename = (UBYTE*)APIPseudoMalloc(strlen((char *)tmp_filename) + 1);

                    if (*ppCache_filename != NULL)
                    {
                        strcpy((char *)*ppCache_filename, (char *)tmp_filename);
                        status = OK;
                    }
                    else
                    {
                        OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
                        status = ERR_OFS_NO_INTERNAL_RESOURCE;
                    }
                }
            }
            else
            {
                OfsError(OFS_PATH_LEN_TOO_LONG);
            }
        }
        else
        {
            OfsError(OFS_SCHEME_NOT_SUPPORTED);
            status = ERR_OFS_INVALID_SCHEME;
        }

        PseudoFree(cache_filename);
    }
    else
    {
        status = ERR_OFS_NO_CACHE_AVAILABLE;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CacheObject
 *  Description   : Cache this object - Priority caching introduced!
 *                  The entry is left LOCKED to prevent it from being flushed.
 *
 *  Parameters    : cachename_tag   the tag for the cache filename string
 *                  namelen         strlen of cache filename string (excludes '\0')
 *                  p_cache_req     pointer to the object change request.
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED, ERR_OFS_NO_CACHE_AVAILABLE,
 *                  ERR_OFS_NO_INTERNAL_RESOURCE, ERROR
 *
 ******************************************************************************/
static STATUS CacheObject(MEMORY_TAG cachename_tag, USHORT namelen, OFS_OBJ_CACHE_REQUEST *p_cache_req)
{
    MEMORY_TAG  ram_tag = NULL;  /*  pointer to object in ram */
    UBYTE  *cache_filename;
    USHORT  cache_index;
    STATUS  status            = ERR_OFS_UNSPECIFIED;
    USHORT  *p_cache_list_head;


    /* Ensure cache has space for this file */
    PurgeCache(p_cache_req->object_size, (ULONG)p_cache_req->cache_priority);

    /* CQ895662: Clone of CQ885882:[IL] STB gets reboot while navigating in the 
     * internet container or item list screen.
     *
     * Note: In DBS MShare project, an HTTP response with 'p_cache_req->object_size'
     * value ~4GB (Max allowed ULONG value) was received for Internet content AlbumArt
     * posters. This resulted in value wrap-up at the below condition and inturn causes
     * memory corruption (i.e. because of improper Object caching).
     * To handle such error scenarios, below validation check is updated correctly.
     */
    if (p_cache_req->object_size <= (OFS_MAX_CACHE_CAPACITY - f_ofs_cache_size))
    {
        if (f_ofs_cache_free_index != OFS_CACHE_INVALID_INDEX)
        {
            if (p_cache_req->cache_priority == OFS_OBJ_CACHING_PRIORITY_HIGH
                && ((f_ofs_high_cache_size + p_cache_req->object_size) > OFS_MAX_HIGH_CACHE_SIZE))
            {
                p_cache_req->cache_priority     = OFS_OBJ_CACHING_PRIORITY_NORMAL;
            }

            /* get the address of the filename */
            status = CMIMemoryLock(cachename_tag, (void**)&cache_filename);

            if (status == OK)
            {
                /* Create cache entry */
                if (p_cache_req->scheme == HTTP_SCHEME || p_cache_req->scheme == USBFS_SCHEME)
                {
                    p_cache_req->file_handle.ram_tag = NULL; /* File system not used for http */
                    /* request a block of memory for the http object */
                    status = CMIMemoryRequest(&ram_tag, 0, (size_t)(p_cache_req->object_size));
                    if (status == OK)
                    {
                        status = CMIMemoryLock(ram_tag, (void**)(&p_cache_req->p_obj_data));
                    }
                    else
                    {
                        OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
                        status = ERR_OFS_NO_INTERNAL_RESOURCE;
                    }
                }
                else
                {
                    status =  FMOpen(cache_filename,
                                (UBYTE*)"w+",
                                &p_cache_req->object_size,
                                &p_cache_req->file_handle,
                                &p_cache_req->p_obj_data);

                    status = OfsConvertFileStatus(status);
                }

                if (status == OK)
                {
                    /* Take an entry from the free list */
                    cache_index = f_ofs_cache_free_index;
                    f_ofs_cache_free_index = f_ofs_cache[cache_index].next_index;

                    if (f_ofs_cache_free_index != OFS_CACHE_INVALID_INDEX)
                    {
                        f_ofs_cache[f_ofs_cache_free_index].previous_index = OFS_CACHE_INVALID_INDEX;
                    }

                    /* fill it in */
                    f_ofs_cache[cache_index].locks = 1;      /* entry is locked */
                    f_ofs_cache[cache_index].cachename_tag = cachename_tag;
                    f_ofs_cache[cache_index].namelen = namelen;
                    memcpy(&f_ofs_cache[cache_index].validity, &p_cache_req->validity, sizeof(OFS_CACHE_VALIDITY));
                    f_ofs_cache[cache_index].size = p_cache_req->object_size;
                    f_ofs_cache[cache_index].scheme = p_cache_req->scheme;
                    f_ofs_cache[cache_index].ram_tag = ram_tag;
                    f_ofs_cache[cache_index].priority = p_cache_req->cache_priority;

                    p_cache_req->cache_index    = cache_index;  /* (output) the cache_index value used */

                    f_ofs_cache_size += p_cache_req->object_size; /* update total cache size */

                    if (p_cache_req->cache_priority == OFS_OBJ_CACHING_PRIORITY_HIGH)
                    {
                        f_ofs_high_cache_size   += p_cache_req->object_size;
                        p_cache_list_head   = &f_ofs_high_cache_head_index;
                    }
                    else
                    {
                        p_cache_list_head   = &f_ofs_norm_cache_head_index;
                    }

                    /* Add it to the head of the cache */
                    if (*p_cache_list_head != OFS_CACHE_INVALID_INDEX)
                    {
                        /* Except when nothing in the cache, we need to set
                            backwards link from existing chain */
                        f_ofs_cache[*p_cache_list_head].previous_index = cache_index;
                    }
                    f_ofs_cache[cache_index].previous_index = OFS_CACHE_INVALID_INDEX;
                    f_ofs_cache[cache_index].next_index = *p_cache_list_head;
                    *p_cache_list_head = cache_index;
                }

                /* now unlock the filename memory (too bad if it fails!) */
                CMIMemoryUnlock(cachename_tag);
            }
        }
        else /*All files in cache could not be removed - perhaps all open!*/
        {
            OfsError(OFS_CACHE_LOCKED);
        }
    }
    else
    {
        /*CQ895662: There is currently no cache space available */
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, 
        "CacheObject", 
        "No OFS Cache space available [Requested Object Length: %lu]", 
        p_cache_req->object_size));

        status = ERR_OFS_NO_CACHE_AVAILABLE;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : FindLeastRecentlyUsed
 *  Description   : Finds the least recently used object by last accessed time.
 *                  (Simple logic is implemented!!!)
 *
 *  Parameters    : cache_q_head    Cache head index
 *
 *
 *  Changes       :
 *  Returns       : cache index of the least recently used object if any,
 *                  otherwise OFS_CACHE_INVALID_INDEX
 *
 ******************************************************************************/
static USHORT FindLeastRecentlyUsed(USHORT cache_q_head)
{
    USHORT  cache_index;
    USHORT  lru_cache_index;

    lru_cache_index = OFS_CACHE_INVALID_INDEX;
    cache_index     = cache_q_head;

    while (cache_index < OFS_CACHE_INVALID_INDEX)
    {
        if (f_ofs_cache[cache_index].locks == 0)
        {
            if (lru_cache_index == OFS_CACHE_INVALID_INDEX)
            {
                /* First unused object in case */
                lru_cache_index = cache_index;
            }
            else if (f_ofs_cache[cache_index].last_accessed_time <= f_ofs_cache[lru_cache_index].last_accessed_time)
            {
                /* LRU is changed even if the last_accessed_time matches. */
                lru_cache_index = cache_index;
            }
        }

        cache_index = f_ofs_cache[cache_index].next_index;
    }

    return lru_cache_index;
}

/*******************************************************************************
 *
 *  Function Name : OfsMakeRoomInHighCache
 *  Description   : Moves high priority objects to normal priority objects when
 *                  high priority cache overflows.
 *
 *
 *  Parameters    : file_size    amount of memory required in high priority cache.
 *
 *
 *  Changes       :
 *  Returns       :
 *
 *
 ******************************************************************************/
static void OfsMakeRoomInHighCache(ULONG file_size)
{
    USHORT  cache_index;
    NDS_TIME nds_time;

    while ((f_ofs_high_cache_size + file_size) > OFS_MAX_HIGH_CACHE_SIZE)
    {
        /* 1. Find the Least Recently Used(LRU) Object in the high priority objects */
        cache_index = FindLeastRecentlyUsed(f_ofs_high_cache_head_index);

        if (cache_index == OFS_CACHE_INVALID_INDEX)
        {
            /* This case should not come */
            /* Either all the objects in high priority cache are opened or No high priority objects. */
#ifdef OFS_INFO_DEBUG_STRINGS
            OfsInfo((UBYTE*)"High Cache Overflow!");
#endif /* OFS_INFO_DEBUG_STRINGS */
            break;
        }


        /* 2. Removing the LRU Object from the list */
        if (f_ofs_cache[cache_index].previous_index == OFS_CACHE_INVALID_INDEX)
        {
            f_ofs_high_cache_head_index = f_ofs_cache[cache_index].next_index;
        }
        else
        {
            f_ofs_cache[f_ofs_cache[cache_index].previous_index].next_index = f_ofs_cache[cache_index].next_index;
        }

        if (f_ofs_cache[cache_index].next_index != OFS_CACHE_INVALID_INDEX)
        {
            f_ofs_cache[f_ofs_cache[cache_index].next_index].previous_index = f_ofs_cache[cache_index].previous_index;
        }

        /* 3. Updating the size occupied in HIGH PRIORITY CACHE */
        f_ofs_high_cache_size   -= f_ofs_cache[cache_index].size;

        /* 4. Updating the Last Accessed Time of the object */
        if (GetUtcNdsCurrentTime(&nds_time) == OK)
        {
            f_ofs_cache[cache_index].last_accessed_time = ConvertNdsTimeToTimeStamp(&nds_time);
        }
        else
        {
            f_ofs_cache[cache_index].last_accessed_time = 0;
        }

        /* 5. Adding the object to the NORMAL PRIORITY CACHE */
        f_ofs_cache[cache_index].priority   = OFS_OBJ_CACHING_PRIORITY_NORMAL;

        if (f_ofs_norm_cache_head_index != OFS_CACHE_INVALID_INDEX)
        {
            f_ofs_cache[f_ofs_norm_cache_head_index].previous_index = cache_index;
        }

        f_ofs_cache[cache_index].previous_index = OFS_CACHE_INVALID_INDEX;
        f_ofs_cache[cache_index].next_index = f_ofs_norm_cache_head_index;
        f_ofs_norm_cache_head_index = cache_index;
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsMakeRoomInCache
 *  Description   : Removes objects from normal priority cache when
 *                  OFS cache overflows.
 *
 *
 *  Parameters    : file_size    amount of memory required in cache.
 *
 *
 *  Changes       :
 *  Returns       :
 *
 *
 ******************************************************************************/
static void OfsMakeRoomInCache(ULONG file_size)
{
    USHORT  lru_cache_index;

    while (f_ofs_norm_cache_head_index != OFS_CACHE_INVALID_INDEX
        && (f_ofs_cache_free_index == OFS_CACHE_INVALID_INDEX ||
        (GetModuleMemoryUsage(OFS_DSMCC_MODULE) + GetModuleMemoryUsage(APP_AND_ENG_MODULE) +\
        file_size) > OFS_MAX_CACHE_CAPACITY))
    {
        lru_cache_index     = FindLeastRecentlyUsed(f_ofs_norm_cache_head_index);

        if (lru_cache_index == OFS_CACHE_INVALID_INDEX)
        {
            break;
        }

        (void)OfsCacheRemoveObject(lru_cache_index);
    }
}

/*******************************************************************************
 *
 *  Function Name : PurgeCache
 *  Description   : Attempts to purge least-recently-used files from cache.
 *
 *
 *  Parameters    : file_size      length of file we need to make room for
 *  Changes       : cache contents
 *  Returns       : none
 *
 ******************************************************************************/
static void PurgeCache(ULONG file_size, ULONG priority)
{
    if (priority == (ULONG)OFS_OBJ_CACHING_PRIORITY_HIGH)
    {
        OfsMakeRoomInHighCache(file_size);
        OfsMakeRoomInCache(file_size);
    }
    else if (priority == (ULONG)OFS_OBJ_CACHING_PRIORITY_NORMAL)
    {
        OfsMakeRoomInCache(file_size);
    }
    else if (priority == OFS_OBJ_CACHING_PRIORITY_ALL)
    {
        OfsCacheClearBySize(file_size);
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsActionPurgeCache
 *  Description   : Event handler for OFS_EV_PURGE_CACHE.
 *                       Attempts to purge least-recently-used files from cache.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void OfsActionPurgeCache(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_PURGE_CACHE *local_payload;
    OFS_PL_SYNC_RETURN ret_payload;

    if (NULL != payload)
    {
        local_payload = (OFS_PL_PURGE_CACHE *)payload;
        PurgeCache(local_payload->size_to_free, OFS_OBJ_CACHING_PRIORITY_ALL);
        ret_payload.status = OK;
        if(NULL != mailbox)
        {
            OSSyncResponse(&ret_payload, sizeof(ret_payload), mailbox, \
                OFS_TASK,DUMMY_TASK, OFS_EV_SYNC_RETURN, mailbox_count);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheIncLock
 *  Description   : Increment cache lock count for existing cache
 *
 *  Parameters    : cache_index         cache index
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheIncLock(USHORT cache_index)
{
  STATUS status = OK;

  if (!f_ofs_cache[cache_index].cachename_tag)
  {
    /* no name, so entry cannot be in use */
    status = ERR_OFS_OBJ_NOT_FOUND;
  }
  else
  {
    ++f_ofs_cache[cache_index].locks;    /* lock it (again, if already locked) */
  }

  return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheIncMemoryLock
 *  Description   : increment the CMI Memory lock count
 *
 *  Parameters    : cache_index         cache index
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheIncMemoryLock(USHORT cache_index)
{
  STATUS  status = ERR_OFS_INVALID_REQ;
  UBYTE *obj_ptr = NULL;

  /* If object found in Cache OK */
  if (f_ofs_cache[cache_index].ram_tag != NULL)
  {
    status = CMIMemoryLock(f_ofs_cache[cache_index].ram_tag, (void**)&obj_ptr);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheMemoryUnlock
 *  Description   : Unlock the CMI Memory block
 *
 *  Parameters    : cache_index         cache index
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheMemoryUnlock(USHORT cache_index)
{
  STATUS  status = ERR_OFS_INVALID_REQ;

  /* If object found in Cache OK */
  if (f_ofs_cache[cache_index].ram_tag != NULL)
  {
    status = CMIMemoryUnlock(f_ofs_cache[cache_index].ram_tag);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsCacheRead
 *  Description   : Read an object from the cache and notify client
 *
 *  Parameters    : cache_index         cache index
 *                  object_index  reference to client object request
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheRead(USHORT cache_index, USHORT object_index)
{
  STATUS  status = ERR_OFS_UNSPECIFIED;
  UBYTE *obj_ptr = NULL;

  /* If object found in Cache OK */
  if (f_ofs_cache[cache_index].ram_tag != NULL)
  {
    status = CMIMemoryLock(f_ofs_cache[cache_index].ram_tag, (void**)&obj_ptr);
  }

  if (status == OK)
  {
    /* Send the client an event to tell it the object has arrived */
    /* Object is now open */
    OfsOpenSucceeded(object_index, obj_ptr, f_ofs_cache[cache_index].size);
  }
  else
  {
    /* Notify application of failed acquisition */
    OfsOpenFailed(object_index, ERR_OFS_OBJ_NOT_FOUND);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsGetAvailableUSBCacheSize
 *  Description   : Return the size of OFS cache that is available for USBFS.
 *
 *  Parameters    : --
 *
 *  Returns       : ULONG  usb_available_cache_size
 *
 ******************************************************************************/
ULONG OfsGetAvailableUSBCacheSize (void)
{

    ULONG usb_available_cache_size; /*free space in OFS cache available for USBFS*/
    ULONG ofs_free_cache_size;      /*total free space in OFS cache*/
    ULONG ofs_usb_free_cache_size;      /*total free space in OFS cache*/
    

    ofs_free_cache_size =     ( OFS_MAX_CACHE_CAPACITY - f_ofs_cache_size) ;

    ofs_usb_free_cache_size = ( OFS_MAX_USBFS_CACHE_CAPACITY - f_ofs_usb_cache_size);

    usb_available_cache_size = ((ofs_free_cache_size < ofs_usb_free_cache_size) ? ofs_free_cache_size : ofs_usb_free_cache_size);
    
    return ( usb_available_cache_size );    
}

/*******************************************************************************
 *
 *  Function Name : OfsGetCacheObjectPointer
 *  Description   : Given the cache index as input, return the pointer to the 
 *                    object in OFS cache.
 *
 *  Parameters    : IN : USHORT cache_index : index of the object in OFS cache 
 *                                              (f_ofs_cache)
 *                    OUT: UBYTE *p_obj_ptr : pointer to object in OFS cache 
 *                                            corresponding to the cache index.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsGetCacheObjectPointer (USHORT cache_index , UBYTE *p_obj_ptr)
{
    MEMORY_TAG  ram_tag = NULL;  /*  pointer to object in ram */
    STATUS status = NOT_OK;
    
    if ( p_obj_ptr != NULL)
    {
        /*Get the ram tag from the cache index.*/
        ram_tag = f_ofs_cache[cache_index].ram_tag;

        /*first unlock the memory*/
        CMIMemoryUnlock(ram_tag);

        status = CMIMemoryLock(ram_tag, (void**)(&p_obj_ptr));
         
    }
    return (status);
    
}

/*******************************************************************************
 *
 *  Function Name : OfsUsbfsCacheSizeIncrement
 *  Description   : This function updates the OFS cache for USBFS. It is called 
 *                    when opening an object in USB and caching it in the OFS USBFS
 *                    space available in cache.
 *
 *  Parameters    : IN : ULONG obj_size      : amount of cache space to be added.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsUsbfsCacheSizeIncrement (ULONG obj_size)
{
    f_ofs_usb_cache_size += obj_size;
}

/*******************************************************************************
 *
 *  Function Name : OfsUsbfsCacheSizeDecrement 
 *  Description   : This function updates the OFS cache for USBFS. It is called 
 *                    when closing an object in USB, thus releasing the cache space
 *                    held by it.
 *
 *  Parameters    : IN : ULONG obj_size      : amount of cache space to be deducted.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsUsbfsCacheSizeDecrement (ULONG obj_size)
{
    f_ofs_usb_cache_size -= obj_size;
}

/*******************************************************************************
 *
 *  Function Name : OfsUsbfsGetObjectCacheSize
 *  Description   : Given the cache index as input, return the size of the 
 *                    object in OFS cache.
 *
 *  Parameters    : IN : USHORT cache_index : index of the object in OFS cache 
 *                                              (f_ofs_cache)
 *                    OUT: ULONG ret_size     : the size of the object in OFS USBFS
 *                                              cache.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
ULONG OfsUsbfsGetObjectCacheSize (USHORT cache_index)
{

    ULONG ret_size = 0;
    
    if ( cache_index < OFS_CACHE_LENGTH)
    {
        ret_size = f_ofs_cache[cache_index].size;
    }

    return ret_size;

}

/*******************************************************************************
 *
 *  Function Name : OfsCacheRetrieveEntryInCache
 *  Description   : Retrieve data pointer from the cache
 *
 *  Parameters    : cache_index         cache index
 *                  p_obj_ptr  reference to client object request
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCacheRetrieveEntryInCache(USHORT cache_index, UBYTE **p_obj_ptr)
{
  STATUS  status = ERR_OFS_OBJ_NOT_FOUND;

  /* If object found in Cache OK */
  if (f_ofs_cache[cache_index].ram_tag != NULL)
  {
    status = CMIMemoryLock(f_ofs_cache[cache_index].ram_tag, (void **)p_obj_ptr);
  }

  return (status);
}


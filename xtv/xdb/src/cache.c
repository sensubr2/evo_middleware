//#define MODULE_DEBUG

#include "xdebug_ng.h"
#include "xdb_common.h"
#include "dbpower.h"

XDEBUG_DEFINE_FILE(__FILE__, XDB)


/* ----------------------------- INTERNAL -------------------------------*/

typedef enum _cache_entry_flags
{
	CACHE_ALLOC  = 0x1,		/* this cache entry is in-use */
	CACHE_DIRTY	 = 0x2,		/* this cache entry needs flushing */
	CACHE_LOCKED = 0x4		/* this cache entry may not be swapped */
} CACHE_ENTRY_FLAGS;

typedef struct _cache_entry
{
	CACHE_ENTRY_FLAGS	flags;
	CLIENT_HANDLE		client_handle;	/* record cached in this entry */
	XUSHORT				prev;			/* previous most recently used */
	XUSHORT				next;			/* next most recently used */
} CACHE_ENTRY;

struct _cache
{
	CACHE_INIT		*init;			/* pointer to COPY of init parameters */
	XCHAR			*cache_data;	/* pointer in memory to base of secondary data */
	CACHE_ENTRY		*entries;		/* information about each cache entry */
	XUSHORT			least_recent;	/* index of least recently used cache entry */
	XUSHORT			most_recent;	/* index of most recently used cache entry */
	XUSHORT			num_clean;		/* keep track of the number of clean entries */
};


XSTATUS CacheRemove(CACHE *cache, XUSHORT idx);
XSTATUS CacheSetDirty(CACHE	*cache, XUSHORT	idx, XBOOL dirty);
XSTATUS CacheGetDirty(CACHE	*cache, XUSHORT idx, XBOOL *dirty);
XSTATUS CacheSetClientHandle(CACHE *cache, XUSHORT idx, CLIENT_HANDLE client_handle);
XSTATUS CacheGetClientHandle(CACHE *cache, XUSHORT idx, CLIENT_HANDLE *client_handle);

static XSTATUS ListAddMRU(
	CACHE		*cache,
	XUSHORT		idx
)
{
	XSTATUS			status = X_OK;
	CACHE_ENTRY		*entry;

	// entries are always added at the end of the list

	entry = cache->entries + idx;
	entry->next = CACHE_EOL;
	entry->prev = cache->most_recent;
	cache->entries[cache->most_recent].next = idx;
	cache->most_recent = idx;

	return (status);
}

static XSTATUS ListAddLRU(
	CACHE		*cache,
	XUSHORT		idx
)
{
	XSTATUS			status = X_OK;
	CACHE_ENTRY		*entry;

	// entries are always added at the end of the list

	entry = cache->entries + idx;
	entry->prev = CACHE_EOL;
	entry->next = cache->least_recent;
	cache->entries[cache->least_recent].prev = idx;
	cache->least_recent = idx;

	return (status);
}

static XSTATUS ListRemove(
	CACHE		*cache,
	XUSHORT		idx
)
{
	XSTATUS			status = X_OK;
	XUSHORT			next;
	XUSHORT			prev;
	CACHE_ENTRY		*entry;

	entry  = cache->entries + idx;
	next = entry->next;
	prev = entry->prev;

	// remove it from the current location in the list

	if (prev != CACHE_EOL)
		cache->entries[prev].next = next;
	if (next != CACHE_EOL)
		cache->entries[next].prev = prev;
	if (cache->least_recent == idx)
		cache->least_recent = next;
	if (cache->most_recent == idx)
		cache->most_recent = prev;

	return (status);
}

/* make the specified entry the MRU */

static XSTATUS CacheTouch(
	CACHE	*cache,
	XUSHORT	idx
)
{
	XSTATUS status = X_OK;

	if (cache->most_recent != idx) {
		status = ListRemove(cache, idx);
		if (!status)
			status = ListAddMRU(cache, idx);
	}
	return (status);
}

static XSTATUS CacheGetPtr(
	CACHE	*cache,
	XUSHORT	idx,
	XCHAR	**data
)
{
	XSTATUS		status = X_OK;

	*data = cache->cache_data + cache->init->rec_len * idx;
	status = CacheTouch (cache, idx);

	return (status);
}

static XSTATUS CacheAdd(
	CACHE			*cache,
	XUSHORT			idx
)
{
	XSTATUS		status = X_OK;
	XUSHORT		new_index	= idx;
	CACHE_ENTRY	*entry;

	if(idx == CACHE_EOL)
	{
		new_index = cache->least_recent;
	}

	entry = cache->entries + new_index;

	/* if there is something already there, swap it out */

	if (entry->flags & CACHE_ALLOC) {
		if (cache->init->callback)
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
			cache->init->callback(cache, cache->init->user_data, idx);
#endif
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
/*Capturing the return value of swap callback in case of failure , for unsafe removal handling*/
			status=cache->init->callback(cache, cache->init->user_data, idx);
#endif
	}

#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
	if (!status)
#endif
		entry->flags |= CACHE_ALLOC;

	return (status);
}

XSTATUS CacheRemove(
	CACHE	*cache,
	XUSHORT	idx
)
{
	XSTATUS		status = X_OK;
	CACHE_ENTRY	*entry;

	entry = cache->entries + idx;
	entry->flags &= ~CACHE_ALLOC;

	/*Reset the cache dirty flag so that the num of clean cache entries (num_clean) is incremented*/
	status = CacheSetDirty(cache, idx, XFALSE);
	
	/* The LRU list also acts as a free list so make the removed slot the LRU */
	if(!status)
		status = ListRemove(cache, idx);

	if (!status)
		status = ListAddLRU(cache, idx);

	return (status);
}

XSTATUS CacheSetDirty(
	CACHE		*cache,
	XUSHORT		idx,
	XBOOL		dirty
)
{
	XSTATUS		status = X_OK;
	CACHE_ENTRY	*entry;
	XBOOL		already_dirty;
	CACHE_INIT	*init;

	entry = cache->entries + idx;

	already_dirty = (entry->flags & CACHE_DIRTY) ? XTRUE : XFALSE ;

	if (dirty && !already_dirty ) {
		entry->flags |= CACHE_DIRTY;
		cache->num_clean--;
		init = cache->init;
		if (init->flush_callback && (cache->num_clean == init->num_records_left) )
			cache->init->flush_callback();
	}
	else if (!dirty && already_dirty) {
		entry->flags &= ~CACHE_DIRTY;
		cache->num_clean++;
	}

	return (status);
}

XSTATUS CacheGetDirty(
	CACHE		*cache,
	XUSHORT		idx,
	XBOOL		*dirty
)
{
	XSTATUS		status = X_OK;
	CACHE_ENTRY	*entry;

	entry = cache->entries + idx;

	*dirty = (entry->flags & CACHE_DIRTY) ? XTRUE : XFALSE ;

	return (status);
}

XSTATUS CacheSetClientHandle(
	CACHE			*cache,
	XUSHORT			idx,
	CLIENT_HANDLE	client_handle
)
{
	XSTATUS		status = X_OK;
	CACHE_ENTRY	*entry;

	entry = cache->entries + idx;

	entry->client_handle = client_handle;

	return (status);
}

XSTATUS CacheGetClientHandle(
	CACHE			*cache,
	XUSHORT			idx,
	CLIENT_HANDLE	*client_handle
)
{
	XSTATUS		status = X_OK;
	CACHE_ENTRY	*entry;

	entry = cache->entries + idx;

	*client_handle = entry->client_handle;

	return (status);
}

XSTATUS CACHE_Init(
	CACHE		**cache,
	CACHE_INIT	*init
)
{
	XDEBUG_DEFINE_FUNC(CACHE_Init)

	XSTATUS status = X_OK;
	XUSHORT	i;

	XDEBUG_ASSERT(cache && init);

	(*cache)			 = (CACHE *)DBPORT_Calloc(sizeof(CACHE), 1);
	(*cache)->init		 = (CACHE_INIT *)DBPORT_Calloc(sizeof(CACHE_INIT), 1);
	memcpy((*cache)->init, init, sizeof(CACHE_INIT));

	(*cache)->cache_data = (XCHAR *)DBPORT_Calloc(init->rec_len, init->num_recs);
	(*cache)->entries	 = (CACHE_ENTRY *)DBPORT_Calloc(sizeof(CACHE_ENTRY), init->num_recs);

	/*  initialize the least-recent-use (LRU) double-linked-list. This list
		is also used as a free list. To begin with, just link all the free
		entries to each other in order. CACHE_EOL (End Of List) is assigned as
		the index at both ends of the list.
	*/

	for (i=0; i<init->num_recs; i++) {
		(*cache)->entries[i].prev = (i==0) ? CACHE_EOL : i-1;
		(*cache)->entries[i].next = (i==(init->num_recs-1)) ? CACHE_EOL : i+1;
	}

	/*	maintain a pointer(index) to the start and end of the LRU list */

	(*cache)->least_recent = 0;
	(*cache)->most_recent  = init->num_recs - 1;
	(*cache)->num_clean = init->num_recs;

	return (status);
}

XSTATUS CACHE_ReplaceSwapCB(CACHE **cache, CACHE_SWAPOUTCALLBACK cb)
{
	
	XSTATUS status = X_OK;

	(*cache)->init->callback = cb;

	return status;
}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL

XSTATUS CACHE_Term(CACHE		*cache)
{
	XSTATUS status = X_OK;

    if (cache != XNULL)

    {

        if (cache->init != XNULL)
		{
            DBPORT_Free(cache->init);
      
        }
        if (cache->cache_data != XNULL)
		{
           DBPORT_Free(cache->cache_data); 
	
       	}

        if (cache->entries != XNULL)
		{
	           
           DBPORT_Free(cache->entries);
       	}
          
    }

	return (status);
}
#else
XSTATUS CACHE_Term(void)
{
	XSTATUS status = X_OK;

	return (status);
}
#endif

XSTATUS CACHE_GetInit(
	CACHE		*cache,
	CACHE_INIT	**init
)
{
	XDEBUG_DEFINE_FUNC(CACHE_GetInit)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (cache && init);
	*init = cache->init;

	return (status);
}

static XSTATUS CacheGetFirstCleanLru(CACHE *cache, XUSHORT *idx)
{
	XSTATUS status = X_OK;
	XBOOL dirty = XTRUE;
	*idx = cache->least_recent;
	
	while(dirty == XTRUE && (*idx) != CACHE_EOL)
	{
		CACHE_ENTRY	*entry;
		CacheGetDirty(cache, *idx, &dirty);
		
		if(dirty == XTRUE)
		{
			entry = cache->entries + *idx;
			*idx = entry->next;
		}
	}
	return status;
}

XSTATUS CACHE_Add(
	CACHE		*cache,
	CACHE_HANDLE	*handle,
	XBOOL			is_disk_spin_down
)
{
	XDEBUG_DEFINE_FUNC(CACHE_Add)

	XSTATUS status = X_OK;
	XUSHORT idx;

	XDEBUG_ASSERT (cache && handle);

	if(is_disk_spin_down == XFALSE)
	{
		idx = cache->least_recent;
	}
	else
	{
		status = CacheGetFirstCleanLru(cache, &idx);
	}

	if(status == X_OK){
		status = CacheAdd (cache, idx);
		if(idx != CACHE_EOL)
		{
			*handle = idx;
		}
		else
		{
			*handle = cache->least_recent;
		}
	}

	return (status);
}

XSTATUS CACHE_AddData(
	CACHE			*cache,
	CACHE_HANDLE	*handle,
	XCHAR			*data
)
{
	XDEBUG_DEFINE_FUNC(CACHE_AddData)

	XSTATUS status;

	XDEBUG_ASSERT (cache && handle && data);

	status = CACHE_Add(cache, handle, XFALSE);

	if (!status) {

		status = CACHE_CopyTo(
					cache,
					*handle,
					0,
					data,
					cache->init->rec_len);
	}

	return (status);
}

XSTATUS CACHE_GetPtr(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XCHAR		**data
)
{
	XDEBUG_DEFINE_FUNC(CACHE_GetPtr)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (cache && data);

	status = CacheGetPtr(cache, handle, data);

	return (status);
}

XSTATUS CACHE_Remove(
	CACHE *cache,
	CACHE_HANDLE handle
)
{
	return (CacheRemove (cache, handle));
}

XSTATUS CACHE_CopyTo(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XUSHORT		offset,
	XCHAR		*src,
	XUSHORT		len
)
{
	XDEBUG_DEFINE_FUNC(CACHE_CopyTo)

	XSTATUS		status = X_OK;
	XCHAR		*dest;

	XDEBUG_ASSERT(cache && src);
	XDEBUG_ASSERT((offset + len) <= cache->init->rec_len);

	status = CacheGetPtr(cache, handle, &dest);

	if (!status)
		memcpy (dest+offset, src, len);

	return (status);
}

XSTATUS CACHE_CopyFrom(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XUSHORT		offset,
	XCHAR		*dest,
	XUSHORT		len
)
{
	XDEBUG_DEFINE_FUNC(CACHE_CopyFrom)

	XSTATUS		status = X_OK;
	XCHAR		*src;

	XDEBUG_ASSERT(cache && dest);
	XDEBUG_ASSERT((offset + len) <= cache->init->rec_len);

	status = CacheGetPtr(cache, handle, &src);

	if (!status)
		memcpy (dest, src+offset, len);

	return (status);
}

XSTATUS CACHE_SetDirty(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XBOOL		 dirty
)
{
	XDEBUG_DEFINE_FUNC(CACHE_SetDirty)

	XDEBUG_ASSERT (cache);

	return (CacheSetDirty(cache, handle, dirty));
}

XSTATUS CACHE_GetDirty(
	CACHE		*cache,
	CACHE_HANDLE handle,
	XBOOL		 *dirty
)
{
	XDEBUG_DEFINE_FUNC(CACHE_GetDirty)

	XDEBUG_ASSERT (cache && dirty);

	return (CacheGetDirty(cache, handle, dirty));
}

XSTATUS CACHE_SetClientHandle(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	CLIENT_HANDLE	client_handle
)
{
	XDEBUG_DEFINE_FUNC(CACHE_SetClientHandle)

	XDEBUG_ASSERT (cache);

	return (CacheSetClientHandle(cache, handle, client_handle));
}

XSTATUS CACHE_GetClientHandle(
	CACHE			*cache,
	CACHE_HANDLE	handle,
	CLIENT_HANDLE	*client_handle
)
{
	XDEBUG_DEFINE_FUNC(CACHE_GetClientHandle)

	CACHE_HANDLE new_handle = handle;

	XDEBUG_ASSERT (cache && client_handle);

	if(handle == CACHE_EOL)
	{
		new_handle = cache->least_recent;
	}

	return (CacheGetClientHandle(cache, new_handle, client_handle));
}


#ifdef MODULE_DEBUG

static XSTATUS callback(
	CACHE			*cache,
	void			*user_data,
	CACHE_HANDLE	handle
)
{
	XSTATUS status = X_OK;
	XCHAR	*data;

	CACHE_GetPtr(cache, handle, &data);
	XDEBUG_LOW_REPORT_1("SWAPPED OUT: %s\n", data);
	return (status);
}

XSTATUS	CACHE_Test()
{

	CACHE_INIT init = {
			CACHE_FLAGS_LRU,	// CACHE_FLAGS		flags;
			callback,			// CACHE_SWAPOUTCALLBACK	callback;
			8,					// XUSHORT			rec_len;
			3,					// XUSHORT			num_recs;
			NULL				// void				*user_data;
	};

	CACHE		*cache;
	CACHE_HANDLE h[4];

	XDEBUG_LOW_REPORT_0("TESTING... Should SWAP out 4 in order\n");

	CACHE_Init(&cache, &init);
	CACHE_AddData(cache, h, "3rd ***");
	CACHE_AddData(cache, h+1, "2nd Out");
	CACHE_AddData(cache, h+2, "1st Out");			   // 3, 2, 1
	CACHE_CopyFrom(cache, *(h+1), 0, "", 0);	   // 3, 1, 2
	CACHE_CopyTo(cache, *(h), 4, "Out", 3);		   // 1, 2, 3
	CACHE_AddData(cache, h, "**ERR**");				   // 1 out
	CACHE_AddData(cache, h+1, "4*ERR**");			   // 2 out
	CACHE_AddData(cache, h+2, "**ERR**");			   // 3 out
	CACHE_CopyTo(cache, *(h+1), 1, "th Out", 6);
	CACHE_CopyFrom(cache, *(h), 0, "", 0);
	CACHE_CopyFrom(cache, *(h+2), 0, "", 0);
	CACHE_AddData(cache, h+2, "4*ERR**");

	return (X_OK);
}

int main(int argc, char **argv)
{

XSTATUS FIFO_Test();
XSTATUS TRANS_Test();
XSTATUS CACHE_Test();
XSTATUS DB_Test();
XSTATUS INDEX_Test();
XSTATUS DBMGR_Test();

	DBMGR_Test();
	//TRANS_Test();
	//FIFO_Test();
	//CACHE_Test();
	//DB_Test();
	//INDEX_Test();

	return (0);
}

#endif

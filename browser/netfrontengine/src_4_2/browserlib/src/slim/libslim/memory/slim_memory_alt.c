/*
	slim_memory_alt.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/basis/memory_a.h>

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
#define	SLIM_ALT_ALLOC(size)	slimMemoryAltMallocPeer((size))
#define SLIM_ALT_FREE(p)		slimMemoryAltFreePeer((p))
#define SLIM_ALT_REALLOC(p, size)	slimMemoryAltReallocPeer((p),(size))
#define SLIM_ALT_NULL	slim_nil
#else
#include <stdlib.h>
#define	SLIM_ALT_ALLOC(size)	malloc((size))
#define SLIM_ALT_FREE(p)		free((p))
#define SLIM_ALT_REALLOC(p, size)	realloc((p),(size))
#define SLIM_ALT_NULL	NULL
#endif

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
/* external variables defined in wv_peer_memory_alt.c */
extern slim_int gMemAltCurrentlyUsed;
extern slim_int gMemAltCurrentlyReq;
extern slim_int gMemAltOrigBlockSize;
#ifdef _DEBUG
extern slim_int gMemAltFreeBlockSize;
#endif

#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
slim_int gMemAlt_MemAllocatedType = 0;

extern slim_int gMemAlt_JSMemAllocated;
extern slim_int gMemAlt_HTMLMemAllocated;
extern slim_int gMemAlt_CSSMemAllocated;
extern slim_int gMemAlt_IMGMemAllocated;
extern slim_int gMemAlt_MISCMemAllocated;

extern slim_int gMemAlt_JSMemAllocCount;
extern slim_int gMemAlt_HTMLMemAllocCount;
extern slim_int gMemAlt_CSSMemAllocCount;
extern slim_int gMemAlt_IMGMemAllocCount;
extern slim_int gMemAlt_MISCMemAllocCount;

extern slim_int gMemAlt_JSMemAllocMax;
extern slim_int gMemAlt_HTMLMemAllocMax;
extern slim_int gMemAlt_CSSMemAllocMax;
extern slim_int gMemAlt_IMGMemAllocMax;
extern slim_int gMemAlt_MISCMemAllocMax;
#endif /*STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE*/
#endif /*STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER*/

/* mutex */
#ifdef SLIM_CONFIG_MULTITHREAD
SLIM_API void
slim_alt_memory_set_mutex(slim_opaque in_mutex)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryMutex) = in_mutex;
}
#endif /* SLIM_CONFIG_MULTITHREAD */

/* macro */

#define SLIM_MEMORY_TALTMEMBLOCK_SIZE		(SLIM_ROUNDUP_P2(sizeof(TAltMemBlock), SLIM_CONFIG_CC_STRUCTALIGN))

#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE

#define debug_alloc_peer(size)		(SLIM_ALT_ALLOC(size))
#define debug_free_peer(p)			(SLIM_ALT_FREE(p))
#define debug_realloc_peer(p, size)	(SLIM_ALT_REALLOC((p),(size)))

static void*
slim_malloc_peer(slim_int in_size)
{
	void *p;
	p = debug_alloc_peer(in_size);
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc))(
			SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY, slim_nil, p, in_size, 0, 0);
	return p;
}

static void
slim_free_peer(void* in_memory)
{
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc))(SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY, slim_nil, in_memory, 0, 0, 0);
	debug_free_peer(in_memory);
}
static void*
slim_realloc_peer(void* in_memory, slim_int in_size)
{
	void *p;
	p =  debug_realloc_peer(in_memory, in_size);
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc))(
			SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY, in_memory, p, in_size, in_size, 0);
	}
	return p;	
}

SLIM_API void
slim_alt_memory_debug_set_notify_proc(SLIM_MemoryAllocFreeDebugNotifyProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltMemoryAllocFreeDebugNotifyProc) = in_proc;
}


/*------- temporary ------- */



static slim_bool
delete_cell(TDebugCell **inout_head, void* p)
{
	TDebugCell *cur, *prev, *next;
	TDebugCell *head = *inout_head;
	
	if(slim_nil == head){
		return slim_false;
	}
	
	cur = head;
	prev = slim_nil;
	while(cur){
		if(cur->fPointer == p){
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_Total) -= cur->fSize;
			if(!prev){/* cur==head */
				next = cur->fNext;
				debug_free_peer(cur);
				*inout_head = next;
				return slim_true;
			}else{
				prev->fNext = cur->fNext;
				debug_free_peer(cur);
				return slim_true;/* unchange head */
			}
		}
		prev = cur;
		cur = cur->fNext;
	}
	return slim_false;
}

static slim_bool
add_new_node(TDebugCell **inout_head, void* p, slim_int in_size){
	TDebugCell *new_node;
	new_node = debug_alloc_peer(sizeof(TDebugCell));
	if(!new_node){
		return slim_false;
	}
	new_node->fPointer = p;
	new_node->fSize = in_size;
	new_node->fNext = *inout_head;
	*inout_head = new_node;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_Total) += in_size;
	return slim_true;
}


/* API */
void
slim_alt_memory_debug_get_free_size(slim_int *out_total, slim_int *dummy)
{
	*out_total = SLIM_RESOLVE_GLOBAL_VAR(gSlim_Total);
}

void
slim_alt_memory_debug_notify(
							 slim_int in_code, void *in_addr1, void *in_addr2, slim_int in_sz1, slim_int in_sz2, slim_word in_from)
{
	slim_bool is_success;
	switch(in_code){
	case SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY:
		if(!in_addr2){
			SLIM_MEM_DP(("alloc failure"));
			break;
		}
		is_success = add_new_node(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_Head), in_addr2, in_sz1);
		if(!is_success){
			SLIM_MEM_DP(("can't alloc debug cell, size=%d addr=%x", in_sz1, in_addr1));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY:
		is_success = delete_cell(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_Head), in_addr2);
		if(!is_success){
			SLIM_MEM_DP(("can't delete debug cell, %x", in_addr2));
		}
		break;
	case SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY:
		if(!in_addr2){
			SLIM_MEM_DP(("realloc failure"));
			break;
		}
		is_success = delete_cell(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_Head), in_addr1);
		if(!is_success){
			SLIM_MEM_DP(("can't delete debug cell, %x", in_addr1));			
		}
		is_success = add_new_node(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_Head), in_addr2, in_sz1);
		if(!is_success){
			SLIM_MEM_DP(("can't alloc debug cell, size=%d addr=%x", in_sz1, in_addr2));
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

#else

#define slim_malloc_peer(size)		(SLIM_ALT_ALLOC(size))
#define slim_free_peer(p)			(SLIM_ALT_FREE(p))
#define slim_realloc_peer(p, size)	(SLIM_ALT_REALLOC((p),(size)))
#endif

SLIM_API slim_bool
slim_alt_memory_initialize(void *in_ptr, slim_int in_len)
{
	SLIM_ASSERT(in_ptr == slim_nil && in_len == 0);
	slim_memset(&SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable), 0, sizeof(TCallbackTable) * SLIM_ALT_MEMORY_MAX_NEW_HANDLERS);
#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
	slim_memory_debug_set_notify_proc(slim_alt_memory_debug_notify);
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_Total) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_Head) = slim_nil;
#endif
#ifdef SLIM_CONFIG_USE_FLAT_VHANDLEPTR
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable) = slim_nil;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount) = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCountMax) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrFailCount) = 0;
#endif
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_init(in_len);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
	return slim_true;
}

SLIM_API void
slim_alt_memory_finalize(void)
{
#ifdef SLIM_CONFIG_USE_FLAT_VHANDLEPTR
	SLIM_ASSERT(SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount) == 0);
#ifdef STB_PATCHES_110
	/* all releases should finally go through slim_alt_memory_free_block so as we can count the allocated memory */
	slim_alt_memory_free_block(SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable));
#else
	slim_free_peer(SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable));
#endif
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable) = slim_nil;
#endif	
}

/* type */

struct TAltMemBlock_ {
	slim_int fSize;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
	slim_int fMemType;
#endif
};
typedef struct TAltMemBlock_ TAltMemBlock;

/* function */
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE

static void slim_alt_memory_add_allocated_ptr ( TAltMemBlock *in_ptr )
{
	if (!(gMemAlt_MemAllocatedType & MEMALT_ALLOCATED_MARKER))
		return;

	in_ptr->fMemType = gMemAlt_MemAllocatedType;
	switch (in_ptr->fMemType)
	{
		case eJSMemory:
			gMemAlt_JSMemAllocated	+= (in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
			if (gMemAlt_JSMemAllocated > gMemAlt_JSMemAllocMax)
				gMemAlt_JSMemAllocMax = gMemAlt_JSMemAllocated;
			gMemAlt_JSMemAllocCount++;
			break;
		case eHTMLMemory:
			gMemAlt_HTMLMemAllocated	+= (in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
			if (gMemAlt_HTMLMemAllocated > gMemAlt_HTMLMemAllocMax)
				gMemAlt_HTMLMemAllocMax = gMemAlt_HTMLMemAllocated;
			gMemAlt_HTMLMemAllocCount++;
			break;
		case eCSSMemory:
			gMemAlt_CSSMemAllocated	+= (in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
			if (gMemAlt_CSSMemAllocated > gMemAlt_CSSMemAllocMax)
				gMemAlt_CSSMemAllocMax = gMemAlt_CSSMemAllocated;
			gMemAlt_CSSMemAllocCount++;
			break;
		case eIMGMemory:
			gMemAlt_IMGMemAllocated	+= (in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
			if (gMemAlt_IMGMemAllocated > gMemAlt_IMGMemAllocMax)
				gMemAlt_IMGMemAllocMax = gMemAlt_IMGMemAllocated;
			gMemAlt_IMGMemAllocCount++;
			break;
		case eMISCMemory:
			gMemAlt_MISCMemAllocated	+= (in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
			if (gMemAlt_MISCMemAllocated > gMemAlt_MISCMemAllocMax)
				gMemAlt_MISCMemAllocMax = gMemAlt_MISCMemAllocated;
			gMemAlt_MISCMemAllocCount++;
			break;
		default:
			break;
	}
}

static void slim_alt_memory_update_allocated_ptr ( TAltMemBlock *in_ptr, slim_int old_size )
{
	if (!(in_ptr->fMemType & MEMALT_ALLOCATED_MARKER))
		return;

	switch (in_ptr->fMemType)
	{
		case eJSMemory:
			gMemAlt_JSMemAllocated	-= old_size;
			gMemAlt_JSMemAllocated	+= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			if (gMemAlt_JSMemAllocated > gMemAlt_JSMemAllocMax)
				gMemAlt_JSMemAllocMax = gMemAlt_JSMemAllocated;
			break;
		case eHTMLMemory:
			gMemAlt_HTMLMemAllocated	-= old_size;
			gMemAlt_HTMLMemAllocated	+= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			if (gMemAlt_HTMLMemAllocated > gMemAlt_HTMLMemAllocMax)
				gMemAlt_HTMLMemAllocMax = gMemAlt_HTMLMemAllocated;
			break;
		case eCSSMemory:
			gMemAlt_CSSMemAllocated	-= old_size;
			gMemAlt_CSSMemAllocated	+= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			if (gMemAlt_CSSMemAllocated > gMemAlt_CSSMemAllocMax)
				gMemAlt_CSSMemAllocMax = gMemAlt_CSSMemAllocated;
			break;
		case eIMGMemory:
			gMemAlt_IMGMemAllocated	-= old_size;
			gMemAlt_IMGMemAllocated	+= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			if (gMemAlt_IMGMemAllocated > gMemAlt_IMGMemAllocMax)
				gMemAlt_IMGMemAllocMax = gMemAlt_IMGMemAllocated;
			break;
		case eMISCMemory:
			gMemAlt_MISCMemAllocated	-= old_size;
			gMemAlt_MISCMemAllocated	+= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			if (gMemAlt_MISCMemAllocated > gMemAlt_MISCMemAllocMax)
				gMemAlt_MISCMemAllocMax = gMemAlt_MISCMemAllocated;
			break;
		default:
			break;
	}
}

static void slim_alt_memory_remove_allocated_ptr ( TAltMemBlock *in_ptr )
{
	if (!(in_ptr->fMemType & MEMALT_ALLOCATED_MARKER))
		return;
	
	switch (in_ptr->fMemType)
	{
		case eJSMemory:
			gMemAlt_JSMemAllocated -= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			gMemAlt_JSMemAllocCount--;
			break;
		case eHTMLMemory:
			gMemAlt_HTMLMemAllocated -= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			gMemAlt_HTMLMemAllocCount--;
			break;
		case eCSSMemory:
			gMemAlt_CSSMemAllocated -= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			gMemAlt_CSSMemAllocCount--;
			break;
		case eIMGMemory:
			gMemAlt_IMGMemAllocated -= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			gMemAlt_IMGMemAllocCount--;
			break;
		case eMISCMemory:
			gMemAlt_MISCMemAllocated -= in_ptr->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
			gMemAlt_MISCMemAllocCount--;
			break;
		default:
			break;
	}
	in_ptr->fMemType = 0;
}
#endif /*STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE*/

static slim_bool
slim_alt_memory_invoke_new_handler(slim_int in_size)
{
	slim_int i;
	for (i = 0; i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS; i++) {
		/* Ugh!: check task ID */
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc) {
			if ((*SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc)(
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fArg, 
				in_size)
			) {
				return slim_true;
			}
		}
	}
	return slim_false;
}

static void *
slim_alt_memory_alloc_block(slim_int in_bytes)
{
	slim_byte *p;
	TAltMemBlock *mp;

	if (in_bytes < 0) {
		return slim_nil;
	} else if (in_bytes == 0) {
		in_bytes = 1;
	}

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	gMemAltCurrentlyReq = in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#endif

 retry:
	if ((mp = slim_malloc_peer(in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE)) == SLIM_ALT_NULL) {
		if (slim_alt_memory_invoke_new_handler(in_bytes))
			goto retry;
		return slim_nil;
	}
	mp->fSize = in_bytes;

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	gMemAltCurrentlyUsed += gMemAltCurrentlyReq;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
	slim_alt_memory_add_allocated_ptr ( mp );
#endif
#endif

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_alloc(in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

	p = (slim_byte *)mp + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
	return p;
}

static void
slim_alt_memory_free_block(void *in_addr)
{
	TAltMemBlock *mp;

	/* free-ing nil poinetr has no effect */
	if (in_addr == slim_nil)
		return;
	mp = (TAltMemBlock *)((slim_byte *)in_addr - SLIM_MEMORY_TALTMEMBLOCK_SIZE);

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
#ifdef _DEBUG
	gMemAltFreeBlockSize = mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#endif
	gMemAltCurrentlyUsed -= mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
	slim_alt_memory_remove_allocated_ptr ( mp );
#endif
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_free(mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

	slim_free_peer(mp);
}

static void *
slim_alt_memory_realloc_block(void *in_addr, slim_int in_bytes)
{
	TAltMemBlock *mp; 
	
	/* special case */
	if (in_bytes < 0) {
		return slim_nil;
	} if (in_bytes == 0){
		slim_alt_memory_free_block(in_addr);
		return slim_alt_memory_alloc_block(0);
	}else if (in_addr == slim_nil){
		return slim_alt_memory_alloc_block(in_bytes);
	}

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_realloc_block();
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	mp = (TAltMemBlock *)((slim_byte *)in_addr - SLIM_MEMORY_TALTMEMBLOCK_SIZE);
	gMemAltOrigBlockSize = mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
	gMemAltCurrentlyReq = in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */

 retry:
	mp = (TAltMemBlock *)((slim_byte *)in_addr - SLIM_MEMORY_TALTMEMBLOCK_SIZE);
	if ((mp = slim_realloc_peer(mp, in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE)) == SLIM_ALT_NULL) {
		if (slim_alt_memory_invoke_new_handler(in_bytes))
			goto retry;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
		slim_consumption_memory_realloc(-1, in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

		return slim_nil;
	}
	mp->fSize = in_bytes;

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	gMemAltCurrentlyUsed += gMemAltCurrentlyReq - gMemAltOrigBlockSize;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
	slim_alt_memory_update_allocated_ptr(mp, gMemAltOrigBlockSize);
#endif
#endif

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	slim_consumption_memory_realloc(in_bytes + SLIM_MEMORY_TALTMEMBLOCK_SIZE, mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */
	
	return (slim_byte *)mp + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
}

static slim_int
slim_alt_memory_block_size(void *in_addr)
{
	return ((TAltMemBlock *)((slim_byte *)in_addr - SLIM_MEMORY_TALTMEMBLOCK_SIZE))->fSize;
}


/* API */

SLIM_API slim_bool
slim_alt_memory_set_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_alt_memory_set_new_handler);
	/* Ugh!: multi task support !!, n entries */
	
	for (i = 0; i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS; i++) {
		if (!SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc = in_callback;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fArg = in_arg;
			break;
		}
	}
	SLIM_ASSERT(i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS;
}

#ifdef MEMORY_CRISIS_STB_PATCHES
SLIM_API slim_bool
slim_alt_memory_append_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;
	
	SLIM_ENTER(slim_alt_memory_set_new_handler);
	/* Ugh!: multi task support !!, n entries */
	
	for (i = 0; i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS; i++) {
		if (!SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc = in_callback;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fArg = in_arg;
			break;
		}
	}
	SLIM_ASSERT(i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS;
}
#endif

SLIM_API slim_bool
slim_alt_memory_clear_new_handler(SLIM_MemoryNewHandlerProc in_callback, slim_opaque in_arg)
{
	slim_int i;

	SLIM_ENTER(slim_alt_memory_clear_new_handler);
	/* Ugh!: multi task support !!, n entries */

	for (i = 0; i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS; i++) {
		if ((SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc == in_callback) &&
			(SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fArg == in_arg)) {
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fProc = slim_nil;
			SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltCallbackTable)[i].fArg = slim_nil;
			break;
		}
	}
	SLIM_ASSERT(i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS);
	return i < SLIM_ALT_MEMORY_MAX_NEW_HANDLERS;
}

SLIM_API void *
slim_alt_memory_alloc(slim_int in_size)
{
	return slim_alt_memory_alloc_block(in_size);
}

SLIM_API void *
slim_alt_memory_zeroalloc(slim_int in_size)
{
	void *p;

	if ((p = slim_alt_memory_alloc_block(in_size)) == slim_nil)
		return slim_nil;
	slim_memset(p, 0, in_size);
	return p;
}

SLIM_API void
slim_alt_memory_free(void *in_memory)
{
	slim_alt_memory_free_block(in_memory);
}

SLIM_API void *
slim_alt_memory_realloc(void *in_memory, slim_int in_size)
{
	return slim_alt_memory_realloc_block(in_memory, in_size);
}

SLIM_API slim_int
slim_alt_handle_size(slim_handle in_handle)
{
	return slim_alt_memory_block_size(in_handle);
}

#ifdef SLIM_CONFIG_USE_FLAT_VHANDLEPTR
#ifndef SLIM_CONFIG_MAX_VHANDLE_NUM
#define SLIM_CONFIG_MAX_VHANDLE_NUM		4096
#endif

#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
static slim_bool
slim_alt_vhandle_debug_validate(void)
{
	void **table = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable);
	void **p = (void**)table[0];
	slim_int count = 0;

	while (p) {
		SLIM_ASSERT(p >= table && p < table + SLIM_CONFIG_MAX_VHANDLE_NUM);
		count++;
		p = (void**)*p;
	}
	return count + SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount) + 1 == SLIM_CONFIG_MAX_VHANDLE_NUM;
}

void
slim_alt_vhandle_debug_get_stat(slim_int *out_count, slim_int *out_max, slim_int *out_fail)
{
	if (out_count) *out_count = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount);
	if (out_max) *out_max = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCountMax);
	if (out_fail) *out_fail = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrFailCount);
}
#else
#define slim_alt_vhandle_debug_validate() (slim_true)
#endif

static void **
slim_alt_vhandle_alloc_ptr(void)
{
	void **table = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable);
	void **ret;
		
	if (table == slim_nil)
	{
		slim_int i;
#ifdef STB_PATCHES_110
		/* all allocations should finally go through slim_alt_memory_alloc_block so as we can count the allocated memory */
		table = slim_alt_memory_alloc_block(sizeof (void *) * SLIM_CONFIG_MAX_VHANDLE_NUM);
#else
		table = slim_malloc_peer(sizeof (void *) * SLIM_CONFIG_MAX_VHANDLE_NUM);
#endif
		if (table == SLIM_ALT_NULL) return slim_nil;

		for (i = 0; i < SLIM_CONFIG_MAX_VHANDLE_NUM - 1; i++) {
			table[i] = &table[i + 1];
		}
		table[i] = slim_nil;
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable) = table;
	}

	SLIM_ASSERT(slim_alt_vhandle_debug_validate());

	ret = (void**)table[0];
	if (ret == slim_nil) {
#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrFailCount)++;
#endif
		SLIM_MEM_DP(("slim_alt_vhandle_alloc_ptr: pointers exhausted"));
		return slim_nil;
	}
	table[0] = *ret;

	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount)++;
#ifdef SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCountMax) = SLIM_MAX(SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount), SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCountMax));
#endif

	return ret;
}
static void
slim_alt_vhandle_free_ptr(void **in_memory)
{
	void **table = SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrTable);

	SLIM_ASSERT(slim_alt_vhandle_debug_validate());

	if (--SLIM_RESOLVE_GLOBAL_VAR(gSlim_AltVHandlePtrCount) > 0) {
		*in_memory = table[0];
		table[0] = in_memory;
	} else {
		SLIM_ASSERT(slim_false);
	}
}
#else
static void **
slim_alt_vhandle_alloc_ptr(void)
{
#ifdef STB_PATCHES_110
	/* all allocations should finally go through slim_alt_memory_alloc_block so as we can count the allocated memory */
	void **p = slim_alt_memory_alloc_block(sizeof (void **));
#else
	void **p = slim_malloc_peer(sizeof (void **));
#endif
	return p != SLIM_ALT_NULL ? p : slim_nil;
}

#ifdef STB_PATCHES_110
	/* all releases should finally go through slim_alt_memory_free_block so as we can count the allocated memory */
	#define slim_alt_vhandle_free_ptr(p) (slim_alt_memory_free_block(p))
#else
#define slim_alt_vhandle_free_ptr(p) (slim_free_peer(p))
#endif

#endif

SLIM_API slim_vhandle
slim_alt_vhandle_alloc(slim_int in_size)
{
	void **h, *p;


#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
	SLIM_MEM_DP(("%d Trying to allocate : %d ",slimGetTickCountPeer(), in_size));
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/


 retry:
	if ((p = slim_alt_memory_alloc_block(in_size)) == slim_nil)
		return slim_nil;
	if ((h = slim_alt_vhandle_alloc_ptr()) == slim_nil) {
		slim_alt_memory_free_block(p);
		if (slim_alt_memory_invoke_new_handler(in_size))
			goto retry;
		return slim_nil;
	}
	*h = p;


#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
	SLIM_MEM_DP(("%d Allocated : %d in : %#X", slimGetTickCountPeer(),in_size, h));
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/

	return (slim_vhandle)h;
}


SLIM_API slim_vhandle
slim_alt_vhandle_zeroalloc(slim_int in_size)
{
	void **h, *p;
#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
	SLIM_MEM_DP(("%d Trying to zeroallocate : %d ",slimGetTickCountPeer(), in_size));
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/
 retry:
	if ((p = slim_alt_memory_alloc_block(in_size)) == slim_nil)
		return slim_nil;
	if ((h = slim_alt_vhandle_alloc_ptr()) == slim_nil) {
		slim_alt_memory_free_block(p);
		if (slim_alt_memory_invoke_new_handler(in_size))
			goto retry;
		return slim_nil;
	}
	slim_memset(p, 0, in_size);
	*h = p;
#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
	SLIM_MEM_DP(("%d ZeroAllocated : %d in : %#X", slimGetTickCountPeer(),in_size, h));
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/
	return (slim_vhandle)h;
}

SLIM_API void
slim_alt_vhandle_free(slim_vhandle in_vhandle)
{
	void **h;

	h = (void **)in_vhandle;
	slim_alt_memory_free_block(*h);
	slim_alt_vhandle_free_ptr(h);
#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
	SLIM_MEM_DP(("%d freeing memory : %#X", slimGetTickCountPeer(), h));
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/
}

SLIM_API slim_bool
slim_alt_vhandle_realloc(slim_vhandle in_vhandle, slim_int in_size)
{
	void **h, *p;

	h = (void **)in_vhandle;

	if ((p = slim_alt_memory_realloc_block(*h, in_size)) == slim_nil)
		return slim_false;
	else {
		*h = p;
		return slim_true;
	}
}

SLIM_API slim_int
slim_alt_vhandle_size(slim_vhandle in_vhandle)
{
	return slim_alt_memory_block_size(*(void **)in_vhandle);
}

slim_handle
slim_alt_handle_valloc(slim_int in_size)
{
	return (slim_handle)slim_alt_memory_alloc(in_size);
}

slim_handle
slim_alt_handle_vzeroalloc(slim_int in_size)
{
	void *h;
	if ((h = slim_alt_memory_alloc(in_size)) == slim_nil)
		return slim_nil;
	slim_memset(h, 0, in_size);
	return (slim_handle)h;
}

void
slim_alt_handle_vfree(slim_handle in_handle)
{
	slim_alt_memory_free(in_handle);
}


/**
 *	consumption memory
**/

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG

TConsumptionMemory _gSlim_ConsumptionMemory;
TConsumptionMemoryTypes _gSlim_ConsumptionMemoryTypes;

slim_int _gSlim_ConsumptionMemoryReallocBlock = slim_false;
slim_int _gSlim_ConsumptionMemoryType = SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
slim_int _gSlim_ConsumptionMemoryPrevAllocatedMemory = 0;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

void slim_consumption_memory_init(slim_int in_len)
{
	slim_memset(&_gSlim_ConsumptionMemory, 0, sizeof(TConsumptionMemory));
	slim_memset(&_gSlim_ConsumptionMemoryTypes, 0, sizeof(TConsumptionMemoryTypes));

	_gSlim_ConsumptionMemoryReallocBlock = slim_false;
	_gSlim_ConsumptionMemoryType = SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED;
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	_gSlim_ConsumptionMemoryPrevAllocatedMemory = 0;
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	if (in_len > 0) {
		_gSlim_ConsumptionMemory.declaredMemory = in_len;
	} else {
		_gSlim_ConsumptionMemory.declaredMemory = -1;
	}
}

void slim_consumption_memory_alloc(slim_int in_size)
{
	if (_gSlim_ConsumptionMemoryReallocBlock == slim_true) {
		return;
	}
	
	_gSlim_ConsumptionMemory.allAllocCounter++;
	if (in_size <= 0) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory += in_size;
	_gSlim_ConsumptionMemory.allocatedCounter++;
}

void slim_consumption_memory_free(slim_int in_size)
{
	if (_gSlim_ConsumptionMemoryReallocBlock == slim_true) {
		return;
	}

	_gSlim_ConsumptionMemory.allFreeCounter++;
	if (in_size <= 0) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory -= in_size;
	_gSlim_ConsumptionMemory.allocatedCounter--;
}

void slim_consumption_memory_realloc(slim_int in_newSize, slim_int in_oldSize)
{
	_gSlim_ConsumptionMemoryReallocBlock = slim_false;
	_gSlim_ConsumptionMemory.allReallocCounter++;
	if ((in_newSize <= 0) || (in_oldSize <= 0)) {
		_gSlim_ConsumptionMemory.errorCounter++;
		return;
	}
	_gSlim_ConsumptionMemory.allocatedMemory += in_newSize - in_oldSize;
}

void slim_consumption_memory_realloc_block()
{
	_gSlim_ConsumptionMemoryReallocBlock = slim_true;
}

void slim_get_consumption_memory(TConsumptionMemory *out_consumptionMemory)
{
#ifdef SLIM_CONFIG_MOD_MEMORY
	slim_int total_bytes =  -1;
	slim_int longest_blocks = -1;

	slim_tank_memory_get_free_size(&total_bytes, &longest_blocks);
	
	_gSlim_ConsumptionMemory.tankTotalFreeWithoutHeaders = total_bytes;
	_gSlim_ConsumptionMemory.tankLongestBlocks = longest_blocks;
#else
	_gSlim_ConsumptionMemory.tankTotalFreeWithoutHeaders = -1;
	_gSlim_ConsumptionMemory.tankLongestBlocks = -1;
#endif /* SLIM_CONFIG_MOD_MEMORY */
	if (_gSlim_ConsumptionMemory.declaredMemory > 0) {
		_gSlim_ConsumptionMemory.totalFree = _gSlim_ConsumptionMemory.declaredMemory - _gSlim_ConsumptionMemory.allocatedMemory;
	} else {
		_gSlim_ConsumptionMemory.totalFree = -1;
	}
	slim_memcpy(out_consumptionMemory, &_gSlim_ConsumptionMemory, sizeof(TConsumptionMemory));
}

void slim_get_consumption_memory_types(TConsumptionMemoryTypes *out_consumptionMemorytypes)
{
	slim_memcpy(out_consumptionMemorytypes, &_gSlim_ConsumptionMemoryTypes, sizeof(TConsumptionMemoryTypes));
}

void slim_display_consumption_memory(void)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);

	SLIM_MEM_DP(("\n\n\n   --- === #### DISPLAY MEMORY CONSUMPTION ### === ---"));
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= ========="));
	SLIM_MEM_DP(("Declared Memory = %d", consumptionMemory.declaredMemory));
	SLIM_MEM_DP(("Allocated Memory = %d", consumptionMemory.allocatedMemory));
	SLIM_MEM_DP(("Allocated Counter = %d", consumptionMemory.allocatedCounter));
	SLIM_MEM_DP(("All Alloc Counter = %d", consumptionMemory.allAllocCounter));
	SLIM_MEM_DP(("All Free Counter = %d", consumptionMemory.allFreeCounter));
	SLIM_MEM_DP(("All Realloc Counter = %d", consumptionMemory.allReallocCounter));
	SLIM_MEM_DP(("Error Counter = %d", consumptionMemory.errorCounter));
	SLIM_MEM_DP(("Total Free = %d", consumptionMemory.totalFree));
#ifdef SLIM_CONFIG_MOD_MEMORY
	SLIM_MEM_DP(("--------- --------- --------- --------- --------- --------- --------- ---------"));
	SLIM_MEM_DP(("TANK Total Free Without Headers = %d", consumptionMemory.tankTotalFreeWithoutHeaders));
	SLIM_MEM_DP(("TANK Longest Block = %d", consumptionMemory.tankLongestBlocks));
#endif /* SLIM_CONFIG_MOD_MEMORY */
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= =========\n"));
}


#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
slim_int slim_consumption_memory_type(slim_int type)
{
	slim_int balance = _gSlim_ConsumptionMemory.allocatedMemory - _gSlim_ConsumptionMemoryPrevAllocatedMemory;
	slim_int test = 0;

	
	if (type > 0) {
		_gSlim_ConsumptionMemoryPrevAllocatedMemory = _gSlim_ConsumptionMemory.allocatedMemory;
	} else switch(_gSlim_ConsumptionMemoryType) {
		case SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP:
			_gSlim_ConsumptionMemoryTypes.pixmap += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_CONTENT:
			_gSlim_ConsumptionMemoryTypes.content += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE:
			_gSlim_ConsumptionMemoryTypes.jsEngine += balance;
			break;
		case SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE:
			_gSlim_ConsumptionMemoryTypes.layoutEngine += balance;
			break;
		default:
			break;
	} /* end of switch */

	_gSlim_ConsumptionMemoryType = type;
	return 0; /* ALWAYS MUST RETURN 0 !!! */
}
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

#endif

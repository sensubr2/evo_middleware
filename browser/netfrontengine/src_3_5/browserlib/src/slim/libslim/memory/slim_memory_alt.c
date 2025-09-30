/*
	slim_memory_alt.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/basis/memory_a.h>

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION

slim_int actualTask = 0;
static slim_int actualId = 0;
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_CONTENT
slim_int actualContentType = -1;
slim_int usedContentType = -1;
#endif

slim_int taskIdSave[maxTaskId]; 
slim_int taskIdValue[maxTaskId] = {0,1,2,3,4,5,6,7,8,9};
#endif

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
#ifdef DEBUG
extern slim_int gMemAltFreeBlockSize;
#endif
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

#define SLIM_MEM_DP SLIM_DP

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
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	slim_int fId;
#endif
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	slim_int fSize;
#endif
	//slim_int fTask;
};
typedef struct TAltMemBlock_ TAltMemBlock;

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
TDbgMemBlock DbgMemBlock[maxDbgMemBlock];
#endif

/* function */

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

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_CONTENT

void
slim_alt_memory_set_ContentType(slim_int contentType)
{
	actualContentType = contentType;
}

void
slim_alt_memory_use_ContentType()
{
	usedContentType = actualContentType;
}

void
slim_alt_memory_free_ContentType()
{
	usedContentType = -1;
}

#endif

slim_int
slim_alt_memory_enter_task(slim_int enterTask)
{
	taskIdSave[enterTask] = actualTask;
    actualTask = actualTask * maxTaskId + taskIdValue[enterTask]; 
	return taskIdSave[enterTask];
}

slim_int
slim_alt_memory_leave_task(slim_int enterTask)
{
	if (actualTask == 0)
		return -1;
	if (actualTask % maxTaskId != taskIdValue[enterTask])
		return -1;

    actualTask = actualTask / maxTaskId; 
	taskIdSave[enterTask] = actualTask;
	return taskIdSave[enterTask];
}

slim_int
slim_alt_memory_get_first_leak_index()
{
	slim_int index = 0;
	do 
	{
		if (DbgMemBlock[index].fAddress != slim_nil)
			return index;
	}
	while (++index < maxDbgMemBlock); 
	return -1;
}

slim_int
slim_alt_memory_get_next_leak_index(slim_int index)
{
	while (++index < maxDbgMemBlock)
	{
		if (DbgMemBlock[index].fAddress != slim_nil)
			return index;
	}
	return -1;
}


slim_int
slim_alt_memory_get_leak_info(slim_int index, slim_int* taskId, slim_int* length, slim_char** memptr)
{
	if (DbgMemBlock[index].fAddress == slim_nil)
	{
		return -1;
	}


*memptr = DbgMemBlock[index].fAddress + SLIM_MEMORY_TALTMEMBLOCK_SIZE; 

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	*length = ((TAltMemBlock*) DbgMemBlock[index].fAddress)->fSize;
#else	
	*length = 0;
#endif
	*taskId = DbgMemBlock[index].fTask;

	if (((TAltMemBlock*) DbgMemBlock[index].fAddress)->fId != index)
	{

		// TAltMemBlock* currentDbgMemBlock = (TAltMemBlock*) DbgMemBlock[index].fAddress;
		*length = -1;
		return 0;
	}

	return 0;
}

slim_int
slim_alt_memory_heapCheck()
{
	slim_int leakCounter = 0;
	slim_int actualId = 0;
	TDbgMemBlock* currentDbgMemBlock;
	do 
	{
		if (DbgMemBlock[actualId].fAddress != slim_nil)
		{
			leakCounter++;
			currentDbgMemBlock = &DbgMemBlock[actualId];
			//if (currentDbgMemBlock->fTask > 1)
			//	currentDbgMemBlock->fTask = currentDbgMemBlock->fTask;
			SLIM_ASSERT(slim_true);
		}

	}
	while (++actualId < maxDbgMemBlock); 

	return leakCounter;
}

slim_int
slim_alt_memory_heapCheckByTask(slim_int taskId)
{
	slim_int leakCounter = 0;
	slim_int actualId = 0;
	TDbgMemBlock* currentDbgMemBlock;
	do 
	{
		if ((DbgMemBlock[actualId].fTask % maxTaskId) == taskId)
		{
			if (DbgMemBlock[actualId].fAddress != slim_nil)
			{
				leakCounter++;
				currentDbgMemBlock = &DbgMemBlock[actualId];
				//if (currentDbgMemBlock->fTask > 1)
				//	currentDbgMemBlock->fTask = currentDbgMemBlock->fTask;
				SLIM_ASSERT(slim_true);
			}
		}

	}
	while (++actualId < maxDbgMemBlock); 

	return leakCounter;
}
#endif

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

	//if (actualTask != 1) 
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	{
		slim_int loopCount = 0;

		if (!actualId)
			slim_memset(&DbgMemBlock, 0, sizeof(DbgMemBlock));

		if (actualId < maxDbgMemBlock)
			actualId++;
		else 
			actualId = 1;

		while (DbgMemBlock[actualId].fAddress != slim_nil)
		{
			//TAltMemBlock* currentDbgMemBlock = (TAltMemBlock*) DbgMemBlock[actualId].fAddress;
			//if (currentDbgMemBlock->fId < 0) 
			//	break;

			actualId++;
			if (actualId >= maxDbgMemBlock)
				actualId = 1;
			if (loopCount++ >= maxDbgMemBlock)
				break;
		}

		p = (slim_byte*) &DbgMemBlock[actualId];
		//DbgMemBlock[actualId].fSize = in_bytes;
		DbgMemBlock[actualId].fTask = actualTask;
		DbgMemBlock[actualId].fAddress = (slim_char*) mp;
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_CONTENT
		if (usedContentType >= 0)
			DbgMemBlock[actualId].fContentType = usedContentType;
		else
			DbgMemBlock[actualId].fContentType = -1;
#endif
		mp->fId = actualId;
	}
#endif


#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	gMemAltCurrentlyUsed += gMemAltCurrentlyReq;
	mp->fSize = in_bytes;
#endif

	//SLIM_DP(("memory used after: %d", gMemAltCurrentlyUsed));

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

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	if ((mp->fId < maxDbgMemBlock) && (mp->fId >= 0))
	{
		if (DbgMemBlock[mp->fId].fAddress)
		{
			if (((TAltMemBlock*) DbgMemBlock[mp->fId].fAddress)->fId == mp->fId)
				DbgMemBlock[mp->fId].fAddress = slim_nil;
		}
	}
#endif

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER

#ifdef DEBUG
	gMemAltFreeBlockSize = mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#endif
	gMemAltCurrentlyUsed -= mp->fSize + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */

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
		return slim_nil;
	}
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	mp->fSize = in_bytes;
#endif
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	DbgMemBlock[mp->fId].fAddress = (slim_char*) mp;
#endif
	//if (mp->fId >= 0)
	//	DbgMemBlock[mp->fId].fSize = in_bytes;

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	gMemAltCurrentlyUsed += gMemAltCurrentlyReq - gMemAltOrigBlockSize;
#endif

	return (slim_byte *)mp + SLIM_MEMORY_TALTMEMBLOCK_SIZE;
}

static slim_int
slim_alt_memory_block_size(void *in_addr)
{
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
	return ((TAltMemBlock *)((slim_byte *)in_addr - SLIM_MEMORY_TALTMEMBLOCK_SIZE))->fSize;
#else
	return 0;
#endif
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
	return (slim_vhandle)h;
}


SLIM_API slim_vhandle
slim_alt_vhandle_zeroalloc(slim_int in_size)
{
	void **h, *p;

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
	return (slim_vhandle)h;
}

SLIM_API void
slim_alt_vhandle_free(slim_vhandle in_vhandle)
{
	void **h;
	
	h = (void **)in_vhandle;
	slim_alt_memory_free_block(*h);
	slim_alt_vhandle_free_ptr(h);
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

#endif

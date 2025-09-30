/*
	slim_memory_tank_node_ptr.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

#ifdef SLIM_CONFIG_POINTER_MEMNODE

/* API */

#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
void
PtrMemNode_DebugSetNotifyProc(PtrMemNode_AllocFreeDebugNotifyProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc) = in_proc;
}
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */

slim_bool
TPtrMemNode_Initialize(TPtrMemNode *self)
{
	SLIM_ENTER(TPtrMemNode_Initialize);
	
	SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TPTRMEMNODE);
	self->fHandles = slim_memory_zeroalloc(sizeof(slim_handle)*SLIM_PTRMEMNODE_DEFAULT_HANDLES);
	if(!self->fHandles){
		return slim_false;
	}
	self->fPtrs = slim_memory_zeroalloc(sizeof(void*)*SLIM_PTRMEMNODE_DEFAULT_HANDLES);
	SLIM_FROM_POP();
	if (!self->fPtrs){
		slim_memory_free(self->fHandles);
		return slim_false;
	}
	self->fHandleSize = SLIM_PTRMEMNODE_DEFAULT_HANDLES;
	self->fUsedPages = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	self->fFrom = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	self->fID = SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeIDLast)++;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))(SLIM_PTRMEMNODE_DEBUGNOTIFY_INIT, self, 0, 0);
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */
	return slim_true;
}

void
TPtrMemNode_Finalize(TPtrMemNode *self)
{
	SLIM_ENTER(TPtrMemNode_Finalize);
	
	TPtrMemNode_FreeAll(self);
	slim_memory_free(self->fHandles);
	slim_memory_free(self->fPtrs);
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))(SLIM_PTRMEMNODE_DEBUGNOTIFY_FINALIZE, self, 0, 0);
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */
}

void *
TPtrMemNode_Lock(TPtrMemNode *self, slim_int in_offset, slim_handle *out_locked_handle)
{
	slim_byte *p;

	SLIM_ENTER(TPtrMemNode_Lock);
	if(out_locked_handle)
		*out_locked_handle = (slim_handle)0xcccc;/*for debug (EndVisit,etc). */
	p = TPtrMemNode_GetPagePtr(self, in_offset);
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))(SLIM_PTRMEMNODE_DEBUGNOTIFY_LOCK, self, in_offset, 1);
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}

void *
TPtrMemNode_Locate(TPtrMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TPtrMemNode_Locate);
	p = TPtrMemNode_GetPagePtr(self, in_offset);
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))(SLIM_PTRMEMNODE_DEBUGNOTIFY_LOCATE, self, in_offset, 1);
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}

#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
void *
TPtrMemNode_LocateX(TPtrMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TPtrMemNode_LocateX);
	p = TPtrMemNode_GetPagePtr(self, in_offset);
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */

void *
TPtrMemNode_ZeroAlloc(TPtrMemNode *self, slim_int in_offset)
{
	slim_handle h;
	void *p;
	slim_int n;
	void *new_addr;
	void *new_ptraddr;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

	SLIM_ENTER(TPtrMemNode_ZeroAlloc);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	if (n < self->fHandleSize) {
		h = self->fHandles[n];
		p = self->fPtrs[n];
	} else {
		/* extend handle array */
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TPTRMEMNODE);
		new_addr = slim_memory_realloc(self->fHandles, sizeof(slim_handle)*(n+SLIM_PTRMEMNODE_EXTENDED_HANDLES));
		SLIM_FROM_RESTORE(fromsave);
		if (new_addr == slim_nil)
			return slim_nil;
		self->fHandles = new_addr;
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TPTRMEMNODE);
		new_ptraddr = slim_memory_realloc(self->fPtrs, sizeof(void*)*(n+SLIM_PTRMEMNODE_EXTENDED_HANDLES));
		SLIM_FROM_RESTORE(fromsave);
		if (new_ptraddr == slim_nil)
			return slim_nil;
		self->fPtrs = new_ptraddr;
		slim_memset(self->fHandles + self->fHandleSize, 0, sizeof(void*)*(n+SLIM_PTRMEMNODE_EXTENDED_HANDLES-self->fHandleSize));
		slim_memset(self->fPtrs + self->fHandleSize, 0, sizeof(void*)*(n+SLIM_PTRMEMNODE_EXTENDED_HANDLES-self->fHandleSize));
		self->fHandleSize = n+SLIM_PTRMEMNODE_EXTENDED_HANDLES;
		p = h = slim_nil;
	}
	
	if (h == slim_nil) {
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TPTRMEMNODE);
		h = slim_handle_zeroalloc(SLIM_MEMORY_BSIZE);
		SLIM_FROM_RESTORE(fromsave);
		if (h) {
			self->fHandles[n] = h;
			p = self->fPtrs[n] = slim_handle_lock(h);
			self->fUsedPages++;
		}
	}
	return p;
}

void
TPtrMemNode_Free(TPtrMemNode *self, slim_int in_offset)
{
	slim_int n;

	SLIM_ENTER(TPtrMemNode_Free);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	SLIM_ASSERT(n < self->fHandleSize);
	SLIM_ASSERT(self->fHandles[n]);
	slim_handle_unlock(self->fHandles[n]);
	slim_handle_free(self->fHandles[n]);
	self->fHandles[n] = slim_nil;
	self->fPtrs[n] = slim_nil;
	self->fUsedPages--;
}

void
TPtrMemNode_FreeAll(TPtrMemNode *self)
{
	slim_int i;

	SLIM_ENTER(TPtrMemNode_FreeAll);
	
	for (i = 0; i < self->fHandleSize; i++) {
		if (self->fHandles[i]) {
			slim_handle_unlock(self->fHandles[i]);
			slim_handle_free(self->fHandles[i]);
			self->fHandles[i] = slim_nil;
			self->fPtrs[i] = slim_nil;
			self->fUsedPages--;
		}
	}
	SLIM_ASSERT(self->fUsedPages == 0);
#ifdef SLIM_CONFIG_PTRMEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_PtrMemNodeAllocFreeDebugNotifyProc))(SLIM_PTRMEMNODE_DEBUGNOTIFY_FREEALL, self, 0, 0);
#endif /* defined(SLIM_CONFIG_PTRMEMNODE_DEBUG) */
}

#endif /* defined(SLIM_CONFIG_POINTER_MEMNODE) */

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */

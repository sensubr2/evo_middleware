/*
	slim_memory_node.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_MEMORY_STANDARD

/* API */

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
void
StdMemNode_DebugSetNotifyProc(StdMemNode_AllocFreeDebugNotifyProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc) = in_proc;
}
#endif

slim_bool
TStdMemNode_Initialize(TStdMemNode *self)
{
	SLIM_ENTER(TStdMemNode_Initialize);
	
	SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
	self->fHandles = slim_std_memory_zeroalloc(sizeof(slim_handle)*SLIM_MEMNODE_DEFAULT_HANDLES);
	SLIM_FROM_POP();
	if (!self->fHandles)
		return slim_false;
	self->fHandleSize = SLIM_MEMNODE_DEFAULT_HANDLES;
	self->fUsedPages = 0;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	self->fFrom = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
#endif
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	self->fID = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemNodeIDLast)++;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_INIT, self, 0, 0);
#endif
	return slim_true;
}

void
TStdMemNode_Finalize(TStdMemNode *self)
{
	SLIM_ENTER(TStdMemNode_Finalize);
	
	TStdMemNode_FreeAll(self);
	slim_std_memory_free(self->fHandles);
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_FINALIZE, self, 0, 0);
#endif
}

void *
TStdMemNode_Lock(TStdMemNode *self, slim_int in_offset, slim_handle *out_locked_handle)
{
	slim_handle h;
	slim_byte *p;

	SLIM_ENTER(TStdMemNode_Lock);
	
	h = TStdMemNode_GetPageHandle(self, in_offset);
	p = slim_std_handle_lock(h);
	if (out_locked_handle)
		*out_locked_handle = h;
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_LOCK, self, in_offset, 1);
#endif
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}

void *
TStdMemNode_Locate(TStdMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TStdMemNode_Locate);
	
	p = slim_std_handle_locate(TStdMemNode_GetPageHandle(self, in_offset));
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_LOCATE, self, in_offset, 1);
#endif
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
void *
TStdMemNode_LocateX(TStdMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TStdMemNode_LocateX);
	
	p = slim_std_handle_locate(TStdMemNode_GetPageHandle(self, in_offset));
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}
#endif

slim_handle
TStdMemNode_ZeroAlloc(TStdMemNode *self, slim_int in_offset)
{
	slim_handle h;
	slim_int n;
	void *new_addr;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif

	SLIM_ENTER(TStdMemNode_ZeroAlloc);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	if (n < self->fHandleSize) {
		h = self->fHandles[n];
	} else {
		/* extend handle array */
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
		new_addr = slim_std_memory_realloc(self->fHandles, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES));
		SLIM_FROM_RESTORE(fromsave);
		if (new_addr == slim_nil)
			return slim_nil;
		self->fHandles = new_addr;
		slim_memset(self->fHandles + self->fHandleSize, 0, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES-self->fHandleSize));
		self->fHandleSize = n+SLIM_MEMNODE_EXTENDED_HANDLES;
		h = slim_nil;
	}
	
	if (h == slim_nil) {
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
		h = slim_std_handle_zeroalloc(SLIM_MEMORY_BSIZE);
		SLIM_FROM_RESTORE(fromsave);
		if (h) {
			self->fHandles[n] = h;
			self->fUsedPages++;
		}
	}
	return h;
}

void
TStdMemNode_Free(TStdMemNode *self, slim_int in_offset)
{
	slim_int n;

	SLIM_ENTER(TStdMemNode_Free);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	SLIM_ASSERT(n < self->fHandleSize);
	SLIM_ASSERT(self->fHandles[n]);
	slim_std_handle_free(self->fHandles[n]);
	self->fHandles[n] = slim_nil;
	self->fUsedPages--;
}

void
TStdMemNode_FreeAll(TStdMemNode *self)
{
	slim_int i;

	SLIM_ENTER(TStdMemNode_FreeAll);
	
	for (i = 0; i < self->fHandleSize; i++) {
		if (self->fHandles[i]) {
			slim_std_handle_free(self->fHandles[i]);
			self->fHandles[i] = slim_nil;
			self->fUsedPages--;
		}
	}
	SLIM_ASSERT(self->fUsedPages == 0);
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_StdMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_FREEALL, self, 0, 0);
#endif
}

#else

void slim_memory_node_file_is_empty(void){}

#endif

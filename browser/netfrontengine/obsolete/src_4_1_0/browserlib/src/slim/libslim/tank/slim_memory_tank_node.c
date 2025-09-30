/*
	slim_memory_tank_node.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/tank/mem_rslv.h>

#ifdef SLIM_CONFIG_MOD_MEMORY

/* API */

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
void
TankMemNode_DebugSetNotifyProc(TankMemNode_AllocFreeDebugNotifyProc in_proc)
{
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc) = in_proc;
}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */

slim_bool
TTankMemNode_Initialize(TTankMemNode *self)
{
	SLIM_ENTER(TTankMemNode_Initialize);
	
	SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
	self->fHandles = slim_tank_memory_zeroalloc(sizeof(slim_handle)*SLIM_MEMNODE_DEFAULT_HANDLES);
	SLIM_FROM_POP();
	if (!self->fHandles) {
		return slim_false;
	}
	self->fHandleSize = SLIM_MEMNODE_DEFAULT_HANDLES;
	self->fUsedPages = 0;

#ifdef SLIM_CONFIG_MEMORY_DEBUG
	self->fFrom = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom);
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	self->fID = SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemNodeIDLast)++;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_INIT, self, 0, 0);
	}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */

	return slim_true;
}

void
TTankMemNode_Finalize(TTankMemNode *self)
{
	SLIM_ENTER(TTankMemNode_Finalize);
	
	TTankMemNode_FreeAll(self);
	if (self->fHandles) {
		SLIM_ASSERT(self->fUsedPages == 0);
		slim_tank_memory_free(self->fHandles);
		self->fHandles = slim_nil;
	}
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_FINALIZE, self, 0, 0);
	}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */
}

void *
TTankMemNode_Lock(TTankMemNode *self, slim_int in_offset, slim_handle *out_locked_handle)
{
	slim_handle h;
	slim_byte *p;

	SLIM_ENTER(TTankMemNode_Lock);
	
	h = TTankMemNode_GetPageHandle(self, in_offset);
	p = slim_tank_handle_lock(h);
	if (out_locked_handle) {
		*out_locked_handle = h;
	}
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_LOCK, self, in_offset, 1);
	}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}

#ifndef SLIM_CONFIG_INLINE_TTankMemNode_Locate
void *
TTankMemNode_Locate(TTankMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TTankMemNode_Locate);
	
	p = slim_handle_locate(TTankMemNode_GetPageHandle(self, in_offset));
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_LOCATE, self, in_offset, 1);
	}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}
#endif /* end SLIM_CONFIG_INLINE_TTankMemNode_Locate */

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
void *
TTankMemNode_LocateX(TTankMemNode *self, slim_int in_offset)
{
	slim_byte *p;

	SLIM_ENTER(TTankMemNode_LocateX);
	
	p = slim_handle_locate(TTankMemNode_GetPageHandle(self, in_offset));
	return p + (in_offset & ((1 << SLIM_MEMORY_BLOG) - 1));
}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */

slim_handle
TTankMemNode_ZeroAlloc(TTankMemNode *self, slim_int in_offset)
{
	slim_handle h;
	slim_int n;
	void *new_addr;
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word fromsave;
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) */

	SLIM_ENTER(TTankMemNode_ZeroAlloc);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	if (n < self->fHandleSize) {
		h = self->fHandles[n];
	} else {
		/* extend handle array */
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
		new_addr = slim_tank_memory_realloc(self->fHandles, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES));
		SLIM_FROM_RESTORE(fromsave);
		if (new_addr == slim_nil) {
			return slim_nil;
		}
		self->fHandles = new_addr;
		slim_memset(self->fHandles + self->fHandleSize, 0, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES-self->fHandleSize));
		self->fHandleSize = n+SLIM_MEMNODE_EXTENDED_HANDLES;
		h = slim_nil;
	}
	
	if (h == slim_nil) {
		SLIM_FROM_SAVE(self->fFrom, &fromsave);
		SLIM_FROM_PUSH(SLIM_MEMORY_FROM_TMEMNODE);
		h = slim_tank_handle_zeroalloc(SLIM_MEMORY_BSIZE);
		SLIM_FROM_RESTORE(fromsave);
		if (h) {
			self->fHandles[n] = h;
			self->fUsedPages++;
		}
	}
	return h;
}

void
TTankMemNode_Free(TTankMemNode *self, slim_int in_offset)
{
	slim_int n;

	SLIM_ENTER(TTankMemNode_Free);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	SLIM_ASSERT(n < self->fHandleSize);
	SLIM_ASSERT(self->fHandles[n]);
	slim_tank_handle_free(self->fHandles[n]);
	self->fHandles[n] = slim_nil;
	self->fUsedPages--;
	if (self->fUsedPages == 0) {
		/* No more used pages */
#ifdef SLIM_TANK_VERIFY
		{
			slim_int i;
			for (i = 0; i < self->fHandleSize; i++) {
				SLIM_ASSERT(self->fHandles[i] == slim_nil);
			}
		}
#endif /* defined(SLIM_TANK_VERIFY) */
		slim_tank_memory_free(self->fHandles);
		self->fHandles = slim_nil;
		self->fHandleSize = 0;
	}
}

void
TTankMemNode_FreeAll(TTankMemNode *self)
{
	slim_int i;

	SLIM_ENTER(TTankMemNode_FreeAll);
	
	for (i = 0; i < self->fHandleSize; i++) {
		if (self->fHandles[i]) {
			slim_tank_handle_free(self->fHandles[i]);
			self->fHandles[i] = slim_nil;
			self->fUsedPages--;
		}
	}
	SLIM_ASSERT(self->fUsedPages == 0);
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc)) {
		(*SLIM_RESOLVE_GLOBAL_VAR(gSlim_TankMemNodeAllocFreeDebugNotifyProc))(SLIM_MEMNODE_DEBUGNOTIFY_FREEALL, self, 0, 0);
	}
#endif /* defined(SLIM_CONFIG_MEMNODE_DEBUG) */
}

#endif /* defined(SLIM_CONFIG_MOD_MEMORY) */

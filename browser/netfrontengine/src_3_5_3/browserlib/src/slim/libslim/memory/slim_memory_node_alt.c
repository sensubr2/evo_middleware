/*
	slim_memory_node_alt.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE

/* API */

slim_bool
TAltMemNode_Initialize(TAltMemNode *self)
{
	SLIM_ENTER(TAltMemNode_Initialize);
	
	self->fHandles = slim_alt_memory_zeroalloc(sizeof(slim_handle)*SLIM_MEMNODE_DEFAULT_HANDLES);
	if (!self->fHandles)
		return slim_false;
	self->fHandleSize = SLIM_MEMNODE_DEFAULT_HANDLES;
	self->fUsedPages = 0;
	return slim_true;
}

void
TAltMemNode_Finalize(TAltMemNode *self)
{
	SLIM_ENTER(TAltMemNode_Finalize);
	
	TAltMemNode_FreeAll(self);
	slim_alt_memory_free(self->fHandles);
}

/*
	in_offset is 'offset'. not 'address'. 
	return aligned page address
*/

slim_handle
TAltMemNode_ZeroAlloc(TAltMemNode *self, slim_int in_offset)
{
	slim_handle h;
	slim_int n;
	void *new_addr;

	SLIM_ENTER(TAltMemNode_ZeroAlloc);
	
	SLIM_ASSERT(in_offset >= 0);
	n = in_offset >> SLIM_MEMORY_BLOG;
	if (n < self->fHandleSize) {
		h = self->fHandles[n];
	} else {
		/* extend handle array */
		new_addr = slim_alt_memory_realloc(self->fHandles, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES));
		if (new_addr == slim_nil)
			return slim_nil;
		self->fHandles = new_addr;
		slim_memset(self->fHandles + self->fHandleSize, 0, sizeof(slim_handle)*(n+SLIM_MEMNODE_EXTENDED_HANDLES-self->fHandleSize));
		self->fHandleSize = n+SLIM_MEMNODE_EXTENDED_HANDLES;
		h = slim_nil;
	}
	
	if (h == slim_nil) {
		h = slim_alt_handle_vzeroalloc(SLIM_MEMORY_BSIZE);
		if (h) {
			self->fHandles[n] = h;
			self->fUsedPages++;
		}
	}
	return h;
}

/*
	in_offset is 'address'. not 'offset'.
*/

void
TAltMemNode_Free(TAltMemNode *self, slim_int in_offset)
{
	slim_int i;

	SLIM_ENTER(TAltMemNode_Free);
	SLIM_ASSERT(in_offset > 0);

	i = TAltMemNode_GetPageNumber(self, in_offset);
	SLIM_ASSERT(0 <= i);
	SLIM_ASSERT(self->fHandles[i]);
	if (0 <= i) {
		slim_alt_handle_vfree(self->fHandles[i]);
		self->fHandles[i] = slim_nil;
		self->fUsedPages--;
	}
}

void
TAltMemNode_FreeAll(TAltMemNode *self)
{
	slim_int i;

	SLIM_ENTER(TAltMemNode_FreeAll);
	
	for (i = 0; i < self->fHandleSize; i++) {
		if (self->fHandles[i]) {
			slim_alt_handle_vfree(self->fHandles[i]);
			self->fHandles[i] = slim_nil;
			self->fUsedPages--;
		}
	}
	SLIM_ASSERT(self->fUsedPages == 0);
}

/*
	in_offset is 'address'. not 'offset'.
*/

slim_handle
TAltMemNode_GetPageHandle(TAltMemNode *self, slim_int in_offset)
{
	slim_byte *p;
	slim_int n;

	p = (slim_byte *)in_offset;
	for (n = 0; n < self->fHandleSize; n++) {
		slim_byte *q;

		q = (slim_byte *)self->fHandles[n];
		if (0 <= p - q && p - q < SLIM_MEMORY_BSIZE) {
			return (slim_handle)q;
		}
	}

	return slim_nil;        
}

/*
	in_offset is 'address'. not 'offset'.
*/

slim_int
TAltMemNode_GetPageNumber(TAltMemNode *self, slim_int in_offset)
{
	slim_byte *p;
	slim_int n;

	p = (slim_byte *)in_offset;
	for (n = 0; n < self->fHandleSize; n++) {
		slim_byte *q;

		q = (slim_byte *)self->fHandles[n];
		if (0 <= p - q && p - q < SLIM_MEMORY_BSIZE) {
			return n;
		}
	}

	return -1;
}

#ifdef SLIM_CONFIG_MEMNODE_DEBUG
/*
	in_offset is 'address'. not 'offset'.
*/

slim_bool
TAltMemNode_IsValidPix(TAltMemNode *self, slim_int in_offset)
{
	slim_int i;

	if (!in_offset)
		return slim_false;
	return (0 <= TALTMemNode_GetPageNumber(self, in_offset));
}
#endif

#endif

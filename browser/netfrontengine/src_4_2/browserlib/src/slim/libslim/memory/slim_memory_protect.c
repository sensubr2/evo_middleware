/*
	slim_memory_protect.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifdef _WIN32
#include <windows.h>
#endif
#include <slim/libcore.h>

void *
slim_memory_protect_alloc(slim_int in_len)
{
	return VirtualAlloc(0, in_len, MEM_RESERVE|MEM_COMMIT, PAGE_NOACCESS);
}

void
slim_memory_protect_free(void *in_ptr)
{
	VirtualFree(in_ptr, 0, MEM_DECOMMIT|MEM_RELEASE);
}

void
slim_memory_protect_block(void *in_addr, slim_int in_len, slim_bool in_can_readwrite)
{
	DWORD old_protect, protect;

	protect = in_can_readwrite ? PAGE_READWRITE : PAGE_NOACCESS;
	SLIM_VERIFY(VirtualProtect(in_addr, in_len, protect, &old_protect));
}

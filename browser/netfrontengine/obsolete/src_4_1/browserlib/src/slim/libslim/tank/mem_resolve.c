/*
	mem_resolve.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* global variables */

#define SLIM_RESOLVE_EXTERN
#include <slim/private/tank/mem_rslv.txt>
#undef SLIM_RESOLVE_EXTERN

/* API */
slim_bool
slim_memory_init_global_variables(void)
{
	return slim_true;
}

void
slim_memory_tidy_global_variables(void)
{
}

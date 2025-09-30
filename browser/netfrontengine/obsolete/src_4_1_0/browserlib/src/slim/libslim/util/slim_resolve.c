/*
	slim_resolve.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* global variables */

#define SLIM_RESOLVE_EXTERN
#include <slim/private/basis/slimrslv.txt>
#undef SLIM_RESOLVE_EXTERN

/* API */
slim_bool
slim_init_global_variables(void)
{
#ifdef SLIM_CONFIG_MOD_MEMORY
	return slim_memory_init_global_variables();
#else
	return slim_true;
#endif
}

void
slim_tidy_global_variables(void)
{
#ifdef SLIM_CONFIG_MOD_MEMORY
	slim_memory_tidy_global_variables();
#endif
}

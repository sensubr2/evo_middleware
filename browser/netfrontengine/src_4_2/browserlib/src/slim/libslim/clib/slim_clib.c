/*
	slim_clib.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* API */

void
slim_clib_initialize(void)
{
	SLIM_ENTER(slim_clib_initialize);
	
	slim_set_random_seed(1);
}

void
slim_clib_finalize(void)
{
	SLIM_ENTER(slim_clib_finalize);
}

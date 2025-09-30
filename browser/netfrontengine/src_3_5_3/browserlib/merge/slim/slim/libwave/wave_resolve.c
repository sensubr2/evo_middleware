/*
	wave_resolve.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

#define SLIM_RESOLVE_EXTERN
#include <slim/private/wave/waverslv.txt>
#undef SLIM_RESOLVE_EXTERN

slim_bool
wave_init_global_variables(void)
{
	TResourceChain_Initialize(waveResourceSystemChain());

	return slim_true;
}

void
wave_tidy_global_variables(void)
{
	TResourceChain_Finalize(waveResourceSystemChain());
}

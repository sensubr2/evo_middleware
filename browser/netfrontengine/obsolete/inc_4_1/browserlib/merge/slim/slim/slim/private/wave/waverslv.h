/*
	waverslv.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WAVE_RESOLVE_H_PRIVATE
#define SLIM_WAVE_RESOLVE_H_PRIVATE

#ifdef NMCS_BUILD
#error You mustn t include this file for NMCS v3.4. Alternatively, use nmcs/slimrslv/slim/private/wave/waverslv.h.
#endif /* NMCS_BUILD */

SLIM_BEGIN_C_LINKAGE

#define	SLIM_RESOLVE_EXTERN	extern
#include <slim/private/wave/waverslv.txt>
#undef SLIM_RESOLVE_EXTERN

SLIM_END_C_LINKAGE

#endif /* SLIM_WAVE_RESOLVE_H_PRIVATE */

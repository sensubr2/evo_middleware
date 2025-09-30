/*
	(private) mem_rslv.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MEM_RSLV_H_MODULE
#define SLIM_MEM_RSLV_H_MODULE

SLIM_BEGIN_C_LINKAGE

#ifndef SLIM_CONFIG_USE_COVERITY_CONFIG
#define	SLIM_RESOLVE_EXTERN	extern
#include <slim/private/tank/mem_rslv.txt>
#undef SLIM_RESOLVE_EXTERN
#endif /* SLIM_CONFIG_USE_COVERITY_CONFIG */

SLIM_END_C_LINKAGE

#endif /* !defined(SLIM_MEM_RSLV_H_MODULE) */

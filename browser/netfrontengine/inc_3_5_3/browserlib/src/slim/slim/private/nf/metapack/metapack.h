/*
	metapack.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAPACK_H_PRIVATE
#define SLIM_METAPACK_H_PRIVATE

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/private/nf/metapack/metaextr.h>
#include <slim/private/nf/metapack/metaobj.h>

enum {
	SLIM_METAPACK_LCPARAM_EXTRACTOR = SLIM_BRLCPRM_WINDOW_start + 2000,	/* Ugh!: */
	SLIM_METAPACK_LCPARAMs
};

#ifdef SLIM_CONFIG_USE_FAVICON
#include <slim/private/nf/metapack/favicon/favicon.h>
#endif

#ifdef SLIM_CONFIG_USE_PREFETCH
#include <slim/private/nf/metapack/prefetch/prefetch.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/private/nf/metapack/metapckp.h>
SLIM_END_C_LINKAGE

#endif

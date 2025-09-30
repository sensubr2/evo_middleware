/*
	metapack.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAPACK_H
#define SLIM_METAPACK_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/nf/metapack/metaextr.h>
#include <slim/nf/metapack/metaobj.h>

#ifdef SLIM_CONFIG_USE_PREFETCH
#include <slim/nf/metapack/prefetch/prefetch.h>
#endif

#ifdef SLIM_CONFIG_USE_FAVICON
#include <slim/nf/metapack/favicon/favicon.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/nf/metapack/metapckp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/nf/metapack/metapack.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

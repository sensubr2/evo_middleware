/*
	libjs.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBJS_H
#define SLIM_LIBJS_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#ifdef SLIM_CONFIG_LOOM
#include <slim/jsglue/jsglue.h>

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libjs.h>
#endif
#else /* end SLIM_CONFIG_LOOM, start !SLIM_CONFIG_LOOM */
#include <slim/js/jsconfig.h>
#include <slim/js/jscompat.h>
#include <slim/js/js.h>
#include <slim/js/jsutil.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/js/jsp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libjs.h>
#endif
#endif /* end !SLIM_CONFIG_LOOM */

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

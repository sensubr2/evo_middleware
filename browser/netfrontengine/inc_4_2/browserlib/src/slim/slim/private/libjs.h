/*
	libjs.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBJS_H_PRIVATE
#define SLIM_LIBJS_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

SLIM_BEGIN_C_LINKAGE
#include <slim/private/jsglue/js_private.h>
#include <slim/private/jsglue/jsp.h>
SLIM_END_C_LINKAGE

#else /* end SLIM_CONFIG_LOOM, start !SLIM_CONFIG_LOOM */
#include <slim/private/js/jsutil.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/private/js/jsp.h>
SLIM_END_C_LINKAGE
#endif /* end !SLIM_CONFIG_LOOM */

#endif

/*
	libpush.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBPUSH_H
#define SLIM_LIBPUSH_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#ifndef SLIM_LIBXML_H
#include <slim/libxml.h>
#endif

#include <slim/package/push/hpdrqstid.h>
#include <slim/package/push/push.h>
#include <slim/package/push/pushstd.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/package/push/pushp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/package/push/libpush.h>
#endif

#endif


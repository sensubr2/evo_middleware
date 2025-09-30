/*
	liboffsc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBOFFSCREEN_H
#define SLIM_LIBOFFSCREEN_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#ifndef SLIM_LIBCODEC_H
#include <slim/libcodec.h>
#endif

#ifndef SLIM_LIBWWW_H
#include <slim/libwww.h>
#endif

#include <slim/offsc/offsc.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/offsc/offscp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/liboffsc.h>
#endif

#endif	/* SLIM_LIBOFFSCREEN_H */


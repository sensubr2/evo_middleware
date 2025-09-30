/*
	libeagle.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBEAGLE_H
#define SLIM_LIBEAGLE_H

#include <slim/config/config.h>

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#ifndef SLIM_LIBCODEC_H
#include <slim/libcodec.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/eagle/eagle.h>
#include <slim/eagle/eaglebase.h>
#include <slim/eagle/eaglenftd.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/eagle/eaglep.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libeagle.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

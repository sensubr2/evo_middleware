/*
	libplate.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBPLATE_H
#define SLIM_LIBPLATE_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#ifndef SLIM_PLATE_PWS_H
#include <slim/plate/pws.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/plate/platep.h>
SLIM_END_C_LINKAGE

#ifndef SLIM_WWW_WWWUTIL_H
#include <slim/www/wwwutil.h>
#endif

#ifndef SLIM_WWW_DEPOT_H
#include <slim/www/depot.h>
#endif

#ifdef SLIM_BUILDING_LIBRARIES
#ifndef SLIM_LIBPLATE_H_PRIVATE
#include <slim/private/libplate.h>
#endif
#endif


#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif	/* SLIM_LIBPLATE_H */

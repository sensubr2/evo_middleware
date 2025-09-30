/*
	libnf.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_H
#define SLIM_LIBNF_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/nf/browser/browsaux.h>
#include <slim/nf/browser/brwfocus.h>
#include <slim/nf/browser/bruievnt.h>
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
#include <slim/nf/browser/brwptr.h>
#include <slim/nf/browser/brwplvp.h>
#endif

#include <slim/nf/acruiser/acruise.h>
#include <slim/nf/dnloader/download.h>
#include <slim/nf/dnloader/brdwnldr.h>
#include <slim/nf/webdata/webdata.h>
#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/nf/applog/nf_applog.h>
#endif
#include <slim/nf/queryfmt/queryfmt.h>

#include <slim/nf/stream.h>
#include <slim/nf/strmimpl.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/nf/nfp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libnf.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

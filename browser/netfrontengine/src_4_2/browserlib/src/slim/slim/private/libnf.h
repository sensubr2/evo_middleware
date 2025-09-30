/*
	libnf.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_H_PRIVATE
#define SLIM_LIBNF_H_PRIVATE

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#include <slim/private/nf/nfconf.h>

#include <slim/private/nf/profile.h>
#include <slim/private/nf/pref.h>

#include <slim/private/nf/attritem.h>
#include <slim/private/nf/bookmark.h>

#include <slim/private/nf/ihist.h>

#include <slim/private/nf/stream.h>
#include <slim/private/nf/strmimpl.h>
#include <slim/private/nf/hstream.h>
#include <slim/private/nf/hsrmimpl.h>
#include <slim/private/nf/tar.h>

#include <slim/private/nf/browser/browsaux.h>
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
#include <slim/private/nf/browser/brwptr.h>
#include <slim/private/nf/browser/brwplvp.h>
#include <slim/private/nf/browser/brwptst.h>
#endif

#include <slim/private/nf/acruiser/acruise.h>
#include <slim/private/nf/dnloader/download.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/private/nf/nfp.h>
SLIM_END_C_LINKAGE

#endif

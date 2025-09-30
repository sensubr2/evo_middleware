/*
	libxml.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBXML_H
#define SLIM_LIBXML_H

#include <slim/config/config.h>

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/xml/xmlread.h>
#include <slim/xml/wbxmltkz.h>
#include <slim/xml/wbxmlrdr.h>

#ifdef SLIM_CONFIG_USE_XML_WRITER
#include <slim/xml/xmlwrite.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/xml/xmlp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libxml.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

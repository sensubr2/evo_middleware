/*
	libxml.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBXML_H_PRIVATE
#define SLIM_LIBXML_H_PRIVATE

#include <slim/private/xml/xmlread.h>
#include <slim/private/xml/wbxmltkz.h>
#include <slim/private/xml/wbxmlrdr.h>

#ifdef SLIM_CONFIG_USE_XML_WRITER
#include <slim/private/xml/xmlwrite.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/private/xml/xmlp.h>
SLIM_END_C_LINKAGE

#endif

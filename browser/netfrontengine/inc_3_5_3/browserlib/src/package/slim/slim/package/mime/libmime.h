/*
	libmime.h
	Copyright(c) 2002-2006 ACCESS CO., LTD.
	All rights are reserved by and ACCESS CO., LTD. whether the whole
	or part of the source code including any modifications.
*/

#ifndef SLIM_MIME_LIBMIME_H
#define SLIM_MIME_LIBMIME_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif
#ifndef SLIM_LIBNF_H
#include <slim/libnf.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/package/mime/mimedata.h>
#include <slim/package/mime/mimeasm.h>
#include <slim/package/mime/mimegen.h>
#include <slim/package/mime/mimepars.h>
#include <slim/package/mime/mimetk.h>
#include <slim/package/mime/nmlmime.h>

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/package/mime/libmime.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif /* SLIM_MIME_LIBMIME_H */

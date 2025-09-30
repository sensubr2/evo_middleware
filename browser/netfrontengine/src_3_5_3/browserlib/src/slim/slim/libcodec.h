/*
	libcodec.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBCODEC_H
#define SLIM_LIBCODEC_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/codec/codec.h>

#include <slim/codec/ijgjpeg.h>

#ifdef STB_PATCHES_108
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
#include <slim/codec/gfxjpeg.h>
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
#include <slim/codec/gfxgif.h>
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
#include <slim/codec/gfxpng.h>
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */
#endif /* STB_PATCHES_108 */

#ifdef SLIM_CONFIG_USE_GIF
#include <slim/codec/gif.h>
#endif
#ifndef SLIM_CONFIG_USE_COVERITY_CONFIG
#ifdef SLIM_CONFIG_USE_PNG
#include <slim/codec/libpng.h>
#endif
#else /* SLIM_CONFIG_USE_COVERITY_CONFIG */
#include <slim/codec/libpng.h>
#endif /* SLIM_CONFIG_USE_COVERITY_CONFIG */
#ifdef SLIM_CONFIG_USE_MNG
#include <slim/codec/mng.h>
#endif
#ifdef SLIM_CONFIG_USE_WBMP
#include <slim/codec/wbmp.h>
#endif
#ifdef SLIM_CONFIG_USE_BMP
#include <slim/codec/bmp.h>
#endif
#ifdef SLIM_CONFIG_USE_ICO
#include <slim/codec/ico.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/codec/codecp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libcodec.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

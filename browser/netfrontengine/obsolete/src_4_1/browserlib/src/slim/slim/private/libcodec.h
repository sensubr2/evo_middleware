/*
	libcodec.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBCODEC_H_PRIVATE
#define SLIM_LIBCODEC_H_PRIVATE

#include <slim/private/codec/codec.h>
#ifdef SLIM_CONFIG_USE_GIF
#include <slim/private/codec/gif.h>
#endif

SLIM_BEGIN_C_LINKAGE
#include <slim/private/codec/codecp.h>
SLIM_END_C_LINKAGE

#endif

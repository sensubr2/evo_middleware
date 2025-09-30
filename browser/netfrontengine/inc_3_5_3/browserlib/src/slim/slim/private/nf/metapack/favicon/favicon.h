/*
	favicon.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef FAVICON_H
#define FAVICON_H

SLIM_BEGIN_C_LINKAGE

/* TFaviconRequestCtx */
#define FaviconRequestCtx_New() (slim_memory_alloc(sizeof(TFaviconRequestCtx)))
#define TFaviconRequestCtx_Delete(self) (slim_memory_free((self)))

SLIM_END_C_LINKAGE
#endif

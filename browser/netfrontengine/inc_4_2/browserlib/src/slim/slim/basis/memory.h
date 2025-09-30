/*
	memory.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MEMORY_H
#define SLIM_MEMORY_H

SLIM_BEGIN_C_LINKAGE

typedef slim_bool (*SLIM_MemoryNewHandlerProc)(slim_opaque in_arg, slim_int in_size);

SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_MOD_MEMORY

#include <slim/basis/mmemory.h>

#else /* SLIM_CONFIG_MOD_MEMORY */

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif /* !SLIM_BASE_H */

SLIM_BEGIN_C_LINKAGE

/* CAUTION:
 * DO NOT write any memory manager dependent code in this file.
 * This file must consist entirely of independent/common codes.
 */

/* config */
#ifndef SLIM_MEMORY_BSIZE
#define SLIM_MEMORY_BSIZE			4096	/* Block size. It must be power of 2 */
#endif /* !SLIM_MEMORY_BSIZE */
#ifndef SLIM_MEMORY_BLOG
#define SLIM_MEMORY_BLOG			12		/* log2(SLIM_MEMORY_BSIZE) */
#endif /* !SLIM_MEMORY_BLOG */

#define SLIM_MEMNODE_DEFAULT_HANDLES	2

#define SLIM_MEMNODE_EXTENDED_HANDLES	3

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
#define SLIM_MEMORY_CHECKOW			0xCD
#define SLIM_MEMORY_CHECKOW_SIZE	4
#define SLIM_MEMORY_CHECKOW_BYTES	(SLIM_ROUNDUP_P2(SLIM_MEMORY_CHECKOW_SIZE, SLIM_CONFIG_CC_STRUCTALIGN))
#else
#define SLIM_MEMORY_CHECKOW_BYTES	0
#endif /* SLIM_CONFIG_MEMORY_CHECKOW_DEBUG */

#if defined SLIM_CONFIG_MEMORY_DEBUG || defined SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE
enum {
	SLIM_MEMORY_DEBUGNOTIFY_INITHEAP,
	SLIM_MEMORY_DEBUGNOTIFY_ALLOCMPTRBLK,
	SLIM_MEMORY_DEBUGNOTIFY_FREEMPTRBLK,
	SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY,
	SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY,
	SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY,
	SLIM_MEMORY_DEBUGNOTIFY_ALLOCHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_FREEHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_LOCKHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_LOCATEHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_ALLOCVHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_FREEVHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_LOCKVHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_LOCATEVHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_REALLOCVHANDLE,
	SLIM_MEMORY_DEBUGNOTIFY_MOVEBLOCK,
	SLIM_MEMORY_DEBUGNOTIFY_FINALIZE,
#if defined(SLIM_CONFIG_LOOM) && defined (SII_CONFIG_USE_SLIMMEMORY)
	SLIM_MEMORY_DEBUGNOTIFY_ALLOCSIIMEMORY,
	SLIM_MEMORY_DEBUGNOTIFY_FREESIIMEMORY,
	SLIM_MEMORY_DEBUGNOTIFY_REALLOCSIIMEMORY,
#endif /* SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY */
	SLIM_MEMORY_DEBUGNOTIFICATIONS
};
#if defined(SLIM_CONFIG_LOOM) && defined(SII_CONFIG_USE_SLIMMEMORY) && defined(SLIM_CONFIG_UNIFY_SIIMEMDEBUG)
#define SLIM_MEMORY_DEBUGNOTIFY_ALLOCSIIMEMORY (SLIM_MEMORY_DEBUGNOTIFY_ALLOCMEMORY)
#define SLIM_MEMORY_DEBUGNOTIFY_FREESIIMEMORY (SLIM_MEMORY_DEBUGNOTIFY_FREEMEMORY)
#define SLIM_MEMORY_DEBUGNOTIFY_REALLOCSIIMEMORY (SLIM_MEMORY_DEBUGNOTIFY_REALLOCMEMORY)
#endif /* SLIM_CONFIG_LOOM && SII_CONFIG_USE_SLIMMEMORY && SLIM_CONFIG_UNIFY_SIIMEMDEBUG */
typedef void (*SLIM_MemoryAllocFreeDebugNotifyProc)(slim_int code, void *addr1, void *addr2, slim_int sz1, slim_int sz2, slim_word from);
#endif /* SLIM_CONFIG_MEMORY_DEBUG || SLIM_CONFIG_MEMORY_DEBUG_ALTERNATIVE */

SLIM_END_C_LINKAGE

/* include */
#include <slim/basis/memory_a.h>
#include <slim/basis/memory_s.h>

#ifdef SLIM_CONFIG_MEMORY_EXTERNAL
#include <slim/basis/memory_e.h>
#else
#include <slim/basis/mmapimap.h>
#endif /* SLIM_CONFIG_MEMORY_EXTERNAL */

#endif /* SLIM_CONFIG_MOD_MEMORY */

/**
 *	consumption memory
**/

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
struct TConsumptionMemory_ {
	slim_int declaredMemory;
	slim_int allocatedMemory;
	slim_int allocatedCounter;
	slim_int allAllocCounter;
	slim_int allFreeCounter;
	slim_int allReallocCounter;
	slim_int errorCounter;
	slim_int totalFree;
	slim_int tankTotalFreeWithoutHeaders;
	slim_int tankLongestBlocks;
};
typedef struct TConsumptionMemory_ TConsumptionMemory;

struct TConsumptionMemoryTypes_ {
	slim_int undefined;
	slim_int pixmap;
	slim_int content;
	slim_int jsEngine;
	slim_int layoutEngine;
};
typedef struct TConsumptionMemoryTypes_ TConsumptionMemoryTypes;

enum {
	SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED,
	SLIM_CONSUMPTION_MEMORY_TYPE_PIXMAP,
	SLIM_CONSUMPTION_MEMORY_TYPE_CONTENT,
	SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE,
	SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE,
	SLIM_CONSUMPTION_MEMORY_TYPES
};

void slim_consumption_memory_init(slim_int in_len);
void slim_consumption_memory_alloc(slim_int in_size);
void slim_consumption_memory_free(slim_int in_size);
void slim_consumption_memory_realloc(slim_int in_newSize, slim_int in_oldSize);
void slim_consumption_memory_realloc_block(void);
void slim_get_consumption_memory(TConsumptionMemory *out_consumptionMemory);
void slim_get_consumption_memory_types(TConsumptionMemoryTypes *out_consumptionMemorytypes);
void slim_display_consumption_memory(void);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
slim_int slim_consumption_memory_type(slim_int type); /* ALWAYS MUST RETURN 0 !!! */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */


#endif /* !SLIM_MEMORY_H */

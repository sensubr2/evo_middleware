/*
	memory.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MEMORY_H
#define SLIM_MEMORY_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION

extern slim_int actualTask;

struct TDbgMemBlock_ {
	//slim_int fSize;
	slim_int fTask;
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_CONTENT
	slim_int fContentType;
#endif
	slim_char *fAddress;
};
typedef struct TDbgMemBlock_ TDbgMemBlock;

#define maxDbgMemBlock  15000 
#define maxTaskId  10

#define tEBL_initialize				1
#define tHTMLPageMaker_Progress		2
#define tBrowser_WindowProgress		3
#define tPWSContext_NotifyUpdate	4
#define tEBL_sendEvent				5
#define tBrowserLib_Progress		6
#define tEBLPanel					7
#define tBrowser_ChangeL2CacheDir	8

extern slim_int taskIdSave[maxTaskId]; 
extern slim_int taskIdValue[maxTaskId];
 
extern TDbgMemBlock DbgMemBlock[maxDbgMemBlock];

slim_int
slim_alt_memory_enter_task(slim_int enterTask);

slim_int
slim_alt_memory_leave_task(slim_int enterTask);

slim_int
slim_alt_memory_heapCheck();

slim_int
slim_alt_memory_heapCheckByTask(slim_int taskId);

slim_int
slim_alt_memory_get_first_leak_index();
slim_int
slim_alt_memory_get_next_leak_index(slim_int index);
slim_int
slim_alt_memory_get_leak_info(slim_int index, slim_int* taskId, slim_int* length, slim_char** memptr);

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_CONTENT
void
slim_alt_memory_set_ContentType(slim_int contentType);
void
slim_alt_memory_use_ContentType();
void
slim_alt_memory_free_ContentType();
#endif

#endif

typedef slim_bool (*SLIM_MemoryNewHandlerProc)(slim_opaque in_arg, slim_int in_size);

SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_MOD_MEMORY

#include <slim/basis/mmemory.h>

#else

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif

SLIM_BEGIN_C_LINKAGE

/* CAUTION:
 * DO NOT write any memory manager dependent code in this file.
 * This file must consist entirely of independent/common codes.
 */

/* config */
#ifndef SLIM_MEMORY_BSIZE
#define SLIM_MEMORY_BSIZE			4096	/* Block size. It must be power of 2 */
#endif
#ifndef SLIM_MEMORY_BLOG
#define SLIM_MEMORY_BLOG			12		/* log2(SLIM_MEMORY_BSIZE) */
#endif

#define SLIM_MEMNODE_DEFAULT_HANDLES	2

#define SLIM_MEMNODE_EXTENDED_HANDLES	3

#ifdef SLIM_CONFIG_MEMORY_CHECKOW_DEBUG
#define SLIM_MEMORY_CHECKOW			0xCD
#define SLIM_MEMORY_CHECKOW_SIZE	4
#define SLIM_MEMORY_CHECKOW_BYTES	(SLIM_ROUNDUP_P2(SLIM_MEMORY_CHECKOW_SIZE, SLIM_CONFIG_CC_STRUCTALIGN))
#else
#define SLIM_MEMORY_CHECKOW_BYTES	0
#endif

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
	SLIM_MEMORY_DEBUGNOTIFICATIONS
};
typedef void (*SLIM_MemoryAllocFreeDebugNotifyProc)(slim_int code, void *addr1, void *addr2, slim_int sz1, slim_int sz2, slim_word from);
#endif

SLIM_END_C_LINKAGE

/* include */
#include <slim/basis/memory_a.h>
#include <slim/basis/memory_s.h>

#ifdef SLIM_CONFIG_MEMORY_EXTERNAL
#include <slim/basis/memory_e.h>
#else
#include <slim/basis/mmapimap.h>
#endif

#endif

#endif

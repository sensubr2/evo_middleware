#ifndef HFL_MEMMGR_SHIMS_H
#define HFL_MEMMGR_SHIMS_H
/**
 * @file HFL_MemMgr_Shims.h
 * @brief Public header for the memory shims.
 * @par Copyright Notice:
 * Fusion OS Harmonizer
 * (c) NDS 2006
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/** @cond DOCUMENT_SHIMS */

/* Redirect all functions debugged version memory debugging is enabled. */
#ifdef HFL_MEMMGR_DEBUG
#define HFL_MemMgr_Calloc(sz)   HFL_MemMgr_Calloc_Debug(__FILE__, __LINE__, sz);
#define HFL_MemMgr_Malloc(sz)   HFL_MemMgr_Malloc_Debug(__FILE__, __LINE__, sz);
#define HFL_MemMgr_Free(p)      HFL_MemMgr_Free_Debug  (__FILE__, __LINE__, p);
#define HFL_MemMgr_Strdup(kstr) HFL_MemMgr_Strdup_Debug(__FILE__, __LINE__, kstr);
#else /* i.e. No memory debug. */
/* Note that there will never be any shims for the four functions below. */
#define HFL_MemMgr_Calloc HFL_MemMgr_Calloc_Impl
#define HFL_MemMgr_Malloc HFL_MemMgr_Malloc_Impl
#define HFL_MemMgr_Free   HFL_MemMgr_Free_Impl
#define HFL_MemMgr_Strdup HFL_MemMgr_Strdup_Impl
#define HFL_MemMgr_OutputAllAllocations()
#define HFL_MemMgr_RemoveAllAllocations()
#endif /* #ifndef HFL_MEMMGR_DEBUG */

/** @endcond */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */
#endif /* #ifndef HFL_MEMMGR_SHIMS_H. */
/*
 * EOF.
 */

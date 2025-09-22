#ifndef HFL_MEMMGR_H
#define HFL_MEMMGR_H
/**
 * @file HFL_MemMgr.h
 * @brief Public header for memory manager for Harmonizer Framework Layer.
 * @par Copyright Notice:
 * Harmonizer Framework
 * (c) NDS 2006
 *
 * Memory debug mode will be enabled if component is compiled with HFL_MEMMGR_DEBUG defined.
 *
 * No tracing of normal allocations / deallocations will be made. Rather, whenever a bad operation happens, the tracing
 * will report this. Bad operations include:
 * @li Freeing a pointer that isn't allocated on the heap.
 * @li Freeing a pointer that has been written beyond its end.
 * @li Failing to allocate memory.
 * 
 * Also, at all times, it is possible to dump the current contents of the heap - and free it as well (the latter should
 * be used with caution - i.e. only when the caller knows that the heap should be completely free).
 *
 * The caller does not need to test for the HFL_MEMMGR_DEBUG define. E.g. the calls to dump/free all memory will be
 * ignored by this component (in fact, the will be defined to be empty) when not in "Memory Debug Mode".
 * Likewise, all allocation and deallocation calls will (through macros) be changed from normal to debug depending on
 * the mode.
 *
 * Example Normal use:
 * @code
 * char* pMemory = HFL_MemMgr_Malloc(100);
 * char* strCopy = HFL_MemMgr_Strdup("String");
 * char* pZero   = HFL_MemMgr_Calloc(10);
 *
 * HFL_MemMgr_OutputAllAllocations();
 *
 * HFL_MemMgr_Free(pMemory);
 * HFL_MemMgr_Free(strCopy);
 * HFL_MemMgr_Free(pZero);
 * @endcode
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* Own headers. */
#include <HFL_MemMgr_Shims.h>

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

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

#ifdef HFL_MEMMGR_DEBUG
/**
 * Allocate zero-initialised memory in debug mode.
 *
 * @param[in] kstrFile     File from where allocation came. Unfolds to __FILE__ when memory debug is enabled.
 * @param[in] Line         Line from where allocation came. Unfolds to __LINE__ when memory debug is enabled.
 * @param[in] szAllocation Number of bytes to allocate.
 *
 * @return A pointer to the allocated and initialised memory. NULL if resources are low.
 */
void* HFL_MemMgr_Calloc_Debug(const char* const kstrFile, int Line, int szAllocation);

/**
 * Allocate memory in debug mode.
 *
 * @param[in] kstrFile     File from where allocation came. Unfolds to __FILE__ when memory debug is enabled.
 * @param[in] Line         Line from where allocation came. Unfolds to __LINE__ when memory debug is enabled.
 * @param[in] szAllocation Number of bytes to allocate.
 *
 * @return A pointer to the allocated memory. NULL if resources are low.
 */
void* HFL_MemMgr_Malloc_Debug(const char* const kstrFile, int Line, int szAllocation);

/**
 * Duplicate a string in debug mode.
 *
 * @param[in] kstrFile        File from where allocation came. Unfolds to __FILE__ when memory debug is enabled.
 * @param[in] Line            Line from where allocation came. Unfolds to __LINE__ when memory debug is enabled.
 * @param[in] kstrToDuplicate NULL-terminated string to duplicate. If NULL, NULL is returned.
 *
 * @return The allocated and copied string. Must be freed with Free. NULL if resources are low or input string was NULL.
 */
char* HFL_MemMgr_Strdup_Debug(const char* const kstrFile, int Line, const char* kstrToDuplicate);

/**
 * Free memory in debug mode.
 *
 * @param[in] kstrFile     File from where allocation came. Unfolds to __FILE__ when memory debug is enabled.
 * @param[in] Line         Line from where allocation came. Unfolds to __LINE__ when memory debug is enabled.
 * @param[in] pMemory      Memory to deallocate. Must have been obtained by calls to Malloc, Alloc or Strdup.
 */
void HFL_MemMgr_Free_Debug(const char* const kstrFile, int Line, void* pMemory);

/**
 * Output all current memory allocations on heap.
 */
void HFL_MemMgr_OutputAllAllocations(void);

/**
 * Remove all current memory allocations on heap.
 *
 * @n Should  only ever be called at the end of the program to free memory leaks.
 */
void HFL_MemMgr_RemoveAllAllocations(void);

/**
 * Allocate zero-initialised memory. Platform specific implementation. Should not be called.
 *
 * @param[in] szAllocation Number of bytes to allocate.
 *
 * @return A pointer to the allocated and initialised memory. NULL if resources are low.
 */
void* HFL_MemMgr_Calloc_Impl(int szAllocation);

/**
 * Allocate memory. Platform specific implementation. Should not be called.
 *
 * @param[in] szAllocation Number of bytes to allocate.
 *
 * @return A pointer to the allocated memory. NULL if resources are low.
 */
void* HFL_MemMgr_Malloc_Impl(int szAllocation);

/**
 * Duplicate a string. Platform specific implementation. Should not be called.
 *
 * @param[in] kstrToDuplicate NULL-terminated string to duplicate. If NULL, NULL is returned.
 *
 * @return The allocated and copied string. Must be freed with Free_Impl. NULL if resources are low or input string was
 *         NULL.
 */
char* HFL_MemMgr_Strdup_Impl(const char* kstrToDuplicate);

/**
 * Free memory. Platform specific implementation. Should not be called.
 *
 * @param[in] pMemory      Memory to deallocate. Must have been obtained by calls to (Ma/A)lloc_Impl or Strdup_Impl.
 */
void HFL_MemMgr_Free_Impl(void* pMemory);

#else

/**
 * Allocate zero-initialised memory. Platform specific implementation.
 *
 * @param[in] szAllocation Number of bytes to allocate.
 *
 * @return A pointer to the allocated and initialised memory. NULL if resources are low.
 */
void* HFL_MemMgr_Calloc(int szAllocation);

/**
 * Allocate memory.
 *
 * @param[in] szAllocation Number of bytes to allocate. Platform specific implementation.
 *
 * @return A pointer to the allocated memory. NULL if resources are low.
 */
void* HFL_MemMgr_Malloc(int szAllocation);

/**
 * Duplicate a string. Platform specific implementation.
 *
 * @param[in] kstrToDuplicate NULL-terminated string to duplicate. If NULL, NULL is returned.
 *
 * @return The allocated and copied string. Must be freed with Free. NULL if resources are low or input string was NULL.
 */
char* HFL_MemMgr_Strdup(const char* kstrToDuplicate);

/**
 * Free memory. Platform specific implementation.
 *
 * @param[in] pMemory      Memory to deallocate. Must have been obtained by calls to Malloc, Alloc, Strdup.
 */
void HFL_MemMgr_Free(void* pMemory);

#endif /* #ifndef HFL_MEMMGR_DEBUG. */

#endif /* #ifndef HFL_MEMMGR_H. */
/*
 * EOF.
 */

#ifndef NU_ADAPTATION_H
#define NU_ADAPTATION_H
/**
 * @file NU_Adaptation.h
 * @brief Public header for the adpatations needed for the NDS Utilities.
 * @par Copyright Notice:
 * Harmonizer Framework
 * (c) NDS 2006
 *
 * Adaptations of memory allocations and mutexes must be provided. Platform specific files will probably need to be
 * included to make this work.
 *
 * Some adapatations are only needed for a subset of the NDS Utilities. This is stated in the comments for the macros
 * or definitions in question.
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* Harmonizer Framework headers. */
#include <HFL_Common.h>
#include <HFL_DebugMgr.h>
#include <HFL_OS.h>
#include <HFL_MemMgr.h>

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Adaptation of assert.
 */
#define NU_ASSERT HFL_DEBUGMGR_ASSERT

/**
 * Adaptation of memory allocation.
 */
#define NU_MALLOC HFL_MemMgr_Malloc

/**
 * Adaptation of memory deallocation.
 */
#define NU_FREE   HFL_MemMgr_Free

/**
 * Adaptation of string duplication. Must have API like ANIS's strdup.
 */
#define NU_STRDUP HFL_MemMgr_Strdup

/**
 * Adaptation of Mutex Creation. Used only by NU_MutexedQueue.
 */
#define NU_MUTEXCREATE(pmutex)  (HFL_IS_SUCCESS(HFL_OS_Semaphore_Create(pmutex, 1)) ? true : false)

/**
 * Adaptation of Mutex Lock. Used only by NU_MutexedQueue.
 */
#define NU_MUTEXLOCK(pmutex)    (HFL_IS_SUCCESS(HFL_OS_Semaphore_Wait(pmutex)) ? true : false)

/**
 * Adaptation of Mutex Unlock. Used only by NU_MutexedQueue.
 */
#define NU_MUTEXUNLOCK(pmutex)  (HFL_IS_SUCCESS(HFL_OS_Semaphore_Post(pmutex)) ? true : false)

/**
 * Adaptation of Mutex Destruction. Used only by NU_MutexedQueue.
 */
#define NU_MUTEXDESTROY(pmutex) (HFL_IS_SUCCESS(HFL_OS_Semaphore_Destroy(pmutex)) ? true : false)

/**
 * NU_StringTableMgr string that indicates that a bitmask is empty (has zero bits set).
 */
#define NU_STRINGTABLEMGR_STR_EMPTY_BITFIELD "No bits set"

/**
 * NU_StringTableMgr string that indicates that a bitmask had unknown bits set (i.e. bits not present in string table).
 */
#define NU_STRINGTABLEMGR_STR_UNKNOWN_BITS "Unknown bits set: "

/**
 * NU_StringTableMgr string that indicates that an unknown enumeration was tried printed.
 */
#define NU_STRINGTABLEMGR_STR_UNKNOWN_ENUM "Unknown enumeration"

/**
 * NU_StringTableMgr string that informs that an enum table was not found.
 */
#define NU_STRINGTABLEMGR_STR_ENUM_TABLE_NOT_FOUND "(Table not found)"

/**
 * NU_StringTableMgr string that delimits bits in a bitfield string.
 */
#define NU_STRINGTABLEMGR_STR_DELIMITER " | "

/**
 * Maximum length (strlen, i.e. does not include terminating 'NULL' character) of the output buffer when converting
 * bitmask to string with NU_StringTableMgr.
 */
#define NU_STRINGTABLEMGR_BITMASKSTRING_MAXLENGTH 1023

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Adaptation of Mutex. Used only by NU_MutexedQueue.
 */
typedef HFL_OS_SemaphoreT NU_MutexT;

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#endif /* #ifndef NU_ADAPTATION_H */

/*
 * EOF.
 */

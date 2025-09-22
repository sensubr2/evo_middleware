#ifndef HFL_THREAD_OSPORTING_H
#define HFL_THREAD_OSPORTING_H
/**
 * @file HFL_Thread_OSPorting.h
 * @brief Public header for the OS Porting of threads.
 * @par Copyright Notice:
 * Fusion OS Harmonizer
 * (c) NDS 2006
 *
 * This file defines all the typedefs and constants for threads using a POSIX-compliant platform.
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* POSIX headers. */
//#include <pthread.h> // Alex:

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/** Platform specific Thread ID definition. */
//typedef pthread_t HFL_OS_ThreadIdT;
typedef void* HFL_OS_ThreadIdT; // Alex

/** Return value from thread. Must be able to be cast to void*. */
typedef void* HFL_OS_ThreadReturnValue;

/** Parameter passed to thread. Must be able to be cast to void*. */
typedef void* HFL_OS_ThreadParam;

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#endif /* #ifndef HFL_THREAD_OSPORTING_H. */
/*
 * EOF.
 */

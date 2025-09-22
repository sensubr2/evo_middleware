#ifndef HFL_OSGENERIC_SEMAPHORE_SHIMS_H
#define HFL_OSGENERIC_SEMAPHORE_SHIMS_H
/**
 * @file HFL_OSGeneric_Semaphore_Shims.h
 * @brief Public header for the semaphore shims.
 * @par Copyright Notice:
 * Fusion OS Harmonizer
 * (c) NDS 2006
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/** @cond DOCUMENT_SHIMS */

/* Redirect all functions to shimmed / implemented version. */
#define HFL_OS_Semaphore_Create    HFL_OS_Semaphore_Create_Shim
#define HFL_OS_Semaphore_Destroy   HFL_OS_Semaphore_Destroy_Shim
#define HFL_OS_Semaphore_Wait      HFL_OS_Semaphore_Wait_Impl
#define HFL_OS_Semaphore_Post      HFL_OS_Semaphore_Post_Impl
#define HFL_OS_Semaphore_TimedWait HFL_OS_Semaphore_TimedWait_Impl

/** @endcond */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */
#endif /* #ifndef HFL_OSGENERIC_SEMAPHORE_SHIMS_H. */
/*
 * EOF.
 */

/*
	prefetch.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file prefetch.h
 * @brief Prefetch header file
 */

#ifndef SLIM_PREFETCH_H_PRIVATE
#define SLIM_PREFETCH_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/**
 * TPrefetchManager_SetExpiresTime sets prefetching time.
 *
 * @param[in]	self		Pointer to the TPrefetchManager.
 * @param[in]	in_time		This param is expires time. If you want set 10 minutes, please set 600sec. So this unit is second.
 *
 * ex) TPrefetchManager_SetExpiresTime(&fPrefetchManager, 600);
 */
#define TPrefetchManager_SetExpiresTime(self, in_time) ((self)->fExpiresTime = (in_time))

/**
 * TPrefetchManager_SetIsValidURLProc
 *
 * @param[in]	self			Pointer to the TPrefetchManager.
 * @param[in]	in_proc			Pointer of callback function.
 *
 * Set callback function to remove invalid URL.
 */
#define TPrefetchManager_SetIsValidURLProc(self, in_proc) ((self)->fIsValidURLProc = (in_proc))

/**
 * TPrefetchManager_SetPrepareRequestProc
 *
 * @param[in]	self			Pointer to the TPrefetchManager.
 * @param[in]	in_proc			Pointer to the callback function.
 * Set PrefetchManager_PrepareRequestProc for adding HTTP header.
 */
#define TPrefetchManager_SetPrepareRequestProc(self, in_proc) ((self)->fPrepareRequestProc = (in_proc))

SLIM_END_C_LINKAGE
#endif

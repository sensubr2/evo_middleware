/*
 * appjam.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined APPJAMP_H
#define APPJAMP_H

#include <slim/libcore.h>
#include <slim/private/version.h>
#ifdef JAM_TEST
#include <jltunittest/jltunittest.h>
#endif /* JAM_TEST */

SLIM_BEGIN_C_LINKAGE
/* Memory Control */
#ifdef JAM_TEST
#define appjam_handle_alloc(size)        (TJltUnitTest_HandleAlloc(JltUnitTest_GetInstance(), (size)))
#define appjam_handle_lock(h)            (TJltUnitTest_HandleLock(JltUnitTest_GetInstance(), (h)))
#define appjam_handle_unlock(h)          (TJltUnitTest_HandleUnlock(JltUnitTest_GetInstance(), (h)))
#define appjam_handle_locate(h)          (TJltUnitTest_HandleLocate(JltUnitTest_GetInstance(), (h)))
#define appjam_handle_unlocate(h)        (TJltUnitTest_HandleUnlocate(JltUnitTest_GetInstance(), (h)))
#define appjam_handle_free(h)            (TJltUnitTest_HandleFree(JltUnitTest_GetInstance(), (h)))
#define appjam_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define appjam_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define appjam_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define appjam_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define appjam_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define appjam_vhandle_free(h)           (slim_vhandle_free((h)))
#define appjam_memory_alloc(size)        (TJltUnitTest_Malloc(JltUnitTest_GetInstance(), (size)))
#define appjam_memory_realloc(ptr, size) (TJltUnitTest_Realloc(JltUnitTest_GetInstance(), (ptr), (size)))
#define appjam_memory_free(ptr)          (TJltUnitTest_Free(JltUnitTest_GetInstance(), (ptr)))
#else  /* !defined JAM_TEST */
#define appjam_handle_alloc(size)        (slim_handle_alloc((size)))
#define appjam_handle_lock(h)            (slim_handle_lock((h)))
#define appjam_handle_unlock(h)          (slim_handle_unlock((h)))
#define appjam_handle_locate(h)          (slim_handle_locate((h)))
#define appjam_handle_unlocate(h)        (slim_handle_unlocate((h)))
#define appjam_handle_free(h)            (slim_handle_free((h)))
#define appjam_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define appjam_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define appjam_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define appjam_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define appjam_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define appjam_vhandle_free(h)           (slim_vhandle_free((h)))
#define appjam_memory_alloc(size)        (slim_memory_alloc((size)))
#define appjam_memory_realloc(ptr, size) (slim_memory_realloc((ptr), (size)))
#define appjam_memory_free(ptr)          (slim_memory_free((ptr)))
#endif /* !defined JAM_TEST */
/* File Control */
SLIM_END_C_LINKAGE

#endif /* !APPJAMP_H */

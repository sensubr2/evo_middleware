/*
 * wm.h
 * Copyright (C) 2006-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_H
#define WM_H

#include <slim/libcore.h>
#include <slim/private/version.h>
#include <slim/libinet.h>
#ifdef WM_TEST
#include <jltunittest.h>
#endif /* WM_TEST */

/* #define JAM_CONFIG_OBOSOLETE_RMS_BLOCKING_IF 1 */

SLIM_BEGIN_C_LINKAGE

/* Function Type */
#define WM_API
#define WM_OVERRIDING
#define WM_PROTECTED

/* To call slim_isctype as function (for Aegis) */
#undef slim_isctype

/* Debug Print */
#define WM_DP(h) SLIM_DP(h)

/* Error code for WM */
enum{
	SLIM_WM_E_FILEIO                    = SLIM_E_enum_tail - 22,
	SLIM_WM_E_ILLEGAL_STATE             = SLIM_E_enum_tail - 23,
	SLIM_WM_E_EXPIRED                   = SLIM_E_enum_tail - 24,
	SLIM_WM_E_SELFSIGN                  = SLIM_E_enum_tail - 25,
	SLIM_WM_E_NO_DOMAIN                 = SLIM_E_enum_tail - 26,
	SLIM_WM_E_NO_FG                     = SLIM_E_enum_tail - 27,
	SLIM_WM_E_NEED_RECOVER              = SLIM_E_enum_tail - 28,
	SLIM_WM_E_NO_PERMISSION             = SLIM_E_enum_tail - 29,
	SLIM_WM_E_EXIST                     = SLIM_E_enum_tail - 30,
	SLIM_WM_E_PACKAGE_SIZE_MISMATCH     = SLIM_E_enum_tail - 31,
	SLIM_WM_E_ATTRIBUTE_MISMATCH        = SLIM_E_enum_tail - 32,
	SLIM_WM_E_INVALID_DESCRIPTOR        = SLIM_E_enum_tail - 33,
	SLIM_WM_E_INVALID_PACKAGE           = SLIM_E_enum_tail - 34,
	SLIM_WM_E_TOOMANY                   = SLIM_E_enum_tail - 35,
	SLIM_WM_E_PACKAGESIZE_LARGE         = SLIM_E_enum_tail - 36,
	SLIM_WM_E_PROFILE_UNSUPPORT         = SLIM_E_enum_tail - 37,
	SLIM_WM_E_OPEN                      = SLIM_E_enum_tail - 38,
	SLIM_WM_E_READ                      = SLIM_E_enum_tail - 39,
	SLIM_WM_E_CERT_FULL                 = SLIM_E_enum_tail - 40,
	SLIM_WM_E_DESCRIPTORSIZE_LARGE		= SLIM_E_enum_tail - 41
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	, SLIM_WM_E_PARSE_XML_SIGNATURE     = SLIM_E_enum_tail - 42,
	SLIM_WM_E_VERIFY_XML_SIGNATURE      = SLIM_E_enum_tail - 43
#endif
};

/* Utility Functions */
WM_PROTECTED slim_int wmutil_ErrorConvertFromAMSFS(slim_int error_code);
WM_PROTECTED void wmutil_serialized_data(slim_byte *out_buf, slim_int *inout_offset, slim_int in_data);
WM_PROTECTED void wmutil_serialized_buffer(slim_byte *out_buf, slim_int *inout_offset, slim_byte *in_data, slim_int in_data_size);

/* Memory Control */
#ifdef WM_TEST
#define wm_handle_alloc(size)        (TJltUnitTest_HandleAlloc(JltUnitTest_GetInstance(), (size)))
#define wm_handle_lock(h)            (TJltUnitTest_HandleLock(JltUnitTest_GetInstance(), (h)))
#define wm_handle_unlock(h)          (TJltUnitTest_HandleUnlock(JltUnitTest_GetInstance(), (h)))
#define wm_handle_locate(h)          (TJltUnitTest_HandleLocate(JltUnitTest_GetInstance(), (h)))
#define wm_handle_unlocate(h)        (TJltUnitTest_HandleUnlocate(JltUnitTest_GetInstance(), (h)))
#define wm_handle_free(h)            (TJltUnitTest_HandleFree(JltUnitTest_GetInstance(), (h)))
#define wm_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define wm_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define wm_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define wm_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define wm_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define wm_vhandle_free(h)           (slim_vhandle_free((h)))
#define wm_memory_alloc(size)        (TJltUnitTest_Malloc(JltUnitTest_GetInstance(), (size)))
#define wm_memory_realloc(ptr, size) (TJltUnitTest_Realloc(JltUnitTest_GetInstance(), (ptr), (size)))
#define wm_memory_free(ptr)          (TJltUnitTest_Free(JltUnitTest_GetInstance(), (ptr)))
#define wm_memory_zeroalloc(size)    (TJltUnitTest_ZeroMalloc(JltUnitTest_GetInstance(), (size)))
#else  /* !defined WM_TEST */
#define wm_handle_alloc(size)        (slim_handle_alloc((size)))
#define wm_handle_lock(h)            (slim_handle_lock((h)))
#define wm_handle_unlock(h)          (slim_handle_unlock((h)))
#define wm_handle_locate(h)          (slim_handle_locate((h)))
#define wm_handle_unlocate(h)        (slim_handle_unlocate((h)))
#define wm_handle_free(h)            (slim_handle_free((h)))
#define wm_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define wm_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define wm_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define wm_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define wm_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define wm_vhandle_free(h)           (slim_vhandle_free((h)))
#define wm_memory_alloc(size)        (slim_memory_alloc((size)))
#define wm_memory_realloc(ptr, size) (slim_memory_realloc((ptr), (size)))
#define wm_memory_free(ptr)          (slim_memory_free((ptr)))
#define wm_memory_zeroalloc(size)    (slim_memory_zeroalloc((size)))
#endif /* !defined WM_TEST */

/* File Control */
#ifdef WM_TEST
typedef struct TWMPeerFuncTbl_ {
	slim_int (*fFileOpenPeer)(slim_char *in_filename,slim_int in_flag);
	void     (*fFileClosePeer)(slim_int in_desc);
	slim_int (*fFileDeletePeer)(slim_char *in_filename);
	slim_int (*fFileReadPeer)(slim_int in_desc, void *out_buf, slim_int in_len);
	slim_int (*fFileSeekPeer)(slim_int in_desc,slim_int in_offset,slim_int in_origin);
	slim_int (*fFileWritePeer)(slim_int in_desc, void *in_buf, slim_int in_len);
	slim_int (*fFileExtGetSizePeer)(slim_char *in_filename);
} TWMPeerFuncTbl;

TWMPeerFuncTbl *WM_GetPeerFuncTbl(void);
void WM_InitializePeerFuncTbl(void);

#define WM_slimFileOpenPeer(f,flg)    (WM_GetPeerFuncTbl()->fFileOpenPeer((f),(flg)))
#define WM_slimFileClosePeer(d)       (WM_GetPeerFuncTbl()->fFileClosePeer((d)))
#define WM_slimFileDeletePeer(f)      (WM_GetPeerFuncTbl()->fFileDeletePeer((f)))
#define WM_slimFileReadPeer(d, b, l)  (WM_GetPeerFuncTbl()->fFileReadPeer((d), (b), (l)))
#define WM_slimFileSeekPeer(d, f, r)  (WM_GetPeerFuncTbl()->fFileSeekPeer((d), (f), (r)))
#define WM_slimFileWritePeer(d, b, l) (WM_GetPeerFuncTbl()->fFileWritePeer((d), (b), (l)))
#define WM_slimFileExtGetSizePeer(f)  (WM_GetPeerFuncTbl()->fFileExtGetSizePeer((f)))
#else  /* !defined WM_TEST */
#define WM_slimFileOpenPeer(f,flg)    (slimFileOpenPeer((f), (flg)))
#define WM_slimFileClosePeer(d)       (slimFileClosePeer((d)))
#define WM_slimFileDeletePeer(d)      (slimFileDeletePeer((d)))
#define WM_slimFileReadPeer(d, b, l)  (slimFileReadPeer((d), (b), (l)))
#define WM_slimFileSeekPeer(d, f, r)  (slimFileSeekPeer((d), (f), (r)))
#define WM_slimFileWritePeer(d, b, l) (slimFileWritePeer((d), (b), (l)))
#define WM_slimFileExtGetSizePeer(f)  (slimFileExtGetSizePeer((f)))
#endif /* !defined WM_TEST */


#define WM_UTIL_32BIT_DATA_SIZE (4)	/* byte */

/* reads a file with big endian */
#define WM_UTIL_READ_INT32(x, n) \
	( (x)[(n) + 3] & 0xFF)        | \
	(((x)[(n) + 2] & 0xFF) <<  8) | \
	(((x)[(n) + 1] & 0xFF) << 16) | \
	(((x)[(n) + 0] & 0xFF) << 24)

/* writes in the file with big endian */
#define WM_UTIL_WRITE_INT32(x, n, d) \
{ \
	(x)[(n) + 0] = (slim_byte)(((d) >> 24) & 0xFF); \
	(x)[(n) + 1] = (slim_byte)(((d) >> 16) & 0xFF); \
	(x)[(n) + 2] = (slim_byte)(((d) >>  8) & 0xFF); \
	(x)[(n) + 3] = (slim_byte)( (d)        & 0xFF); \
}

#define WM_MIN(x, y) ((x)<(y)?(x):(y))
#define WM_MAX(x, y) ((x)>(y)?(x):(y))


SLIM_END_C_LINKAGE

#endif /* !WM_H */

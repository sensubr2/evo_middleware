/*
 * jltunittest.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include "jltunittest.h"

#ifdef JLTUNIT_TEST

#ifdef JLTUNIT_OVER_CHECK
#define PRE_OVER_CHECK_LEN	(16)
#define POST_OVER_CHECK_LEN	(16)
#define SIZE_OVER_CHECK_LEN	(sizeof(slim_int))
#else /* !JLTUNIT_OVER_CHECK */
#define PRE_OVER_CHECK_LEN	(0)
#define POST_OVER_CHECK_LEN	(0)
#define SIZE_OVER_CHECK_LEN	(0)
#endif /* !JLTUNIT_OVER_CHECK */
#define OVER_CHECK_WORD		((slim_char)0xBC)

enum {
	JLTUNITTEST_MALLOC_TYPE_HANDLE,
	JLTUNITTEST_MALLOC_TYPE_POINTER,
	JLTUNITTEST_MALLOC_TYPES
};

struct malloc_entry_t {
	void* fP;
	slim_int fSize;
	slim_bool fFreed;
	slim_int fType;
	struct malloc_entry_t *fNext;
};

static void
TJltUnitTest_ErrorMemory(TJltUnitTest *self, slim_int in_verbosity, slim_char *in_msg);

static void
TJltUnitTest_MallocCheckEnd(TJltUnitTest *self);

static slim_bool
TJltUnitTest_MallocRestCountChk(TJltUnitTest *self,	slim_int in_size);

#ifdef JLTUNIT_OVER_CHECK
static void
JltUnitTest_MemoryTerritory(slim_char *in_p, slim_int in_size);

static slim_char*
JltUnitTest_FreeOverCheck(slim_char *in_p, slim_int in_size);
#endif /* JLTUNIT_OVER_CHECK */

/**
 * @brief Acquisition of fContext
 *
 * @param[in] self Information on test case
 *
 * @return  Address of fContext
 */
TJltUnitTestContext*
TJltUnitTest_GetContext(TJltUnitTest *self)
{
	SLIM_ASSERT(self);
	return self->fContext;
}

static void
TJltUnitTest_AddMallocList(TJltUnitTest *self, void *in_p, slim_int in_size, slim_int in_type)
{
	struct malloc_entry_t *new_entry = slim_memory_alloc(sizeof(struct malloc_entry_t));
	struct malloc_entry_t **entry = &TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocList;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_p);
	SLIM_ASSERT(in_size >= 0);
	SLIM_ASSERT(new_entry);
	
	new_entry->fP = in_p;
	new_entry->fSize = in_size;
	new_entry->fFreed = slim_false;
	new_entry->fType = in_type;
	new_entry->fNext = *entry;
	
	*entry = new_entry;
}

static slim_bool
TJltUnitTest_ModMallocList(TJltUnitTest *self, void *in_src_p, void *in_dst_p, slim_int in_size, slim_int in_type)
{
	struct malloc_entry_t **entry = &TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocList;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_src_p);
	SLIM_ASSERT(in_dst_p);
	SLIM_ASSERT(in_size >= 0);
	
	while (*entry) {
		if ((*entry)->fP == in_src_p && !(*entry)->fFreed) {
			SLIM_ASSERT(in_type == (*entry)->fType);
			(*entry)->fP = in_dst_p;
			(*entry)->fSize = in_size;
			return slim_true;
		}
		entry = &(*entry)->fNext;
	}
	return slim_false;
}

static slim_bool
TJltUnitTest_RemoveMallocList(TJltUnitTest *self, void *in_p, slim_int in_type, slim_int *out_size)
{
	struct malloc_entry_t **entry = &TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocList;
	struct malloc_entry_t *tentry = slim_nil;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_p);
	SLIM_ASSERT(out_size);
	
	while ( *entry ) {
		if ( (*entry)->fP == in_p && !(*entry)->fFreed ) {
			(*entry)->fFreed = slim_true;
			SLIM_ASSERT( (*entry)->fType == in_type );
			*out_size = (*entry)->fSize;
			return slim_true;
		}
		entry = &(*entry)->fNext;
	}
	return slim_false;
}

static slim_bool 
TJltUnitTest_IsExistsInMallocList(TJltUnitTest *self, void *in_p, slim_int in_type)
{
	struct malloc_entry_t **entry = &TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocList;
	struct malloc_entry_t *tentry = slim_nil;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_p);
	
	while ( *entry ) {
		if ( (*entry)->fP == in_p && (*entry)->fType == in_type && !(*entry)->fFreed ) {
			return slim_true;
		}
		entry = &(*entry)->fNext;
	}
	return slim_false;
}

static void
TJltUnitTest_ClearMallocList(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context = TJltUnitTest_GetContext(self);
	struct malloc_entry_t *entry = test_context->fSuiteContext->fMemory->fMallocList;
	struct malloc_entry_t *tentry = slim_nil;
	
	SLIM_ASSERT(self);
	
	while ( entry ) {
		slim_char *ip, *end_p;
	
		tentry = entry;
		entry = entry->fNext;
	
		if ( tentry->fType == JLTUNITTEST_MALLOC_TYPE_POINTER ) {
			ip = ((slim_char*)tentry->fP + SIZE_OVER_CHECK_LEN);
			end_p = ((slim_char*)tentry->fP + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + tentry->fSize + POST_OVER_CHECK_LEN);
		} else {
			slim_char *ip2 = slim_handle_lock(tentry->fP);
			ip = ip2 + SIZE_OVER_CHECK_LEN;
			end_p = ip2 + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + tentry->fSize + POST_OVER_CHECK_LEN;
		}
		
		if ( tentry->fFreed ) {
			while ( ip < end_p ) {
				if ( *ip != OVER_CHECK_WORD ) {
					TJltUnitTest_Assert(slim_nil, 0, "access violation!!!");
					break;
				}
				ip++;
			}
			if ( tentry->fType == JLTUNITTEST_MALLOC_TYPE_POINTER ) {
				slim_memory_free(tentry->fP);
			} else {
				slim_handle_unlock(tentry->fP);
				slim_handle_free(tentry->fP);
			}
		}
		slim_memory_free(tentry);

	}
	test_context->fSuiteContext->fMemory->fMallocList = slim_nil;
}

/**
 * @brief Area securing of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_size Area size
 *
 * @return Address of secured Handle
 */
slim_handle
TJltUnitTest_HandleAlloc(TJltUnitTest *self, slim_int in_size)
{
	slim_handle h;
	slim_char *p;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self);
	
	ret_bool = TJltUnitTest_MallocRestCountChk(self, in_size);
	if (!ret_bool) {
		return slim_nil;
	}
	
	h = slim_handle_alloc(SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + in_size + POST_OVER_CHECK_LEN);
	if (!h) {
		return slim_nil;
	}
	p = slim_handle_lock(h);
	
#ifdef JLTUNIT_OVER_CHECK
	*((slim_int*)p) = in_size;
#endif /* JLTUNIT_OVER_CHECK */
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		TJltUnitTest_AddMallocList(self, h, in_size, JLTUNITTEST_MALLOC_TYPE_HANDLE);
	}
	
#ifdef JLTUNIT_OVER_CHECK
	JltUnitTest_MemoryTerritory(p, in_size);
#endif /* JLTUNIT_OVER_CHECK */
	
	slim_handle_unlock(h);
	return h;
}

/**
 * @brief Lock of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_h Handle for lock
 *
 * @return Address of Handle
 */
void*
TJltUnitTest_HandleLock(TJltUnitTest *self, slim_handle in_h)
{
	slim_char *p;
	/* slim_char *n; */
	
	SLIM_ASSERT(self);
	
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		/* SLIM_ASSERT(is_exists_in_malloc_list(h, JLTUNITTEST_MALLOC_TYPE_HANDLE)); */
	}
	p = slim_handle_lock(in_h);
	/* n = p + sizeof(slim_int) + PRE_OVER_CHECK_LEN; */
	return (void *)(p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
}

/**
 * @brief UnLock of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_h Handle for Unlock
 */
void
TJltUnitTest_HandleUnlock(TJltUnitTest *self, slim_handle in_h)
{
	SLIM_ASSERT(self);
	
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		/* SLIM_ASSERT(is_exists_in_malloc_list(h, JLTUNITTEST_MALLOC_TYPE_HANDLE)); */
	}
	slim_handle_unlock(in_h);
}

/**
 * @brief Locate of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_h Handle for locate
 *
 * @return Address of Handle
 */
void*
TJltUnitTest_HandleLocate(TJltUnitTest *self, slim_handle in_h)
{
	slim_char *p;
	
	SLIM_ASSERT(self);
	
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		/* SLIM_ASSERT(is_exists_in_malloc_list(h, JLTUNITTEST_MALLOC_TYPE_HANDLE)); */
	}
	p = slim_handle_locate(in_h);
	return (void *)(p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
}

/**
 * @brief UnLocate of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_h Handle for unlocate
 */
void
TJltUnitTest_HandleUnlocate(TJltUnitTest *self, slim_handle in_h)
{
	SLIM_ASSERT(self);
	
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		/* SLIM_ASSERT(is_exists_in_malloc_list(h, JLTUNITTEST_MALLOC_TYPE_HANDLE)); */
	}
	slim_handle_unlocate(in_h);
}

/**
 * @brief Free of Handle
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_h Handle for Free
 */
void
TJltUnitTest_HandleFree(TJltUnitTest *self, slim_handle in_h)
{
	slim_char *p;
	slim_char *ip;
	slim_int size;
	slim_int actual_size;
	slim_bool onlist;
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	
	if (test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		SLIM_ASSERT(TJltUnitTest_IsExistsInMallocList(self, in_h, JLTUNITTEST_MALLOC_TYPE_HANDLE));
	}
	p = slim_handle_lock(in_h);
#ifdef JLTUNIT_OVER_CHECK
	size = *((slim_int*)p);
#endif /* JLTUNIT_OVER_CHECK */
	
	onlist = TJltUnitTest_RemoveMallocList(self, in_h, JLTUNITTEST_MALLOC_TYPE_HANDLE, &actual_size);
	if (test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		TJltUnitTest_Assert(slim_nil, (slim_int)onlist, "free unmalloced memory!!!");
	}
	
#ifdef JLTUNIT_OVER_CHECK
	SLIM_ASSERT(size == actual_size);
	ip = JltUnitTest_FreeOverCheck(p, size);
#else /* !JLTUNIT_OVER_CHECK */
	size = actual_size;
	ip = p;
#endif /* !JLTUNIT_OVER_CHECK */
	
	if (onlist) {
		slim_memset(ip, OVER_CHECK_WORD, (PRE_OVER_CHECK_LEN + size + POST_OVER_CHECK_LEN));
	}
	
	slim_handle_unlock(in_h);
	if (!test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		slim_handle_free(in_h);
	}
}

/**
 * @brief Securing of area
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_size Size of area
 *
 * @return Address in secured area
 */
void*
TJltUnitTest_Malloc(TJltUnitTest *self, slim_int in_size)
{
	slim_char *p;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self);


	ret_bool = TJltUnitTest_MallocRestCountChk(self, in_size);
	if (!ret_bool) {
		return slim_nil;
	}
	
	p = (slim_char*)slim_memory_alloc(SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + in_size + POST_OVER_CHECK_LEN);
	if (!p) {
		return slim_nil;
	}
	
#ifdef JLTUNIT_OVER_CHECK
	*((slim_int*)p) = in_size;
#endif /* JLTUNIT_OVER_CHECK */
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		TJltUnitTest_AddMallocList(self, p, in_size, JLTUNITTEST_MALLOC_TYPE_POINTER);
	}
	
#ifdef JLTUNIT_OVER_CHECK
	JltUnitTest_MemoryTerritory(p, in_size);
#endif /* JLTUNIT_OVER_CHECK */
	
	return (void*)(p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
}

/**
 * @brief Security and initialization of area
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_size Size of area
 *
 * @return Address in secured area
 */
void*
TJltUnitTest_ZeroMalloc(TJltUnitTest *self, slim_int in_size)
{
	slim_char *p;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self);


	ret_bool = TJltUnitTest_MallocRestCountChk(self, in_size);
	if (!ret_bool) {
		return slim_nil;
	}
	
	p = (slim_char*)slim_memory_zeroalloc(SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + in_size + POST_OVER_CHECK_LEN);
	if (!p) {
		return slim_nil;
	}
	
#ifdef JLTUNIT_OVER_CHECK
	*((slim_int*)p) = in_size;
#endif /* JLTUNIT_OVER_CHECK */
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		TJltUnitTest_AddMallocList(self, p, in_size, JLTUNITTEST_MALLOC_TYPE_POINTER);
	}
	
#ifdef JLTUNIT_OVER_CHECK
	JltUnitTest_MemoryTerritory(p, in_size);
#endif /* JLTUNIT_OVER_CHECK */
	
	return (void*)(p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
}

/**
 * @brief Re-Securing of area
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_p Address of area
 *
 * @param[in] in_size Size of area
 *
 * @return Address in secured area
 */
void*
TJltUnitTest_Realloc(TJltUnitTest *self, void *in_ptr, slim_int in_size)
{
	slim_char *src_p;
	slim_char *dst_p;
	slim_bool ret_bool;
#ifdef JLTUNIT_OVER_CHECK
	slim_int  size;
#endif /* JLTUNIT_OVER_CHECK */
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_ptr);
	SLIM_ASSERT(in_size >= 0);

	test_context = TJltUnitTest_GetContext(self);

	ret_bool = TJltUnitTest_MallocRestCountChk(self, in_size);
	if (!ret_bool) {
		return slim_nil;
	}
	
	src_p = ((slim_char*)in_ptr) - (SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
#ifdef JLTUNIT_OVER_CHECK
	size = *((slim_int*)src_p);
	
	(void)JltUnitTest_FreeOverCheck(src_p, size);
#endif /* JLTUNIT_OVER_CHECK */
	
	dst_p = (slim_char*)slim_memory_realloc(src_p, SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + in_size + POST_OVER_CHECK_LEN);
	if (!dst_p) {
		return slim_nil;
	}
	
#ifdef JLTUNIT_OVER_CHECK
	*((slim_int*)dst_p) = in_size;
#endif /* JLTUNIT_OVER_CHECK */
	if (TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus) {
		ret_bool = TJltUnitTest_ModMallocList(self, src_p, dst_p, in_size, JLTUNITTEST_MALLOC_TYPE_POINTER);
		TJltUnitTest_Assert(slim_nil, (slim_int)ret_bool, "Realloc unmalloced memory!!!");
	}
	
#ifdef JLTUNIT_OVER_CHECK
	JltUnitTest_MemoryTerritory(dst_p, in_size);
#endif /* JLTUNIT_OVER_CHECK */
	
	return (void*)(dst_p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
}

/**
 * @brief Opening of area
 *
 * @param[in] self Information on test case
 *
 * @param[in,out] Opened area
 *
 * @param[in] in_size Size of area
 */
void
TJltUnitTest_Free(TJltUnitTest *self, void *in_ptr)
{
	slim_char *p;
	slim_char *ip;
	slim_int size;
	slim_int actual_size;
	slim_bool onlist;
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_ptr);
	
	test_context = TJltUnitTest_GetContext(self);
	
	p = ((slim_char*)in_ptr) - (SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN);
#ifdef JLTUNIT_OVER_CHECK
	size = *((slim_int*)p);
#endif /* JLTUNIT_OVER_CHECK */
	
	onlist = TJltUnitTest_RemoveMallocList(self, p, JLTUNITTEST_MALLOC_TYPE_POINTER, &actual_size);
	if (test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		TJltUnitTest_Assert(slim_nil, (slim_int)onlist, "free unmalloced memory!!!");
	}
	
#ifdef JLTUNIT_OVER_CHECK
	SLIM_ASSERT(size == actual_size);
	ip = JltUnitTest_FreeOverCheck(p, size);
#else /* !JLTUNIT_OVER_CHECK */
	size = actual_size;
	ip = p;
#endif /* !JLTUNIT_OVER_CHECK */
	
	if (onlist) {
		slim_memset(ip, OVER_CHECK_WORD, (PRE_OVER_CHECK_LEN + size + POST_OVER_CHECK_LEN));
	} else if (!test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		slim_memory_free(p);
	}
}

/**
 * @brief The dump of the area is displayed. 
 * 
 * @param[in] self Information on test case
 *
 * @param[in] in_dump  Dump display flag
 *
 * @return Number of displays 
 */
slim_int
TJltUnitTest_MallocDump(TJltUnitTest *self, slim_bool in_dump)
{
	slim_int c = 0;
	struct malloc_entry_t **entry = &TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocList;
	
	SLIM_ASSERT(self);
	
	while ( *entry ) {
		if ( !(*entry)->fFreed ) {
			if ( in_dump ) {
				slim_char *type = ((*entry)->fType) == JLTUNITTEST_MALLOC_TYPE_HANDLE ? SLIM_T("HANDLE") : SLIM_T("POINTER");
				JLTUNIT_DP(("::::JltUnitTest::::     [MallocDump] %s size=%d p=0x%x", type, (*entry)->fSize, (*entry)->fP));
			}
			c++;
		}
		entry = &(*entry)->fNext;
	}
	return c;
}

void
TJltUnitTest_MallocCheckStart(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	test_context->fSuiteContext->fMemory->fMallocCheckStatus = slim_true;
	test_context->fSuiteContext->fMemory->fMallocRestCount = -1;
}

static void
TJltUnitTest_MallocCheckEnd(TJltUnitTest *self)
{
	slim_int n;
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	test_context->fSuiteContext->fMemory->fMallocCheckStatus = slim_false;
	n = TJltUnitTest_MallocDump(self, slim_true);
	if (n != 0) {
		test_context->fSuiteContext->fStep = n;
		TJltUnitTest_ErrorMemory(self, 0, "memory leak detect!!!");
	}
	TJltUnitTest_ClearMallocList(self);
	test_context->fSuiteContext->fMemory->fMallocRestCount = -1;
}

void
TJltUnitTest_SetCanMallocCount(TJltUnitTest *self, slim_int in_n)
{
	TJltUnitTestContext *test_context;
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	
	if (test_context->fSuiteContext->fMemory->fMallocCheckStatus) {
		test_context->fSuiteContext->fMemory->fMallocRestCount = in_n;
	}
}

/**
 * @brief The flag is set in fMallocCheckStatus. 
 *
 * @param[out] self Information on test case
 *
 * @param[in] in_flg Check Flag
 */
void
TJltUnitTest_EnableMallocCheck(TJltUnitTest *self, slim_bool in_flg)
{
	SLIM_ASSERT(self);
	
	TJltUnitTest_GetContext(self)->fSuiteContext->fMemory->fMallocCheckStatus = in_flg;
}

static const slim_char*
JltUnitTest_AltAssertFilenamePrefixIndex(slim_char *in_filename)
{
	slim_int i, len;
	
	SLIM_ASSERT(in_filename);
	
	len = slim_strlen(in_filename);
	for (i = len-1; 0 <= i; i--) {
		if (in_filename[i] == SLIM_C('/') || in_filename[i] == SLIM_C('\\')) {
			return &in_filename[i+1];
		}
	}
	return in_filename;
}

void
TJltUnitTest_Assert(TJltUnitTest *self, slim_int in_verbosity, slim_char* in_msg)
{
	TJltUnitTestContext *test_context;
	slim_char *suite_name;
	slim_char *case_name;
	
	SLIM_ASSERT(in_msg);
	
	if (self) {
		test_context = TJltUnitTest_GetContext(self);
		test_context->fTotalCount++;
	}
	if (!in_verbosity) {
		if (self) {
			test_context = TJltUnitTest_GetContext(self);
			suite_name = TString_Lock(test_context->fSuiteContext->fSuiteName);
			case_name = TString_Lock(test_context->fSuiteContext->fCaseName);
			JLTUNIT_DP(("::::JltUnitTest::::     ##### ERROR ##### [\"%s\"] at module=\"%s\" test=\"%s\" step=%d",
					   in_msg, suite_name, case_name, test_context->fSuiteContext->fStep));
			TString_Unlock(test_context->fSuiteContext->fCaseName);
			TString_Unlock(test_context->fSuiteContext->fSuiteName);
			test_context->fFailCount++;
		}
		else {
			JLTUNIT_DP(("::::JltUnitTest::::     ##### ERROR ##### [\"%s\"] at module=\"%s\" test=\"%s\" step=%d",
					   in_msg, "", "", -1));
		}
		SLIM_ASSERT(0);
	}
	
}

static void
TJltUnitTest_ErrorMemory(TJltUnitTest *self, slim_int in_verbosity, slim_char *in_msg)
{
	TJltUnitTestContext *test_context;
	slim_char *suite_name;
	slim_char *case_name;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_msg);
	
	test_context = TJltUnitTest_GetContext(self);
	
	if ( !in_verbosity ) {
		suite_name = TString_Lock(test_context->fSuiteContext->fSuiteName);
		case_name = TString_Lock(test_context->fSuiteContext->fCaseName);
		JLTUNIT_DP(("::::JltUnitTest::::     ##### ERROR MEMORY ##### [\"%s\"] at module=\"%s\" test=\"%s\" step=%d",
					in_msg, suite_name, case_name, test_context->fSuiteContext->fStep));
		TString_Unlock(test_context->fSuiteContext->fCaseName);
		TString_Unlock(test_context->fSuiteContext->fSuiteName);
		SLIM_ASSERT(0);
	}
}

void
JltUnitTest_Start()
{
	JLTUNIT_DP((":::: JltUnitTest START ::::"));
}

void
JltUnitTest_End()
{
	JLTUNIT_DP((":::: JltUnitTest DONE ::::"));
}

void
TJltUnitTest_Invoked(TJltUnitTest *self, TJltUnitTestEntryProc in_proc)
{
	TJltUnitTestCBInfo *cb_info;
	TOpaqueList *list;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_proc);
	
	cb_info = (TJltUnitTestCBInfo*)slim_memory_alloc(sizeof(TJltUnitTestCBInfo));
	if (!cb_info) {
		SLIM_ASSERT(0);
	}
	
	cb_info->fProc = in_proc;
	
	list = &TJltUnitTest_GetContext(self)->fSuiteContext->fInvokedCBList;
	if (!TOpaqueList_Append(list, (slim_opaque)cb_info)) {
		slim_memory_free(cb_info);
		SLIM_ASSERT(0);
	}
}

void
TJltUnitTest_AssertInvoked(TJltUnitTest *self, TJltUnitTestEntryProc in_proc)
{
	TJltUnitTestCBInfo *cb_info;
	TOpaqueList *list;
	slim_pix pix;
	slim_bool found;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_proc);
	
	list = &TJltUnitTest_GetContext(self)->fSuiteContext->fInvokedCBList;
	pix = TOpaqueList_First(list);
	found = slim_false;
	while (pix) {
		cb_info = (TJltUnitTestCBInfo*)TOpaqueList_GetItem(list, pix);
		if (cb_info->fProc == in_proc) {
			slim_memory_free(cb_info);
			TOpaqueList_Remove(list, pix);
			found = slim_true;
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	
	if (!found) {
		TJltUnitTest_Assert(self, 0, "The callback function is not called!!!");
	}
}

void
TJltUnitTest_TestSuiteStart(TJltUnitTest *self, slim_char *in_filename, slim_int in_line)
{
	const slim_char *f;
	TJltUnitTestContext *test_context;
	slim_char *suite_name;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_filename);
	
	test_context = TJltUnitTest_GetContext(self);
	
	f = JltUnitTest_AltAssertFilenamePrefixIndex(in_filename);
	suite_name = TString_Lock(test_context->fSuiteContext->fSuiteName);
	JLTUNIT_DP(("::::JltUnitTest:::: [[[[[[[[[ TEST SUITE -> %s ]]]]]]]]] at %s %d",
			   suite_name, f, in_line));
	TString_Unlock(test_context->fSuiteContext->fSuiteName);
}

void
TJltUnitTest_TestSuiteEnd(TJltUnitTest *self)
{
	SLIM_ASSERT(self);
}

void
TJltUnitTest_TestCaseStart(TJltUnitTest *self, slim_char *in_testname, slim_char *in_filename, slim_int in_line)
{
	const slim_char *f;
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_testname);
	SLIM_ASSERT(in_filename);
	
	test_context = TJltUnitTest_GetContext(self);
	
	f = JltUnitTest_AltAssertFilenamePrefixIndex(in_filename);
	JLTUNIT_DP(("::::JltUnitTest::::   ========= TEST CASE -> %s ========= at %s %d", in_testname, f, in_line));
	test_context->fSuiteContext->fCaseName = String_NewCS(in_testname);
	SLIM_ASSERT(test_context->fSuiteContext->fCaseName);
	
	TJltUnitTest_MallocCheckStart(self);
}

void
TJltUnitTest_TestCaseEnd(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context;
	TOpaqueList *list;
	slim_bool ret;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	
	TJltUnitTest_MallocCheckEnd(self);
	
	/* Finalize of TJltUnitTestCBInfo */
	list = &test_context->fSuiteContext->fInvokedCBList;
	ret = TSpecList_IsEmpty(list);
	if (!ret) {
		TJltUnitTest_ClearCBInfoList(self);
		TJltUnitTest_Assert(self, 0, "The callback sequence is inconsistent!!!");
	}
	
	/* Clearness of TJltUnitTestSuiteContext */
	TString_Delete(test_context->fSuiteContext->fCaseName);
	test_context->fSuiteContext->fCaseName = slim_nil;
	test_context->fSuiteContext->fStep = 0;
}

static slim_bool
TJltUnitTest_MallocRestCountChk(TJltUnitTest *self,
								slim_int in_size)
{
	TJltUnitTestContext *test_context;
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);

	if (in_size & 0x80000000) {
		return slim_false;
	}
	
	if (test_context->fSuiteContext->fMemory->fMallocRestCount >= 0) {
		if (test_context->fSuiteContext->fMemory->fMallocRestCount == 0) {
			return slim_false;
		}
		test_context->fSuiteContext->fMemory->fMallocRestCount--;
	}
	
	return slim_true;
}

#ifdef JLTUNIT_OVER_CHECK
static void
JltUnitTest_MemoryTerritory(slim_char *in_p,
							 slim_int in_size)
{
	slim_char *cp;
	
	SLIM_ASSERT(in_p);
	SLIM_ASSERT(in_size >= 0);
	cp = in_p;
	cp += SIZE_OVER_CHECK_LEN;
	
	slim_memset(cp, OVER_CHECK_WORD, PRE_OVER_CHECK_LEN);
	cp += PRE_OVER_CHECK_LEN + in_size;
	slim_memset(cp, OVER_CHECK_WORD, POST_OVER_CHECK_LEN);
}

static slim_char*
JltUnitTest_FreeOverCheck(slim_char *in_p, slim_int in_size)
{
	slim_char *ip, *end_p;
	
	SLIM_ASSERT(in_p);
	SLIM_ASSERT(in_size >= 0);
	ip = (in_p + SIZE_OVER_CHECK_LEN);
	end_p = ((slim_char*)ip + PRE_OVER_CHECK_LEN);
	while (ip < end_p) {
		if (*ip != OVER_CHECK_WORD) {
			TJltUnitTest_Assert(slim_nil, 0, "memory overrun detect!!! (0)");
			break;
		}
		ip++;
	}
	
	ip = (in_p + SIZE_OVER_CHECK_LEN + PRE_OVER_CHECK_LEN + in_size);
	end_p = ((slim_char*)ip + POST_OVER_CHECK_LEN);
	while (ip < end_p) {
		if (*ip != OVER_CHECK_WORD) {
			TJltUnitTest_Assert(slim_nil, 0, "memory overrun detect!!! (1)");
			break;
		}
		ip++;
	}
	return (in_p + SIZE_OVER_CHECK_LEN);
}
#endif /* JLTUNIT_OVER_CHECK */

/**
 * @brief Acquisition of address of fParam
 *
 * @param[in] self Information on test case
 *
 * @return Address of fparam
 */
void *
TJltUnitTest_GetParam(TJltUnitTest *self)
{
	SLIM_ASSERT(self);
	return self->fParam;
}

/**
 * @brief Address setting to fParam		
 *
 * @param[out] self Information on test case
 *
 * @param[in] Address of fparam
 */
void
TJltUnitTest_SetParam(TJltUnitTest *self, void *in_param)
{
	SLIM_ASSERT(self);
	self->fParam = (TJltUnitTestParam *)in_param;
}

/**
 * @brief Acquisition of address of fCaseParam
 *
 * @param[in] self Information on test case
 *
 * @return Address of fparam
 */
void *
TJltUnitTest_GetCaseParam(TJltUnitTest *self)
{
	SLIM_ASSERT(self);
	return self->fCaseParam;
}

/**
 * @brief Address setting to fCaseParam		
 *
 * @param[out] self Information on test case
 *
 * @param[in] Address of fCaseparam
 */
void
TJltUnitTest_SetCaseParam(TJltUnitTest *self, void *in_param)
{
	SLIM_ASSERT(self);
	self->fCaseParam = (TJltUnitTestCaseParam *)in_param;
}

#endif /* JLTUNIT_TEST */

/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/

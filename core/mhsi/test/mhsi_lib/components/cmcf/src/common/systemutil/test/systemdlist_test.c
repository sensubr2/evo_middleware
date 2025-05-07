/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.

 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */
#include <CUnit.h>
#include <string.h>

#include "systemutil_ctx.h"
#include "systemutil_dlist.h"

#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "diag_log.h"

#ifdef SYSTEMUTIL_TRUSTED_CLIENT
#define SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
#endif

#if 0
#ifdef CU_ASSERT_FALSE
#undef CU_ASSERT_FALSE
#define CU_ASSERT_FALSE(cond) \
    do { bool temp = !(cond); CU_ASSERT_TRUE(temp); } while 0
#endif
#endif

MEMMAN_API_MemoryPoolHandle *gMyOwnMemoryPool;
SYSTEMUTIL_CTX_Context gContext, gContextNoMemory, gContextFreeUnsuccessful;
DIAG_LOG_uiSegmentId_t gMyOwnSegmentId;
DIAG_CMN_tRPCTable_t *gptRPCTable = NULL;

#define MY_OWN_SEGMENT_NAME "TEST_DLIST"

/* Added for porting from fusion to evolution */
#define MEMMAN_API_MemoryPoolCreateP(_a, _b, _c, _d, _e, _f, _g)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, _b, _d, _e)

#define MEMMAN_API_GetMemorySizeP(a_, b_)\
            (uint32_t)APIGetUnfragSizeInPartition((a_)->partition_tag)

#define MEMMAN_API_CheckMemoryP(_a_, _b_)\
            ((SYSTEM_STATUS) MEMMAN_API_STATUS_OK)

int systemdlist_test_main(void);

void testCreateDestroy(void);
void testNodeCreateNodeDestroy(void);
void    testNodeInitNodeCleanup(void);
void testAppend(void);
void testPrepend(void);
void testInit(void);
void testTerm(void);
void testSort(void);
void testSortWithUserData(void);
void testTransfer(void);
void testExtract(void);
void testMerge(void);
void testMergeWithUserData(void);
void generalTests(void);
int32_t add_SYSTEMUTIL_DLIST_Tests(CU_pSuite pSuite);

static char testString1[] = "azertyuiopqsdfghjklmwxcvbn";
static char testString2[] = "acegikmoqsuwy";
static char testString3[] = "bdfhjlnprtvxz";
static char testString4[] = "cbadfeacdfeb";

static char *getFromString(char *src, int pos);

static void displayNode(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  lnode, void *context);

static void processNode2(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  lnode, void *context);

static int32_t comparenodes2(const void *key1, const void *key2);
static int32_t compare_wud(const void *key1, const void *key2, uint32_t user_data);
static int32_t matchnodes(const void *data, const void *key);
static int32_t match_wud(const void *data, const void *key, uint32_t user_data);

static char *my_strncat(char *s1, const char *s2, size_t n);

static void ListToString(SYSTEMUTIL_DLIST_List_t  list, char *dst, int size);

void   *myOwnMalloc(uint32_t size);
void   *myOwnMallocNoMemory(uint32_t size);
SYSTEM_STATUS myOwnFree(void *ptr);
SYSTEM_STATUS myOwnFreeUnsuccessful(void *ptr);
int     myOwnPrintMsg(char *msg);
int     myOwnPrintErr(char *msg);
int     initDListSuite(void);
int     termDListSuite(void);

static char *getFromString(char *src, int pos)
{
    char   *buf = (char *) malloc(2);  /* TODO use MEMMAN */

    /* TODO so far, the data items are never freed. This shall be done in a later version */
    buf[0] = src[pos];
    buf[1] = '\0';
    return buf;
}

static void displayNode(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  lnode, void *context)
{
    char   *data = (char *) SYSTEMUTIL_DLIST_NodeGet(lnode);

    CU_ASSERT_PTR_NOT_NULL(data);
    printf("%s node data: %s\n", (char *) context, data);
}

static void processNode2(const SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  lnode, void *context)
{
    char   *data = (char *) SYSTEMUTIL_DLIST_NodeGet(lnode);

    assert(data);
    (void) my_strncat((char *) context, data, 1);
}

static int32_t comparenodes2(const void *key1, const void *key2)
{
    return strncmp(key1, key2, 1U);
}

static int32_t compare_wud(const void *key1, const void *key2, uint32_t user_data)
{
    return strncmp(key1, key2, 1U);
}

static int32_t matchnodes(const void *data, const void *key)
{
    return strncmp(data, key, 1U);
}

static int32_t match_wud(const void *data, const void *key, uint32_t user_data)
{
    return strncmp(data, key, 1U);
}

static void ListToString(SYSTEMUTIL_DLIST_List_t  list, char *dst, int size)
{
    memset(dst, 0, (size_t) size);
    (void) SYSTEMUTIL_DLIST_Process(list, dst, processNode2);
}

static char *my_strncat(char *s1, const char *s2, size_t n)
{
    char   *s = s1;

    while (*s1 != 0)
    {
        s1++;
    }
    while ((n-- != 0) && (*s1++ = *s2++))
    {
        if (n == 0)
        {
            *s1 = '\0';
        }
    }
    return s;
}

void   *myOwnMalloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(gMyOwnMemoryPool, size);
}

void   *myOwnMallocNoMemory(uint32_t size)
{
    return NULL;
}

SYSTEM_STATUS myOwnFree(void *ptr)
{
    return MEMMAN_API_FreeStaticP(gMyOwnMemoryPool, ptr);
}

SYSTEM_STATUS myOwnFreeUnsuccessful(void *ptr)
{
    (void) MEMMAN_API_FreeStaticP(gMyOwnMemoryPool, ptr);
    return SYSTEMUTIL_STATUS_FAILED;
}
int myOwnPrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("myOwnPrintMsg");
    DIAG_LOG_INFO(gMyOwnSegmentId, ("%s", msg));
    return 0;
}
int myOwnPrintErr(char *msg)
{
    DIAG_DECLARE_FUNCTION("myOwnPrintErr");
    DIAG_LOG_ERROR(gMyOwnSegmentId, ("%s", msg));
    return 0;
}

int initDListSuite(void)
{
    SYSTEM_STATUS status;
#ifdef DIAG_RELEASE
    uint32_t traceSettings;
#endif /* DIAG_RELEASE */

#ifdef DIAG_RELEASE
    /* Init DIAG and create client segment */
    (void) DIAG_LOG_Init();
    (void) DIAG_LOG_RegisterTraceSegment(MY_OWN_SEGMENT_NAME, strlen(MY_OWN_SEGMENT_NAME), gptRPCTable,
            &gMyOwnSegmentId);
    (void) DIAG_LOG_FormatTraceSegment(gMyOwnSegmentId, "", "", " %f@%l");
    traceSettings =
        (uint32_t) DIAG_CMN_TRACE_FN_ENTRY | (uint32_t) DIAG_CMN_TRACE_FN_EXIT | (uint32_t) DIAG_CMN_TRACE_RETURN |
        (uint32_t) DIAG_CMN_TRACE_PARAMS | (uint32_t) DIAG_CMN_TRACE_INFO | (uint32_t) DIAG_CMN_TRACE_WARN | (uint32_t) DIAG_CMN_TRACE_ERROR
        | (uint32_t) DIAG_CMN_TRACE_FATAL;
    (void) DIAG_LOG_SetTraceSettings(gMyOwnSegmentId, traceSettings);
#endif /* DIAG_RELEASE */

    /* Init MEMMAN and create client pool */
    (void) MEMMAN_API_Init();
    status =
        MEMMAN_API_MemoryPoolCreateP(&gMyOwnMemoryPool, "DLIST tests", 0U, NULL, 4096U,
                MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U);


    /* Create SYSTEMUTIL context */
    (void) SYSTEMUTIL_CTX_ContextCreate(&gContext, myOwnMalloc, myOwnFree, myOwnPrintMsg,
            myOwnPrintErr);
    (void) SYSTEMUTIL_CTX_ContextCreate(&gContextNoMemory, myOwnMallocNoMemory, myOwnFree,
            myOwnPrintMsg, myOwnPrintErr);
    (void) SYSTEMUTIL_CTX_ContextCreate(&gContextFreeUnsuccessful, myOwnMalloc,
            myOwnFreeUnsuccessful, myOwnPrintMsg, myOwnPrintErr);
    return 0;
}
int termDListSuite(void)
{
    (void) DIAG_LOG_Term();
    (void) MEMMAN_API_Term();
    return 0;
}

/**
 * @brief testInit
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.1
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testInit(void)
{
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_DLIST_Init());
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_DLIST_Init());
}

/**
 * @brief testTerm
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.14
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testTerm(void)
{
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_DLIST_Term());
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_DLIST_Term());
}

/**
 * @brief testCreateDestroy
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.2
  *  \li \b REQUIREMENTS 201581 201587 201588
  *  @endif
  *
 **/
void testCreateDestroy(void)
{
    /* test Create and Destroy */
    SYSTEM_STATUS status;
    int     dummy;
    bool    result;
    SYSTEMUTIL_DLIST_Count_t count;

    SYSTEMUTIL_CTX_Context notAContext = (SYSTEMUTIL_CTX_Context) & dummy;
    SYSTEMUTIL_CTX_Context unalignedContext = (SYSTEMUTIL_CTX_Context) ((uint8_t *) gContext + 4);
    SYSTEMUTIL_DLIST_List_t list;
    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);

    /* Create, error cases */
    status = SYSTEMUTIL_DLIST_Create(NULL, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Create(&list, NULL, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Create(&list, notAContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);
    status = SYSTEMUTIL_DLIST_Create(&list, unalignedContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);
    status = SYSTEMUTIL_DLIST_Create(&list, gContextNoMemory, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NO_MEMORY);

    /* Create, nominal case */
    status = SYSTEMUTIL_DLIST_Create(&list, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list);

    /* do some checks on the newly created (empty) list */
    status = SYSTEMUTIL_DLIST_IsEmpty(list, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);
    status = SYSTEMUTIL_DLIST_Count(list, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Count(NULL, &count);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Count(list, &count);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(count, 0U);
    status = SYSTEMUTIL_DLIST_Verify(list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Destroy, nominal case */
    status = SYSTEMUTIL_DLIST_Destroy(list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Destroy, error cases */
    status = SYSTEMUTIL_DLIST_Destroy(NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Create(&list, gContextFreeUnsuccessful, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list);
    status = SYSTEMUTIL_DLIST_Destroy(list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_FAILED);

    /* TODO The NOT_EMPTY case shall be tested somewhere else */
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    };
}

/**
 * @brief testNodeCreateNodeDestroy
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.3
  *  \li \b REQUIREMENTS 201581 201587 201588
  *  @endif
  *
 **/
void testNodeCreateNodeDestroy(void)
{
    /* test NodeCreate and NodeDestroy */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_ListNode_t lnode;
    int     dummy;

    SYSTEMUTIL_CTX_Context notAContext = (SYSTEMUTIL_CTX_Context) & dummy;
    SYSTEMUTIL_CTX_Context unalignedContext = (SYSTEMUTIL_CTX_Context) ((uint8_t *) gContext + 4);
    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);

    /* NodeCreate, error cases */
    status = SYSTEMUTIL_DLIST_NodeCreate(NULL, gContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, NULL, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, notAContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, unalignedContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContextNoMemory, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NO_MEMORY);

    /* NodeCreate, nominal case */
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(lnode);

    /* NodeCleanup on a static node */
    status = SYSTEMUTIL_DLIST_NodeCleanup(lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* NodeDestroy, nominal case */
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* NodeDestroy, error cases */
    status = SYSTEMUTIL_DLIST_NodeDestroy(NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContextFreeUnsuccessful, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(lnode);
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_FAILED);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    };
}

/**
 * @brief testNodeInitNodeCleanup
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.4
  *  \li \b REQUIREMENTS 201581 201587 201588
  *  @endif
  *
 **/
void testNodeInitNodeCleanup(void)
{
    SYSTEM_STATUS status;
    struct SYSTEMUTIL_DLIST_ListNodeTag lnode;
    int     dummy;

    SYSTEMUTIL_CTX_Context notAContext = (SYSTEMUTIL_CTX_Context) & dummy;
    SYSTEMUTIL_CTX_Context unalignedContext = (SYSTEMUTIL_CTX_Context) ((uint8_t *) gContext + 4);
    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);

    /* Create MEMMAN allocator to allocate the nodes */

    /* NodeInit, error cases */
    status = SYSTEMUTIL_DLIST_NodeInit(NULL, gContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode, NULL, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode, notAContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode, unalignedContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* NodeInit, nominal case */
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode, gContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* NodeInit, a second time */
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode, gContext, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);

    /* NodeDestroy on a static node */
    status = SYSTEMUTIL_DLIST_NodeDestroy(&lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* NodeCleanup, nominal case */
    status = SYSTEMUTIL_DLIST_NodeCleanup(&lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* NodeCleanup, a second time */
    status = SYSTEMUTIL_DLIST_NodeCleanup(&lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* NodeCleanup, error cases */
    status = SYSTEMUTIL_DLIST_NodeCleanup(NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)
    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    };
}

/**
 * @brief testAppend
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.5
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testAppend(void)
{

    /* Test Append */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);

    /* Create a first node */
    pos = 0;
    data = getFromString(testString1, pos);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Append, error cases */
    status = SYSTEMUTIL_DLIST_Append(NULL, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Append(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Append(list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Append(list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);
    status = SYSTEMUTIL_DLIST_Append(list2, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_IN_USE);
#endif
    /* Nominal case */

    /* create some nodes, and append them to the list */
    for (pos = 1; pos < (int) strlen(testString1); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* display list */
    (void) SYSTEMUTIL_DLIST_Process(list1, "test append: node value: ", displayNode);

    /* check results */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopqsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}

/**
 * @brief testPrepend
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.6
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testPrepend(void)
{

    /* Test Prepend */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);

    /* Create a first node */
    pos = 0;
    data = getFromString(testString1, pos);
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Prepend, error cases */
    status = SYSTEMUTIL_DLIST_Prepend(NULL, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Prepend(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Prepend(list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Prepend(list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);
    status = SYSTEMUTIL_DLIST_Prepend(list2, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_IN_USE);
#endif
    /* Nominal case */

    /* create some nodes, and prepend them to the list */
    for (pos = 1; pos < (int) strlen(testString1); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Prepend(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Prev(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Next(list1, lnode));
        }
    }

    /* display list */
    (void) SYSTEMUTIL_DLIST_Process(list1, "test prepend: node value: ", displayNode);

    /* check results */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "nbvcxwmlkjhgfdsqpoiuytreza"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}

/**
 * @brief testSort
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.7
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testSort(void)
{
    /* Test Sort */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, sorted_list;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];
    bool    result;

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&sorted_list, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(sorted_list);

    /* create some nodes, and append them to the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* InsertSorted error cases */
    status = SYSTEMUTIL_DLIST_InsertSorted(NULL, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, NULL, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, lnode, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);
    status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_IN_USE);
#endif

    /* InsertSortedNoDupes error cases */
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(NULL, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(list1, NULL, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(list1, lnode, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(list1, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_IN_USE);
#endif

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopqsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Sort list */
    status = SYSTEMUTIL_DLIST_IsSorted(list1, comparenodes2, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);
    status = SYSTEMUTIL_DLIST_Sort(list1, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_IsSorted(list1, comparenodes2, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Same test, with InsertSorted */

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)

    {
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Same test, with InsertSortedNoDupes */

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)

    {
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(sorted_list, lnode, comparenodes2);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* unsorted list error case */
    lnode = SYSTEMUTIL_DLIST_Last(sorted_list);
    CU_ASSERT_PTR_NOT_NULL(lnode);
    status = SYSTEMUTIL_DLIST_Remove(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Prepend(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    lnode = SYSTEMUTIL_DLIST_Last(sorted_list);
    CU_ASSERT_PTR_NOT_NULL(lnode);
    status = SYSTEMUTIL_DLIST_Remove(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
    status = SYSTEMUTIL_DLIST_InsertSortedNoDupes(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif
    /* re-insert, just to allow node de-allocation */
    status = SYSTEMUTIL_DLIST_Prepend(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Another InsertSorted test case*/

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString4); pos++)

    {
        data = getFromString(testString4, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "aabbccddeeff"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Another InsertSorted test case*/

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString4); pos++)

    {
        data = getFromString(testString4, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        if(SYSTEMUTIL_STATUS_ALREADY_DONE == SYSTEMUTIL_DLIST_InsertSortedNoDupes(sorted_list, lnode, comparenodes2))
        {
            /* Duplicated node */
            (void) SYSTEMUTIL_DLIST_NodeDestroy(lnode);
        }
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdef"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)
    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}


/**
 * @brief testSortWithUserData
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.8
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testSortWithUserData(void)
{
    /* Test Sort */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, sorted_list;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void *data;
    int  pos;
    char resultString[80];
    bool result;

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&sorted_list, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(sorted_list);

    /* create some nodes, and append them to the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)
    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)
        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* InsertSortedWithUserData error cases */
    status = SYSTEMUTIL_DLIST_InsertSorted(NULL, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, NULL, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, lnode, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_InsertSorted(list1, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_ALREADY_DONE);
    status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_IN_USE);
#endif

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopqsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Sort list */
    status = SYSTEMUTIL_DLIST_IsSortedWithUserData(list1, compare_wud, &result, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);
    status = SYSTEMUTIL_DLIST_SortWithUserData(list1, compare_wud, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_IsSortedWithUserData(list1, compare_wud, &result, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Same test, with InsertSortedWithUserData */

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)

    {
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* unsorted list error case */
    lnode = SYSTEMUTIL_DLIST_Last(sorted_list);
    CU_ASSERT_PTR_NOT_NULL(lnode);
    status = SYSTEMUTIL_DLIST_Remove(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Prepend(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    lnode = SYSTEMUTIL_DLIST_Last(sorted_list);
    CU_ASSERT_PTR_NOT_NULL(lnode);
    status = SYSTEMUTIL_DLIST_Remove(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif
    /* re-insert, just to allow node de-allocation */
    status = SYSTEMUTIL_DLIST_Prepend(sorted_list, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Another InsertSortedWithUserData test case*/

    /* create some nodes, and insert them into the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString4); pos++)
    {
        data = getFromString(testString4, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_InsertSorted(sorted_list, lnode, comparenodes2);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Check result */
    ListToString(sorted_list, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "aabbccddeeff"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(sorted_list);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}




/**
 * @brief testTransfer
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.9
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testTransfer(void)
{

    /* Test Transfer */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];

    bool    found;
    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list2);

    /* create some nodes, and append them to the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)
    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopqsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Find the 'q' node */
    lnode = SYSTEMUTIL_DLIST_First(list1);
    found = false;
    while (!found && (lnode != SYSTEMUTIL_DLIST_Last(list1)))
    {
        data = SYSTEMUTIL_DLIST_NodeGet(lnode);
        CU_ASSERT_PTR_NOT_NULL(data);
        found = (((char *) data)[0] == 'q');
        if (found)
        {
            break;
        }
        lnode = SYSTEMUTIL_DLIST_Next(list1, lnode);
    }
    CU_ASSERT(found);

    /* Transfer, error cases */
    status = SYSTEMUTIL_DLIST_Transfer(NULL, list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Transfer(list2, NULL, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Transfer(list2, list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Transfer(list1, list2, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif

    /* Transfer, nominal case */
    status = SYSTEMUTIL_DLIST_Transfer(list2, list1, lnode);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "qsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Test the NOT_EMPTY case here */
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NOT_EMPTY);
    status = SYSTEMUTIL_DLIST_DestroyNodes(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* do it twice */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}

/**
 * @brief testExtract
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.10
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testExtract(void)
{

    /* Test Extract */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev, lnode1, lnode2;
    void   *data;

    bool found;
    int  pos;
    char resultString[80];

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list2);

    /* create some nodes, and append them to the list */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString1); pos++)
    {
        lnode_prev = lnode;
        data = getFromString(testString1, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopqsdfghjklmwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Find the 'q' node */
    lnode1 = SYSTEMUTIL_DLIST_First(list1);
    found = false;
    while (!found && (lnode1 != SYSTEMUTIL_DLIST_Last(list1)))
    {
        data = SYSTEMUTIL_DLIST_NodeGet(lnode1);
        CU_ASSERT_PTR_NOT_NULL(data);
        found = (((char *) data)[0] == 'q');
        if (found)
        {
            break;
        }
        lnode1 = SYSTEMUTIL_DLIST_Next(list1, lnode1);
    }
    CU_ASSERT(found);

    /* Find the 'm' node */
    lnode2 = lnode1;
    found = false;
    while (!found && (lnode2 != SYSTEMUTIL_DLIST_Last(list1)))
    {
        data = SYSTEMUTIL_DLIST_NodeGet(lnode2);
        CU_ASSERT_PTR_NOT_NULL(data);
        found = (((char *) data)[0] == 'm');
        if (found)
        {
            break;
        }
        lnode2 = SYSTEMUTIL_DLIST_Next(list1, lnode2);
    }
    CU_ASSERT(found);

    /* Extract, error cases */
    status = SYSTEMUTIL_DLIST_Extract(NULL, list1, lnode1, lnode2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Extract(list2, NULL, lnode1, lnode2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Extract(list2, list1, NULL, lnode2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Extract(list2, list1, lnode1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Extract(list1, list2, lnode1, lnode2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif

    /* Extract, nominal case */
    status = SYSTEMUTIL_DLIST_Extract(list2, list1, lnode1, lnode2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "qsdfghjklm"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "azertyuiopwxcvbn"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_DestroyNodes(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}

/**
 * @brief testMerge
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.11
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testMerge(void)
{

    /* Test Merge */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list2);

    /* create some nodes, and append them to list1 */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString2); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString2, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "acegikmoqsuwy"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* create some nodes, and append them to list2 */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString3); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString3, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list2, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list2, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list2, lnode));
        }
    }

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "bdfhjlnprtvxz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Merge, error cases */
    status = SYSTEMUTIL_DLIST_Merge(NULL, list1, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Merge(list2, NULL, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Merge(list2, list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_First(list2), "z");
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Merge(list2, list1, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif
    status = SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_First(list2), "b");
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Merge, nominal case */
    status = SYSTEMUTIL_DLIST_Merge(list2, list1, comparenodes2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}


/**
 * @brief testMergeWithUserData
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.12
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void testMergeWithUserData(void)
{

    /* Test Merge */
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1, list2;
    SYSTEMUTIL_DLIST_ListNode_t lnode, lnode_prev;
    void   *data;
    int pos;
    char    resultString[80];

    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);
    status = SYSTEMUTIL_DLIST_Create(&list2, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list2);

    /* create some nodes, and append them to list1 */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString2); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString2, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list1, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list1, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list1, lnode));
        }
    }

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "acegikmoqsuwy"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* create some nodes, and append them to list2 */
    lnode = NULL;
    for (pos = 0; pos < (int) strlen(testString3); pos++)

    {
        lnode_prev = lnode;
        data = getFromString(testString3, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
        status = SYSTEMUTIL_DLIST_Append(list2, lnode);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

        /* check node position in list */
        if (lnode_prev)

        {
            CU_ASSERT_PTR_EQUAL(lnode, SYSTEMUTIL_DLIST_Next(list2, lnode_prev));
            CU_ASSERT_PTR_EQUAL(lnode_prev, SYSTEMUTIL_DLIST_Prev(list2, lnode));
        }
    }

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "bdfhjlnprtvxz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Merge, error cases */
    status = SYSTEMUTIL_DLIST_MergeWithUserData(NULL, list1, compare_wud, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_MergeWithUserData(list2, NULL, compare_wud, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_MergeWithUserData(list2, list1, NULL, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_First(list2), "z");
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_MergeWithUserData(list2, list1, compare_wud, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif
    status = SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_First(list2), "b");
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Merge, nominal case */
    status = SYSTEMUTIL_DLIST_MergeWithUserData(list2, list1, compare_wud, 0x1U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Check result */
    ListToString(list2, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "abcdefghijklmnopqrstuvwxyz"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Now destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Destroy(list2);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}



/**
 * @brief generalTests
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.13
  *  \li \b REQUIREMENTS 201581
  *  @endif
  *
 **/
void generalTests(void)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list1;
    SYSTEMUTIL_DLIST_ListNode_t lnode_prev;
    struct SYSTEMUTIL_DLIST_ListNodeTag lnode_static;
    void   *data;
    int    pos;
    char   resultString[80];
    char   *lTestString = "the quick brown fox";
    bool   result;

    SYSTEMUTIL_DLIST_ListNode_t lnode[19];
    uint32_t sizeBefore =
        MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize);
    status = SYSTEMUTIL_DLIST_Create(&list1, gContext, 19U);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_PTR_NOT_NULL(list1);

    /* Create some nodes */
    memset(lnode, 0, sizeof(lnode));
    for (pos = 0; pos < (int) strlen(lTestString); pos++)

    {
        data = getFromString(lTestString, pos);

        /* TODO check data != null */
        status = SYSTEMUTIL_DLIST_NodeCreate(&lnode[pos], gContext, data);
        CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    }

    /* Insert the last word */
    status = SYSTEMUTIL_DLIST_Append(list1, lnode[18]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[17], lnode[18]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[16], lnode[17]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[15], lnode[16]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Test Contains */
    status = SYSTEMUTIL_DLIST_Contains(NULL, lnode[14], &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Contains(list1, NULL, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Contains(list1, lnode[14], NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_DLIST_Contains(list1, lnode[15], &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);

    status = SYSTEMUTIL_DLIST_Contains(list1, lnode[14], &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);

    /* Test NodeIsInAList */
    status = SYSTEMUTIL_DLIST_NodeIsInAList(NULL, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeIsInAList(lnode[15], NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_NodeIsInAList(lnode[15], &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);
    status = SYSTEMUTIL_DLIST_NodeIsInAList(lnode[14], &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);

    /* Insert the first word */
    status = SYSTEMUTIL_DLIST_Prepend(list1, lnode[0]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[1], lnode[0]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[2], lnode[1]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[3], lnode[2]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    ListToString(list1, resultString, 80);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Test Find */
    lnode_prev = SYSTEMUTIL_DLIST_Find(list1, "k", matchnodes);
    CU_ASSERT_PTR_NULL(lnode_prev);
    lnode_prev = SYSTEMUTIL_DLIST_Find(list1, " ", matchnodes);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);
    lnode_prev = SYSTEMUTIL_DLIST_FindWithUserData(list1, "k", match_wud, 0x1U);
    CU_ASSERT_PTR_NULL(lnode_prev);
    lnode_prev = SYSTEMUTIL_DLIST_FindWithUserData(list1, " ", match_wud, 0x1U);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);

    /* Insert the third word */
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[10], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[11], lnode[10]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[12], lnode[11]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[13], lnode[12]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertAfter(list1, lnode[14], lnode[13]);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    lnode_prev = SYSTEMUTIL_DLIST_Find(list1, "b", matchnodes);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);
    lnode_prev = SYSTEMUTIL_DLIST_FindWithUserData(list1, "b", match_wud, 0x1U);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);
    ListToString(list1, resultString, 80);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Insert the second word */
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[4], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[5], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[6], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[7], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[8], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_InsertBefore(list1, lnode[9], lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, lTestString), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* Verify */
    status = SYSTEMUTIL_DLIST_Verify(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Tests on a full list */
    status = SYSTEMUTIL_DLIST_IsFull(NULL, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_IsFull(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_IsFull(list1, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT(result);
    status = SYSTEMUTIL_DLIST_IsEmpty(NULL, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_IsEmpty(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_IsEmpty(list1, &result);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);

    /* Modify the list */
    lnode_prev = SYSTEMUTIL_DLIST_Find(list1, "b", matchnodes);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);
    lnode_prev = SYSTEMUTIL_DLIST_FindWithUserData(list1, "b", match_wud, 0x1U);
    CU_ASSERT_PTR_NOT_NULL(lnode_prev);
    status = SYSTEMUTIL_DLIST_Remove(list1, lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_RemoveLast(list1, &lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_RemoveFirst(list1, &lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Error cases */
#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    status = SYSTEMUTIL_DLIST_Remove(list1, lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_INVALID_PARAMETER);
#endif
    status = SYSTEMUTIL_DLIST_Remove(NULL, lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_Remove(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_RemoveLast(NULL, &lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_RemoveLast(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_RemoveFirst(NULL, &lnode_prev);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);
    status = SYSTEMUTIL_DLIST_RemoveFirst(list1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_NULL_POINTER);

    /* Check result */
    ListToString(list1, resultString, 80);
    CU_ASSERT_EQUAL(strcmp(resultString, "he quick rown fo"), 0);
    printf("%s:%d resultString = %s\n", __FILE__, __LINE__, resultString);

    /* insert a static node, just for fun */
    status = SYSTEMUTIL_DLIST_NodeInit(&lnode_static, gContext, "!");
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    status = SYSTEMUTIL_DLIST_Append(list1, &lnode_static);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* Now really destroy the nodes ... */
    status = SYSTEMUTIL_DLIST_DestroyNodes(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);

    /* ... and the list(s) */
    status = SYSTEMUTIL_DLIST_Destroy(list1);
    CU_ASSERT_EQUAL(status, SYSTEMUTIL_STATUS_OK);
    if (MEMMAN_API_GetMemorySizeP(gMyOwnMemoryPool, MEMMAN_API_MemInfoPoolFreeSize) != sizeBefore)

    {
        CU_FAIL("");
        (void) MEMMAN_API_CheckMemoryP(gMyOwnMemoryPool, (int32_t) MEMMAN_API_MEMSTATUS_USED);
    }
    else
    {
        CU_PASS("");
    }
}

int32_t add_SYSTEMUTIL_DLIST_Tests(CU_pSuite pSuite)
{
    if (NULL == CU_add_test(pSuite, "3.1 Test Init", testInit))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.2 Test Create And Destroy", testCreateDestroy))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.3 Test NodeCreate And NodeDestroy", testNodeCreateNodeDestroy))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.4 Test NodeInit And NodeCleanup", testNodeInitNodeCleanup))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.5 Test Append", testAppend))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.6 Test Prepend", testPrepend))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.7 Test Sort", testSort))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.8 Test SortWithUserData", testSortWithUserData))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.9 Test Transfer", testTransfer))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.10 Test Extract", testExtract))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.11 Test Merge", testMerge))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.12 Test MergeWithUserData", testMergeWithUserData))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.13 General tests", generalTests))
    {
        goto error;
    }
    if (NULL == CU_add_test(pSuite, "3.14 Test Term", testTerm))
    {
        goto error;
    }

    return (int32_t) CU_get_error();

error:
    CU_cleanup_registry();
    return (int32_t) CU_get_error();
}

int systemdlist_test_main(void)
{
    CU_pSuite pSuite = NULL;

    /* initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

#if 0
    /* Memory manager default pool initialisation */
    MEMMAN_API_Init();
    MEMMAN_API_MemoryInit(NULL, 16 << 20, MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0);
    bef = MEMMAN_API_GetMemorySize(MEMMAN_API_MemInfoPoolFreeSize);
    printf("MEMMAN: memory available == %d\n", bef);

#endif  /*  */
    /* add a suite to the registry */
    pSuite = CU_add_suite("SYSTEMUTIL DLIST Suite", initDListSuite, termDListSuite);

    // pSuite = CU_add_suite("SYSTEMUTIL DLIST Suite", NULL, NULL);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add dlist tests to the suite */
    if (CUE_SUCCESS != add_SYSTEMUTIL_DLIST_Tests(pSuite))
        return CU_get_error();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();

#else   /* CUNIT_USE_BASIC */
    CU_automated_run_tests();
    CU_list_tests_to_file();
    CU_cleanup_registry();

#endif  /* CUNIT_USE_BASIC */
    return CU_get_error();
}


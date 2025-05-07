/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

/* Standard headers */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>


/* Debug headers */
#if defined(__SU_HASH_MEMCHECK)
#include <mcheck.h>
#endif

/* Library headers */
#include "systemutil_ctx.h"
#include "systemutil_hash.h"

/* MEMMAN / DIAG library headers */
#include "memman_api.h"
#include "diag_log.h"

#include "CUnit.h"

#ifdef CU_ASSERT
#undef CU_ASSERT
#define CU_ASSERT(condition) \
  do { bool CU_temp = (condition); CU_ASSERT_TRUE(CU_temp); } while (0)
#endif

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

#define USER_DATA_STRING	"SYSTEMUTIL_HASH_P_TestHarness is running..."
#define TABLE_SIZE(table)	(sizeof(table) / sizeof(table[0]))
#define SEGMENT_NAME		"HASH"

#define MEMORY_POOLSZ		(8192)

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

static SYSTEMUTIL_CTX_Context ctx = NULL;
static MEMMAN_API_MemoryPoolHandle *h_mpool;

#ifndef __DOXYGEN_ICD_WORKAROUND

#ifndef DIAG_RELEASE
static DIAG_LOG_uiSegmentId_t sid;
#endif

#else
static DIAG_LOG_uiSegmentId_t sid;
#endif

/*****************************************************************************/

typedef struct _hash_entry_t
{
    const void *key;
    void   *data;
} hash_entry_t;

const hash_entry_t data_table[] = {
    {"abc", "123"}, {"def", "456"}, {"ghi", "789"}, {"jkl", "987"},
    {"nop", "654"}, {"qrs", "321"}, {"tuv", "000"}, {"wxy", "111"},
    {"zyx", "222"}, {"wvu", "333"}, {"tsr", "444"}, {"qpo", "555"},
    {"nlk", "666"}, {"jih", "777"}, {"gfe", "888"}, {"dcb", "999"},
    {"aAB", "110"}, {"CDE", "220"}, {"FGH", "330"}, {"IJK", "440"},
    {"LMN", "550"}, {"OPQ", "660"}, {"RST", "770"}, {"UVW", "880"},
    {"XYZ", "990"}, {"123", "abc"}, {"456", "def"}, {"789", "ghi"},
    {"987", "jkl"}, {"654", "nop"}, {"321", "qrs"}, {"000", "tuv"},
    {"111", "wxy"}, {"222", "zyx"}, {"333", "wvu"}, {"444", "tsr"},
    {"555", "qpo"}, {"666", "nlk"}, {"777", "jih"}, {"888", "gfe"},
    {"999", "dcb"}, {"110", "aAB"}, {"220", "CDE"}, {"330", "FGH"},
    {"440", "IJK"}, {"550", "LMN"}, {"660", "OPQ"}, {"770", "RST"},
    {"880", "UVW"}, {"990", "XYZ"}, {"&&&", "abc"}, {"###", "def"},
    {"---", "ghi"}, {"+++", "jkl"}, {"***", "nop"}, {"$$$", "qrs"},
    {"!!!", "tuv"}, {"...", "wxy"}, {",,,", "zyx"}, {";;;", "wvu"},
    {":::", "wxy"}, {"§§§", "qpo"}, {"<<<", "nlk"}, {">>>", "jih"},
    {"]]]", "gfe"}, {"[[[", "dcb"}, {"(((", "aAB"}, {")))", "CDE"},
    {"???", "FGH"}, {"===", "IJK"}, {"£££", "LMN"}, {"|||", "OPQ"}
};

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

extern int SYSTEMUTIL_HASH_UT_Configure(void);

/*****************************************************************************/

static int SYSTEMUTIL_HASH_P_Init(void);
static int SYSTEMUTIL_HASH_P_Teardown(void);

static void *myAllocFunc(uint32_t size);
static SYSTEM_STATUS myFreeFunc(void *ptr);
static int myPErrorFunc(char *msg);
static SYSTEMUTIL_HASH_HashValue_t myHashFunc(const void *data);
static void SYSTEMUTIL_HASH_P_TestHarness(void);

/*****************************************************************************/
/*****************************************************************************/

int SYSTEMUTIL_HASH_P_Init(void)
{
#ifndef DIAG_RELEASE
    uint32_t trace_bitpattern = (uint32_t) DIAG_CMN_TRACE_FN_ENTRY
        | (uint32_t) DIAG_CMN_TRACE_FN_EXIT
        | (uint32_t) DIAG_CMN_TRACE_RETURN
        | (uint32_t) DIAG_CMN_TRACE_PARAMS
        | (uint32_t) DIAG_CMN_TRACE_INFO | (uint32_t) DIAG_CMN_TRACE_WARN | (uint32_t)
        DIAG_CMN_TRACE_ERROR | (uint32_t) DIAG_CMN_TRACE_FATAL;

    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
    {
        return -1;
    }

    if (!SYSTEM_STATUS_IS_OK
        (DIAG_LOG_RegisterTraceSegment(SEGMENT_NAME, strlen(SEGMENT_NAME), NULL, &sid)))
    {
        return -1;
    }

    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_SetTraceSettings(sid, trace_bitpattern)))
    {
        return -1;
    }
#endif         /* DIAG_RELEASE */

    (void) MEMMAN_API_Init();

    if (!SYSTEM_STATUS_IS_OK
        (MEMMAN_API_MemoryPoolCreateP
         (&h_mpool, "HASH Test Harness", 0, NULL, MEMORY_POOLSZ, MEMMAN_API_MEMORY_POOL_NO_CHUNK,
          0)))
    {
        return -1;
    }

    if (!SYSTEM_STATUS_IS_OK
        (SYSTEMUTIL_CTX_ContextCreate(&ctx, myAllocFunc, myFreeFunc, NULL, myPErrorFunc)))
    {
        return -1;
    }

    return 0;
}

/*****************************************************************************/

int SYSTEMUTIL_HASH_P_Teardown(void)
{
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextDestroy(ctx)))
    {
        return -1;
    }

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Term()))
    {
        return -1;
    }

    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term()))
    {
        return -1;
    }

    return 0;
}

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

void   *myAllocFunc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(h_mpool, size);
}

/*****************************************************************************/

SYSTEM_STATUS myFreeFunc(void *ptr)
{
    return MEMMAN_API_FreeStaticP(h_mpool, ptr);
}

/*****************************************************************************/

int myPErrorFunc(char *msg)
{
    DIAG_DECLARE_FUNCTION("myPErrorFunc");

    DIAG_LOG_FN_ENTRY(sid);
    {
        DIAG_LOG_ERROR(sid, ("%s", msg));
    }
    DIAG_LOG_FN_EXIT(sid, SYSTEMUTIL_STATUS_OK);

    return 0;
}

/*****************************************************************************/

/* Hash function returning the sum of each character of a string */
SYSTEMUTIL_HASH_HashValue_t myHashFunc(const void *data)
{
    SYSTEMUTIL_HASH_HashValue_t hash = 0;
    char   *str = (char *) data;

    for (; *str; ++str)
    {
        hash += *str;
    }

    return hash;
}

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

/**
 * @brief SYSTEMUTIL_HASH_P_TestHarness
  *
  *
  *  @if REQPRO
  *  \li \b TEST 5.1
  *  \li \b REQUIREMENTS 201583 201587 201588
  *  @endif
  *
**/
void SYSTEMUTIL_HASH_P_TestHarness(void)
{
    SYSTEM_STATUS status;
    bool    check;

    uint32_t dummy = 0xDEADC0DEU;

    SYSTEMUTIL_CTX_Context dummy_ctx = (SYSTEMUTIL_CTX_Context) & dummy;
    SYSTEMUTIL_HASH_Table_t dummy_htable = (SYSTEMUTIL_HASH_Table_t) & dummy;
    SYSTEMUTIL_HASH_Node_t dummy_hnode = (SYSTEMUTIL_HASH_Node_t) & dummy;

    SYSTEMUTIL_HASH_Table_t htable = NULL;
    SYSTEMUTIL_HASH_TableScan_t hscan = { 0 };

    SYSTEMUTIL_HASH_Node_t hnodes_table[TABLE_SIZE(data_table) + 1] = { NULL };
    SYSTEMUTIL_HASH_Node_t hnode = NULL;
    SYSTEMUTIL_HASH_Count_t count, hsize;

    char   *data = NULL;
    const void *key = NULL;
    register uint32_t i = 0;

    struct SYSTEMUTIL_HASH_NodeTag hnode_static;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_HASH_P_TestHarness");

    DIAG_LOG_FN_ENTRY(sid);

#if defined(__SU_HASH_MEMCHECK)
    mtrace();
#endif

    status = SYSTEMUTIL_HASH_Init();
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

/**************************************/
/* Test SYSTEMUTIL_HASH_Create() call */
/**************************************/

    status = SYSTEMUTIL_HASH_Create(NULL /* invalid parameter */ , ctx, TABLE_SIZE(data_table),
                                    NULL /* use default compare function */ ,
                                    myHashFunc /* use default hash function */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Create(&htable, NULL /* invalid parameter */ , TABLE_SIZE(data_table),
                                    NULL /* use default compare function */ ,
                                    myHashFunc /* use default hash function */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Create(&htable, ctx, 0 /* invalid parameter */ ,
                                    NULL /* use default compare function */ ,
                                    myHashFunc /* use default hash function */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    status = SYSTEMUTIL_HASH_Create(&htable, dummy_ctx /* corrupted context */ , 0,
                                    NULL /* use default compare function */ ,
                                    myHashFunc /* use default hash function */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_Create(&htable, ctx, TABLE_SIZE(data_table), NULL  /* use default
                                                                                 * compare function
                                                                                 */ ,
                                    NULL /* use default hash function */ );
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

/***************************************/
/* Test SYSTEMUTIL_HASH_IsEmpty() call */
/***************************************/

    status = SYSTEMUTIL_HASH_IsEmpty(NULL /* invalid parameter */ , &check);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_IsEmpty(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_IsEmpty(dummy_htable /* corrupted table */ , NULL  /* invalid
                                                                                 * parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_IsEmpty(htable, &check);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status) && check == true);

/******************************************/
/* Test SYSTEMUTIL_HASH_NodeCreate() call */
/******************************************/

    status = SYSTEMUTIL_HASH_NodeCreate(NULL /* invalid parameter */ , ctx, data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodeCreate(&hnodes_table[0], NULL /* invalid parameter */ ,
                                        data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        status = SYSTEMUTIL_HASH_NodeCreate(&hnodes_table[i], ctx, NULL /* valid parameter */ );
        CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }

/******************************************/
/* Test SYSTEMUTIL_HASH_NodeInit() call */
/******************************************/

    status = SYSTEMUTIL_HASH_NodeInit(NULL /* invalid parameter */ , ctx, data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodeInit(&hnode_static, NULL /* invalid parameter */ ,
                                      data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodeInit(&hnode_static, ctx, NULL /* valid parameter */ );
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

/***************************************/
/* Test SYSTEMUTIL_HASH_NodePut() call */
/***************************************/

    status = SYSTEMUTIL_HASH_NodePut(NULL /* invalid parameter */ , data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodePut(dummy_hnode /* corrupted hnode */ , data_table[0].data);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_NodePut(hnodes_table[0], NULL);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        status = SYSTEMUTIL_HASH_NodePut(hnodes_table[i], data_table[i].data);
        CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }

/***************************************/
/* Test SYSTEMUTIL_HASH_NodeGet() call */
/***************************************/

    data = SYSTEMUTIL_HASH_NodeGet(NULL /* invalid parameter */ );
    CU_ASSERT(data == NULL);

    data = SYSTEMUTIL_HASH_NodeGet(dummy_hnode /* corrupted hnode */ );
    CU_ASSERT(data == NULL);

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        data = SYSTEMUTIL_HASH_NodeGet(hnodes_table[i]);
        CU_ASSERT(data == data_table[i].data);
    }

/*****************************************************************************************/
/* Test SYSTEMUTIL_HASH_Insert()/SYSTEMUTIL_HASH_Count()/SYSTEMUTIL_HASH_Size() call */
/*****************************************************************************************/

    /* SYSTEMUTIL_HASH_Insert() */
    status =
        SYSTEMUTIL_HASH_Insert(NULL /* invalid parameter */ , hnodes_table[0], data_table[0].key);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Insert(htable, NULL /* invalid parameter */ , data_table[0].key);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    /*
     * CQ345138 : the key value is the responsability of the client - can be NULL.
     *
     * status = SYSTEMUTIL_HASH_Insert(htable, hnodes_table[0], NULL);
     * CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);
     */

    status = SYSTEMUTIL_HASH_Insert(dummy_htable /* corrupted table */ , hnodes_table[0],
                                    data_table[0].key);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_Insert(htable, dummy_hnode /* corrupted hnode */ , data_table[0].key);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* SYSTEMUTIL_HASH_Count() */
    status = SYSTEMUTIL_HASH_Count(NULL /* invalid parameter */ , &count);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Count(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Count(dummy_htable /* corrupted table */ , &count);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* SYSTEMUTIL_HASH_Size() */
    status = SYSTEMUTIL_HASH_Size(NULL /* invalid parameter */ , &hsize);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Size(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Size(dummy_htable /* corrupted table */ , &hsize);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        status = SYSTEMUTIL_HASH_Insert(htable, hnodes_table[i], data_table[i].key);
        CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

        status = SYSTEMUTIL_HASH_Count(htable, &count);
        CU_ASSERT(SYSTEM_STATUS_IS_OK(status) && count == (i + 1));
        DIAG_LOG_INFO(sid,
                      ("count = %d : node = (key : %s, value : %s)\n", count,
                       (char *) SYSTEMUTIL_HASH_NodeGetKey(hnodes_table[i]),
                       (char *) SYSTEMUTIL_HASH_NodeGet(hnodes_table[i])));
    }

    status =
        SYSTEMUTIL_HASH_NodeCreate(&hnodes_table[TABLE_SIZE(data_table)], ctx,
                                   (void *) "dummy_data");
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status =
        SYSTEMUTIL_HASH_Insert(htable, hnodes_table[TABLE_SIZE(data_table)],
                               (const void *) "dummy_key");
    CU_ASSERT(status == SYSTEMUTIL_STATUS_FULL);        /* hash table is full */

    status = SYSTEMUTIL_HASH_Size(htable, &hsize);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    DIAG_LOG_INFO(sid, ("hsize = %d\n", hsize));

/******************************************/
/* Test SYSTEMUTIL_HASH_NodeGetKey() call */
/******************************************/

    key = SYSTEMUTIL_HASH_NodeGetKey(NULL /* invalid parameter */ );
    CU_ASSERT(key == NULL);

    key = SYSTEMUTIL_HASH_NodeGetKey(dummy_hnode /* corrupted hnode */ );
    CU_ASSERT(key == NULL);

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        key = SYSTEMUTIL_HASH_NodeGetKey(hnodes_table[i]);
        CU_ASSERT(key == data_table[i].key);
    }

/**************************************/
/* Test SYSTEMUTIL_HASH_IsFull() call */
/**************************************/

    status = SYSTEMUTIL_HASH_IsFull(NULL /* invalid parameter */ , &check);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_IsFull(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_IsFull(dummy_htable /* corrupted table */ , NULL   /* invalid *
                                                                                 * parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_IsFull(htable, &check);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status) && check == true);

/**************************************/
/* Test SYSTEMUTIL_HASH_Lookup() call */
/**************************************/

    hnode = SYSTEMUTIL_HASH_Lookup(NULL /* invalid parameter */ , data_table[0].key);
    CU_ASSERT(hnode == NULL);

    /*
     * CQ345138 : the key value is the responsability of the client - can be NULL.
     *
     * hnode = SYSTEMUTIL_HASH_Lookup(htable, NULL);
     * CU_ASSERT(hnode == NULL);
     */

    hnode = SYSTEMUTIL_HASH_Lookup(dummy_htable, data_table[0].key);
    CU_ASSERT(hnode == NULL);

    for (i = 0; i < TABLE_SIZE(data_table); i++)
    {
        hnode = SYSTEMUTIL_HASH_Lookup(htable, data_table[i].key);
        CU_ASSERT(hnode == hnodes_table[i]);
    }

/****************************************************/
/* Test SYSTEMUTIL_HASH_Remove()/NodeDestroy() call */
/****************************************************/

    hnode = SYSTEMUTIL_HASH_Lookup(htable, data_table[0].key);

    /* SYSTEMUTIL_HASH_Remove() */
    status = SYSTEMUTIL_HASH_Remove(NULL /* invalid parameter */ , hnodes_table[0]);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Remove(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Remove(dummy_htable /* corrupted table */ , hnodes_table[0]);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_Remove(htable, dummy_hnode /* corrupted hnode */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_Remove(htable, hnode);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* SYSTEMUTIL_HASH_NodeDestroy() */
    status = SYSTEMUTIL_HASH_NodeDestroy(NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodeDestroy(dummy_hnode /* corrupted hnode */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_NodeDestroy(&hnode_static /* static hnode */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_NodeCleanup(hnode /* dynamic hnode */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_NodeDestroy(hnode);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_HASH_NodeDestroy(hnodes_table[TABLE_SIZE(data_table)]);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* SYSTEMUTIL_HASH_NodeCleanup() */
    status = SYSTEMUTIL_HASH_NodeCleanup(NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_NodeCleanup(dummy_hnode /* corrupted hnode */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_NodeCleanup(&hnode_static);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

/************************************************************/
/* Test SYSTEMUTIL_HASH_ScannerBegin()/Next()/Remove() call */
/************************************************************/

    /* SYSTEMUTIL_HASH_ScannerBegin() */
    status = SYSTEMUTIL_HASH_ScannerBegin(NULL /* invalid parameter */ , htable);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_ScannerBegin(&hscan, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_ScannerBegin(&hscan, dummy_htable /* corrupted table */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_ScannerBegin(&hscan, htable);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* SYSTEMUTIL_HASH_ScannerRemove() */
    status = SYSTEMUTIL_HASH_ScannerRemove(NULL /* invalid parameter */ , hnodes_table[0]);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_ScannerRemove(htable, NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_ScannerRemove(dummy_htable /* corrupted table */ , hnodes_table[0]);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_ScannerRemove(htable, dummy_hnode /* corrupted node */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* SYSTEMUTIL_HASH_ScannerNext() */
    hnode = SYSTEMUTIL_HASH_ScannerNext(NULL /* invalid parameter */ );
    CU_ASSERT(hnode == NULL);

    hnode = SYSTEMUTIL_HASH_ScannerNext(&hscan);
    CU_ASSERT(hnode != NULL);

    status = SYSTEMUTIL_HASH_ScannerRemove(htable, hnode);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    DIAG_LOG_INFO(sid, ("remove node = (key : %s (%#08x), value : %s)\n",
                        (char *) SYSTEMUTIL_HASH_NodeGetKey(hnode),
                        myHashFunc((char *) SYSTEMUTIL_HASH_NodeGetKey(hnode)),
                        (char *) SYSTEMUTIL_HASH_NodeGet(hnode)));

    status = SYSTEMUTIL_HASH_NodeDestroy(hnode);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_HASH_RemoveAndDestroyNodes(htable);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_OK);

    status = SYSTEMUTIL_HASH_IsEmpty(htable, &check);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status) && check == true);

/*****************************************************/
/* Test SYSTEMUTIL_HASH_RemoveAndDestroyNodes() call */
/*****************************************************/

    status = SYSTEMUTIL_HASH_RemoveAndDestroyNodes(NULL);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_RemoveAndDestroyNodes(htable);
    CU_ASSERT(status == SYSTEMUTIL_STATUS_OK);

 #if 0
/***************************************/
/* Test SYSTEMUTIL_HASH_Destroy() call */
/***************************************/

    status = SYSTEMUTIL_HASH_Destroy(NULL /* invalid parameter */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_NULL_POINTER);

    status = SYSTEMUTIL_HASH_Destroy(dummy_htable /* corrupted table */ );
    CU_ASSERT(status == SYSTEMUTIL_STATUS_INVALID_OBJECT);

    status = SYSTEMUTIL_HASH_Destroy(htable);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));


    CU_ASSERT(MEMORY_POOLSZ ==
              (count = MEMMAN_API_GetMemorySizeP(h_mpool, MEMMAN_API_MemInfoPoolFreeSize)));


    DIAG_LOG_INFO(sid, ("Memory free size = %d (%d max.) \n", count, MEMORY_POOLSZ));

    status = MEMMAN_API_CheckMemoryP(h_mpool, MEMMAN_API_MEMSTATUS_USED_STATIC);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_HASH_Term();
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
#endif

#if defined(__SU_HASH_MEMCHECK)
    muntrace();
#endif

    DIAG_LOG_FN_EXIT(sid, SYSTEMUTIL_STATUS_OK);
}

/*****************************************************************************/
/*****************************************************************************/
/*****************************************************************************/

int SYSTEMUTIL_HASH_UT_Configure(void)
{

    CU_pSuite suite = NULL;

    suite =
        CU_add_suite("SYSTEMUTIL_HASH Tests Harness", SYSTEMUTIL_HASH_P_Init,
                     SYSTEMUTIL_HASH_P_Teardown);
    if (NULL == suite)
    {
        return (int) CU_get_error();
    }

    if (NULL ==
        CU_add_test(suite, "5.1 SYSTEMUTIL_HASH Unitary Tests", SYSTEMUTIL_HASH_P_TestHarness))
    {
        return (int) CU_get_error();
    }

    return (int) CU_get_error();
}

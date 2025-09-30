/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-utils/test
*  File Name           :  daiutil-test-circbuf-suite.c
*  Author              :  Ravi Vaikunthe / Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
DAIUTILS_S03_T01_CircularBufferInterface
    S1 : Constructs Circular buffer of 4KB and calls API's to get capacity, free space, size and write pointers
    S2 : Performs write operation and again calls API's to get capacity, free space, size and Read pointers
    S3 : Performs read operation from the circular buffer again calls API's to get capacity, free space, size
    S4 : Cleans the buffer
DAIUTILS_S03_T02_CircularBufferRandomFileRead
    S1 : Constructs Circular buffer of 4KB
    S2 : Writes Contents of a file to a circular buffer
    S3 : Once the data from the file is completely written to the circular buffer, reads the contents from circular buffer till its empty
    S4 : Cleans the buffer
DAIUTILS_S03_T03_CircularBufferWrap
    S1 : Constructs Circular buffer of 4KB
    S2 : Writes 3KB buffer to a circular buffer and ensures no wrap around
    S3 : Copies 128Bytes from circular buffer to a local array
    S4 : Checks if aux_space is created, gets write pointers and creates a wrap around between space and aux_space
    S5 : Cleans the buffer
DAIUTILS_S03_T04_CircularBufferFull
    S1 : Constructs Circular buffer of 4KB
    S2 : Writes 3KB buffer to a circular buffer and ensures no wrap around
    S3 : Gets write pointer to check if more data can be written and data is written to circular buffer till its full
    S4 : Cleans the buffer
DAIUTILS_S03_T05_WriteMoreThanFreeSpace
    S1 : Constructs Circular buffer of 4KB
    S2 : Verifies that write less than free space is successful
    S3 : Verifies that write more than free space fails
    S4 : Verifies that further good writes are successful
DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize
    S1 : Constructs Circular buffer of 4KB
    S2 : Writes some data to the circular buffer
    S3 : Reads less than available data size and verifies it is successful
    S4 : Verifies that read more than available data size fails
    S5 : Verifies that further good reads are successful
*/
/* IRIS_TEST_END */

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

/* Interface under test */
#include "iris-impl-util-circular-buffer.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define STRINGIZER(identifier)  #identifier
#define ARRAY_SIZE(array)       sizeof(array)/sizeof(array[0])

#define TEST_BUFFER_SIZE        4096
#define BYTES_128               128
#define BYTES_512               512
#define ONE_KB                  1024

#define DAIUTIL_DECLARE_FUNCTION(function)
// #define ENABLE_TEST_VERBOSE_LOGGING
#ifdef ENABLE_TEST_VERBOSE_LOGGING
#define DAIUTIL_LOG_MIL(message)            TEST_LOG_MIL message
#define DAIUTIL_LOG_ERROR(message)          TEST_LOG_ERROR message
#define DAIUTIL_LOG_FATAL(message)          TEST_LOG_FATAL message
#else
#define DAIUTIL_LOG_MIL(message)
#define DAIUTIL_LOG_ERROR(message)
#define DAIUTIL_LOG_FATAL(message)
#endif

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */

static void DAIUTILS_S03_T01_CircularBufferInterface(void);
static void DAIUTILS_S03_T02_CircularBufferRandomFileRead(void);
static void DAIUTILS_S03_T03_CircularBufferWrap(void);
static void DAIUTILS_S03_T04_CircularBufferFull(void);
static void DAIUTILS_S03_T05_WriteMoreThanFreeSpace(void);
static void DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize(void);

static IRIS_IMPL_CIRCULAR_BUFFER f_test_circular_buffer;
static uint8_t f_buffer[TEST_BUFFER_SIZE];

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* TODO: SafeC not yet supported, so replace 'memcpy_s' with 'memcpy' */
#define EOK     (0)
static int memcpy_s(void *dest, size_t dmax, const void *src, size_t slen)
{
    memcpy(dest, src, slen);
    return EOK;
}

/**
 * @brief Tests suite for DAI-UTILS Circular buffer tests
 */
CU_ErrorCode IRIS_IMPL_Suite_CircularBuffer(CU_SuiteInfo *p_suite_info,
                                           const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {STRINGIZER(DAIUTILS_S03_T01_CircularBufferInterface), DAIUTILS_S03_T01_CircularBufferInterface},
        {STRINGIZER(DAIUTILS_S03_T02_CircularBufferRandomFileRead), DAIUTILS_S03_T02_CircularBufferRandomFileRead},
        {STRINGIZER(DAIUTILS_S03_T03_CircularBufferWrap), DAIUTILS_S03_T03_CircularBufferWrap},
        {STRINGIZER(DAIUTILS_S03_T04_CircularBufferFull), DAIUTILS_S03_T04_CircularBufferFull},
        {STRINGIZER(DAIUTILS_S03_T05_WriteMoreThanFreeSpace), DAIUTILS_S03_T05_WriteMoreThanFreeSpace},
        {STRINGIZER(DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize), DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize},
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests Circular buffer Interfaces with some test read and write
 */
static void DAIUTILS_S03_T01_CircularBufferInterface(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint32_t    free_space,
                used_buffer_size;
    uint32_t    capacity;

    /* Variables to hold write pointer details */
    uint32_t    space,
                space_aux;
    uint8_t     *p_address;
    uint8_t     *p_address_aux;
    uint8_t     write_string[BYTES_128] = "This is test string to check read and write functionality of Circular buffer";

    /* Variables to hold read pointer details */
    uint8_t     read_string[BYTES_128+1] = "";
    uint8_t     *p_where,
                *p_where_aux;
    uint32_t    amount,
                amount_aux;

    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T01_CircularBufferInterface");
    DAIUTIL_LOG_MIL(("====================================================="));
    DAIUTIL_LOG_MIL(("===== DAIUTILS_S03_T01_CircularBufferInterface ======"));
    DAIUTIL_LOG_MIL(("====================================================="));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer, f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer status 0x%X", status));

    capacity = IRIS_IMPL_UTIL_CIRCBUF_GetCapacity(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(capacity, (TEST_BUFFER_SIZE - 1));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetCapacity capacity %u", capacity));

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(used_buffer_size, 0);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, (TEST_BUFFER_SIZE - 1));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers space [%u] p_address [%p] space_aux [%u] p_address_aux [%p]",
                     space, p_address, space_aux, p_address_aux));

    CU_ASSERT_EQUAL(space, (TEST_BUFFER_SIZE - 1));
    CU_ASSERT_EQUAL(space_aux, 0);
    /* if we have sufficient space then copy entire string to main area only */
    if(space >= sizeof(write_string))
    {
        memcpy(p_address, write_string, sizeof(write_string));
    }
    else if((space + space_aux) >= sizeof(write_string))
    {
        memcpy(p_address, &(write_string[0]), space);
        memcpy(p_address_aux, &(write_string[space]), (sizeof(write_string) - space));
    }
    else
    {
        DAIUTIL_LOG_ERROR((" sizeof(write_string) = %u bytes not available in circular buffer"));
        status = IRIS_IMPL_STATUS_FAILED;
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    if(IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, sizeof(write_string));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
        DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers status 0x%X", status));
    }

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(used_buffer_size, sizeof(write_string));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, (TEST_BUFFER_SIZE - 1 - sizeof(write_string)));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                         &p_where, &amount, &p_where_aux, &amount_aux);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers amount [%u] p_where [%p] amount_aux [%u] p_where_aux [%p]",
                     amount, p_where,  amount_aux, p_where_aux));

    CU_ASSERT_EQUAL(amount, sizeof(write_string));
    CU_ASSERT_EQUAL(amount_aux, 0);
    /* Copy from circular buffer to local array */
    if((amount <= sizeof(read_string)) && (p_where != NULL))
    {
        memcpy(read_string, p_where, amount);
        DAIUTIL_LOG_MIL(("read_string [%s]", read_string));
    }
    else if(((amount + amount_aux) <= sizeof(read_string))
             && (p_where != NULL) && (p_where_aux != NULL))
    {
        memcpy(read_string, p_where, amount);
        memcpy(&(read_string[amount]), p_where, amount_aux);
        DAIUTIL_LOG_MIL(("read_string [%s]", read_string));
    }
    else
    {
        DAIUTIL_LOG_ERROR((" Invalid pointers returned from IRISW_CIRCBUF_GetReadPointers"));
        status = IRIS_IMPL_STATUS_FAILED;
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    if(IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer, (amount + amount_aux));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
        DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers status 0x%X", status));
    }

    capacity = IRIS_IMPL_UTIL_CIRCBUF_GetCapacity(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(capacity, (TEST_BUFFER_SIZE - 1));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetCapacity capacity %u", capacity));

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(used_buffer_size, 0);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, (TEST_BUFFER_SIZE - 1));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    /* Clean the buffer */
    IRIS_IMPL_UTIL_CIRCBUF_Empty(&f_test_circular_buffer);

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                         &p_where, &amount, &p_where_aux, &amount_aux);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,1, 0, &p_where, &amount, &p_where_aux, &amount_aux);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);
}


/**
 * @brief Tests read data from file to Circular buffer and then read data from Circular buffer.
 * Please note that for this test we are using dai-utils-test binary itself.
 */
static void DAIUTILS_S03_T02_CircularBufferRandomFileRead(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint32_t    free_space,
                used_buffer_size = 0,
                iteration = 0;
    int         fd = 0;

    /* Variables to hold write pointer details */
    uint32_t    space,
                space_aux;
    uint32_t    used_space,
                used_space_aux;
    uint8_t     *p_address;
    uint8_t     *p_address_aux;

    /* Variables to hold read pointer details */
    uint8_t     read_string[BYTES_512+1] = "";
    uint8_t     *p_where,
                *p_where_aux;
    uint32_t    amount,
                amount_aux,
                read_size;
    bool        file_read_complete = false;

    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T02_CircularBufferRandomFileRead");
    DAIUTIL_LOG_MIL(("====================================================="));
    DAIUTIL_LOG_MIL(("=== DAIUTILS_S03_T02_CircularBufferRandomFileRead ==="));
    DAIUTIL_LOG_MIL(("====================================================="));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer, f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    fd = open("iris-impl-evo-test", O_RDONLY);
    if(fd == -1)
    {
        status = IRIS_IMPL_STATUS_FAILED;
        file_read_complete = true;
        DAIUTIL_LOG_ERROR(("dai-utils-test doesn't exist"));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    /* Write contents of file to circular buffer and read 512 bytes at a time */
    while(file_read_complete == false)
    {
        IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);

        used_space = 0;
        used_space_aux = 0;
        if((space != 0) && (p_address != NULL))
        {
            used_space = read(fd, p_address, space);
        }
        else if((space_aux != 0) && (p_address_aux != NULL))
        {
            used_space_aux = read(fd, p_address_aux, space_aux);
        }
        if((used_space+used_space_aux) == 0)
        {
            file_read_complete = true;
        }
        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, (used_space+used_space_aux));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
        status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                             &p_where, &amount, &p_where_aux, &amount_aux);
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        /* Copy from circular buffer to local array, maximum of 512 bytes */
        read_size = 0;
        memset(read_string, 0, sizeof(read_string));
        if((amount > 0) && (p_where != NULL))
        {
            if(amount > BYTES_512)
            {
                read_size = BYTES_512;
            }
            else
            {
                read_size = amount;
            }
            memcpy(read_string, p_where, read_size);
        }
        else if((amount_aux > 0) && (p_where_aux != NULL))
        {
            if(amount_aux > BYTES_512)
            {
                read_size = BYTES_512;
            }
            else
            {
                read_size = amount_aux;
            }
            memcpy(read_string, p_where_aux, read_size);
        }
        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer, read_size);
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        iteration++;
        used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
        free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);

        DAIUTIL_LOG_MIL(("iteration [%d] used_buffer_size [%d] free_space[%d]",
                          iteration, used_buffer_size, free_space));
        DAIUTIL_LOG_MIL(("Number of bytes written to buffer [%d]", (used_space+used_space_aux)));
        DAIUTIL_LOG_MIL(("Number of bytes read from buffer [%d]", read_size));
    }

    /* Data from file is completely read to Circular buffer, read contents of circular buffer
       Until circular buffer is empty */
    while(used_buffer_size > 0)
    {
        status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                             &p_where, &amount, &p_where_aux, &amount_aux);
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        /* Copy from circular buffer to local array, maximum of 512 bytes */
        read_size = 0;
        memset(read_string, 0, sizeof(read_string));
        if((amount > 0) && (p_where != NULL))
        {
            if(amount > BYTES_512)
            {
                read_size = BYTES_512;
            }
            else
            {
                read_size = amount;
            }
            memcpy(read_string, p_where, read_size);
        }
        else if((amount_aux > 0) && (p_where_aux != NULL))
        {
            if(amount_aux > BYTES_512)
            {
                read_size = BYTES_512;
            }
            else
            {
                read_size = amount_aux;
            }
            memcpy(read_string, p_where_aux, read_size);
        }

        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer, read_size);
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        iteration++;
        used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
        free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);

        DAIUTIL_LOG_MIL(("iteration [%d] used_buffer_size [%d] free_space[%d]",
                         iteration, used_buffer_size, free_space));
    }
    close(fd);
    /* Clean the buffer */
    IRIS_IMPL_UTIL_CIRCBUF_Empty(&f_test_circular_buffer);

}

/**
 * @brief Tests Circular buffer wrap around functionality
 */
static void DAIUTILS_S03_T03_CircularBufferWrap(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint32_t    free_space,
                used_buffer_size;

    /* Variables to hold write pointer details */
    uint32_t    space,
                space_aux;
    uint8_t     *p_address;
    uint8_t     *p_address_aux;
    uint8_t     write_string[ONE_KB] = "This is test string to check read and write functionality of Circular buffer";
    uint8_t     write_string1[ONE_KB+50] = "This is test string to check read and write functionality of Circular buffer";

    /* Variables to hold read pointer details */
    uint8_t     read_string[BYTES_128+1] = "";
    uint8_t     *p_where,
                *p_where_aux;
    uint32_t    amount,
                amount_aux;
    int         idx = 0;


    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T03_CircularBufferWrap");
    DAIUTIL_LOG_MIL(("====================================================="));
    DAIUTIL_LOG_MIL(("======== DAIUTILS_S03_T03_CircularBufferWrap ========"));
    DAIUTIL_LOG_MIL(("====================================================="));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer, f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer status 0x%X", status));


    /* Write 1K buffer 3 times and ensure that there is no wrap around */
    for(idx = 0; idx < 3; idx++)
    {
        IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);
        DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers space [%u] p_address [%p] space_aux [%u] p_address_aux [%p]",
                         space, p_address, space_aux, p_address_aux));
        CU_ASSERT_EQUAL(space_aux, 0);
        memcpy(p_address, write_string, sizeof(write_string));
        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, sizeof(write_string));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(used_buffer_size, 3*ONE_KB);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, (TEST_BUFFER_SIZE - 1 - (3 * ONE_KB)));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                         &p_where, &amount, &p_where_aux, &amount_aux);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers amount [%u] p_where [%p] amount_aux [%u] p_where_aux [%p]",
                      amount, p_where,  amount_aux, p_where_aux));

    CU_ASSERT_EQUAL(amount, (3*ONE_KB));
    CU_ASSERT_EQUAL(amount_aux, 0);
    /* Copy 128 bytes from circular buffer to local array */
    memcpy(read_string, p_where, BYTES_128);
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer, BYTES_128);

    /* Now get the write pointers and check if space_aux is created and wrap around the data between space and aux_space*/
    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers space [%u] p_address [%p] space_aux [%u] p_address_aux [%p]",
                     space, p_address, space_aux, p_address_aux));
    if(space >= sizeof(write_string1))
    {
        memcpy(p_address, write_string, sizeof(write_string1));
    }
    else if((space + space_aux) >= sizeof(write_string1))
    {
        memcpy(p_address, &(write_string1[0]), space);
        memcpy(p_address_aux, &(write_string1[space]), (sizeof(write_string1) - space));
    }

    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, sizeof(write_string1));
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&f_test_circular_buffer,used_buffer_size, 0,
                                         &p_where, &amount, &p_where_aux, &amount_aux);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers amount [%u] p_where [%p] amount_aux [%u] p_where_aux [%p]",
                     amount, p_where,  amount_aux, p_where_aux));

    CU_ASSERT_NOT_EQUAL(amount, 0);
    CU_ASSERT_NOT_EQUAL(amount_aux, 0);

    /* Clean the buffer */
    IRIS_IMPL_UTIL_CIRCBUF_Empty(&f_test_circular_buffer);
}

/**
 * @brief Tests Circular buffer full scenario
 */
static void DAIUTILS_S03_T04_CircularBufferFull(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint32_t    free_space,
                used_buffer_size;

    /* Variables to hold write pointer details */
    uint32_t    space,
                space_aux;
    uint8_t     *p_address;
    uint8_t     *p_address_aux;
    uint8_t     write_string[ONE_KB] = "This is test string to check read and write functionality of Circular buffer";
    uint8_t     write_string1[ONE_KB+50] = "This is test string to check read and write functionality of Circular buffer";
    int         idx = 0;
    int         bytes_written = 0;


    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T04_CircularBufferFull");
    DAIUTIL_LOG_MIL(("====================================================="));
    DAIUTIL_LOG_MIL(("======== DAIUTILS_S03_T04_CircularBufferFull ========"));
    DAIUTIL_LOG_MIL(("====================================================="));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer, f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer status 0x%X", status));


    /* Write 1K buffer 3 times and ensure that there is no wrap around */
    for(idx = 0; idx < 3; idx++)
    {
        IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);
        DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers space [%u] p_address [%p] space_aux [%u] p_address_aux [%p]",
                         space, p_address, space_aux, p_address_aux));
        CU_ASSERT_EQUAL(space_aux, 0);

        if (EOK != memcpy_s(p_address, space, write_string, sizeof(write_string)))
        {
            DAIUTIL_LOG_FATAL(("memcpy_s failed"));
        }

        status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, sizeof(write_string));
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    }

    used_buffer_size = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(used_buffer_size, 3*ONE_KB);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetSize used_buffer_size %u", used_buffer_size));

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, (TEST_BUFFER_SIZE - 1 - (3 * ONE_KB)));
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    /* Now get the write pointers and check if we can write some more data */
    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&f_test_circular_buffer, &space, &p_address, &space_aux, &p_address_aux);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers space [%u] p_address [%p] space_aux [%u] p_address_aux [%p]",
                     space, p_address, space_aux, p_address_aux));
    if(space >= sizeof(write_string))
    {
        if (EOK != memcpy_s(p_address, space, write_string, sizeof(write_string)))
        {
            DAIUTIL_LOG_FATAL(("memcpy_s failed"));
        }
    }
    else if((space + space_aux) >= sizeof(write_string))
    {
        if (EOK != memcpy_s(p_address, space, &(write_string1[0]), space))
        {
            DAIUTIL_LOG_FATAL(("memcpy_s failed"));
        }

        if (EOK != memcpy_s(p_address_aux, space_aux, &(write_string1[space]),
                                (sizeof(write_string) - space)))
        {
            DAIUTIL_LOG_FATAL(("memcpy_s failed"));
        }
    }
    else
    {
        /* Write whatever possible */
        if(space > 0)
        {
            if (EOK != memcpy_s(p_address, space, &(write_string1[0]), space))
            {
                DAIUTIL_LOG_FATAL(("memcpy_s failed"));
            }
            bytes_written += space;
        }
        if(space_aux > 0)
        {
            if (EOK != memcpy_s(p_address_aux, space_aux, &(write_string1[space]),
                                space_aux))
            {
                DAIUTIL_LOG_FATAL(("memcpy_s failed"));
            }
            bytes_written += space_aux;
        }
    }

    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer, bytes_written);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    free_space = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    CU_ASSERT_EQUAL(free_space, 0);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace free_space %u", free_space));

    /* Clean the buffer */
    IRIS_IMPL_UTIL_CIRCBUF_Empty(&f_test_circular_buffer);
}

/**
 * @brief Verify that writing more than available freespace is failed gracefully
 */
static void DAIUTILS_S03_T05_WriteMoreThanFreeSpace(void)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;
    int                 bytes_to_write = 0;

    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T05_WriteMoreThanFreeSpace");
    DAIUTIL_LOG_MIL(("========================================================="));
    DAIUTIL_LOG_MIL(("======== DAIUTILS_S03_T05_WriteMoreThanFreeSpace ========"));
    DAIUTIL_LOG_MIL(("========================================================="));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer,
                                   f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer status 0x%X", status));

    /* Verify that write less than free space is successful */
    bytes_to_write = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer) / 2;
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer,
                                              bytes_to_write);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /* Verify that write more than free space is FAILED */
    bytes_to_write = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer) + 1;
    DAIUTIL_LOG_MIL(("FreeSpace %u, BytesToWrite %d",
                    IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer),
                    bytes_to_write));
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer,
                                              bytes_to_write);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);

    /* Verify that further good writes are successful */
    bytes_to_write = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer);
    DAIUTIL_LOG_MIL(("FreeSpace %u, BytesToWrite %d",
                    IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer),
                    bytes_to_write));
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer,
                                              bytes_to_write);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

/**
 * @brief Verify that writing more than available size is failed gracefully
 */
static void DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize(void)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;
    int                 bytes_to_write = 0;
    int                 bytes_to_read = 0;

    DAIUTIL_DECLARE_FUNCTION("DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize");
    DAIUTIL_LOG_MIL(("================================================================"));
    DAIUTIL_LOG_MIL(("======== DAIUTILS_S03_T06_ReadMoreThanAvailableDataSize ========"));
    DAIUTIL_LOG_MIL(("================================================================"));

    status = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&f_test_circular_buffer,
                                   f_buffer, TEST_BUFFER_SIZE);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
    DAIUTIL_LOG_MIL(("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer status 0x%X", status));

    /* write some data */
    bytes_to_write = IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(&f_test_circular_buffer) / 2;
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&f_test_circular_buffer,
                                              bytes_to_write);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /* read less than available data size and verify it is successful */
    bytes_to_read = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer) / 2;
    DAIUTIL_LOG_MIL(("AvailableDataSize %u, BytesToWrite %d",
                    IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer),
                    bytes_to_read));
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer,
                                             bytes_to_read);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /* Verify that read more than available data size is FAILED */
    bytes_to_read = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer) + 1;
    DAIUTIL_LOG_MIL(("AvailableDataSize %u, BytesToWrite %d",
                    IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer),
                    bytes_to_read));
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer,
                                             bytes_to_read);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);

    /* Verify that further good reads are successful */
    bytes_to_read = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer);
    DAIUTIL_LOG_MIL(("AvailableDataSize %u, BytesToWrite %d",
                    IRIS_IMPL_UTIL_CIRCBUF_GetSize(&f_test_circular_buffer),
                    bytes_to_read));
    status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(&f_test_circular_buffer,
                                             bytes_to_read);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

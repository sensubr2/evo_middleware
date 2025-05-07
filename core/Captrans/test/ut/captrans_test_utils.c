/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "captrans_test_internal.h"

extern CAPTRANS_UTILS_Buffers f_BufferList;

void *CAPTRANS_UTILS_ThreadMalloc(uint32_t size);
SYSTEM_STATUS CAPTRANS_UTILS_ThreadFree(void *ptr);
int CAPTRANS_UTILS_Thread_PrintMsg(char *msg);
int CAPTRANS_UTILS_Thread_PrintError(char *msg);

static const CAPTRANS_UTILS_ClutEntry CAPTRANS_UTILS_TEST_PNGClut[4] =
{
    {0x00U, 0x00U, 0x00U, 0x00U},
    {0xFFU, 0x00U, 0x00U, 0x7FU},
    {0x00U, 0xFFU, 0x00U, 0x7FU},
    {0x00U, 0x00U, 0xFFU, 0x7FU}
};

static const uint8_t CAPTRANS_UTILS_TEST_PNGData[64] =
{
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U,
    0x00U, 0x01U, 0x02U, 0x02U, 0x02U, 0x02U, 0x01U, 0x00U,
    0x00U, 0x01U, 0x02U, 0x03U, 0x03U, 0x02U, 0x01U, 0x00U,
    0x00U, 0x01U, 0x02U, 0x03U, 0x03U, 0x02U, 0x01U, 0x00U,
    0x00U, 0x01U, 0x02U, 0x02U, 0x02U, 0x02U, 0x01U, 0x00U,
    0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
};

/*****************************************************************************/
/**                                                                         **/
/**                              Real Test Cases                            **/
/**                                                                         **/
/*****************************************************************************/



/** @brief CAPTRANS_UTILS_TEST_MPMStatus
  * conversion of CAPTRANS_STATUS to MPM_ESDECODE_STATUS
  */
 void CAPTRANS_UTILS_TEST_MPMStatus(void)
{
    SYSTEM_STATUS mpm_status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_TEST_MPMStatus");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_UTILS_MapCaptransStatusToMpm(CAPTRANS_STATUS_OK, &mpm_status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(mpm_status, MPM_ESDECODE_STATUS_OK);

    CAPTRANS_UTILS_MapCaptransStatusToMpm(CAPTRANS_STATUS_PARAMETER_ERROR, &mpm_status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(mpm_status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    CAPTRANS_UTILS_MapCaptransStatusToMpm(CAPTRANS_STATUS_HARDWARE_ERROR, &mpm_status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(mpm_status, MPM_ESDECODE_STATUS_HARDWARE_ERROR);

    CAPTRANS_UTILS_MapCaptransStatusToMpm(CAPTRANS_STATUS_NOT_OK, &mpm_status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(mpm_status, MPM_ESDECODE_STATUS_NOT_OK);

    CAPTRANS_UTILS_MapCaptransStatusToMpm(CAPTRANS_STATUS_NOT_IMPLEMENTED, &mpm_status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(mpm_status, MPM_ESDECODE_STATUS_NOT_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/** @brief CAPTRANS_UTILS_TEST_SysInit
  * takes CAPTRANS through SYSINIT api cycle.
  */
void CAPTRANS_UTILS_TEST_ThreadUtils(void)
{
    SYSTEM_STATUS status;
    int rv;
    void* p_data;
    sem_t test_sem;
    MEMMAN_API_MemoryPoolHandle  *store_pool;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_TEST_ThreadUtils");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    store_pool = p_captrans_test_mem_pool_handle;
    p_captrans_test_mem_pool_handle = NULL;
    status = CAPTRANS_UTILS_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    p_captrans_test_mem_pool_handle = store_pool;
    (void)CAPTRANS_UTILS_Init();

    p_data = CAPTRANS_UTILS_ThreadMalloc(1U);
    CAPTRANS_TEST_CU_ASSERT_NOT_NULL(p_data);

    status = CAPTRANS_UTILS_ThreadFree(p_data);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MEMMAN_API_STATUS_OK);

    rv = CAPTRANS_UTILS_Thread_PrintMsg("Test Message");
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(rv, 0);

    rv = CAPTRANS_UTILS_Thread_PrintError("Test Error Message");
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(rv, 0);

    (void)sem_init(&test_sem, 0, 1U);
    status = CAPTRANS_UTILS_SemTimedWait(&test_sem, 1);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_UTILS_SemTimedWait(&test_sem, 1);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    (void)sem_destroy(&test_sem);

    status = CAPTRANS_UTILS_ThreadCreate(NULL, NULL, NULL, NULL, 0U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

 void CAPTRANS_UTILS_TEST_CircularBuffer(void)
{
    CAPTRANS_UTILS_CIRCULAR_BUFFER circ_buf;
    uint8_t buf_data[0x100U];
    uint8_t temp[0x20U];
    uint32_t i;
    SYSTEM_STATUS status;
    CAPTRANS_UTILS_Buffer* buffer;
    uint8_t* pubDataBytePtr;
    uint8_t* temp_ptr;
    uint32_t t;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_TEST_Timing");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    circ_buf.base = (uint8_t*)buf_data;
    circ_buf.size = (uint32_t)sizeof(buf_data);
    circ_buf.read_pos = 0U;
    circ_buf.write_pos = 0U;

    for(i = 0U; i < 0x100U; i++)
    {
        buf_data[i] = (uint8_t)i;
    }

    CAPTRANS_UTILS_CopyCircBytesToLinear(&circ_buf, 0x80U, (uint8_t*)temp, sizeof(temp));

    for(i = 0U; i < 20U; i++)
    {
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(temp[i], ((0x80U+i)%0x100U));
    }

    CAPTRANS_UTILS_CopyCircBytesToLinear(&circ_buf, 0xF0U, (uint8_t*)temp, sizeof(temp));

    for(i = 0U; i < 20U; i++)
    {
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(temp[i], ((0xF0U+i)%0x100U));
    }

    i = CAPTRANS_UTILS_CalculateBufferOffsetIndex(&circ_buf, 0x80U, 0x40U);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 0xC0U);

    i = CAPTRANS_UTILS_CalculateBufferOffsetIndex(&circ_buf, 0x80U, 0xC0U);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 0x40U);

    i = CAPTRANS_UTILS_CalculateBufferFreeSpace(&circ_buf);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 0xFFU);

    circ_buf.read_pos = 0x80U;
    circ_buf.write_pos = 0x40U;
    i = CAPTRANS_UTILS_CalculateBufferFreeSpace(&circ_buf);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 0x3FU);

    circ_buf.read_pos = 0x40U;
    circ_buf.write_pos = 0x80U;
    i = CAPTRANS_UTILS_CalculateBufferFreeSpace(&circ_buf);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 0xBFU);

    /* test invalid create */
    status = CAPTRANS_UTILS_BufferCreate(0x100U, 0x200U, (uint8_t*)buf_data, &buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    for (i = 0U; i < CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS; i++)
    {
        f_BufferList.atBufferData[i].bInUse = true;
    }
    status = CAPTRANS_UTILS_BufferCreate(0x100U, 0x10U, (uint8_t*)buf_data, &buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);
    for (i = 0U; i < CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS; i++)
    {
        f_BufferList.atBufferData[i].bInUse = false;
    }
    status = CAPTRANS_UTILS_BufferCreate(0x100U, 0x10U, NULL, &buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);


    /* test valid create */
    status = CAPTRANS_UTILS_BufferCreate(0x100U, 0x10U, (uint8_t*)buf_data, &buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferClear(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    for(i = 0U; i < 20U; i++)
    {
        temp[i] = (uint8_t)i;
    }
    status = CAPTRANS_UTILS_BufferWrite(buffer, 20U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    memset(temp, 0, 20U);

    for(i = 0U; i < 20U; i++)
    {
        status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, &pubDataBytePtr);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
        t = (uint32_t)*pubDataBytePtr;
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }

    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    for(i = 0U; i < 10U; i++)
    {
        t = (uint32_t)pubDataBytePtr[i];
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }

    i = CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(buffer);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 10U);

    i = CAPTRANS_UTILS_BufferGetNumberOfBytesFree(buffer);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(i, 230U);

    status = CAPTRANS_UTILS_BufferResetPeekPtr(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    for(i = 0U; i < 10U; i++)
    {
        status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, &pubDataBytePtr);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
        t = *pubDataBytePtr;
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i+10U);
    }

    /* test invalid destroy */
    buffer->bInUse = false;
    status = CAPTRANS_UTILS_BufferDestroy(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);
    buffer->bInUse = true;

    /* test NULL buffer calls */
    status = CAPTRANS_UTILS_BufferCreate(0x100U, 0x10U, (uint8_t*)buf_data, NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferClear(NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferResetPeekPtr(NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferPeekReadByte(NULL, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferRead(NULL, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferRead(buffer, 0U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    temp_ptr = buffer->pubBufferStartPtr;
    buffer->pubBufferStartPtr = NULL;

    status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);
    status = CAPTRANS_UTILS_BufferResetPeekPtr(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);

    buffer->pubBufferStartPtr = temp_ptr;

    status = CAPTRANS_UTILS_BufferWrite(buffer, 0U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferWrite(NULL, 10U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferWrite(buffer, 10U, NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_UTILS_BufferDestroy(NULL);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_PARAMETER_ERROR);

    /* test valid destroy */
    status = CAPTRANS_UTILS_BufferDestroy(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    /* test reserve buffer */
    status = CAPTRANS_UTILS_BufferCreate(25U, 10U, (uint8_t*)buf_data, &buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    for(i = 0U; i < 20U; i++)
    {
        temp[i] = (uint8_t)i;
    }
    status = CAPTRANS_UTILS_BufferWrite(buffer, 10U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 5U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 5U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferWrite(buffer, 10U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferWrite(buffer, 10U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);

    for(i = 0U; i < 10U; i++)
    {
        status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, &pubDataBytePtr);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
        t = (uint32_t)*pubDataBytePtr;
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }
    status = CAPTRANS_UTILS_BufferPeekReadByte(buffer, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    for(i = 0U; i < 10U; i++)
    {
        t = (uint32_t)pubDataBytePtr[i];
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }
    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 15U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_UTILS_BufferWrite(buffer, 5U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 5U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    for(i = 0U; i < 5U; i++)
    {
        t = (uint32_t)pubDataBytePtr[i];
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }

    status = CAPTRANS_UTILS_BufferWrite(buffer, 10U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferWrite(buffer, 2U, (uint8_t*)temp);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_UTILS_BufferRead(buffer, 10U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    for(i = 0U; i < 10U; i++)
    {
        t = (uint32_t)pubDataBytePtr[i];
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }

    status = CAPTRANS_UTILS_BufferRead(buffer, 2U, &pubDataBytePtr);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);
    for(i = 0U; i < 2U; i++)
    {
        t = (uint32_t)pubDataBytePtr[i];
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(t, i);
    }

    status = CAPTRANS_UTILS_BufferDestroy(buffer);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

void CAPTRANS_UTILS_TEST_PNGEncode(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_UTILS_ChunkList chunk_list;
    CAPTRANS_UTILS_ChunkListBase64Context base64Ctx;
    const uint8_t *data;
    uint32_t data_length;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_TEST_PNGEncode");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

printf("\n RSH: CAPTRANS_UTILS_TEST_PNGEncode called \n");
    CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x1000U, p_captrans_test_mem_pool_handle);
    CAPTRANS_UTILS_InitBase64(&base64Ctx);
   
    (void)CAPTRANS_UTILS_ChunkListWriteBase64(&chunk_list, (const uint8_t*)"Hello World\r\n", (uint32_t)strlen("Hello World\r\n"), &base64Ctx);
    (void)CAPTRANS_UTILS_FlushBase64(&chunk_list, &base64Ctx);
    (void)CAPTRANS_UTILS_ReadLine(&chunk_list, &data, &data_length);
    CAPTRANS_TEST_CU_ASSERT_STRING(data, "SGVsbG8gV29ybGQNCg==");
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(data_length, 20U);
    CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);

    CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x1000U, p_captrans_test_mem_pool_handle);

    CAPTRANS_UTILS_InitBase64(&base64Ctx);
    (void)CAPTRANS_UTILS_ChunkListWriteBase64(&chunk_list, (const uint8_t*)"Hello World\r\n", (uint32_t)strlen("Hello World\r\n"), &base64Ctx);
    (void)CAPTRANS_UTILS_FlushBase64(&chunk_list, &base64Ctx);

    CAPTRANS_UTILS_FreeChunk(&chunk_list, chunk_list.next);
    CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);

    CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x1000U, p_captrans_test_mem_pool_handle);
    status = CAPTRANS_UTILS_PNGEncodeBase64(&chunk_list, CAPTRANS_UTILS_TEST_PNGData, CAPTRANS_UTILS_TEST_PNGClut, 4U, 8U, 8U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)CAPTRANS_UTILS_ReadLine(&chunk_list, &data, &data_length);   
    CAPTRANS_TEST_CU_ASSERT_STRING(data,"iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAMAAADz0U65AAAADFBMVEUAAAD/AAAA/wAAAP+bwBPc");
//CAPTRANS_TEST_CU_ASSERT_STRING(data,"iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAMAAAAAAAAAAAAADFBMVEUAAAD/AAAA/wAAAP8AAAAA");
 CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(data_length, 76U);
    CAPTRANS_UTILS_FreeLine(&chunk_list, data);

    (void)CAPTRANS_UTILS_ReadLine(&chunk_list, &data, &data_length);
   CAPTRANS_TEST_CU_ASSERT_STRING(data, "AAAABHRSTlMAf39/hCNAYwAAAFpJREFUeAFiZIACAAAAAP//YmRgBLP+AwAAAP//AjJArP//AQAA");
 //  CAPTRANS_TEST_CU_ASSERT_STRING(data, "AAAABHRSTlMAf39/AAAAAAAAAFpJREFUeAFiZIACAAAAAP//YmRgBLP+AwAAAP//AjJArP//AQAA");
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(data_length, 76U);
    CAPTRANS_UTILS_FreeLine(&chunk_list, data);

    CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);

    CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x10U, p_captrans_test_mem_pool_handle);
    status = CAPTRANS_UTILS_PNGEncodeBase64(&chunk_list, CAPTRANS_UTILS_TEST_PNGData, CAPTRANS_UTILS_TEST_PNGClut, 4U, 8U, 8U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

void CAPTRANS_UTILS_TEST_Timing(void)
{
    uint32_t ms;
    ClockValue pts;
    ClockValue stc;
    int32_t diff_ms;
    xint64_t xint64_t_num;
    char xint64_t_string[32];
    int test;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_TEST_Timing");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* convert 1 day from pts to ms */
    pts.high = 0x00000001U;
    pts.low = 0xCF7C5800U;
    ms = CAPTRANS_UTILS_ConvertPtsToMilliSeconds(pts);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(86400000U, ms);

    pts.high = 0U;
    pts.low = 180000U;
    stc.high = 0U;
    stc.low = 90000U;
    printf("\n RSH: CAPTRANS_UTILS_TEST_Timing with pts.high as %d, stc high %d ",pts.high,stc.high);
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(1000, diff_ms);

    pts.high = 0U;
    pts.low = 90000U;
    stc.high = 0U;
    stc.low = 180000U;
    printf("\n RSH: CAPTRANS_UTILS_TEST_Timing with pts.high as %d, stc high %d ",pts.high,stc.high);
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(-1000, diff_ms);

    diff_ms = CAPTRANS_UTILS_GetPtsMilliSecondsLatency(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(1000, diff_ms);

    /* Wrap checks */

    pts.high = 0U;
    pts.low = 90000U;
    stc.high = 1U;
    stc.low = 0xFFFEA070U;
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(2000, diff_ms);

    pts.high = 1U;
    pts.low = 0xFFFEA070U;
    stc.high = 0U;
    stc.low = 90000U;
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(-2000, diff_ms);

    /* Out of range checks */

    pts.high = 2U;
    pts.low = 0U;
    stc.high = 0U;
    stc.low = 0xFFFFFFFFU;
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, diff_ms);

    pts.high = 0U;
    pts.low = 0U;
    stc.high = 2U;
    stc.low = 0xFFFFFFFFU;
    diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, diff_ms);

    xint64_t_num = i32_to_xint64_t(0x1234567,0x89ABCDEFU);
    test = strcmp("81985529216486895", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = xint64_t_sub(&i64zero,&xint64_t_num);
    test = strcmp("-81985529216486895", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = i32_to_xint64_t(0x1234,0x56789ABCU);
    test = strcmp("20015998343868", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = xint64_t_sub(&i64zero,&xint64_t_num);
    test = strcmp("-20015998343868", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = i32_to_xint64_t(0,0x123456U);
    test = strcmp("1193046", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = xint64_t_sub(&i64zero,&xint64_t_num);
    test = strcmp("-1193046", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    /* leading zero tests */

    xint64_t_num = i32_to_xint64_t(0x2386F2,0x7BACC203U);
    test = strcmp("10000000200000003", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = xint64_t_sub(&i64zero,&xint64_t_num);
    test = strcmp("-10000000200000003", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = i32_to_xint64_t(0,0x5F5E102U);
    test = strcmp("100000002", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    xint64_t_num = xint64_t_sub(&i64zero,&xint64_t_num);
    test = strcmp("-100000002", xint64_t_to_string(&xint64_t_num, xint64_t_string, sizeof(xint64_t_string)));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, test);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


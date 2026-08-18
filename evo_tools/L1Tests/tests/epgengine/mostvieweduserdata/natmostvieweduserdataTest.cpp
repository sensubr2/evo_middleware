/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * L1 unit tests for mostvieweduserdata.c
 */

#include "natmostvieweduserdataMock.h"

namespace {
class NatmostvieweduserdataMock
    : public ::testing::NiceMock<epgEngine_natmostvieweduserdataMock>
{
};
} /* namespace */

class epgEngine_natmostvieweduserdataTest
    : public EvoBaseFixture<NatmostvieweduserdataMock>
{
protected:
    static const void *VALID_ENV;
};

const void *epgEngine_natmostvieweduserdataTest::VALID_ENV =
    reinterpret_cast<void *>(0xDEADBEEF);

/**
 * @Test Case Number: 1
 * @brief: APIMalloc failure returns NULL.
 * @details: If APIMalloc returns NULL, the function returns NULL and
 *           does not call StatEngine or APIFree.
 * @param[in] env valid, request type 0, size 5
 * @return NULL
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_APIMallocFails_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return((void *)NULL));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(::testing::_))
        .Times(0);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 5);

    EXPECT_EQ((jintArray)0, result);
}

/**
 * @Test Case Number: 2
 * @brief: StatEngine failure returns NULL.
 * @details: Allocation succeeds but query returns ERROR. Function must
 *           return NULL and free allocated memory.
 * @param[in] env valid, request type 0, size 5
 * @return NULL
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_StatEngineQueryFails_TestNegative)
{
    USHORT buffer[5] = {0};

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(5 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 5);

    EXPECT_EQ((jintArray)0, result);
}

/**
 * @Test Case Number: 3
 * @brief: Zero channel response returns NULL.
 * @details: Query succeeds but channel count is zero; this is a valid,
 *           expected outcome (zero most-viewed channels is a possible
 *           state), so JNI array conversion must not run and memory
 *           must be freed.
 * @param[in] env valid, request type 0, size 5
 * @return NULL
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_ZeroChannelsReturned_TestPositive)
{
    USHORT buffer[5] = {0};

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(5 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                *count = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 5);

    EXPECT_EQ((jintArray)0, result);
}

/**
 * @Test Case Number: 4
 * @brief: MOST_WATCHED success path.
 * @details: Query returns 3 channels and JNI array conversion succeeds.
 * @param[in] env valid, request type 0, size 5
 * @return non-zero jintArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_MostWatchedSuccess_TestPositive)
{
    USHORT buffer[5] = {0};
    const jintArray VALID_ARRAY = 0xABCD;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(5 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                channelList[0] = 101;
                channelList[1] = 102;
                channelList[2] = 103;
                *count = 3;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    const_cast<void *>(VALID_ENV), buffer, 3))
        .Times(1)
        .WillOnce(::testing::Return(VALID_ARRAY));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 5);

    EXPECT_EQ(VALID_ARRAY, result);
}

/**
 * @Test Case Number: 5
 * @brief: RECENT_WATCHED success path.
 * @details: Verifies request type forwarding and successful JNI output.
 * @param[in] env valid, request type 1, size 3
 * @return non-zero jintArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_RecentWatchedSuccess_TestPositive)
{
    USHORT buffer[3] = {0};
    const jintArray VALID_ARRAY = 0xBEEF;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(3 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)1, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                channelList[0] = 201;
                channelList[1] = 202;
                *count = 2;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    const_cast<void *>(VALID_ENV), buffer, 2))
        .Times(1)
        .WillOnce(::testing::Return(VALID_ARRAY));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 1, 3);

    EXPECT_EQ(VALID_ARRAY, result);
}

/**
 * @Test Case Number: 6
 * @brief: Java int array creation failure.
 * @details: Upstream query succeeds but Java array conversion returns
 *           NULL; function returns NULL and still frees memory.
 * @param[in] env valid, request type 0, size 5
 * @return NULL
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_JavaArrayCreationFails_TestNegative)
{
    USHORT buffer[5] = {0};

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(5 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                channelList[0] = 100;
                *count = 1;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return((jintArray)0));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 5);

    EXPECT_EQ((jintArray)0, result);
}

/**
 * @Test Case Number: 7
 * @brief: CLIENT_GetEPGNvramBufferGenreIndexInfo failure returns 0.
 * @details: Function aborts before storage access on client config
 *           retrieval failure.
 * @param[in] env valid, request type 0
 * @return 0 jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_ClientConfigFails_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ((jbyteArray)0, result);
}

/**
 * @Test Case Number: 8
 * @brief: Invalid offset returns 0.
 * @details: Offset at or above max EPG buffer size is rejected.
 * @param[in] env valid, request type 0
 * @return 0 jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_InvalidBufferOffset_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset = EPGE_NV_MAX_EPG_BUFFER_SIZE;
                info->number_of_bytes = 2;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ((jbyteArray)0, result);
}

/**
 * @Test Case Number: 9
 * @brief: Storage read failure returns 0.
 * @details: Client info retrieval succeeds but storage read fails,
 *           so byte array conversion must not be called.
 * @param[in] env valid, request type 0
 * @return 0 jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_StorageGetFails_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset = 0;
                info->number_of_bytes = 4;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(::testing::_, 0, 4))
        .Times(1)
        .WillOnce(::testing::Return(ERROR));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaByteArrayFromCDataArray(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(0);

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ((jbyteArray)0, result);
}

/**
 * @Test Case Number: 10
 * @brief: natGetMostViewedInfo success path.
 * @details: Reads EPG byte for request index and marshals low/high
 *           nibble values as Java byte array.
 * @param[in] env valid, request type 2
 * @return non-zero jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_SuccessPath_TestPositive)
{
    const jbyteArray VALID_BYTE_ARRAY = 0xFACE;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset = 0;
                info->number_of_bytes = 10;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(::testing::_, 0, 10))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](UBYTE *buffer, USHORT offset, USHORT length) -> STATUS {
                memset(buffer, 0, length);
                buffer[2] = 0x35;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaByteArrayFromCDataArray(
                    const_cast<void *>(VALID_ENV), ::testing::_, 2))
        .Times(1)
        .WillOnce(::testing::Return(VALID_BYTE_ARRAY));

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 2);

    EXPECT_EQ(VALID_BYTE_ARRAY, result);
}

/**
 * @Test Case Number: 11
 * @brief: Minimum size happy path for channel list.
 * @details: size 1 with one returned channel should marshal correctly.
 * @param[in] env valid, request type 0, size 1
 * @return non-zero jintArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_SingleChannelMinSize_TestPositive)
{
    USHORT buffer[1] = {0};
    const jintArray VALID_ARRAY = 0x1111;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(1 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                channelList[0] = 999;
                *count = 1;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    const_cast<void *>(VALID_ENV), buffer, 1))
        .Times(1)
        .WillOnce(::testing::Return(VALID_ARRAY));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 1);

    EXPECT_EQ(VALID_ARRAY, result);
}

/**
 * @Test Case Number: 12
 * @brief: Full buffer usage path.
 * @details: Returned channel count exactly equals requested size.
 * @param[in] env valid, request type 0, size 3
 * @return non-zero jintArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetChannelList_BufferFullAllSlotsUsed_TestPositive)
{
    USHORT buffer[3] = {0};
    const jintArray VALID_ARRAY = 0x2222;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIMalloc(3 * sizeof(USHORT)))
        .Times(1)
        .WillOnce(::testing::Return((void *)buffer));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStatisticsEngineGetChannelLcnList(
                    (SE_CHANNEL_LIST_TYPE)0, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](SE_CHANNEL_LIST_TYPE type, USHORT *count,
               USHORT *channelList) -> STATUS {
                channelList[0] = 10;
                channelList[1] = 20;
                channelList[2] = 30;
                *count = 3;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaIntArrayFromCShortArray(
                    const_cast<void *>(VALID_ENV), buffer, 3))
        .Times(1)
        .WillOnce(::testing::Return(VALID_ARRAY));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                APIFree(buffer))
        .Times(1);

    jintArray result = Java_com_nds_core_MostViewedUserData_natGetChannelList(
        const_cast<void *>(VALID_ENV), (jclass)0, 0, 3);

    EXPECT_EQ(VALID_ARRAY, result);
}

/**
 * @Test Case Number: 13
 * @brief: Boundary valid offset path.
 * @details: offset == max-1 is still valid and must continue to storage
 *           read and JNI conversion.
 * @param[in] env valid, request type 0
 * @return non-zero jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_BoundaryValidOffset_TestPositive)
{
    const jbyteArray VALID_BYTE_ARRAY = 0xB0ED;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset =
                    EPGE_NV_MAX_EPG_BUFFER_SIZE - 1;
                info->number_of_bytes = 1;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(
                    ::testing::_,
                    (USHORT)(EPGE_NV_MAX_EPG_BUFFER_SIZE - 1),
                    (USHORT)1))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](UBYTE *buffer, USHORT offset, USHORT length) -> STATUS {
                buffer[0] = 0x12;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaByteArrayFromCDataArray(
                    const_cast<void *>(VALID_ENV), ::testing::_, 2))
        .Times(1)
        .WillOnce(::testing::Return(VALID_BYTE_ARRAY));

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ(VALID_BYTE_ARRAY, result);
}

/**
 * @Test Case Number: 14
 * @brief: Request index zero nibble decode path.
 * @details: Uses first byte and validates conversion path for request
 *           type 0.
 * @param[in] env valid, request type 0
 * @return non-zero jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_RequestTypeZeroFirstByte_TestPositive)
{
    const jbyteArray VALID_BYTE_ARRAY = 0xCA11;

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset = 0;
                info->number_of_bytes = 5;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(::testing::_, 0, 5))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](UBYTE *buffer, USHORT offset, USHORT length) -> STATUS {
                memset(buffer, 0, length);
                buffer[0] = 0xAB;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaByteArrayFromCDataArray(
                    const_cast<void *>(VALID_ENV), ::testing::_, 2))
        .Times(1)
        .WillOnce(::testing::Return(VALID_BYTE_ARRAY));

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ(VALID_BYTE_ARRAY, result);
}

/**
 * @Test Case Number: 15
 * @brief: Java byte array creation failure returns 0.
 * @details: Upstream calls succeed but JavaByteArrayFromCDataArray
 *           returns 0.
 * @param[in] env valid, request type 0
 * @return 0 jbyteArray
 */
TEST_F(epgEngine_natmostvieweduserdataTest,
       natGetMostViewedInfo_JavaByteArrayCreationFails_TestNegative)
{
    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                CLIENT_GetEPGNvramBufferGenreIndexInfo(::testing::_))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](EPG_NVRAM_BUFFER_INFO *info) -> STATUS {
                info->nvram_buffer_offset = 0;
                info->number_of_bytes = 4;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                ENGAPIStorageGetEpgBuffer(::testing::_, 0, 4))
        .Times(1)
        .WillOnce(::testing::Invoke(
            [](UBYTE *buffer, USHORT offset, USHORT length) -> STATUS {
                memset(buffer, 0, length);
                buffer[0] = 0x55;
                return OK;
            }));

    EXPECT_CALL(GetInstance<epgEngine_natmostvieweduserdataMock>(),
                JavaByteArrayFromCDataArray(
                    ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::Return((jbyteArray)0));

    jbyteArray result =
        Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
            const_cast<void *>(VALID_ENV), (jclass)0, 0);

    EXPECT_EQ((jbyteArray)0, result);
}

#include "db_test_internal.h"

/* DVB service population */
void Test_02_01_DBS_BasicPopulation()
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    PL_NEW_BAT_SUB_TABLE    bat_sub_table = {0};
    uint16_t                bouquet_id = TEST_BOQUET_ID;
    bool                    bool_true = TRUE;
    PL_NEW_SDT_SUB_TABLE    sdt_sub_table = {0};

    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_BOUQUET_ID, (void *)&bouquet_id);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_PROCESS_NEW_TABLE, (void *)&bool_true);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_NW_SCAN, (void *)&bool_true);

    bat_sub_table.bouquet_id = TEST_BOQUET_ID;
    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_PostEvent(
                                                EV_NEW_BAT_SUB_TABLE,
                                                (const void *)&bat_sub_table,
                                                sizeof(PL_NEW_BAT_SUB_TABLE))))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    sdt_sub_table.transport_stream_id = 1;
    sdt_sub_table.original_network_id = 2;
    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_PostEvent(
                                                EV_NEW_SDT_SUB_TABLE,
                                                (const void *)&sdt_sub_table,
                                                sizeof(PL_NEW_SDT_SUB_TABLE))))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);


    return_status = DP_API_Term();
}



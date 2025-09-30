#include "db_test_internal.h"

void DBC_Callback(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload)
{
    //Do nothing;
}

void Test_01_01_DP_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    CDB_SCHEMA_CLASS *  cdb_class;
    CDB_CONFIG          cdb_conf;

    return_status = DP_API_Init();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    /* Allow DB task to run and complete init process */
    sleep(1);

    DBE_GetSchemaMethods(&cdb_class);
    cdb_conf.days_of_ei_to_store = 4;
    cdb_conf.max_memory = 10 * 10 * 1024;
    cdb_class->CDB_Init(&cdb_conf);

    return_status = DP_API_Term();
}

void Test_01_02_DP_Init_Again(void)
{
    SYSTEM_STATUS   return_status;

    return_status = DP_API_Init();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    /* Calling Init again */
    return_status = DP_API_Init();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_03_DP_Term(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    return_status = DP_API_Init();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_04_DP_Term_Again(void)
{
    SYSTEM_STATUS   return_status;

    return_status = DP_API_Init();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_05_DP_CreateClient(void)
{
    SYSTEM_STATUS       return_status;
    DBC_CLIENT_INFO     client_info;
    DBC_CLIENT_HANDLE   client_handle;

    return_status = DP_API_Init();

    client_info.callback = DBC_Callback;
    strcpy(client_info.name, "Test_01_05");
    return_status = DBC_RegisterClient(
                        &client_info,
                        &client_handle);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DBC_DeRegisterClient(client_handle);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_06_DP_MaxCreateClient(void)
{
    SYSTEM_STATUS       return_status;
    DBC_CLIENT_INFO     client_info[DBC_MAX_NUMBER_OF_CLIENT + 1];
    DBC_CLIENT_HANDLE   client_handle[DBC_MAX_NUMBER_OF_CLIENT + 1];
    uint32_t            access_type;

    return_status = DP_API_Init();

    for (access_type = 0; access_type < DBC_MAX_NUMBER_OF_CLIENT - 1; access_type++)
    {
        client_info[access_type].callback = DBC_Callback;
        sprintf(client_info[access_type].name, "Test_01_06.%d", access_type);
        client_info[access_type].db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK | DBC_DB_PLANNER_MASK;
        return_status = DBC_RegisterClient(
                            &client_info[access_type],
                            &client_handle[access_type]);
        CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    }

    /* Now create extra client, this should give me error */
    client_info[access_type].callback = DBC_Callback;
    client_info[access_type].db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK | DBC_DB_PLANNER_MASK;
    sprintf(client_info[access_type].name, "Test_01_06.%d", access_type);
    return_status = DBC_RegisterClient(
                        &client_info[access_type],
                        &client_handle[access_type]);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NOT_OK);

    for (access_type = 0; access_type < DBC_MAX_NUMBER_OF_CLIENT - 1; access_type++)
    {
        return_status = DBC_DeRegisterClient(client_handle[access_type]);
        CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    }

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_07_DP_CheckEventLocks(void)
{
    SYSTEM_STATUS       return_status;
    DBC_CLIENT_INFO     client_info;
    DBC_CLIENT_HANDLE   client_handle;
    sqlite3 *           sqlite_handle;
    uint32_t            access_type;
    uint32_t            loop_index;

    return_status = DP_API_Init();

    client_info.callback = DBC_Callback;
    strcpy(client_info.name, "Test_01_07");
    client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK | DBC_DB_PLANNER_MASK;
    return_status = DBC_RegisterClient(
                        &client_info,
                        &client_handle);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    for ( access_type = DBC_DB_ACCESS_TYPE_UNDEF + 1;
          access_type < DBC_DB_ACCESS_TYPE_LAST;
          access_type++)
    {
        return_status = DBC_AcquireDBAccess(
                            client_handle,
                            DBC_SOURCE_DB_EVENT,
                            access_type,
                            &sqlite_handle);
        CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NEW_DB_HANDLE);

        return_status = DBC_ReleaseDBAccess(
                            client_handle,
                            DBC_SOURCE_DB_EVENT,
                            access_type);
        CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    }

    /* Parallel 10 read test */
    for (loop_index = 0; loop_index < 10; loop_index++)
    {
        return_status = DBC_AcquireDBAccess(
                            client_handle,
                            DBC_SOURCE_DB_EVENT,
                            DBC_DB_ACCESS_TYPE_READ,
                            &sqlite_handle);
        if (0 == loop_index)
        {
            CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NEW_DB_HANDLE);
        }
        else
        {
            CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
        }
    }

    for (loop_index = 0; loop_index < 10; loop_index++)
    {
        return_status = DBC_ReleaseDBAccess(
                            client_handle,
                            DBC_SOURCE_DB_EVENT,
                            DBC_DB_ACCESS_TYPE_READ);
        CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    }

    return_status = DBC_DeRegisterClient(client_handle);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}

void Test_01_08_DP_CheckPKNGetStatement(void)
{
    SYSTEM_STATUS       return_status;
    LOCATOR             event_locator;
    sqlite3_stmt *      sqlite_statement;

    return_status = DP_API_Init();

    event_locator.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
    event_locator.loc.evt_ref.event_id = 0x11;
    event_locator.loc.evt_ref.service_id = 0x12;
    event_locator.loc.evt_ref.transport_stream_id = 0x13;
    event_locator.loc.evt_ref.original_network_id = 0x14;
    return_status = PKN_CheckAndGetStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        (void *)&event_locator,
                        &sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

    return_status = PKN_ReleaseStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    event_locator.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
    event_locator.loc.evt_ref.event_id = 0x11;
    event_locator.loc.evt_ref.service_id = 0x12;
    event_locator.loc.evt_ref.transport_stream_id = 0x13;
    event_locator.loc.evt_ref.original_network_id = 0x14;
    return_status = PKN_CheckAndGetStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        (void *)&event_locator,
                        &sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

    return_status = PKN_ReleaseStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    event_locator.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
    event_locator.loc.evt_ref.event_id = 0x11;
    event_locator.loc.evt_ref.service_id = 0x12;
    event_locator.loc.evt_ref.transport_stream_id = 0x13;
    event_locator.loc.evt_ref.original_network_id = 0x14;
    return_status = PKN_CheckAndGetStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        (void *)&event_locator,
                        &sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

    return_status = PKN_ReleaseStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    event_locator.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
    event_locator.loc.evt_ref.event_id = 0x09;
    event_locator.loc.evt_ref.service_id = 0x12;
    event_locator.loc.evt_ref.transport_stream_id = 0x13;
    event_locator.loc.evt_ref.original_network_id = 0x14;
    return_status = PKN_CheckAndGetStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        (void *)&event_locator,
                        &sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

    return_status = PKN_ReleaseStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    event_locator.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
    event_locator.loc.evt_ref.event_id = 0x09;
    event_locator.loc.evt_ref.service_id = 0x12;
    event_locator.loc.evt_ref.transport_stream_id = 0x13;
    event_locator.loc.evt_ref.original_network_id = 0x14;
    return_status = PKN_CheckAndGetStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        (void *)&event_locator,
                        &sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_NO_DATA);

    return_status = PKN_ReleaseStatement(
                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                        sqlite_statement);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
}


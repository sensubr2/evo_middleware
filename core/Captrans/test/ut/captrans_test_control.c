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

static MPM_ESDECODE_STREAM_HANDLE f_stream_handle = 2U;

static CAPTRANS_CONTROL_Handle f_control_handle = CAPTRANS_HANDLE_INVALID;
static CAPTRANS_INPUT_DATA_TRANSFER f_decoder_transfer_func = NULL;
//int g_captrans_test_errorReturn = 0;

static uint32_t f_encoder_new_count = 0U;
static uint32_t f_encoder_delete_count = 0U;

static CAPTRANS_HTTP_Handle f_http_handle[2] = {(CAPTRANS_HTTP_Handle)5U, (CAPTRANS_HTTP_Handle)6U};
static CAPTRANS_ConnPset f_http_conn_pset[2];

static CAPTRANS_OUTPUT_Handle f_output_handle;
static CAPTRANS_Handle f_senddata_handle;
static CAPTRANS_ENCODE_SendData_func f_pfnSendData;

static CAPTRANS_OUTPUT_CueHandle f_pending_cue_handle = CAPTRANS_HANDLE_INVALID;
static uint32_t f_ms = 0U;

static uint32_t f_expected_cues = 0U;
static uint32_t f_expected_cues_seen = 0U;
static uint32_t f_unexpexted_cues_seen = 0U;
static const uint32_t* f_expected_cues_start_time = NULL;
static const uint32_t* f_expected_cues_end_time = NULL;

static sem_t f_test_control_decoder_sem;
static sem_t f_test_control_cue_sem;

/* Allow us to peak into the pending connection state */
extern uint8_t f_captrans_control_pending_requests_count;


/*****************************************************************************/
/**                                                                         **/
/**                          Function Prototypes                            **/
/**                                                                         **/
/*****************************************************************************/
//static void CAPTRANS_CONTROL_TEST_Version(void);
//static void CAPTRANS_CONTROL_TEST_SysInit(void);
//static void CAPTRANS_CONTROL_TEST_ConnectAfterStart(void);
//static void CAPTRANS_CONTROL_TEST_ConnectBeforeStart(void);
static void CAPTRANS_CONTROL_TESTcoverage(void);
//static void CAPTRANS_CONTROL_TESToutOfSequenceCalls(void);
//static void CAPTRANS_CONTROL_TESTlockProblems(void);


SYSTEM_STATUS CAPTRANS_TEST_EnableCaptionDelivery(CAPTRANS_Handle stream_handle, CAPTRANS_INPUT_DATA_TRANSFER transfer_func)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_EnableCaptionDelivery");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    f_control_handle = stream_handle;
    f_decoder_transfer_func = transfer_func;


    (void)sem_post(&f_test_control_decoder_sem);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Create a new encoder context.
  *
  *  @param[out] encoder - returns encoder handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_New(CAPTRANS_ENCODER_Handle *encoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_MIME_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    *encoder = (CAPTRANS_ENCODER_Handle)f_encoder_new_count;

    f_encoder_new_count++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Deletes an encoder context.
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Delete(CAPTRANS_ENCODER_Handle encoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_MIME_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    f_encoder_delete_count++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Initializes an encoder context. The encode should send an initial
  *  response to the pfnSendData callback to inform client subtitle format.
  *  pfnSendData is stored for use with all lates encoded cue's
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] output_handle - handle of output database
  *  @param[in] pfnSendData - callback function to recieve encoded data
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Init(CAPTRANS_ENCODER_Handle encoder, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_Handle senddata_handle, CAPTRANS_ENCODE_SendData_func pfnSendData, CAPTRANS_INPUT_DATA_TYPE input_data_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_MIME_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(input_data_type,CAPTRANS_INPUT_DATA_TYPE_TEST);

    if((encoder & 0x1U) == 0U)
    {
        printf("\n RSH: CAPTRANS_CONTROL_TEST_MIME_Init: Assigning the send data callbacks \n");
        f_output_handle = output_handle;
        f_senddata_handle = senddata_handle;
        f_pfnSendData = pfnSendData;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Terminates an encoder context. The encode should send any
  *  termination data at this point
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_Term(CAPTRANS_ENCODER_Handle encoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_MIME_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Encodes a number of cues using given encoder context.
  *  The encode shall send all encoded data relating to these cues to the
  *  pfnSendData privided at initialization.
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] cue_handle - array of cue handles to encode
  *  @param[in] cue_count - coint of entries in cue handle array
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_CONTROL_TEST_MIME_EncodeCue(CAPTRANS_ENCODER_Handle encoder, const CAPTRANS_OUTPUT_CueHandle *cue_handle, uint32_t cue_count)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i;
    CAPTRANS_OUTPUT_Time start_time;
    CAPTRANS_OUTPUT_Time end_time;
    CAPTRANS_UTILS_ChunkList chunk_list;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_MIME_EncodeCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    if((encoder & 0x1U) == 0U)
    {
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(cue_count,1U);

        for(i = 0U; i < cue_count; i++)
        {
            (void)CAPTRANS_OUTPUT_getCueStartTime(cue_handle[i], &start_time);
            (void)CAPTRANS_OUTPUT_getCueEndTime(cue_handle[i], &end_time);

            if(f_expected_cues_seen < f_expected_cues)
            {
                CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_cues_start_time[f_expected_cues_seen], xint64_t_low(&start_time.ms));
                CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_cues_end_time[f_expected_cues_seen], xint64_t_low(&end_time.ms));
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("cue %i recieved start_time = %ums expected %ums end_time = %ums expected = %ums",
                                                     f_expected_cues_seen,
                                                     xint64_t_low(&start_time.ms),
                                                     f_expected_cues_start_time[f_expected_cues_seen],
                                                     xint64_t_low(&end_time.ms),
                                                     f_expected_cues_end_time[f_expected_cues_seen]));
                f_expected_cues_seen++;
            }
            else
            {
                DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: Unexpected cue recieved start_time = %ums end_time = %ums", xint64_t_low(&start_time.ms), xint64_t_low(&end_time.ms)));
                CAPTRANS_TEST_CU_FAIL("Unexpected cue recieved");
                f_unexpexted_cues_seen++;
            }

            /* Post a semaphore for each cue to enable the test to move time on */
            CAPTRANS_TEST_SEMPOST(&f_test_control_cue_sem);
        }


        CAPTRANS_UTILS_ChunkListInit(&chunk_list,1U,p_captrans_test_mem_pool_handle);
        chunk_list.chunk_data = (uint8_t*)"Hello World";
        chunk_list.chunk_length = (uint32_t)strlen((const char*)"Hello World");
        (void)f_pfnSendData(f_senddata_handle, &chunk_list);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_SendData(CAPTRANS_Handle handle, const CAPTRANS_UTILS_ChunkList* chunk_list)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    int check;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_SendData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    printf("\n RSH: CAPTRANS_CONTROL_TEST_SendData: called!! \n");
    check = strncmp("Hello World", (const char*)chunk_list->chunk_data, (size_t)chunk_list->chunk_length);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(check, 0);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(chunk_list->chunk_length,(uint32_t)strlen("Hello World"));

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_RetrieveConnPset(CAPTRANS_HTTP_Handle job_handle, CAPTRANS_ConnPset *pset)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_RetrieveConnPset");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    for(i = 0U; i < 2U; i++)
    {
        if(f_http_handle[i] == job_handle)
        {
            (void)SYSTEMLOCATOR_Clone(f_http_conn_pset[i].content_loc, &pset->content_loc);
            strncpy((char*)pset->mime_type, (const char*)f_http_conn_pset[i].mime_type, CAPTRANS_HTTP_MAX_MIME_LEN);
            strncpy((char*)pset->destination, (const char*)f_http_conn_pset[i].destination, CAPTRANS_HTTP_MAX_IP_LEN);
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS CAPTRANS_CONTROL_TEST_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_Time cue_time;
    CAPTRANS_OUTPUT_Span span;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_CueHandle cue_handle;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(data_length,4U);

    f_ms += 1000U;
    cue_time.pts.high = 0U;
    cue_time.pts.low = f_ms*90U;
    cue_time.ms = i32_to_xint64_t(0, 0);

printf("\n RSH: CAPTRANS_CONTROL_TEST_DecodeData with pending cue handle 0x%x", f_pending_cue_handle);
    if(f_pending_cue_handle != CAPTRANS_HANDLE_INVALID)
    {
        status = CAPTRANS_OUTPUT_setCueEndTime(f_pending_cue_handle, &cue_time);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

        status = CAPTRANS_CONTROL_PostCue(f_control_handle, CAPTRANS_HANDLE_INVALID);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

        f_pending_cue_handle = CAPTRANS_HANDLE_INVALID;
    }


    span.style_handle = CAPTRANS_HANDLE_INVALID;
    span.utf8_text = (const uint8_t*)"Hello World";
    memset(&cue, 0, sizeof(cue));

    status = CAPTRANS_OUTPUT_addCue(f_output_handle, &cue, &cue_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addSpan(cue_handle, &span);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    status = CAPTRANS_CONTROL_PostCue(f_control_handle, cue_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    /* Update pending cue list */
    status = CAPTRANS_CONTROL_PostCue(f_control_handle, CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

    f_pending_cue_handle = cue_handle;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}


/*****************************************************************************/
/**                                                                         **/
/**                              Real Test Cases                            **/
/**                                                                         **/
/*****************************************************************************/

#if 0
/** @brief CAPTRANS_CONTROL_TEST_SysInit
  * takes CAPTRANS through SYSINIT api cycle.
  */
static void CAPTRANS_CONTROL_TEST_Version(void)
{
    char versionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_Version");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

//    CU_STAT_START_TIME(cu_stats); /* Start time for routine */

    /* check we cope with NULL pointer */
   // status = CAPTRANS_GetVersionString(NULL);
  //  CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_GetVersionString(versionString);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
   // CU_STAT_END_TIME(cu_stats);
   // CU_STAT_GET_MEM(cu_stats);
//    CU_STATS(cu_stats);
}
#endif

/** @brief CAPTRANS_CONTROL_TEST_SysInit
  * takes CAPTRANS through SYSINIT api cycle.
  */
  #if 0
static void CAPTRANS_CONTROL_TEST_SysInit(void)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_SysInit");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

   // CU_STAT_START_TIME(cu_stats); /* Start time for routine */

    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* -ve test */
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestUndef, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_NOT_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Full cycle */
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestActive, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestPVR, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestStandby, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* restart for future tests */
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    /* Module test run in Initialised state
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    status = CAPTRANS_RunLevelRequest(SYSINIT_RunLevelRequestActive, g_component_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSINIT_STATUS_OK);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    */

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
   // CU_STAT_END_TIME(cu_stats);
   // CU_STAT_GET_MEM(cu_stats);
   // CU_STATS(cu_stats);
}
#endif

void CAPTRANS_CONTROL_TEST_ConnectAfterStart(void)
{
    SYSTEM_STATUS status;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 1U;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    SYSTEMLOCATOR_Handle source;
    SYSTEMLOCATOR_Handle destination;
    const uint8_t data[4] = {0x01U, 0x23U, 0x45U, 0x67U};
    ClockValue pts = {0U, 0U};
    xint64_t orig_PTS;
    xint64_t tx_PTS;
    xint64_t tx_ms;
    CAPTRANS_OUTPUT_Time cue_time;
    static const uint32_t expexted_cues_start_time[] = {1000U, 2000U, 3000U, 3000U};
    static const uint32_t expexted_cues_end_time[] = {2000U, 3000U, 4000U, 4500U};

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_ConnectAfterStart");

    f_encoder_new_count = 0U;
    f_encoder_delete_count = 0U;
    f_ms = 0U;
    f_expected_cues = 4U;
    f_expected_cues_seen = 0U;
    f_unexpexted_cues_seen = 0U;
    f_expected_cues_start_time = &expexted_cues_start_time[0];
    f_expected_cues_end_time = &expexted_cues_end_time[0];

    (void)sem_init(&f_test_control_decoder_sem, 0, 0U);
    (void)sem_init(&f_test_control_cue_sem, 0, 0U);

    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &source);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 1U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 2U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, 3U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 4U);

    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION, &destination);
    (void)SYSTEMLOCATOR_SetIntegerProperty(destination, SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, 1U);
    (void)SYSTEMLOCATOR_SetStringProperty(destination, SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, (uint8_t*)"127.0.0.1");

    data_source.data_type = MPM_ESDECODE_DATA_TYPE_TEST;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    CAPTRANS_TEST_SetCurrentStreamTime(MCM_MEDIACONN_HANDLE_INVALID, 0U, 0U, true);

    CAPTRANS_Initialise();

   printf("\n RSH: CAPTRANS_Initialise is done!@! \n ");

    status = CAPTRANS_CONTROL_Init();
     printf("\n RSH: CAPTRANS_CONTROL_Init status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    printf("\n RSH: CAPTRANS_TEST_OpenDecoder status %d ",status);

    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Decoder must be configured before delivery is enabled!! */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);

    printf("\n RSH: CAPTRANS_TEST_ConfigDecoder status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, source, destination);
     printf("\n RSH: CAPTRANS_TEST_SetLocators status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* do it again for coverage */
    status = CAPTRANS_TEST_SetLocators(f_stream_handle, source, destination);
    printf("\n RSH: CAPTRANS_TEST_SetLocators2 status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    printf("\n RSH: CAPTRANS_TEST_StartFiltering status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    printf("\n RSH: CAPTRANS_TEST_StartDecoding status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    (void)sem_wait(&f_test_control_decoder_sem);

    f_http_conn_pset[0].content_loc = source;
    strncpy((char*)f_http_conn_pset[0].mime_type, "test", CAPTRANS_HTTP_MAX_MIME_LEN);
    strncpy((char*)f_http_conn_pset[0].destination, "127.0.0.1", CAPTRANS_HTTP_MAX_IP_LEN);

    status = CAPTRANS_CONTROL_ConnectionRequest(f_http_handle[0], CAPTRANS_CONNECTION_TYPE_TEST);
        printf("\n RSH: CAPTRANS_CONTROL_ConnectionRequest status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    printf("\n RSH: CAPTRANS_CONTROL_ConnectionRequest passed 1 \n");

   /* f_http_conn_pset[1].content_loc = source;
    strncpy((char*)f_http_conn_pset[1].mime_type, "test", CAPTRANS_HTTP_MAX_MIME_LEN);
    strncpy((char*)f_http_conn_pset[1].destination, "127.0.0.1", CAPTRANS_HTTP_MAX_IP_LEN);

    status = CAPTRANS_CONTROL_ConnectionRequest(f_http_handle[1], CAPTRANS_CONNECTION_TYPE_TEST);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    printf("\n RSH: CAPTRANS_CONTROL_ConnectionRequest passed 2 \n");*/

    /* Allow connections to establish */
    (void)sleep(2U);

    /* Check pending connection table - we should have 1 pending connection */
    //CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(1U, f_captrans_control_pending_requests_count);
    printf("\n RSH: f_decoder_transfer_func calling \n");

    f_decoder_transfer_func(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);

       printf("\n RSH: f_decoder_transfer_func call done out \n");
    /* Notify 1 second */
    orig_PTS = i32_to_xint64_t(0, 90000U);
    tx_PTS = i32_to_xint64_t(0, 90000U);
    tx_ms = i32_to_xint64_t(0, 1000U);
    CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);

    printf("\n RSH: SetCurrentStreamTime 1 sec \n ");
    /* SCR = 1 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 90000U, false);

    /* Sleep to allow timer to fire and NOT send cue - we will do this when we hit 2000 */
    sleep(1);

    printf("\n RSH: SetCurrentStreamTime 2 sec \n ");

    /* SCR = 2 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 180000U, false);
    CAPTRANS_CONTROL_TEST_DecodeData(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
   //  f_decoder_transfer_func(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
   // CAPTRANS_TEST_SEMWAIT(&f_test_control_cue_sem, 3U);

    printf("\n RSH: SetCurrentStreamTime 3 sec \n ");
    /* SCR = 3 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 270000U, false);
   //  sleep(1);
   // CAPTRANS_TEST_SEMWAIT(&f_test_control_cue_sem, 3U);
   // f_decoder_transfer_func(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
   CAPTRANS_CONTROL_TEST_DecodeData(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);

    printf("\n RSH: SetCurrentStreamTime 4 sec \n ");
    /* SCR = 4 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 360000U, false);
   //  sleep(1);
//    CAPTRANS_TEST_SEMWAIT(&f_test_control_cue_sem, 3U);

// f_decoder_transfer_func(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
CAPTRANS_CONTROL_TEST_DecodeData(f_control_handle, pts, data, sizeof(data), CAPTRANS_INPUT_FLAG_DATA_COMPLETE);

    f_ms = 5500U;
    cue_time.pts.high = 0U;
    cue_time.pts.low = f_ms*90U;
    cue_time.ms = i32_to_xint64_t(0, 0);

    printf("\n RSH: Set orig PTS to 450000 \n ");

    orig_PTS = i32_to_xint64_t(0, 450000U);
    tx_PTS = i32_to_xint64_t(0, 360000U);
    tx_ms = i32_to_xint64_t(0, 4000U);
    CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);

    if(f_pending_cue_handle != CAPTRANS_HANDLE_INVALID)
    {
        status = CAPTRANS_OUTPUT_setCueEndTime(f_pending_cue_handle, &cue_time);
         printf("\n RSH: CAPTRANS_OUTPUT_setCueEndTime status %d ",status);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

        status = CAPTRANS_CONTROL_PostCue(f_control_handle, CAPTRANS_HANDLE_INVALID);
         printf("\n RSH: CAPTRANS_CONTROL_PostCue status %d ",status);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status,CAPTRANS_STATUS_OK);

        f_pending_cue_handle = CAPTRANS_HANDLE_INVALID;
    }
    printf("\n RSH: 1 \n");

    /* NOTE that the timings for this packet appear to go backwards due to current discontinuity handling behaviour
     * this may need revisiting in the future */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 45000U, false);
    CAPTRANS_TEST_SEMWAIT(&f_test_control_cue_sem, 3U);
    printf("\n RSH: 2 \n");

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
       printf("\n RSH: CAPTRANS_TEST_FlushBuffer status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);
    printf("\n RSH: 3 \n");

    status = CAPTRANS_CONTROL_ConnectionClosed(f_http_handle[0]);
    printf("\n RSH: CAPTRANS_CONTROL_ConnectionClosed status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    printf("\n RSH: 4 \n");

    /* Allow connections to terminate - the 'pending' connection should be closed automatically */
    (void)sleep(10U);

    /* Check pending connection table - there should be no pending connections here */
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, f_captrans_control_pending_requests_count);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    printf("\n RSH: CAPTRANS_TEST_StopDecoding status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);
    printf("\n RSH: 5 \n");

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    printf("\n RSH: CAPTRANS_TEST_StopFiltering status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    printf("\n RSH: CAPTRANS_TEST_CloseDecoder status %d ",status);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    (void)SYSTEMLOCATOR_Delete(source);
    (void)SYSTEMLOCATOR_Delete(destination);

    printf("\n RSH: 6 \n");

    (void)sem_destroy(&f_test_control_decoder_sem);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_cues_seen, f_expected_cues);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_unexpexted_cues_seen, 0U);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_encoder_new_count, 1U);    /* 2 requests but only 1 serviced */
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_encoder_delete_count, 1U); /* ditto */
    f_expected_cues_start_time = NULL;
    f_expected_cues_end_time = NULL;
}

void CAPTRANS_CONTROL_TEST_ConnectBeforeStart(void)
{
    SYSTEM_STATUS status;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 2U;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    SYSTEMLOCATOR_Handle source;
    SYSTEMLOCATOR_Handle destination;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_ConnectBeforeStart");

    f_encoder_new_count = 0U;
    f_encoder_delete_count = 0U;
CAPTRANS_Initialise();

printf("\n RSH: Before start: 1 ");
    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &source);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 1U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 2U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, 3U);
    (void)SYSTEMLOCATOR_SetIntegerProperty(source, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 4U);

    (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION, &destination);
    (void)SYSTEMLOCATOR_SetIntegerProperty(destination, SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, 1U);
    (void)SYSTEMLOCATOR_SetStringProperty(destination, SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, (uint8_t*)"127.0.0.1");
    //(void)SYSTEMLOCATOR_SetStringProperty(destination, SYSTEMLOCATOR_PROPID_S_CONTENT_URI, (uint8_t*)"http://127.0.0.1:4731/trans_caption/BOOK:000000/profile0.test");
    //(void)SYSTEMLOCATOR_SetIntegerProperty(destination, SYSTEMLOCATOR_PROPID_I_STREAMING_URI_TAG, 1U);
    //(void)SYSTEMLOCATOR_SetStringProperty(destination, SYSTEMLOCATOR_PROPID_S_UDN, (uint8_t*)"12345678");
printf("\n RSH: Before start: 2 ");
    data_source.data_type = MPM_ESDECODE_DATA_TYPE_TEST;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    status = CAPTRANS_CONTROL_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
printf("\n RSH: Before start: 3 ");
//    CAPTRANS_TEST_VrmJobs(true,source,destination);

    f_http_conn_pset[0].content_loc = source;
    strncpy((char*)f_http_conn_pset[0].mime_type, "test", CAPTRANS_HTTP_MAX_MIME_LEN);
    strncpy(f_http_conn_pset[0].destination, "127.0.0.1", CAPTRANS_HTTP_MAX_IP_LEN);

    status = CAPTRANS_CONTROL_ConnectionRequest(f_http_handle[0], CAPTRANS_CONNECTION_TYPE_TEST);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

   /* f_http_conn_pset[1].content_loc = source;
    strncpy((char*)f_http_conn_pset[1].mime_type, "test", CAPTRANS_HTTP_MAX_MIME_LEN);
    strncpy(f_http_conn_pset[1].destination, "127.0.0.1", CAPTRANS_HTTP_MAX_IP_LEN);

    status = CAPTRANS_CONTROL_ConnectionRequest(f_http_handle[1], CAPTRANS_CONNECTION_TYPE_TEST);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);*/

    /* Allow connection to establish */
    (void)sleep(1U);

    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Decoder must be configured before delivery is enabled!! */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, source, destination);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Allow all the display alarms to be handled */
    (void)sleep(1U);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_CONTROL_ConnectionClosed(f_http_handle[0]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    //status = CAPTRANS_CONTROL_ConnectionClosed(f_http_handle[1]);
    //CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Allow connection to terminate */
    (void)sleep(1U);

    (void)SYSTEMLOCATOR_Delete(source);
    (void)SYSTEMLOCATOR_Delete(destination);

  //  status = CAPTRANS_CONTROL_Term();
    //CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* call after Term to generate extra code coverage */
//    CAPTRANS_TEST_VrmJobs(false,SYSTEMLOCATOR_NULL_HANDLE,SYSTEMLOCATOR_NULL_HANDLE);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_encoder_new_count, 1U);    /* 2 requests but only 1 serviced */
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_encoder_delete_count, 1U); /* ditto */
}

/** @brief CAPTRANS_CONTROL_TESTcoverage
  * Bad arguments, wtc....
  */
static void CAPTRANS_CONTROL_TESTcoverage(void)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TESTcoverage");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

  //  CU_STAT_START_TIME(cu_stats); /* Start time for routine */

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
    //CU_STAT_END_TIME(cu_stats);
//    CU_STAT_GET_MEM(cu_stats);
  //  CU_STATS(cu_stats);
}

/** @brief CAPTRANS_CONTROL_TESToutOfSequenceCalls
  * Sets up a standard text job but makes a large number of out of
  * sequence calls along the way.
  */
 void CAPTRANS_CONTROL_TESToutOfSequenceCalls(void)
{
    SYSTEM_STATUS status;
    uint32_t ret;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 3U;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    uint32_t dummy;
    uint8_t dummy_data[] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    PTS dummy_pts = {0U, 0U};

    DIAG_DECLARE_FUNCTION("TEST_outOfSequenceCalls");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    //CU_STAT_START_TIME(cu_stats); /* Start time for routine */

    status = CAPTRANS_CONTROL_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    data_source.data_type = MPM_ESDECODE_DATA_TYPE_TEST;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    /* Handle not yet recognised for config, start, stop, close sequence */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

#if 0
    status = CAPTRANS_TEST_GetSubBufferState(f_stream_handle, &dummy, &dummy);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_SetSubDiscardMode(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_SetSubLowThreshold(f_stream_handle, 100U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    ret = CAPTRANS_TEST_WriteSubData(f_stream_handle, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);

    ret = CAPTRANS_TEST_WriteSubDataEx(f_stream_handle, dummy_pts, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);

 #endif

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, SYSTEMLOCATOR_NULL_HANDLE, SYSTEMLOCATOR_NULL_HANDLE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);
    /* Open the decoder with invalid stream handle */
    status = CAPTRANS_TEST_OpenDecoder(SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    /* Open the decoder properly */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Open it again - should fail */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    /* Wrong state for following start, stop sequence */
    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

#if 0
    status = CAPTRANS_TEST_GetSubBufferState(f_stream_handle, &dummy, &dummy);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_SetSubDiscardMode(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_SetSubLowThreshold(f_stream_handle, 100U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    ret = CAPTRANS_TEST_WriteSubData(f_stream_handle, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);

    ret = CAPTRANS_TEST_WriteSubDataEx(f_stream_handle, dummy_pts, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);
 #endif

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, SYSTEMLOCATOR_NULL_HANDLE, SYSTEMLOCATOR_NULL_HANDLE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    /* But close is valid from OPENED */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Check that we can't close the same one again */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_PARAMETER_ERROR);

    /* Now re-open the decoder and kick off the next phase */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Try to configure for an invalid caption type */
    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_NONE;
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    /* Now do the configure and enable delivery */
    data_source.data_type = MPM_ESDECODE_DATA_TYPE_TEST;
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Now try to configure the same decoder again */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Wrong state for configure */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    /* Wrong state for close too! */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

 //   status = CAPTRANS_CONTROL_Term();
   // CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_stream_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
//    CU_STAT_END_TIME(cu_stats);
  //  CU_STAT_GET_MEM(cu_stats);
  //  CU_STATS(cu_stats);
}


/** @brief CAPTRANS_CONTROL_TESTlockProblems
  * Tests that prevent CAPTRANS from being able to lock jobs when it expects to
  * be able to.
  */
void CAPTRANS_CONTROL_TESTlockProblems(void)
{
    SYSTEM_STATUS status;
    uint32_t ret;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 4U;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    uint32_t dummy;
    uint8_t dummy_data[] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    PTS dummy_pts = {0U, 0U};

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TESTlockProblems");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    //CU_STAT_START_TIME(cu_stats); /* Start time for routine */

    status = CAPTRANS_CONTROL_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    data_source.data_type = MPM_ESDECODE_DATA_TYPE_TEST;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    /* Grab the job list semaphore using this crudely hijacked function */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U, 0U, 0U, CAPTRANS_TEST_LOCK_JOB_SEMAPHORE, 0U, 0U);

    /* Go through all the control operations - they should all fail */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    /* Now do the configure and enable delivery */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, SYSTEMLOCATOR_NULL_HANDLE, SYSTEMLOCATOR_NULL_HANDLE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

#if 0
    status = CAPTRANS_TEST_SetSubDiscardMode(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_SetSubLowThreshold(f_stream_handle, 100U);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    status = CAPTRANS_TEST_GetSubBufferState(f_stream_handle, &dummy, &dummy);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    ret = CAPTRANS_TEST_WriteSubData(f_stream_handle, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);

    ret = CAPTRANS_TEST_WriteSubDataEx(f_stream_handle, dummy_pts, dummy_data, sizeof(dummy_data));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(0U, ret);
#endif

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_NOT_OK);

    /* Now release the semaphore */
    CAPTRANS_TEST_RestoreConfigData();

 //   status = CAPTRANS_CONTROL_Term();
   // CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_stream_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
    //CU_STAT_END_TIME(cu_stats);
    //CU_STAT_GET_MEM(cu_stats);
    //CU_STATS(cu_stats);
}

/*===========================================================================*/
/**  @brief This is effectively the starting point for the CAPTRANS test
  *  harness. It is called when the CAPTRANS_TEST is instructed to go to
  *  the "Active" state by SysInit. It begins by initialising the CAPTRANS
  *  component client library and then starts a series of tests using CUnit.
  *  @return 0 if the tests are run properly.
  *  @return -1 if there is some error in the setup of the tests..
  */
/*===========================================================================*/

#if 0
int CAPTRANS_CONTROL_TEST_main(void)
{
    CU_pSuite pSuite = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_CONTROL_TEST_main");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* add basic tests to the registry */
    pSuite = CU_add_suite("CAPTRANS_CONTROL Tests", NULL, NULL);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }

    if (NULL == CU_add_test(pSuite, "1.3 HTTP Connect after MC start", CAPTRANS_CONTROL_TEST_ConnectAfterStart))
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }
    if (NULL == CU_add_test(pSuite, "1.4 HTTP Connect before MC start", CAPTRANS_CONTROL_TEST_ConnectBeforeStart))
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }

    if (NULL == CU_add_test(pSuite, "2.1 Control Coverage", CAPTRANS_CONTROL_TESTcoverage))
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }
    if (NULL == CU_add_test(pSuite, "2.2 Control Out Of Sequence Calls", CAPTRANS_CONTROL_TESToutOfSequenceCalls))
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }
    if (NULL == CU_add_test(pSuite, "2.3 Control Lock Problems", CAPTRANS_CONTROL_TESTlockProblems))
    {
        CU_cleanup_registry();
        g_captrans_test_errorReturn = (int)CU_get_error();
        return -1;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
    return 0;
}
#endif




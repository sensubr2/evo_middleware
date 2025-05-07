#ifndef CAPTRANS_TEST_H_
#define CAPTRANS_TEST_H_


#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <semaphore.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>

#include <nds/xstd.h>
#include <nds/xstore.h>
#include <png.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "memman.h"
#include "locator.h"

#include "type.h"
#include "xtvtypes.h"
#include "device.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apievent.h"

#include "diag_common.h"
#include "diag_log.h"
#include "system_common.h"
#include "memman_api.h"
#include "sysinit_common.h"
#include "svm_captrans_esdecode.h"
#include "ms.h"
#include "mpm_esdecode.h"
#include "captrans_utils.h"

#include "systemlocator.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "diag_config.h"

#include "captrans_private_common.h"
#include "captrans_test_private_common.h"
#include "captrans_output.h"
#include "captrans_output_private.h"
#include "captrans_http.h"
#include "captrans_encode.h"
#include "captrans_encode_ttml.h"
#include "captrans_decode.h"
#include "captrans_decode_ttml.h"

#include "captrans_decode_ttx.h"
#include "captrans_decode_dvb.h"
#include "captrans_decode_cc.h"

#include "captrans_test_test_utils.h"

#include "audiodecoder.h"
#include "demuxcommon.h"
#include "demuxelementaryfilter.h"
#include "avoutputcommon.h"

#include "systemalarm.h"

#include "captrans.h"
#include "captrans_common.h"
#include "captrans_config.h"

#include "captrans_monitor.h"
#include "mock_msm_new.h"

#include "captrans_control.h"
#include "captrans_input.h"
#include "captrans_test_control.h"
#include "captrans_test_test_utils.h"
#include "svm_captrans_esdecode.h"
#include "zlib.h"

#define CAPTRANS_TEST_NAME                    ((uint8_t*)"CAPTRANS_TEST")

#define CAPTRANS_TEST_HUNDREDTHTH_OF_A_SECOND   (10000U)
#define CAPTRANS_TEST_TENTH_OF_A_SECOND         (100000U)

#define TRACE_ALL ( (uint32_t)DIAG_CMN_TRACE_FATAL | \
                    (uint32_t)DIAG_CMN_TRACE_ERROR | \
                    (uint32_t)DIAG_CMN_TRACE_WARN | \
                    (uint32_t)DIAG_CMN_TRACE_INFO  | \
                    (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | \
                    (uint32_t)DIAG_CMN_TRACE_FN_EXIT  | \
                    (uint32_t)DIAG_CMN_TRACE_EVENT    | \
                    (uint32_t)DIAG_CMN_TRACE_PARAMS   | \
                    (uint32_t)DIAG_CMN_TRACE_RETURN   )

/* A bitfield to be used to control server side tests from the client side */
#define CAPTRANS_TEST_CONTROL_NONE                   (0x00000000U)
#define CAPTRANS_TEST_CONTROL_FORCE_DISCARD          (0x00000001U)

/* A special value used to hijack the OverideConfigData function */
#define CAPTRANS_TEST_LOCK_JOB_SEMAPHORE             (100U)

/* A arbitrary number */
#define MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM      (5U)

extern DIAG_LOG_uiSegmentId_t CAPTRANS_TEST_LogID;

extern MEMMAN_API_MemoryPoolHandle  *p_captrans_test_mem_pool_handle;

#define CU_STAT_GET_MEM(x)  do { (x).nMemoryFree = MEMMAN_API_GetMemorySizeAll(MEMMAN_API_MemInfoPoolFreeSize); } while (0)

#define CAPTRANS_TEST_MALLOC(size) MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, (uint32_t)(size))
#define CAPTRANS_TEST_FREE(ptr)   MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, (void *)(ptr))


#define DIAG_LOG_ERROR(id, message) printf("Captrans: "); printf message; printf("\n")

#define DIAG_LOG_INFO(id, message) printf("Captrans: "); printf message; printf("\n")

/*
 * For testcase tracing....
 */
#define CAPTRANS_TEST_CU_ASSERT_STRING(a,b) \
    do { \
        const char* sa = (const char*)(a);\
        const char* sb = (const char*)(b);\
        if(strcmp(sa,sb) == 0) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_EQUAL SYNC %s==%s", sa, sb)); \
            CU_PASS(("CU_ASSERT_STRING")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_EQUAL SYNC %s==%s", sa, sb)); \
            CU_FAIL(("CU_ASSERT_STRING")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_STATUS(a,b) \
    do { \
        SYSTEM_STATUS sa = (SYSTEM_STATUS)(a);\
        SYSTEM_STATUS sb = (SYSTEM_STATUS)(b);\
        if(sa == sb) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_EQUAL SYNC 0x%08X==0x%08X", sa, sb)); \
            CU_PASS(("CU_ASSERT_STATUS")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_EQUAL SYNC 0x%08X==0x%08X", sa, sb)); \
            CU_FAIL(("CU_ASSERT_STATUS")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(a,b) \
    do { \
        SYSTEM_STATUS sa = (SYSTEM_STATUS)(a);\
        SYSTEM_STATUS sb = (SYSTEM_STATUS)(b);\
        if(sa != sb) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_NOT_EQUAL SYNC 0x%08X!=0x%08X", sa, sb)); \
            CU_PASS(("CU_ASSERT_NOT_STATUS")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_NOT_EQUAL SYNC 0x%08X!=0x%08X", sa, sb)); \
            CU_FAIL(("CU_ASSERT_NOT_STATUS")); \
        } \
    } while (0)


#define CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(a,b) \
    do { \
        uint32_t ua = (uint32_t)(a);\
        uint32_t ub = (uint32_t)(b);\
        if(ua == ub) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_EQUAL SYNC %u==%u", ua, ub)); \
            CU_PASS(("CU_ASSERT_EQUAL")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_EQUAL SYNC %u==%u", ua, ub)); \
            CU_FAIL(("CU_ASSERT_EQUAL")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(a,b) \
    do { \
        int ia = (int)(a);\
        int ib = (int)(b);\
        if(ia == ib) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_EQUAL SYNC %d==%d", ia, ib)); \
            CU_PASS(("CU_ASSERT_EQUAL")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_EQUAL SYNC %d==%d", ia, ib)); \
            CU_FAIL(("CU_ASSERT_EQUAL")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_UINT(a,b) \
    do { \
        uint32_t ua = (uint32_t)(a);\
        uint32_t ub = (uint32_t)(b);\
        if(ua != ub) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_NOT_EQUAL SYNC %u!=%u", ua, ub)); \
            CU_PASS(("CU_ASSERT_NOT_EQUAL")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_NOT_EQUAL SYNC %u!=%u", ua, ub)); \
            CU_FAIL(("CU_ASSERT_NOT_EQUAL")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(a,b) \
    do { \
        int ia = (int)(a);\
        int ib = (int)(b);\
        if(ia != ib) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_NOT_EQUAL SYNC %d!=%d", ia, ib)); \
            CU_PASS(("CU_ASSERT_NOT_EQUAL")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_NOT_EQUAL SYNC %d!=%d", ia, ib)); \
            CU_FAIL(("CU_ASSERT_NOT_EQUAL")); \
        } \
    } while (0)


#define CAPTRANS_TEST_CU_ASSERT_NOT_NULL(a) \
    do { \
        void* pa = (void*)(a);\
        if(pa != NULL) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_NOT_EQUAL SYNC %p!=NULL", pa )); \
            CU_PASS(("CU_ASSERT_NOT_EQUAL")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_NOT_EQUAL SYNC %p!=NULL", pa)); \
            CU_FAIL(("CU_ASSERT_NOT_EQUAL")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_TRUE(a) \
    do { \
        bool ba = (bool)(a);\
        if(ba != false) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_TRUE SYNC %s", ba ? "true" : "false")); \
            CU_PASS(("CU_ASSERT_TRUE")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_TRUE SYNC %s", ba ? "true" : "false")); \
            CU_FAIL(("CU_ASSERT_TRUE")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_ASSERT_FALSE(a) \
    do { \
        bool ba = (bool)(a);\
        if(ba == false) \
        { \
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("PASS: CU_ASSERT_FALSE SYNC %s", ba ? "true" : "false")); \
            CU_PASS(("CU_ASSERT_FALSE")); \
        } \
        else \
        { \
            DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("FAIL: CU_ASSERT_FALSE SYNC %s", ba ? "true" : "false")); \
            CU_FAIL(("CU_ASSERT_FALSE")); \
        } \
    } while (0)

#define CAPTRANS_TEST_CU_PASS(a) do { DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ((a))); CU_PASS((a)); } while (0)
#define CAPTRANS_TEST_CU_FAIL(a) do { DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ((a))); CU_FAIL((a)); } while (0)


typedef struct
{
    int fd;
    int request;
    void * argp;
    int rv;
} CAPTRANS_TEST_EXPECTED_IOCTLS;

typedef enum e_captrans_test_control
{
    CAPTRANS_TEST_UNDEF,
    CAPTRANS_TEST_FORCE_DISCARD,
    CAPTRANS_TEST_SMALL_BUFFERS,
    CAPTRANS_TEST_CHECK_READ_ADDRESS,
    CAPTRANS_TEST_LASTVALUE
} CAPTRANS_TEST_CONTROL;

typedef struct HTTPSERVER_MOCK_serverCache_tag
{
    struct HTTPSERVER_MOCK_serverCache_tag *next;
    uint8_t *data;
}HTTPSERVER_MOCK_serverCache;

typedef struct
{
    int fd;
    HTTPSERVER_MOCK_serverCache *cache;
    uint32_t request_handle;
}HTTPSERVER_MOCK_serverConnection;

typedef struct
{
    bool pbag_create_fail;
    bool pbag_seturi_fail;
    bool pbag_setip_fail;
    bool pbag_setport_fail;
    bool pbag_seturicb_fail;
    bool register_uricb_fail;
    bool pbag_destroy_fail;
    bool get_socket_fail;
    bool get_path_fail;
    bool get_destip_fail;
    bool unreg_uricb_fail;
    bool close_socket_fail;
    bool client_disconn;
    bool evt_response_sent;
    bool evt_status_error;
    bool dump;
}HTTPSERVER_CRITERIA;

typedef struct
{
    bool strm_parseuri_fail;
    bool strm_parseuri_invalidtype;
    bool strm_createloc_fail;
}SCM_CRITERIA;

extern HTTPSERVER_CRITERIA g_httpserver_mock_criteria;

extern SYSINIT_ComponentHandle g_component_handle;

extern CAPTRANS_TEST_EXPECTED_IOCTLS * current_ioctl_set;
extern CAPTRANS_TEST_CONTROL captrans_test_control;
extern bool ioctlCheckingEnabled;
extern sem_t resultWait; /* Used to signal that a device callback has been called */
extern uint32_t num_bytes_to_read;   /* number of bytes that are read by CAPTRANS */

/* Dummy PES data */
extern sem_t captrans_test_pes_data_sem;
extern uint32_t captrans_test_pes_data_index;   /* current index into pes_data */
extern uint32_t captrans_test_pes_data_len;
extern uint8_t *captrans_test_pes_data;

extern SVM_CAPTRANS_ESDECODE_OPEN test_decoder_open;
extern SVM_CAPTRANS_ESDECODE_CONFIGURE test_decoder_configure;
extern SVM_CAPTRANS_ESDECODE_START_FILTERING test_decoder_start_filtering;
extern SVM_CAPTRANS_ESDECODE_START_DECODING test_decoder_start_decoding;
extern SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER test_decoder_flush_buffer;
extern SVM_CAPTRANS_ESDECODE_STOP_FILTERING test_decoder_stop_filtering;
extern SVM_CAPTRANS_ESDECODE_STOP_DECODING test_decoder_stop_decoding;
extern SVM_CAPTRANS_ESDECODE_CLOSE test_decoder_close;
extern SVM_CAPTRANS_ESDECODE_SET_LOCATORS test_decoder_set_locators;

extern MS_TIMING_NOTIFY_FUNC test_transcode_timing_notify;
extern SYSTEMLOCATOR_Handle test_transcode_vrm_ShrecLocator;
extern SYSTEMLOCATOR_Handle test_transcode_vrm_SrcLocator;


void CAPTRANS_TEST_SetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle, uint32_t stc_high, uint32_t stc_low, bool reset);


void CAPTRANS_TEST_setOpenDetails(const char* expected_path, int expected_flags, mode_t expected_mode, int rv);
void CAPTRANS_TEST_setCloseDetails(int expected_d, int rv);
void CAPTRANS_TEST_setIoctlDetails(CAPTRANS_TEST_EXPECTED_IOCTLS *expected_ioctls);
void CAPTRANS_TEST_injectPollData(int cyclesUntilDelivery, int fd, short event);
int CAPTRANS_TEST_waitOnsem(sem_t * const sem, const time_t seconds);

/*===========================================================================*/
/**  @brief This is effectively the starting point for the CAPTRANS test
  *  harness. It is called when the CAPTRANS_TEST_CLIENT is instructed to go to
  *  the "Active" state by SysInit. It begins by initialising the CAPTRANS
  *  component client library and then starts a series of tests using CUnit.
  *
  *  @return 0 if the tests are run properly.
  *  @return -1 if there is some error in the setup of the tests..
  */
/*===========================================================================*/
int CAPTRANS_TEST_main(void);
int CAPTRANS_END2END_TEST_main(void);
/*=================================================*/
void CAPTRANS_CONTROL_TEST_ConnectAfterStart(void);
void CAPTRANS_CONTROL_TEST_ConnectBeforeStart(void);
void CAPTRANS_CONTROL_TESToutOfSequenceCalls(void);
void CAPTRANS_CONTROL_TESTlockProblems(void);
/*=================================================*/
 void CAPTRANS_DECODE_DVB_TEST_init(void);
void CAPTRANS_DECODE_DVB_TEST_Simple(void);
void CAPTRANS_DECODE_DVB_TEST_InvalidData(void);
void CAPTRANS_DECODE_DVB_TEST_NegativeTests(void);
/*=================================================*/
void CAPTRANS_HTTP_TEST_singleConnection(void);
void CAPTRANS_HTTP_TEST_ClientDisconnected(void);
void CAPTRANS_HTTP_TEST_negative(void);

void test_HTTPSERVER_createClientConn(uint32_t *conn_handle);
void test_HTTPSERVER_ResponseVerify(uint32_t request_handle, const char * const *expected_data, uint32_t num_requests);
void test_HTTPSERVER_setDestIP(const char *dest_ip);
void test_HTTPSERVER_reset(void);
ssize_t test_HTTPSERVER_write(int fd, const void *buf, size_t nbyte);

/*=================================================*/
void CAPTRANS_ENCODER_TTML_TEST_Simple(void);
/*=================================================*/
void CAPTRANS_END2END_TEST_Simple_DVB_TTML(void);
/*=================================================*/

 void CAPTRANS_INPUT_TESTsimpleSubsJobDeliverOn(void);
/*=================================================*/
  void CAPTRANS_OUTPUT_TEST_fontHandlingSucceed(void);
void  CAPTRANS_OUTPUT_TEST_fontHandlingFail(void);
 void CAPTRANS_OUTPUT_TEST_styleHandlingSucceed(void);
  void CAPTRANS_OUTPUT_TEST_styleHandlingFail(void);
 void CAPTRANS_OUTPUT_TEST_cueHandlingSucceed(void);
 void CAPTRANS_OUTPUT_TEST_cueHandlingFail(void);
 void CAPTRANS_OUTPUT_TEST_regionHandlingSucceed(void);
void CAPTRANS_OUTPUT_TEST_regionHandlingFail(void);
void CAPTRANS_OUTPUT_TEST_DataRefCount(void);
/*=================================================*/
void CAPTRANS_UTILS_TEST_ThreadUtils(void);
void CAPTRANS_UTILS_TEST_CircularBuffer(void);
void CAPTRANS_UTILS_TEST_PNGEncode(void);
void CAPTRANS_UTILS_TEST_Timing(void);
void CAPTRANS_UTILS_TEST_MPMStatus(void);
bool CAPTRANS_TEST_PNGCheck(const CAPTRANS_UTILS_ChunkList *base64PngData, const uint8_t *bmp_data, const uint8_t (*clut)[4], uint16_t clut_count, uint16_t width, uint16_t height);
/*=================================================*/
void CAPTRANS_TEST_RegisterMPMMocks(void);
/*=================================================*/
void CAPTRANS_TEST_common_start( SYSTEMLOCATOR_Handle *source,
                                                SYSTEMLOCATOR_Handle *destination,
                                                SYSTEMLOCATOR_Handle *content,
                                                bool ttml);

void CAPTRANS_TEST_common_end( SYSTEMLOCATOR_Handle source,
                                              SYSTEMLOCATOR_Handle destination,
                                              SYSTEMLOCATOR_Handle content);

/*=================================================*/
void CAPTRANS_END2END_TEST_Simple_DVB_TTML(void);
void CAPTRANS_END2END_TEST_init(void);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's config decoder function.
  *
  *  @param[in] h_media_connection - mediaconn handle.
  *  @param[in] stream_handle - identifies the decoder "instance".
  *  @param[in] data_source - provides access to the data stream.
  *  @param[in] mc_type - the mediaconn type.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_ConfigDecoder(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                MPM_ESDECODE_DATA_SOURCE data_source,
                                                MCM_MEDIACONN_TYPE mc_type);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's start filtering function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_StartFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's start decoding function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_StartDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's flush buffer function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_FlushBuffer(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's stop filtering function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_StopFiltering(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's stop decoding function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_StopDecoding(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that calls CAPTRANS's close decoder function.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_CloseDecoder(MPM_ESDECODE_STREAM_HANDLE stream_handle);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that starts the playout of the dummy PES data stream.
  *
  *  @param[in] stream_handle - identifies the decoder "instance".
  *  @param[in] test_control - a bitfield containing test control options
  *             that the server side should implement.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_PlayDataStream(MPM_ESDECODE_STREAM_HANDLE stream_handle, uint32_t test_control);


/*===========================================================================*/
/**  @brief starts the playout of the PES data stream from a file.
  *
  *  @param[in] mediaconn_handle - identifies the media connection
  *  @param[in] stream_handle - identifies the decoder "instance".
  *  @param[in] filename - name of file containing data.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_PlayPesDataFromFile(MCM_MEDIACONN_HANDLE mediaconn_handle, MPM_ESDECODE_STREAM_HANDLE stream_handle, const char* filename);

/*===========================================================================*/
/**  @brief starts the playout of the user data stream from a file.
  *
  *  @param[in] mediaconn_handle - identifies the media connection
  *  @param[in] stream_handle - identifies the decoder "instance".
  *  @param[in] filename - name of file containing data.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_PARAMETER_ERROR if the handle is not recognised.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_PlayUserDataFromFile(MCM_MEDIACONN_HANDLE mediaconn_handle, MPM_ESDECODE_STREAM_HANDLE stream_handle, const char* filename);



/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that overrides CAPTRANS's buffer sizes.
  *
  *  @param[in] new_incoming_txt_size - incoming buffer size for text streams.
  *  @param[in] new_incoming_txt_res - size of reserved portion.
  *  @param[in] new_holding_vbi_size - holding buffer size for vbi data.
  *  @param[in] new_incoming_subs_size - incoming buffer size for subs streams.
  *  @param[in] new_incoming_subs_res - size of reserved portion.
  *  @param[in] new_packet_sync_count - num consecutive packets reqd for sync.
  *  @param[in] new_incoming_file_size - incoming buffer size for file streams
  *  @param[in] new_incoming_file_res - size of reserved portion
  */
/*===========================================================================*/
void CAPTRANS_TEST_OverrideConfigData(uint32_t new_incoming_txt_size,
                                            uint32_t new_incoming_txt_res,
                                            uint32_t new_incoming_subs_size,
                                            uint32_t new_incoming_subs_res,
                                            uint32_t new_packet_sync_count,
                                            uint32_t new_incoming_file_size,
                                            uint32_t new_incoming_file_res);



/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that restores CAPTRANS's buffer sizes.
  */
/*===========================================================================*/
void CAPTRANS_TEST_RestoreConfigData(void);


/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that allows a sample PES data stream to be loaded for tests.
  *
  *  @param[in] new_data_len - the length of the PES data.
  *  @param[in] new_data - pointer to the PES data.
  *  @param[in] reset_STC - if true STC is reset to 22500U.
  *
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_LoadPesData(uint32_t new_data_len,
                                                    uint8_t *new_data,
                                                    bool reset_STC);

/*===========================================================================*/
/** @brief Client side entry point to server side function that allows setting
 * of CAPTRANS PTS out of range behaviour
 *
 * @param ptsBehaviour - required out of range behaviour
 *
 *  @retval #CAPTRANS_STATUS_OK upon successful completion.
 *  @retval #CAPTRANS_STATUS_NOT_OK on any other error.
 */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_SetPtsBehaviour(uint32_t ptsBehaviour);

/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that allows data to be written to the input buffer.
  *  @param[in] new_data_len - the length of the PES data.
  *  @param[in] new_data - pointer to the PES data.
  *  @return num bytes written.
  */
/*===========================================================================*/
uint32_t CAPTRANS_TEST_WriteSubData(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                               const uint8_t *address,
                                               uint32_t num_bytes);

/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that allows data to be written to the input buffer.
  *  @param[in] stream_handle   Identifies the decoder "instance"
  *  @param[in] address         Pointer to the location of the bytes to be
  *                             written
  *  @param[in] num_bytes  Number of bytes to be written
  *  @return num bytes written.
  */
/*===========================================================================*/
uint32_t CAPTRANS_TEST_WriteSubDataEx(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                               PTS pts,
                                               const uint8_t *address,
                                               uint32_t num_bytes);

/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that sets the low threshold level.
  *  @param[in] stream_handle - the handle of the stream to use.
  *  @param[in] low_threshold - the threshold value to set.
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_SetSubLowThreshold(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                     uint32_t low_threshold);

/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that allows sets the discard mode.
  *  @param[in] stream_handle - the handle of the stream to use.
  *  @param[in] discard_mode - the discard mode to set.
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_SetSubDiscardMode(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                    bool discard_mode);

/*===========================================================================*/
/**  @brief This is the client side entry point to the server side function
  *  that provides the status of the input buffer.
  *  @param[in] stream_handle - the handle of the stream to use.
  *  @param[out] size - a uint32_t to place the size of the buffer in.
  *  ~param[out] occupancy - a uint32_t to place the number of used bytes in.
  *  @return #CAPTRANS_STATUS_OK upon successful completion.
  *  @return #CAPTRANS_STATUS_NOT_OK on any other error.
  *
  *  NOTE:- When buffer is empty occupancy will be reported as 1U - this is to leave a
  *  'spare' byte in the buffer for internal purposes.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_GetSubBufferState(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                    uint32_t *size,
                                                    uint32_t *occupancy);

/*==================================================================*/
/**  @brief Prototype of a callback function supplied by an external
 *  decoder.
 *  When registered, this function will be called to set the source and
 *  destination locators associated with media connection the device
 *  is being used on.
 *
 *  @param[in] stream_handle   Identifies the decoder "instance"
 *  @param[in] source          Source locator of the media connection this device is used for.
 *  @param[in] destination     Destination locator of the media conection this device is used for.
 *
 *  @retval The number of bytes successfully written.
 *
 *  @pre  The decoder must have been configured
 */
/*==================================================================*/
SYSTEM_STATUS CAPTRANS_TEST_SetLocators(MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                SYSTEMLOCATOR_Handle source,
                                                SYSTEMLOCATOR_Handle destination);


/** @brief CAPTRANS_TEST_OpenDecoder
  * Opens a decoder instance.
  */
SYSTEM_STATUS CAPTRANS_TEST_OpenDecoder(MPM_ESDECODE_STREAM_HANDLE stream_handle, bool is_transcode);

/**
 * @brief transcodeoutput timing event notify callback prototype
 *
 * @param[in] hMC	media-connection handle.
 * @param[in] orig_PTS		original PTS value of video frame
 * @param[in] tx_PTS		PTS value of video frame after transcoding
 * @param[in] tx_ms		millisecond offset of transcoded stream.
*
**/
void CAPTRANS_TEST_NotifyTranscodeTiming(MCM_MEDIACONN_HANDLE hMC,
		xint64_t orig_PTS,
		xint64_t tx_PTS,
		xint64_t tx_ms);

ssize_t test_HTTPSERVER_write(int fd, const void *buf, size_t nbyte);

void CAPTRANS_INPUT_TESTRegisterEsDecoders(void);

void CAPTRANS_INPUT_TESTUnRegisterEsDecoders(void);

SYSTEM_STATUS CAPTRANS_TEST_Init(void);

SYSTEM_STATUS CAPTRANS_TEST_Initialise(void);

#endif




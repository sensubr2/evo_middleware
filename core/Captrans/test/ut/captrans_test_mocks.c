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

/*
 *  captrans_test_mocks.c
 */

#include "captrans_test_internal.h"


/*****************************************************************************/
/**                                                                         **/
/**                          Fake POSIX Functions                           **/
/**                                                                         **/
/*****************************************************************************/

/* These function stubs allow us to set the expected arguments passed in
 * ahead of time, and fail CUnit tests if these are not correct. We can also
 * specify the return values ahead of time, allowing us to fake the failure
 * of an open call, etc.
 */

/* Open call replacement */
char open_expected_path[128];
int open_expected_flags;
mode_t open_expected_mode;
int open_rv;

/* Close call replacement */
static int close_expected_d;
static int close_rv;

/* poll call replacement */
int poll_newDataDelivery = -1;
int poll_fd = 0;
short poll_event = 0;

/* ioctl call replacement */
int ioctlCallNo = 0;
bool ioctlCheckingEnabled = false;
uint32_t num_bytes_to_read = 0U;   /* number of bytes that are read by CAPTRANS */

sem_t resultWait; /* Used to signal that a device callback has been called */

CAPTRANS_TEST_EXPECTED_IOCTLS * current_ioctl_set;
CAPTRANS_TEST_CONTROL captrans_test_control = CAPTRANS_TEST_UNDEF;

/* Dummy PES data */
sem_t captrans_test_pes_data_sem;
uint32_t captrans_test_pes_data_index = 0U;   /* current index into pes_data */
uint32_t captrans_test_pes_data_len = 0U;
uint8_t *captrans_test_pes_data = NULL;

/* STC value */
#if 1
static ClockValue f_current_stc = {0U, 22500U};   /* Corresponds to 250ms */
static ClockValue f_alarm_stc = {0U, 0U};
static SVM_CAPTRANS_STC_ALARM f_alarm_func = NULL;
static SVM_CAPTRANS_STC_TAG f_alarm_tag = 0U;
static SVM_CAPTRANS_STC_USER_COOKIE f_alarm_user_cookie = 0U;
static SYSTEMUTIL_THR_Mutex_t f_stc_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


static SVM_CAPTRANS_STC_TAG f_stc_tag = 0U;
static SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE test_decoder_comp_handle = 10U;  /* Any old value */
#endif

SVM_CAPTRANS_ESDECODE_OPEN test_decoder_open;
SVM_CAPTRANS_ESDECODE_CONFIGURE test_decoder_configure;
SVM_CAPTRANS_ESDECODE_START_FILTERING test_decoder_start_filtering;
SVM_CAPTRANS_ESDECODE_START_DECODING test_decoder_start_decoding;
SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER test_decoder_flush_buffer;
SVM_CAPTRANS_ESDECODE_STOP_FILTERING test_decoder_stop_filtering;
SVM_CAPTRANS_ESDECODE_STOP_DECODING test_decoder_stop_decoding;
SVM_CAPTRANS_ESDECODE_CLOSE test_decoder_close;
SVM_CAPTRANS_ESDECODE_SET_LOW_THRESHOLD test_decoder_set_threshold;
SVM_CAPTRANS_ESDECODE_WRITE_DATA test_decoder_write_data;
SVM_CAPTRANS_ESDECODE_GET_BUFFER_STATE test_decoder_get_buffer_state;
SVM_CAPTRANS_ESDECODE_SET_DISCARD_MODE test_decoder_set_discard_mode;
SVM_CAPTRANS_ESDECODE_SET_LOCATORS test_decoder_set_locators;
SVM_CAPTRANS_ESDECODE_WRITE_DATA_EX test_decoder_write_data_ex;

MS_TIMING_NOTIFY_FUNC test_transcode_timing_notify;
SYSTEMLOCATOR_Handle test_transcode_vrm_ShrecLocator;
SYSTEMLOCATOR_Handle test_transcode_vrm_SrcLocator;

static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_Register(uint32_t supported_types,
                                                SVM_CAPTRANS_ESDECODE_OPEN pfn_open,
                                                SVM_CAPTRANS_ESDECODE_CONFIGURE pfn_configure,
                                                SVM_CAPTRANS_ESDECODE_START_FILTERING pfn_start_filtering,
                                                SVM_CAPTRANS_ESDECODE_START_DECODING pfn_start_decoding,
                                                SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER pfn_flush_buffer,
                                                SVM_CAPTRANS_ESDECODE_STOP_FILTERING pfn_stop_filtering,
                                                SVM_CAPTRANS_ESDECODE_STOP_DECODING pfn_stop_decoding,
                                                SVM_CAPTRANS_ESDECODE_CLOSE pfn_close,
                                                SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE *comp_handle);
static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_UnRegister(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle);
static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_RegisterEx(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle,
                                           SVM_CAPTRANS_ESDECODE_SET_LOCATORS fn_set_loc);
static SYSTEM_STATUS MOCK_MPM_STC_GetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle, ClockValue * stc);
static SYSTEM_STATUS MOCK_MPM_STC_SetPtsAlarm(MCM_MEDIACONN_HANDLE mc_handle,
                                        ClockValue pts,
                                        SVM_CAPTRANS_STC_ALARM alarm_func,
                                        SVM_CAPTRANS_STC_USER_COOKIE user_cookie,
                                        SVM_CAPTRANS_STC_TAG *tag);
static SYSTEM_STATUS MOCK_MPM_STC_AbortPtsAlarm(MPM_STC_TAG tag);
static SYSTEM_STATUS MOCK_MPM_STC_Init(void);
static SYSTEM_STATUS MOCK_MPM_STC_Term(void);

static SYSTEM_STATUS MOCK_MSM_RegisterTranscodeOutputTimingHandler( MCM_MEDIACONN_HANDLE hMC,
                                                                    MS_TIMING_NOTIFY_FUNC pfn_transcode_timing);

static SYSTEM_STATUS MOCK_MSM_UnregisterTranscodeOutputTimingHandler(MCM_MEDIACONN_HANDLE hMC);


void CAPTRANS_TEST_setOpenDetails(const char* expected_path, int expected_flags,
                                 mode_t expected_mode, int rv)
{
    (void)strcpy(open_expected_path, expected_path);
    open_expected_flags = expected_flags;
    open_expected_mode = expected_mode;
    open_rv = rv;
}

int CAPTRANS_TEST_open(const char* path, int flags, mode_t mode)
{
    int rv = open_rv;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_open");

    if (open_rv != CAPTRANS_POSIX_ERROR)
    {
        if ((strcmp(path, open_expected_path) != 0) ||
            (flags != open_expected_flags) ||
            (mode != open_expected_mode))
        {
            rv = CAPTRANS_POSIX_ERROR;
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("OPEN called with unexpected parameters - forcing rv to -1"));
        }
    }

    return rv;
}

void CAPTRANS_TEST_setCloseDetails(int expected_d, int rv)
{
    close_expected_d = expected_d;
    close_rv = rv;
}

int CAPTRANS_TEST_close(int d)
{
    int rv = close_rv;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_close");

    if (close_rv != CAPTRANS_POSIX_ERROR)
    {
        if (d != close_expected_d)
        {
            rv = CAPTRANS_POSIX_ERROR;
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("CLOSE called with unexpected parameters - forcing rv to -1"));
        }
    }

    return rv;
}

int CAPTRANS_TEST_fcntl(int fd, int cmd)
{
    CAPTRANS_IGNORE_UNUSED_PARAM(fd);
    CAPTRANS_IGNORE_UNUSED_PARAM(cmd);
    return 0;
}

int CAPTRANS_TEST_fcntl_int(int fd, int cmd, int val)
{
    CAPTRANS_IGNORE_UNUSED_PARAM(fd);
    CAPTRANS_IGNORE_UNUSED_PARAM(cmd);
    CAPTRANS_IGNORE_UNUSED_PARAM(val);
    return 0;
}

void CAPTRANS_TEST_setIoctlDetails(CAPTRANS_TEST_EXPECTED_IOCTLS *expected_ioctls)
{
    ioctlCallNo = 0;
    current_ioctl_set = expected_ioctls;
}

int CAPTRANS_TEST_ioctl_pvoid(int fd, int request, void* data)
{
    int out_val;
    if (ioctlCheckingEnabled)
    {
        switch (request)
        {
            case DEMUX_GET_EVENTS:
                if (captrans_test_control == CAPTRANS_TEST_FORCE_DISCARD)
                {
                    /* Simulate DATA_DISCARDED event */
                    out_val = (int)DEMUX_EVENT_DATA_DISCARDED;
                }
                else
                {
                    /* Simulate THRESHOLD_CROSSED event */
                    out_val = (int)DEMUX_EVENT_HIGH_THRESHOLD_CROSSED;
                }
                memcpy(data, &out_val, sizeof(out_val));
                break;

            case DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE:
                /* Tell CAPTRANS how many bytes are available to be read */
                (void)sem_wait(&captrans_test_pes_data_sem);
                if ((captrans_test_pes_data_len - captrans_test_pes_data_index) > num_bytes_to_read)
                {
                    out_val = (int)num_bytes_to_read;
                }
                else
                {
                    out_val = (int)captrans_test_pes_data_len - (int)captrans_test_pes_data_index;
                }
                memcpy(data, &out_val, sizeof(out_val));
                (void)sem_post(&captrans_test_pes_data_sem);
                break;

            default:
                break;
        }

        ioctlCallNo++;
    }

    return current_ioctl_set[ioctlCallNo].rv;
}

int CAPTRANS_TEST_ioctl_puint8_t(int fd, int request, uint8_t* data)
{
    CAPTRANS_ARG_COULD_BE_CONST(data);
    if (ioctlCheckingEnabled)
    {
        ioctlCallNo++;
    }
    return current_ioctl_set[ioctlCallNo].rv;
}

int CAPTRANS_TEST_ioctl_uint32_t(int fd, int request, uint32_t data)
{
    if (ioctlCheckingEnabled)
    {
        ioctlCallNo++;
    }
    return current_ioctl_set[ioctlCallNo].rv;
}

ssize_t CAPTRANS_TEST_read(int fd, void *buf, size_t nbyte)
{
    size_t bytes_to_copy;

    (void)sem_wait(&captrans_test_pes_data_sem);
    if (captrans_test_pes_data_index < captrans_test_pes_data_len)
    {
        if ((captrans_test_pes_data_len - captrans_test_pes_data_index) > nbyte)
        {
            bytes_to_copy = nbyte;
        }
        else
        {
            bytes_to_copy = (size_t)captrans_test_pes_data_len - (size_t)captrans_test_pes_data_index;
        }
        memcpy(buf, &captrans_test_pes_data[captrans_test_pes_data_index], bytes_to_copy);
        captrans_test_pes_data_index += (uint32_t)bytes_to_copy;
        (void)sem_post(&captrans_test_pes_data_sem);
        (void)sem_post(&resultWait);
        return (ssize_t)bytes_to_copy;
    }
    else
    {
        (void)sem_post(&captrans_test_pes_data_sem);
        (void)sem_post(&resultWait);
        return CAPTRANS_POSIX_ERROR;
    }
}

ssize_t CAPTRANS_TEST_write(int fd, const void *buf, size_t nbyte)
{
    return test_HTTPSERVER_write(fd, buf, nbyte);
}

void CAPTRANS_TEST_injectPollData(int cyclesUntilDelivery, int fd, short event)
{
    poll_newDataDelivery = cyclesUntilDelivery;
    poll_fd = fd;
    poll_event = event;

    if (poll_newDataDelivery == 0)
    {
        (void)SYSTEMITC_API_PostEvent( CAPTRANS_INPUT_DEVMON_QUEUE,
                                                   CAPTRANS_DEVMON_EV_TEST_POLL,
                                                   NULL,
                                                   0U);
    }
}

int CAPTRANS_TEST_poll(struct pollfd *fds, nfds_t nfds, int timeout)
{
    int rv;
    if (poll_newDataDelivery >= 0)
    {
        poll_newDataDelivery--;
    }

    if (poll_newDataDelivery == 0)
    {
        if (poll_fd < nfds)
        {
            fds[poll_fd].revents = poll_event;
        }
        rv = 1;
    }
    else
    {
        /* Only ever really poll one device, as that's the message queue - The rest we've made up */
        rv = poll(fds, 1, 10);
        if (poll_newDataDelivery == 0)
        {
            if (poll_fd < nfds)
            {
                fds[poll_fd].revents = poll_event;
            }
            rv = 1;
        }
    }
    return rv;
}


/*****************************************************************************/
/**                                                                         **/
/**                                MPM Mocks                                **/
/**                                                                         **/
/*****************************************************************************/

static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_Register(uint32_t supported_types,
                                                SVM_CAPTRANS_ESDECODE_OPEN pfn_open,
                                                SVM_CAPTRANS_ESDECODE_CONFIGURE pfn_configure,
                                                SVM_CAPTRANS_ESDECODE_START_FILTERING pfn_start_filtering,
                                                SVM_CAPTRANS_ESDECODE_START_DECODING pfn_start_decoding,
                                                SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER pfn_flush_buffer,
                                                SVM_CAPTRANS_ESDECODE_STOP_FILTERING pfn_stop_filtering,
                                                SVM_CAPTRANS_ESDECODE_STOP_DECODING pfn_stop_decoding,
                                                SVM_CAPTRANS_ESDECODE_CLOSE pfn_close,
                                                SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE *comp_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_OK;

    test_decoder_open = pfn_open;
    test_decoder_configure = pfn_configure;
    test_decoder_start_filtering = pfn_start_filtering;
    test_decoder_start_decoding = pfn_start_decoding;
    test_decoder_flush_buffer = pfn_flush_buffer;
    test_decoder_stop_filtering = pfn_stop_filtering;
    test_decoder_stop_decoding = pfn_stop_decoding;
    test_decoder_close = pfn_close;
    *comp_handle = test_decoder_comp_handle;

    return status;
}

static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_RegisterMCType(MCM_MEDIACONN_TYPE mc_type,
                                                      uint32_t supported_types,
                                                      SVM_CAPTRANS_ESDECODE_OPEN pfn_open,
                                                      SVM_CAPTRANS_ESDECODE_CONFIGURE pfn_configure,
                                                      SVM_CAPTRANS_ESDECODE_START_FILTERING pfn_start_filtering,
                                                      SVM_CAPTRANS_ESDECODE_START_DECODING pfn_start_decoding,
                                                      SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER pfn_flush_buffer,
                                                      SVM_CAPTRANS_ESDECODE_STOP_FILTERING pfn_stop_filtering,
                                                      SVM_CAPTRANS_ESDECODE_STOP_DECODING pfn_stop_decoding,
                                                      SVM_CAPTRANS_ESDECODE_CLOSE pfn_close,
                                                      SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE *comp_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_OK;

    test_decoder_open = pfn_open;
    test_decoder_configure = pfn_configure;
    test_decoder_start_filtering = pfn_start_filtering;
    test_decoder_start_decoding = pfn_start_decoding;
    test_decoder_flush_buffer = pfn_flush_buffer;
    test_decoder_stop_filtering = pfn_stop_filtering;
    test_decoder_stop_decoding = pfn_stop_decoding;
    test_decoder_close = pfn_close;
    *comp_handle = test_decoder_comp_handle;

    return status;
}

static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_UnRegister(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_OK;

    if (comp_handle != test_decoder_comp_handle)
    {
        status = MPM_ESDECODE_STATUS_NOT_OK;
    }

    return status;
}

static SYSTEM_STATUS MOCK_SVM_CAPTRANS_ESDECODE_RegisterEx(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle,
                                           SVM_CAPTRANS_ESDECODE_SET_LOCATORS fn_set_loc)
{
    SYSTEM_STATUS status = MPM_ESDECODE_STATUS_OK;

    test_decoder_set_locators = fn_set_loc;

    return status;
}

void CAPTRANS_TEST_SetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle, uint32_t stc_high, uint32_t stc_low, bool reset)
{
    ClockValue stc;
    SVM_CAPTRANS_STC_ALARM alarm_func;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_SetCurrentStreamTime");

    (void)SYSTEMUTIL_THR_MutexLock(&f_stc_mutex);

    f_current_stc.high = stc_high;
    f_current_stc.low = stc_low;

    if(reset)
    {
        f_alarm_func = NULL;
    }

    if(f_alarm_func != NULL)
    {
        if( (f_current_stc.high == f_alarm_stc.high) &&
            (f_current_stc.low >= f_alarm_stc.low))
        {
            stc.high = f_current_stc.high;
            stc.low = f_current_stc.low;

            alarm_func = f_alarm_func;
            f_alarm_func = NULL;

          /*  Mock_Callback_MPM_STC_ALARM(alarm_func,
                                        0,
                                        f_alarm_tag,
                                        stc,
                                        f_alarm_user_cookie);*/
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_stc_mutex);
}

static SYSTEM_STATUS MOCK_MPM_STC_GetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle, ClockValue * stc)
{
    ClockValue local_stc;

    /*
    Initially, f_current_stc_low is set to 250ms.
    Current_stc_low is reset to 250ms when fresh PES data is loaded at the start of each test.
    */
    (void)SYSTEMUTIL_THR_MutexLock(&f_stc_mutex);

    local_stc.high = f_current_stc.high;
    local_stc.low  = f_current_stc.low;       /* Initially set to 250ms */

    *stc = local_stc;

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_stc_mutex);

    return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS MOCK_MPM_STC_SetPtsAlarm(MCM_MEDIACONN_HANDLE mc_handle,
                                              ClockValue pts,
                                              SVM_CAPTRANS_STC_ALARM alarm_func,
                                              SVM_CAPTRANS_STC_USER_COOKIE user_cookie,
                                              SVM_CAPTRANS_STC_TAG *tag)
{
    (void)SYSTEMUTIL_THR_MutexLock(&f_stc_mutex);

    *tag = f_stc_tag++;

    f_alarm_stc.high = pts.high;
    f_alarm_stc.low = pts.low;
    f_alarm_func = alarm_func;
    f_alarm_tag = *tag;
    f_alarm_user_cookie = user_cookie;

    if( (f_current_stc.high == f_alarm_stc.high) &&
        (f_current_stc.low >= f_alarm_stc.low))
    {
        ClockValue stc;

        stc.high = f_current_stc.high;
        stc.low = f_current_stc.low;

        f_alarm_func = NULL;

    /*    Mock_Callback_MPM_STC_ALARM(alarm_func,
                                    0,
                                    f_alarm_tag,
                                    stc,
                                    f_alarm_user_cookie);*/
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_stc_mutex);

    return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS MOCK_MPM_STC_AbortPtsAlarm(MPM_STC_TAG tag)
{

    (void)SYSTEMUTIL_THR_MutexLock(&f_stc_mutex);
    f_alarm_func = NULL;
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_stc_mutex);

    return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS MOCK_MPM_STC_Init(void)
{
    f_alarm_func = NULL;

     return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS MOCK_MPM_STC_Term(void)
{
    f_alarm_func = NULL;
    return CAPTRANS_STATUS_OK;

}

static SYSTEM_STATUS MOCK_MSM_RegisterTranscodeOutputTimingHandler( MCM_MEDIACONN_HANDLE hMC,
                                                                    MS_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
    test_transcode_timing_notify = pfn_transcode_timing;
    return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS MOCK_MSM_UnregisterTranscodeOutputTimingHandler(MCM_MEDIACONN_HANDLE hMC)
{
    test_transcode_timing_notify = NULL;
    return CAPTRANS_STATUS_OK;
}


/** @brief CAPTRANS_TEST_RegisterMocks
  * Pre-test initialisation
  */
void CAPTRANS_TEST_RegisterMPMMocks(void)
{
    SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE test_comp_handle_http;
    SVM_CAPTRANS_ESDECODE_SET_LOCATORS pfn;

    (void)sem_init(&captrans_test_pes_data_sem, 0, 1U);


    MOCK_SVM_CAPTRANS_ESDECODE_RegisterMCType(MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP,
                                     SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES,
                                     CAPTRANS_TEST_OpenDecoder,
                                     CAPTRANS_TEST_ConfigDecoder,
                                     CAPTRANS_TEST_StartFiltering,
                                     CAPTRANS_TEST_StartDecoding,
                                     CAPTRANS_TEST_FlushBuffer,
                                     CAPTRANS_TEST_StopFiltering,
                                     CAPTRANS_TEST_StopDecoding,
                                     CAPTRANS_TEST_CloseDecoder,
                                     &test_comp_handle_http);

    pfn = CAPTRANS_TEST_SetLocators;
    MOCK_SVM_CAPTRANS_ESDECODE_RegisterEx(test_comp_handle_http, pfn);

    //Register_Mock_MPM_STC_SetPtsAlarm(MOCK_MPM_STC_SetPtsAlarm);
   // Register_Mock_MPM_STC_AbortPtsAlarm(MOCK_MPM_STC_AbortPtsAlarm);
   // Register_Mock_MPM_STC_GetCurrentStreamTime(MOCK_MPM_STC_GetCurrentStreamTime);
   // Register_Mock_MPM_STC_Init(MOCK_MPM_STC_Init);
  //  Register_Mock_MPM_STC_Term(MOCK_MPM_STC_Term);
    Register_Mock_MSM_RegisterTranscodeOutputTimingHandler(MOCK_MSM_RegisterTranscodeOutputTimingHandler);
    Register_Mock_MSM_UnregisterTranscodeOutputTimingHandler(MOCK_MSM_UnregisterTranscodeOutputTimingHandler);
}

/*SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel)

{
    componentHandle = componentHandle;
    newRunLevel = newRunLevel ;
    return SYSINIT_STATUS_OK;

}*/



/******************************************************************************
 * These are MSM mocks
 *****************************************************************************/
static FUNC_TYPE_MS_RegisterTranscodeOutputTimingHandler f_MS_RegisterTranscodeOutputTimingHandler = NULL;
void Register_Mock_MSM_RegisterTranscodeOutputTimingHandler(FUNC_TYPE_MS_RegisterTranscodeOutputTimingHandler fn_ptr)
{
    f_MS_RegisterTranscodeOutputTimingHandler = fn_ptr;
}

SYSTEM_STATUS MS_Mock_RegisterTranscodeOutputTimingHandler( MCM_MEDIACONN_HANDLE hMC,
                                                                    MS_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
    if (NULL == f_MS_RegisterTranscodeOutputTimingHandler)
    {
        CU_FAIL("Using an uninitialised mock function (Register_Mock_MSM_RegisterTranscodeOutputTimingHandler)!");
         return CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        return f_MS_RegisterTranscodeOutputTimingHandler(hMC, pfn_transcode_timing);
    }
}

static FUNC_TYPE_MS_UnregisterTranscodeOutputTimingHandler f_MS_UnregisterTranscodeOutputTimingHandler = NULL;
void Register_Mock_MSM_UnregisterTranscodeOutputTimingHandler(FUNC_TYPE_MS_UnregisterTranscodeOutputTimingHandler fn_ptr)
{
    f_MS_UnregisterTranscodeOutputTimingHandler = fn_ptr;
}

SYSTEM_STATUS MS_Mock_UnregisterTranscodeOutputTimingHandler(MCM_MEDIACONN_HANDLE hMC)
{
    if (NULL == f_MS_UnregisterTranscodeOutputTimingHandler)
    {
        CU_FAIL("Using an uninitialised mock function (Register_Mock_MSM_UnregisterTranscodeOutputTimingHandler)!");
        return CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        return f_MS_UnregisterTranscodeOutputTimingHandler(hMC);
    }
}



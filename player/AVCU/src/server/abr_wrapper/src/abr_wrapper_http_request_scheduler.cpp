extern "C"
{
#include "diag_log.h"
}
#include "abr_wrapper_http_request_scheduler.hpp"
#include "avcu_api.h"
#include "avcu_config.h"
#include "avcu_common.h"


#define STRINGIFY(x) #x
#define LOCATION __FILE__ ":"  STRINGIFY(__LINE__)
#define THROW_RUNTIME_ERROR(message) throw porting::runtime_error(LOCATION message)

uint32_t AbrWrapper::Arbiter::request_item::next_req_id = 1u;


AbrWrapper::Arbiter *AbrWrapper::Arbiter::s_instance = NULL;
AbrWrapper::Arbiter* AbrWrapper::Arbiter::getInstance()
{
    DIAG_DECLARE_FUNCTION("getInstance");

    if (AVCU_CONFIG_UseArbiter())
    {
        if(s_instance == NULL)
        {
            s_instance = new AbrWrapper::Arbiter();

            if (s_instance == NULL)
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to allocate memory"));
            }
        }
        if (s_instance) {
            s_instance->m_usageCount++;
        }
    }

    return s_instance;
}

void AbrWrapper::Arbiter::releaseInstance()
{
    if (s_instance) {
        if (--s_instance->m_usageCount == 0) {
            s_instance->~Arbiter();
            delete s_instance;
            s_instance = NULL;
        }
    }
}


uint32_t AbrWrapper::Arbiter::get_highest_priority()
{
    uint32_t highest_priority = 0u;

    if (!m_requests.empty())
    {
        for (porting::list<request_item>::iterator request_list_itr = m_requests.begin(); request_list_itr != m_requests.end() ; ++request_list_itr)
        {
            if (request_list_itr->priority > highest_priority) {
                highest_priority = request_list_itr->priority;
            }
        }
    }

    return highest_priority;
}

bool AbrWrapper::Arbiter::find_request_in_list(porting::list<request_item>::iterator &request_list_itr, HTTP_API_Handle_t *sessionHandle)
{
    bool rv = false;

    if (!m_requests.empty())
    {
        for (request_list_itr = m_requests.begin(); request_list_itr != m_requests.end() ; ++request_list_itr)
        {
            if (request_list_itr->sessionHandle == sessionHandle) {
                rv = true;
                break;
            }
        }
    }

    return rv;
}


SYSTEM_STATUS AbrWrapper::Arbiter::add_request(HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *userData, uint32_t priority)
{
    DIAG_DECLARE_FUNCTION("add_request");

    SYSTEM_STATUS   stat = AVCU_API_STATUS_OK;

    Utils::Lock::ScopedLock lock(m_lock);

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Perform(queueHandle, sessionHandle, httpAsyncCB, userData))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to trigger asynchronous HTTP request 0x%08X", sessionHandle));
        stat = AVCU_API_STATUS_FAILURE;
    }
    else
    {
        request_item    req(queueHandle, sessionHandle, httpAsyncCB, userData, priority, REQUEST_STATE_RUNNING);
        m_requests.push_back(req);
        DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Request 0x%08x session 0x%08x started priority %u", req.req_id, sessionHandle, priority));
    }

    return stat;
}


SYSTEM_STATUS AbrWrapper::Arbiter::cancel_request(HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *sessionHandle)
{
    porting::list<request_item>::iterator   request_list_itr;
    SYSTEM_STATUS   stat = AVCU_API_STATUS_FAILURE;
    SYSTEM_STATUS   http_stat;

    DIAG_DECLARE_FUNCTION("cancel_request");

    Utils::Lock::ScopedLock lock(m_lock);

    if (find_request_in_list(request_list_itr, sessionHandle))
    {
        if (REQUEST_STATE_PAUSED == request_list_itr->state)
        {
            request_list_itr->condition->signal();
            DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Signal request 0x%08x session 0x%08x to resume", request_list_itr->req_id, request_list_itr->sessionHandle));
        }
        request_list_itr->state = REQUEST_STATE_CANCELLING;

        /* Need to unlock here since HTTP may have its internal mutex locked during a complete notification,
        which would then cause deadlock. */
        m_lock.unlock();
        http_stat = HTTP_API_ASYNC_CancelDownload(queueHandle, sessionHandle);
        m_lock.lock();

        /* Complete notification may have removed the item while the list was unlocked. */
        if (find_request_in_list(request_list_itr, sessionHandle))
        {
            if (!SYSTEM_STATUS_IS_OK(http_stat)) {
                request_list_itr->state = REQUEST_STATE_RUNNING;
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to cancel asynchronous HTTP request 0x%08X", sessionHandle));
            } else {
                DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Request 0x%08x session 0x%08x cancelled", request_list_itr->req_id, request_list_itr->sessionHandle));
                stat = AVCU_API_STATUS_OK;
            }
        } else {
            DIAG_LOG_WARN(gAvcuSegmentId, ("Cannot find request 0x%08X, maybe completed during the cancel", sessionHandle));
        }
    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Cannot find request 0x%08X to cancel", sessionHandle));
    }

    return stat;
}

void AbrWrapper::Arbiter::bytes_received(HttpRequest *request, size_t num_bytes)
{
    porting::list<request_item>::iterator   request_list_itr;

    Utils::Lock::ScopedLock lock(m_lock);

    if (find_request_in_list(request_list_itr, request->m_request))
    {
        request_list_itr->bytes_received += num_bytes;
    }
}

bool AbrWrapper::Arbiter::wait_on_request(HttpRequest *request, Utils::Condition * condition)
{
    porting::list<request_item>::iterator   request_list_itr;
    bool    rv = false;

    DIAG_DECLARE_FUNCTION("wait_on_request");

    Utils::Lock::ScopedLock lock(m_lock);

    uint32_t highest_priority = get_highest_priority();

    if (find_request_in_list(request_list_itr, request->m_request))
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Request 0x%08X checking to see if needs to wait its priority %u, highest priority %u", request_list_itr->sessionHandle, request_list_itr->priority, highest_priority));

        if ((request_list_itr->priority < highest_priority) &&
            (REQUEST_STATE_RUNNING == request_list_itr->state))
        {
            rv = true;
            request_list_itr->state = REQUEST_STATE_PAUSED;
            request_list_itr->condition = condition;
            DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Signal request 0x%08x session 0x%08x to pend", request_list_itr->req_id, request_list_itr->sessionHandle));
        }
    }

    return rv;
}

void AbrWrapper::Arbiter::request_complete(HttpRequest *request)
{
    porting::list<request_item>::iterator request_list_itr;
    DIAG_DECLARE_FUNCTION("request_complete");

    Utils::Lock::ScopedLock lock(m_lock);

    /* Remove request from request list */
    if (find_request_in_list(request_list_itr, request->m_request))
    {
        DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Request 0x%08x session 0x%08x complete, bytes read %u, list size now %u", request_list_itr->req_id, request_list_itr->sessionHandle, request_list_itr->bytes_received, m_requests.size()));
        m_requests.erase(request_list_itr);
    }

    /* Find highest priority in list and ensure active */
    if (!m_requests.empty())
    {
        uint32_t highest_priority = get_highest_priority();

        for (request_list_itr = m_requests.begin(); request_list_itr != m_requests.end() ; ++request_list_itr)
        {
            if ((request_list_itr->priority == highest_priority) &&
                (REQUEST_STATE_PAUSED == request_list_itr->state)) {
                DIAG_LOG_MIL(gAvcuSegmentId, ("Arbiter: Unlocking request 0x%08x session 0x%08x", request_list_itr->req_id, request_list_itr->sessionHandle));
                request_list_itr->state = REQUEST_STATE_RUNNING;
                request_list_itr->condition->signal();
            }
        }
    }
    else
    {
        DIAG_LOG_INFO(gAvcuSegmentId, ("No requests waiting"));
    }
}
AbrWrapper::HttpHeaderList::HttpHeaderList() {}
AbrWrapper::HttpHeaderList::~HttpHeaderList() {}

size_t AbrWrapper::HttpHeaderList::parse_header(const char *p_header_data, size_t data_size)
{
    porting::string whitespace(" \t\r\n");

    porting::string headerData(p_header_data);

    size_t delimiter = headerData.find_first_of(":");

    // Header name is the text up to the colon
    porting::string headerName = headerData.substr(0, delimiter);

    // Find first non-whitespace character after delimiter
    size_t found = headerData.find_first_not_of(whitespace, delimiter + 1);

    // Check data has been found
    if (found != porting::string::npos)
    {
        // Strip leading and trailing space from the header value
        porting::string headerValue = headerData.substr(
                found,
                headerData.npos );
        headerValue.erase(headerValue.find_last_not_of(whitespace) + 1);
        // Add the parsed header to the list
        if (!headerName.empty())
        {
            m_headers.push_back(porting::make_pair(headerName, headerValue));
        }
    }

    return data_size;
}

const char* AbrWrapper::HttpHeaderList::get_value(const char* header) const
{
    const porting::string strheader(header);
    for (porting::list<porting::pair<porting::string, porting::string> >::const_iterator iter = m_headers.begin(); iter != m_headers.end() ; ++iter)
    {
        if (iter->first == strheader)
            return iter->second.c_str();
    }
    return NULL;
}

AbrWrapper::HttpRequest::HttpRequest(void                     *parent,
                                     HEADER_CALLBACK           header_callback,
                                     HTTP_API_WriteCallback_t  write_callback,
                                     PROGRESS_CALLBACK         progress_callback,
                                     size_t                    buffer_size,
                                     uint8_t                   request_timeout) :
    m_user_data(0),
    m_request(HTTP_API_SessionCreate()),
    m_buffer_size(buffer_size),
    m_buffer(new uint8_t[buffer_size]),
    m_usage_count(0),
    m_is_from_cache(false)
{
    DIAG_DECLARE_FUNCTION("HttpRequestScheduler");

    bool all_good = false;

    if (!m_request) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_SessionCreate() FAILED"));
    } else if (!m_buffer) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" memory allocation of the buffer FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_DOWNLOAD_BUFFER, m_buffer))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_DOWNLOAD_BUFFER) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_DOWNLOAD_BUFFERSIZE, m_buffer_size))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_DOWNLOAD_BUFFERSIZE) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_WRITEFUNCTION, write_callback))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_WRITEFUNCTION) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_WRITEDATA, parent))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_WRITEDATA) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_HEADERFUNCTION, header_callback))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_HEADERFUNCTION) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_WRITEHEADER, parent))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_HEADERFUNCTION) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_TIMEOUT, request_timeout))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_TIMEOUT) FAILED"));
    } else if ((progress_callback != NULL) && (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_PROGRESSFUNCTION, progress_callback)))){
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_PROGRESSFUNCTION) FAILED"));
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_Setopt(m_request, HTTP_API_OPT_PROGRESSDATA, parent))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, (" HTTP_API_Setopt(HTTP_API_OPT_PROGRESSDATA) FAILED"));
    }else {
        all_good = true;
    }

    if (!all_good) {
        if (m_buffer) {
            delete[] m_buffer;
            m_buffer = NULL;
        }
        if (m_request) {
            HTTP_API_SessionDestroy(m_request);
            m_request = NULL;
        }
    }
}

void AbrWrapper::HttpRequest::set_in_use(bool in_use)
{
    if (in_use) {
        m_usage_count++;
    } else {
        if (m_usage_count > 0) {
            m_usage_count--;
        }
    }
}

SYSTEM_STATUS AbrWrapper::HttpRequest::setopt(HTTP_API_Option_t option, int value)
{
    return HTTP_API_Setopt(m_request, option, value);
}

SYSTEM_STATUS AbrWrapper::HttpRequest::setopt(HTTP_API_Option_t option, const char* value)
{
    return HTTP_API_Setopt(m_request, option, value);
}

SYSTEM_STATUS AbrWrapper::HttpRequest::setopt(HTTP_API_Option_t option, HTTP_API_Slist_t* value)
{
    return HTTP_API_Setopt(m_request, option, value);
}

int AbrWrapper::HttpRequest::get_http_status_code()
{
    SYSTEM_STATUS status;
    int status_code = m_is_from_cache ? 200 : 0;

    if (!status_code)
    {
        status = HTTP_API_GetInfo(m_request, HTTP_API_INFO_RESPONSE_CODE, &status_code);
        if (HTTP_API_E_OK != status)
        {
            // Oups we are in a mess
        }
    }
    return status_code;
}

SYSTEM_STATUS AbrWrapper::HttpRequest::trigger_write_callback()
{
    return HTTP_API_TriggerWriteCallback(m_request, HTTP_API_ACTIVATE_TRIGGER);
}

AbrWrapper::HttpRequest::~HttpRequest() {
    if (m_buffer) {
        delete[] m_buffer;
        m_buffer = NULL;
    }
    if (m_request) {
        HTTP_API_SessionDestroy(m_request);
        m_request = NULL;
    }

}


AbrWrapper::HttpRequestScheduler::HttpRequestScheduler() :
    m_arbiter(NULL),
    m_queue_handle(0)
{
    DIAG_DECLARE_FUNCTION("HttpRequestScheduler");

    enum THROW_REASON {
        FAILED_GET_THR_PRIO = 0,
        FAILED_HTTP_INIT,
        FAILED_HTTP_ASYNC_INIT,
        FAILED_CREATE_QUEUE,
        FAILED_SETOPT,
        NO_FAILURE
    };

    THROW_REASON err = NO_FAILURE;

    uint32_t httplib_thread_prio     = 14U;

    if (!SYSTEM_STATUS_IS_OK(AVCU_CONFIG_GetHTTPThreadPriority(&httplib_thread_prio))) {
        err = FAILED_GET_THR_PRIO;
    } else {
        DIAG_LOG_INFO(gAvcuSegmentId, ("HTTP Thread Priority: %u", httplib_thread_prio));

        if (!SYSTEM_STATUS_IS_OK(HTTP_API_Init())) {
            err = FAILED_HTTP_INIT;
        } else {
            DIAG_LOG_INFO(gAvcuSegmentId, ("Initialised HTTP library"));

            if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Init())) {
                err = FAILED_HTTP_ASYNC_INIT;
            } else {
                DIAG_LOG_INFO(gAvcuSegmentId, ("Initialised HTTP Asynchronous library"));

                m_queue_handle = HTTP_API_ASYNC_CreateQueue(httplib_thread_prio, NULL);
                if (NULL == m_queue_handle) {
                    err = FAILED_CREATE_QUEUE;
                } else {
                    if(!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Setopt(m_queue_handle, HTTP_API_ASYNC_OPT_SEPARATE_THREAD, HTTP_API_ASYNC_QUEUE_MODE_SEPARATE))) {
                        err = FAILED_SETOPT;
                    } else {
                        DIAG_LOG_INFO(gAvcuSegmentId, ("Set HTTP_API_ASYNC_OPT_SEPARATE_THREAD"));
                    }
                }
            }
        }
    }

    switch (err) {
        case FAILED_SETOPT :
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Ctor handling failure SETOPT"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle))) {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to destroy Asynchronous HTTP Queue"));
                } else {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Destroyed Asynchronous HTTP Queue"));
                }
            }
        case FAILED_CREATE_QUEUE : // Intentional fallthrough
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Ctor handling failure CREATE_QUEUE"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Term())) {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to terminate Asynchronous HTTP library"));
                } else {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Terminated Asynchronous HTTP library"));
                }
            }
        case FAILED_HTTP_ASYNC_INIT : // Intentional fallthrough
            {
                DIAG_LOG_ERROR(gAvcuSegmentId, ("Ctor handling failure HTTP_ASYNC_INIT"));
                if (!SYSTEM_STATUS_IS_OK(HTTP_API_Term())) {
                    DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to terminate HTTP library"));
                } else {
                    DIAG_LOG_INFO(gAvcuSegmentId, ("Terminated HTTP library"));
                }
            }
        case FAILED_HTTP_INIT :
        case FAILED_GET_THR_PRIO :
        case NO_FAILURE :
        default :
            break;
    }
}

AbrWrapper::HttpRequestScheduler::~HttpRequestScheduler()
{
    DIAG_DECLARE_FUNCTION("~HttpRequestScheduler");

    // Make sure there is nothing stuck in the queue (although all downloads
    // get cancelled in the HttpManager dtor anyway...
    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_ResetQueue(m_queue_handle))) {
        DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to reset Asynchronous HTTP Queue"));
    } else {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Reset Asynchronous HTTP Queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(m_queue_handle))) {
        DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to destroy Asynchronous HTTP Queue"));
    } else {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Destroyed Asynchronous HTTP Queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Term())) {
        DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to terminate Asynchronous HTTP library"));
    } else {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Terminated Asynchronous HTTP library"));
    }

    if (!SYSTEM_STATUS_IS_OK(HTTP_API_Term())) {
        DIAG_LOG_WARN(gAvcuSegmentId, ("FAILED to terminate HTTP library"));
    } else {
        DIAG_LOG_INFO(gAvcuSegmentId, ("Terminated HTTP library"));
    }
}

SYSTEM_STATUS AbrWrapper::HttpRequestScheduler::schedule_request(HttpRequest                     *request,
                                                                 HTTP_API_ASYNC_NotificationCB_t  callback,
                                                                 void                            *user_data,
                                                                 uint32_t                         priority,
                                                                 void                             **req_handle)
{
    DIAG_DECLARE_FUNCTION("schedule_request");

    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;

    if (NULL == request) {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("request == NULL"));
    } else if (m_arbiter) {
        stat = m_arbiter->add_request(m_queue_handle, request->m_request, callback, user_data, priority);
        *req_handle = request->m_request;
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_Perform(m_queue_handle, request->m_request, callback, user_data))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to trigger asynchronous HTTP request"));
    } else {
        *req_handle = request->m_request;
        stat = AVCU_API_STATUS_OK;
    }

    return stat;
}

SYSTEM_STATUS AbrWrapper::HttpRequestScheduler::cancel_request(HttpRequest *request)
{
    DIAG_DECLARE_FUNCTION("cancel_request");

    SYSTEM_STATUS stat = AVCU_API_STATUS_FAILURE;

    if (NULL == request) {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("request == NULL"));
    } else if (m_arbiter) {
        stat = m_arbiter->cancel_request(m_queue_handle, request->m_request);
    } else if (!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_CancelDownload(m_queue_handle, request->m_request))) {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("Failed to cancel asynchronous HTTP request"));
    } else {
        stat = AVCU_API_STATUS_OK;
    }
    return stat;
}


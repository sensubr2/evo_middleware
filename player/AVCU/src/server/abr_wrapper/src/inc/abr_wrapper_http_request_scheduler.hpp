#ifndef ABR_WRAPPER_HTTP_REQUEST_SCHEDULER_H__
#define ABR_WRAPPER_HTTP_REQUEST_SCHEDULER_H__ 1
#ifdef __cplusplus
extern "C" {
#include "http_api.h"
#include "http_api_async.h"
}
#endif

#include "abr_wrapper_utils.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"

using namespace avcu;

namespace AbrWrapper {

    typedef size_t(*HEADER_CALLBACK) (const char * ptr, size_t size, size_t nmemb, void * stream);
    typedef size_t(*PROGRESS_CALLBACK) (void *clientp,double dltotal,double dlnow,double ultotal,double ulnow);

    class HttpHeaderList : public AVCUAllocation {
        public:
            HttpHeaderList();
            ~HttpHeaderList();

            void clear() { m_headers.clear(); }

            size_t parse_header(const char *p_header_data, size_t data_size);

            const char* get_value(const char* header) const;

        private:
            porting::list<porting::pair<porting::string, porting::string> > m_headers;
    };

    class HttpRequest : public AVCUAllocation {
        public:
            HttpRequest(void*                    parent,
                        HEADER_CALLBACK          header_callback,
                        HTTP_API_WriteCallback_t write_callback,
                        PROGRESS_CALLBACK        progress_callback,
                        size_t                   m_buffer_size,
                        uint8_t                  request_timeout);
            ~HttpRequest();

            void set_user_data(void* user_data) { m_user_data = user_data; }
            void* get_user_data() const         { return m_user_data; }

            SYSTEM_STATUS setopt(HTTP_API_Option_t option,
                                 int               value);
            SYSTEM_STATUS setopt(HTTP_API_Option_t  option,
                                 const char        *string);
            SYSTEM_STATUS setopt(HTTP_API_Option_t  option,
                                 HTTP_API_Slist_t *list);

            int get_http_status_code();

            void set_in_use(bool in_use);

            bool is_in_use(void) { return (m_usage_count > 0); }

            void set_is_from_cache(bool from_cache) { m_is_from_cache = from_cache; }

            bool is_from_cache(void) { return (m_is_from_cache); }
            /**
             * @brief Force Data Notification
             *
             * This will trigger the write callback with whatever data is available at the time.
             *
             * @retval #HTTP_API_E_OK if successful
             */

            SYSTEM_STATUS trigger_write_callback();

        private:
            void              *m_user_data;
            HTTP_API_Handle_t *m_request;
            size_t             m_buffer_size;
            uint8_t           *m_buffer;
            int32_t            m_usage_count;

            bool               m_is_from_cache;

            friend class HttpRequestScheduler;
            friend class Arbiter;
    };

    class Arbiter : public AVCUAllocation {
        public:
            /* Action the request on the HTTP interface and if successful, add it to the list of requests in progress.      */
            SYSTEM_STATUS add_request(HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *request, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *userData, uint32_t priority);

            /* If the request is currently paused, signal the request to continue. Pass the cancel onto the HTTP interface. */
            SYSTEM_STATUS cancel_request(HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *request);

            /* Check if the request should be paused. If true is returned the caller must wait on the condition variable.   */
            bool wait_on_request(HttpRequest *request, Utils::Condition * condition);

            /* Inform the arbiter the request has completed. Causing the request list to be reevaluated.                    */
            void request_complete(HttpRequest *request);

            /* The arbitor is a singleton, get an instance of it to use.                                                    */
            static Arbiter* getInstance();
            /* Release the instance - we don't want leaks...*/
            void releaseInstance();

            size_t get_request_count(void) {return m_requests.size();}

            /* Track the bytes recieved for diagnostics. */
            void bytes_received(HttpRequest *request, size_t num_bytes);

        private:
            enum e_REQUEST_STATE {
                REQUEST_STATE_RUNNING = 0,
                REQUEST_STATE_PAUSED,
                REQUEST_STATE_CANCELLING,
                REQUEST_STATE_LAST_VALUE
            };

            struct request_item {
                static uint32_t                  next_req_id;
                HTTP_API_ASYNC_Handle_t         *queueHandle;
                HTTP_API_Handle_t               *sessionHandle;
                uint32_t                         req_id;
                HTTP_API_ASYNC_NotificationCB_t  httpAsyncCB;
                void                            *userData;
                uint32_t                         priority;
                e_REQUEST_STATE                  state;
                Utils::Condition                *condition;
                uint32_t                         bytes_received;

                request_item(HTTP_API_ASYNC_Handle_t         *_queueHandle,
                             HTTP_API_Handle_t               *_sessionHandle,
                             HTTP_API_ASYNC_NotificationCB_t  _httpAsyncCB,
                             void                            *_userData,
                             uint32_t                         _priority,
                             e_REQUEST_STATE                  _state)
                    :
                             queueHandle(_queueHandle),
                             sessionHandle(_sessionHandle),
                             httpAsyncCB(_httpAsyncCB),
                             userData(_userData),
                             priority(_priority),
                             state(_state),
                             condition(NULL),
                             bytes_received(0) {req_id = ++next_req_id;};

                ~request_item() {};
            };

            Arbiter() : m_usageCount(0)  {};
            ~Arbiter()  {};

            /* Find the highest priority request in the list                                                                */
            uint32_t    get_highest_priority();

            /* Find the request in the request list, returning true if found, otherwise false.                              */
            bool        find_request_in_list(porting::list<request_item>::iterator &request_list_itr, HTTP_API_Handle_t *sessionHandle);

            static Arbiter                 *s_instance;
            porting::list<request_item>     m_requests;
            Utils::Lock                     m_lock;
            uint32_t                        m_usageCount;
    };


    class HttpRequestScheduler : public AVCUAllocation {
        public:
            HttpRequestScheduler();
            ~HttpRequestScheduler();

            SYSTEM_STATUS schedule_request(HttpRequest                     *request,
                                          HTTP_API_ASYNC_NotificationCB_t  callback,
                                          void                            *user_data,
                                          uint32_t                         priority,
                                          void                             **req_handle);

            SYSTEM_STATUS cancel_request(HttpRequest* request);

            void set_arbiter(Arbiter * arbiter) {m_arbiter = arbiter;};

        private:
            Arbiter                 *m_arbiter;
            HTTP_API_ASYNC_Handle_t *m_queue_handle;
    };
};

#endif


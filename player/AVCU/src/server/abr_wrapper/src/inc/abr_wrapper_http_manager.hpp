#ifndef ABR_WRAPPER_HTTP_MANAGER_H_
#define ABR_WRAPPER_HTTP_MANAGER_H_ 1
#include "abr_wrapper_circular_buffer.hpp"
#include "abr_wrapper_http_request_scheduler.hpp"
#include "avcu_common_porting_stl.h"
#include "avcu_mem.h"
#include "abr_wrapper_cache_manager.hpp"
#include "avcu_config.h"
#include "abr_wrapper_session_interface.hpp"

#include "HttpTypesAll.h"
#include "HttpTypesAsync.h"
#include "ABR.h"

extern "C" {

ABR_HEADER_PARSE_STATUS AVCU_AbrGetResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue);

}

using namespace avcu;

namespace AbrWrapper {

    typedef enum e_HTTP_TRANSFER_STATE {
        HTTP_TRANSFER_UNDEF = 0,
        HTTP_TRANSFER_IN_PROGRESS,
        HTTP_TRANSFER_PENDING_SPACE,
        HTTP_TRANSFER_CANCELLED,
        HTTP_TRANSFER_LAST_VALUE
    } HTTP_TRANSFER_STATE;

    typedef enum e_HTTP_MANAGER_JOB_TYPE {
        HTTP_MANAGER_JOB_TYPE_UNDEF = 0,
        HTTP_MANAGER_JOB_TYPE_DASH,
        HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD,
        HTTP_MANAGER_JOB_TYPE_LAST_VALUE
    } HTTP_MANAGER_JOB_TYPE;

    typedef struct HTTP_REQUEST_HEADER_INFO_Tag
    {
        uint32_t http_header_len;
        char *header;
    }HTTP_REQUEST_HEADER_INFO;

    typedef enum e_HTTP_MANAGER_STREAM_TYPE {
        HTTP_MANAGER_STREAM_TYPE_UNDEF = 0,
        HTTP_MANAGER_STREAM_TYPE_VIDEO,
        HTTP_MANAGER_STREAM_TYPE_AUDIO,
        HTTP_MANAGER_STREAM_TYPE_SUBTITLE,
        HTTP_MANAGER_STREAM_TYPE_LAST_VALUE
    } HTTP_MANAGER_STREAM_TYPE;

    typedef struct HTTP_MANAGER_STREAM_METADATA_Tag
    {
        uint32_t segment_response_time;
        uint32_t total_segment_size;
        uint32_t total_segments;
    }HTTP_MANAGER_STREAM_METADATA;


    class HttpManager : public AVCUAllocation {
        public:
            /* AbrAsyncCreateHttpContentDownload */

            HttpManager(CircularBuffer       *buffer,
                        HTTP_MANAGER_JOB_TYPE job_type = HTTP_MANAGER_JOB_TYPE_UNDEF,
                        CacheManager* cache_manager = NULL, SessionInterface* session_interface = NULL);

            /* AbrAsyncDestroyHttpContentDownload */
            ~HttpManager();

            typedef void(*AVCU_RegisterPlaybackMetadataListener) (ABR_SESSION session, AVCU_API_PLAYBACK_PROGRESS_METADATA progress_metadata);

            void set_abr_session(ABR_SESSION session);
            void remove_abr_session();

            /* AbrAsyncIssueHttpRequest*/
            ABR_ASYNC_ACTION_RESULT issue_http_request(OBJECT_TYPE                          type,
                                                       const DOWNLOAD_REQUEST_DETAIL *const request_details);

            /* AbrAsyncCancelHttpRequest */
            ABR_ASYNC_ACTION_RESULT cancel_http_request();

            /* AbrGetResponseHeader */
            ABR_HEADER_PARSE_STATUS get_response_header(const char *const   header_field,
                                                        const char ** const response_value);

            /* AbrAsyncUpdateDataReceived */
            ABR_ASYNC_ACTION_RESULT force_data_update_notification();

            /* AbrAsyncFreeMultipleObjectData */
            ABR_ASYNC_ACTION_RESULT free_objects(const OBJECT_TYPE              type,
                                                 const ABR_HTTP_TRANSFER_PIECE *object_data,
                                                 size_t                         object_count);

            /* Used by the HttpRequest to parse header */
            size_t http_async_header_callback(const char* p_header_data,
                                              size_t data_size,
                                              size_t nitems);

            /* Used by the HttpRequest to store data and notify ABR */
            size_t http_async_write_callback(unsigned char* p_data,
                                             size_t         data_size,
                                             size_t         nitems);

            /* Used by the HttpRequest to notify status changes */
            void http_async_notification_callback(HTTP_API_ASYNC_Event_t event,
                                                  SYSTEM_STATUS          status);

            /* Used by the HttpRequest to notify segment download progress changes
             * ultotal & ulnow are upload parameters will not be used in this context
             */
            size_t http_async_progress_callback(double dltotal,
                                                        double dlnow,
                                                        double ultotal,
                                                        double ulnow);

            void add_reference(const unsigned char * data, size_t range) {
                m_buffer->add_reference(data, range);
            }

            void del_reference(const unsigned char *data, size_t range) {
                m_buffer->del_reference(data, range);
            }

            void release_content(const unsigned char * data, size_t range) {
                m_buffer->release_content(data, range);
            }

            bool is_within_buffer_scope(const unsigned char * const addr) {
                return m_buffer->contains(addr);
            }

            HttpRequest* get_active_request(){return m_active_request;};

            HTTP_MANAGER_JOB_TYPE get_job_type() {return m_job_type;}

            uint32_t get_last_request_segment_position() { return m_current_requested_segment_position; }

            HTTP_MANAGER_STREAM_METADATA get_stream_metadata(void);

            void reset_stream_metadata(void);

            void set_buffer_progress_callback(AVCU_RegisterPlaybackMetadataListener listener);


        private:
            /* Calculate the priority of the request, the higher the number the higher the priority. */
            uint32_t http_manager_calculate_priority();

            void flag_request_in_use(bool in_use);

            HttpRequestScheduler  m_scheduler;
            CircularBuffer       *m_buffer;
            ABR_SESSION           m_abr_session;
            HttpRequest          *m_active_request;
            bool                  m_abr_coupled;
            HTTP_TRANSFER_STATE   m_active_request_state;
            OBJECT_TYPE           m_active_request_object_type;
            HttpHeaderList        m_active_request_headers;
            Utils::Semaphore      m_sem_cancel_request;
            Utils::Lock           m_lock;
            Utils::Condition      m_condition;
            char                 *m_request_memory;
            HTTP_MANAGER_JOB_TYPE m_job_type;
            Arbiter              *m_arbiter;
            AVCU_RegisterPlaybackMetadataListener m_http_manager_plbk_progress_listener;

            uint32_t    m_request_size;

            CacheManager * m_cache_manager; // CacheManager instance pointer for use in DASH download
            bool                  m_content_needs_alignment; // flag for whether content should be aligned to quantum in the circular buffer
            bool                  m_content_alignment_done; // flag for whether content alignment has been done
            bool                  m_buffer_configuration_enabled; //flag to check if the buffer progress callback needs to set or not

            uint32_t    m_current_requested_segment_position; // current segment position in ms, parsed from "referenceID" in DASH download
            SessionInterface *m_session_interface; // Session Interface insance for reporting disk failure notifications
            uint32_t                    m_num_of_header_params; // Number of header parameters to set for each HTTP request
            HTTP_REQUEST_HEADER_INFO   *m_header_info;          // List of headers to set for each HTTP request
            HTTP_API_Slist_t            *m_http_header_list;    // Header List to be set with HTTP Wrapper
            HTTP_MANAGER_STREAM_TYPE    m_stream_type;          // Stream Type
            uint32_t                      m_segment_start_time; // Segment start time
            uint32_t                      m_segment_size;       // Segment Size
            uint32_t m_segment_response_time;                   // Segment Response Time
            uint32_t m_total_segments;                          // Total number of Segments
            uint32_t m_video_segment_size;                      // Video segment size for each http write callback
            HTTP_MANAGER_STREAM_METADATA m_stream_metadata;     // Stream Metadata

            friend class TestHttpManager;
    };
};
#endif

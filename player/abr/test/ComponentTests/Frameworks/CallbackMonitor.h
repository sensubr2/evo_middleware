
#include "UserCallLogger.h"

namespace abr {

class CallbackMonitor {
public:
    typedef enum _CALLBACK_EVENT_TYPE {
        ABR_PERSIST_FULL_MANIFEST,
        ABR_CHECK_URL_PROXIMITY,
        ABR_PERSIST_FULL_SEGMENT,
        ABR_HANDLE_PROXIMITY_CHANGE,
        ABR_START_OF_ASSET_DOWNLOAD,
        ABR_END_OF_ASSET_DOWNLOAD,
        ABR_START_OF_CONTENT,
        ABR_END_OF_CONTENT,
        ABR_START_OF_CHUNK,
        ABR_END_OF_CHUNK,
        ABR_HANDLE_DATA,
        ABR_RENDER_DATA,
        ABR_LOGGER,
        ABR_STATUS_CATCHER,
        ABR_EXPOSE_STATS,
        ABR_STREAMING_READY,
        ABR_DELAY_START,
        ABR_REVIEW_BUFFER_EXPIRING,
        ABR_INITIAL_CONTENT_UNAVAILABLE,
        ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION,
        ABR_FLUSH_COMPLETE_NOTIFICATION,
        ABR_REFRESH_SUBCHANNELS,
        ABR_HANDLE_KEY_URI_CHANGE,
        ABR_PREPROCESS_CHUNK,
        ABR_ASYNC_PREPROCESS_CHUNK,
        ABR_REFRESH_STREAMS,
        ABR_RETRIEVAL_ERROR,
        ABR_HANDLE_PES,
        ABR_HANDLE_DEMUX_TICK,
        ABR_HANDLE_H264_PICTURE,
        ABR_HANDLE_DEMUX_READY,
        ABR_UTC_NOTIFICATION,
        ABR_FLUSH_CHUNK_TOKENS,
        ABR_SEEK_COMPLETE
    } CALLBACK_EVENT_TYPE;

    inline abr::porting::string evtToStr(CALLBACK_EVENT_TYPE v) {
        switch (v) {
        case (ABR_PERSIST_FULL_MANIFEST) : return abr::porting::string("ABR_PERSIST_FULL_MANIFEST"); break;
        case (ABR_CHECK_URL_PROXIMITY) : return abr::porting::string("ABR_CHECK_URL_PROXIMITY"); break;
        case (ABR_PERSIST_FULL_SEGMENT) : return abr::porting::string("ABR_PERSIST_FULL_SEGMENT"); break;
        case (ABR_HANDLE_PROXIMITY_CHANGE) : return abr::porting::string("ABR_HANDLE_PROXIMITY_CHANGE"); break;
        case (ABR_START_OF_ASSET_DOWNLOAD) : return abr::porting::string("ABR_START_OF_ASSET_DOWNLOAD"); break;
        case (ABR_END_OF_ASSET_DOWNLOAD) : return abr::porting::string("ABR_END_OF_ASSET_DOWNLOAD"); break;
        case (ABR_START_OF_CONTENT) : return abr::porting::string("ABR_START_OF_CONTENT"); break;
        case (ABR_END_OF_CONTENT) : return abr::porting::string("ABR_END_OF_CONTENT"); break;
        case (ABR_START_OF_CHUNK) : return abr::porting::string("ABR_START_OF_CHUNK"); break;
        case (ABR_END_OF_CHUNK) : return abr::porting::string("ABR_END_OF_CHUNK"); break;
        case (ABR_HANDLE_DATA) : return abr::porting::string("ABR_HANDLE_DATA"); break;
        case (ABR_RENDER_DATA) : return abr::porting::string("ABR_RENDER_DATA"); break;
        case (ABR_LOGGER) : return abr::porting::string("ABR_LOGGER"); break;
        case (ABR_STATUS_CATCHER) : return abr::porting::string("ABR_STATUS_CATCHER"); break;
        case (ABR_EXPOSE_STATS) : return abr::porting::string("ABR_EXPOSE_STATS"); break;
        case (ABR_STREAMING_READY) : return abr::porting::string("ABR_STREAMING_READY"); break;
        case (ABR_DELAY_START) : return abr::porting::string("ABR_DELAY_START"); break;
        case (ABR_REVIEW_BUFFER_EXPIRING) : return abr::porting::string("ABR_REVIEW_BUFFER_EXPIRING"); break;
        case (ABR_INITIAL_CONTENT_UNAVAILABLE) : return abr::porting::string("ABR_INITIAL_CONTENT_UNAVAILABLE"); break;
        case (ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION) : return abr::porting::string("ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION"); break;
        case (ABR_FLUSH_COMPLETE_NOTIFICATION) : return abr::porting::string("ABR_FLUSH_COMPLETE_NOTIFICATION"); break;
        case (ABR_REFRESH_SUBCHANNELS) : return abr::porting::string("ABR_REFRESH_SUBCHANNELS"); break;
        case (ABR_HANDLE_KEY_URI_CHANGE) : return abr::porting::string("ABR_HANDLE_KEY_URI_CHANGE"); break;
        case (ABR_PREPROCESS_CHUNK) : return abr::porting::string("ABR_PREPROCESS_CHUNK"); break;
        case (ABR_ASYNC_PREPROCESS_CHUNK) : return abr::porting::string("ABR_ASYNC_PREPROCESS_CHUNK"); break;
        case (ABR_REFRESH_STREAMS) : return abr::porting::string("ABR_REFRESH_STREAMS"); break;
        case (ABR_RETRIEVAL_ERROR) : return abr::porting::string("ABR_RETRIEVAL_ERROR"); break;
        case (ABR_HANDLE_PES) : return abr::porting::string("ABR_HANDLE_PES"); break;
        case (ABR_HANDLE_DEMUX_TICK) : return abr::porting::string("ABR_HANDLE_DEMUX_TICK"); break;
        case (ABR_HANDLE_H264_PICTURE) : return abr::porting::string("ABR_HANDLE_H264_PICTURE"); break;
        case (ABR_HANDLE_DEMUX_READY) : return abr::porting::string("ABR_HANDLE_DEMUX_READY"); break;
        case (ABR_UTC_NOTIFICATION) : return abr::porting::string("ABR_UTC_NOTIFICATION"); break;
        case (ABR_FLUSH_CHUNK_TOKENS) : return abr::porting::string("ABR_FLUSH_CHUNK_TOKENS"); break;
        default: return abr::porting::string("(CALLBACK_EVENT_TYPE)") + abr::porting::lexical_cast<abr::porting::string>(v); break;
        }
    }


    CallbackMonitor()
        : m_currentStatus(ABR_STATUS_NOT_A_PROBLEM)
        , m_treatNetworkLossAsError(true)
    {}

    // Method to signal that a callback has occurred
    void signalEvent(const CALLBACK_EVENT_TYPE theEvent) {
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        m_signalledEvents.push_back(theEvent);
        m_conditionCallbackEvent.notify_all();
    }

    // Method to forget about old callbacks
    void clearEvents() {
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        m_signalledEvents.clear();
    }

    /**
     * Helper to check for events that haven't been waited on
     * @param[in] theEvent The event that the caller is interested in.
     * @returns true if this event is waiting in the signalled event queue
     */
    bool eventQueueContains(const CALLBACK_EVENT_TYPE theEvent) {
        bool foundEvent = false;
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        for (porting::vector<CALLBACK_EVENT_TYPE>::iterator it = m_signalledEvents.begin(); it != m_signalledEvents.end(); it++) {
            if (*it == theEvent) {
                foundEvent = true;
                break;
            }
        }
        return foundEvent;
    }

    // Signal that a status update from the library has arrived
    void signalStatus(const enum ABR_STATUS theStatus) {
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        // Latch an error status, if we have seen one.
        if (!statusIsErrorStatus()) {
            m_currentStatus = theStatus;
        }
        m_conditionCallbackEvent.notify_all();
    }

    /** Method to wait for a callback to occur from a particular handler, or for an error 
        condition to fire
        @param[in] waitEvent The event that the caller is going to wait for.
        @param[out] statusIsError A flag indicating that current status means an error.
        @param[in] timeout Duration of allowed timeout in ms, 5000 by default.
        @return true if \cwaitEvent was signalled or if a valid error condition occurred.
        @return false if a timeout fired before either the event was signalled or a 
                      valid error condition occurred.
    */
    bool waitEventOrStatusError(const CALLBACK_EVENT_TYPE waitEvent, bool * statusIsError, unsigned long timeout = 5000) {
        struct predicate : public porting::ConditionPredicate::Predicate {
            CallbackMonitor& self;
            CALLBACK_EVENT_TYPE m_waitEvent;
            predicate(CallbackMonitor& _self, const CALLBACK_EVENT_TYPE waitEvent):self(_self), m_waitEvent(waitEvent) {}
            bool operator ()() {
                bool satisfied = self.statusIsErrorStatus();
                if (!satisfied) {
                    for (porting::vector<CALLBACK_EVENT_TYPE>::iterator it = self.m_signalledEvents.begin(); it != self.m_signalledEvents.end(); it++) {
                        if (*it == m_waitEvent) {
                            satisfied = true;
                            // Get rid of the signalled event if we have seen it
                            self.m_signalledEvents.erase(it);
                            break;
                        }
                    }
                }
                return satisfied;
            }
        };
        predicate p(*this, waitEvent);
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        bool satisfied = m_conditionCallbackEvent.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
        *statusIsError = statusIsErrorStatus();
        LOG_MESSAGE(__FUNCTION__ + ((satisfied) ? " SATISFIED" : " NOT SATISFIED") + 
            " for event " + evtToStr(waitEvent) + 
            " with " + ((statusIsErrorStatus() ? "ERROR STATUS " : "NON-ERROR STATUS ")) + paramToStr<ABR_STATUS>(m_currentStatus));
        return satisfied;
    }

    /** Method to wait for a particular status to be notified.
        Will not exit early in the case of an error status.

        @param[in] waitEvent The event that the caller is going to wait for.
        @return true if \cwaitEvent was signalled or if a valid error condition occurred.
        @return false if a timout fired before either the event was signalled or a 
                      valid error condition occurred.
    */
    bool waitStatus(const ABR_STATUS waitStatus, bool * statusIsError, unsigned long timeout = 5000) {
        struct predicate : public porting::ConditionPredicate::Predicate {
            CallbackMonitor& self;
            ABR_STATUS m_waitStatus;
            predicate(CallbackMonitor& _self, const ABR_STATUS waitStatus):self(_self), m_waitStatus(waitStatus) {}
            bool operator ()() {
                bool satisfied = self.statusIsErrorStatus();
                if (!satisfied) {
                    if (self.m_currentStatus == m_waitStatus) {
                        satisfied = true;
                    }
                }
                return satisfied;
            }
        };
        predicate p(*this, waitStatus);
        porting::mutex::scoped_lock l(m_lockCallbackEvent);
        bool satisfied = m_conditionCallbackEvent.timed_wait(l, porting::milliseconds(timeout), porting::ConditionPredicate(p));
        *statusIsError = statusIsErrorStatus();
        LOG_MESSAGE(__FUNCTION__ + ((satisfied) ? " SATISFIED" : " NOT SATISFIED") + 
            " for status " + paramToStr<ABR_STATUS>(waitStatus) + 
            " with " + ((statusIsErrorStatus() ? "ERROR STATUS " : "NON-ERROR STATUS ")) + paramToStr<ABR_STATUS>(m_currentStatus));
        return satisfied;
    }

    ABR_STATUS getCurrentStatus() {
        return m_currentStatus;
    }

    void setNetworkLossErrorStatus(bool errorStatus) {
        m_treatNetworkLossAsError = errorStatus;
    }

    bool statusIsErrorStatus() {
        bool isError = false;
        switch (m_currentStatus) {
            // The following cases are not classed as error states for the purposes of the test harness
        case ABR_STATUS_NOT_A_PROBLEM :
        case ABR_STATUS_BANDWIDTH_TOO_LOW :
        case ABR_STATUS_BANDWIDTH_OK :
        case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT :
        case ABR_STATUS_BUFFER_IS_EMPTY :
        case ABR_STATUS_BUFFER_HAS_DATA :
        case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE :
        case ABR_STATUS_CONTENT_NOT_DECRYPTED :
        case ABR_STATUS_BANDWIDTH_STARVATION :
        case ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT :
        case ABR_STATUS_DOWNLOAD_COMPLETE :
        case ABR_STATUS_UNSUPPORTED_SEEK_OPERATION :
        case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY :
        case ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA :
        case ABR_STATUS_QUERY_URI_COMPLETE:
        case ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION:
        case ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION:
            break;
            // The following cases are classed as network error states, and may be set to be ignored by some tests
        case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION :
        case ABR_STATUS_POINTER_NOT_FOUND :
        case ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE :
            if (m_treatNetworkLossAsError) {
                isError = true;
            }
            break;
            // The following cases are classed as error states, as they indicate that an expected callback will
            // not occur.
        case ABR_STATUS_MALFORMED_URI :
        case ABR_STATUS_POINTER_FILE_CORRUPT :
        case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST :
        case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
        case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT :
        case ABR_STATUS_OBJECT_NOT_AVAILABLE :
        case ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED :
        case ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED :
        case ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED :
        case ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED :
        case ABR_STATUS_EVENT_EXPIRED :
            isError = true;
        }
        return isError;
   }

private:
    // Lock to protext the callback event conditional
    porting::mutex m_lockCallbackEvent;
    // Conditional to signal that an event has occurred
    porting::condition m_conditionCallbackEvent;
    // The currenlty maintained status, which will latch an error status if seen.
    ABR_STATUS m_currentStatus;
    // Flag to indicate whether network loss should be seen as an error or not.
    bool m_treatNetworkLossAsError;
    // Vector of events that have been signalled.
    porting::vector<CALLBACK_EVENT_TYPE> m_signalledEvents;
};



} // namespace abr


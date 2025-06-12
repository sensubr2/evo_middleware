#include "ContentRetrievalProxies.h"

#include <fstream>
#include <cstdio>
#include <cmath>

#if _MSC_VER
# define snprintf _snprintf
#endif

namespace abr {

ProxyTimer::ProxyTimer() {}

void ProxyTimer::start() {
    porting::mutex::scoped_lock lock(m_lockTimer);
    if (!m_started) {
        LOG_MESSAGE("Starting live proxy timer");
        m_started = true;
        m_mark = porting::getMillisecondCounter();
    }
}

void ProxyTimer::simulateDelay(DurationMs delay) {
    porting::mutex::scoped_lock lock(m_lockTimer);
    m_offset = delay;
}

void ProxyTimer::reset() {
    porting::mutex::scoped_lock lock(m_lockTimer);
    m_started = false;
}

DurationMs ProxyTimer::elapsedMilli() const {
    porting::mutex::scoped_lock lock(m_lockTimer);
    DurationMs elapsedTime = m_offset;
    if (m_started) {
        elapsedTime = m_offset + porting::getMillisecondCounter() - m_mark;
    }
    return elapsedTime;
}

float ProxyTimer::elapsedSec() const {
    return elapsedMilli() / 1000.0f;
}

DurationMs ProxyTimer::realElapsedMilli() const {
    porting::mutex::scoped_lock lock(m_lockTimer);
    DurationMs elapsedTime = 0;
    if (m_started) {
        elapsedTime = porting::getMillisecondCounter() - m_mark;
    }
    return elapsedTime;
}

float ProxyTimer::realElapsedSec() const {
    return realElapsedMilli() / 1000.0f;
}


networkLossStorage* networkLossStorage::nls = 0;

networkLossStorage* networkLossStorage::instance() {
    if (!nls) {
        nls = new networkLossStorage();
    }
    return nls;
}

networkLossStorage::~networkLossStorage() {
    if (nls) {
        delete nls;
    }
}

bool networkLossStorage::isNetworkAvailable() const {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    return m_isNetworkAvailable;
}

void networkLossStorage::setNetworkState(bool available) {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    if (m_isNetworkAvailable != available) { // state has changed
        if (available) {
            LOG_MESSAGE("Set network state to NETWORK_AVAILABLE");
        }
        else {
            LOG_MESSAGE("Set network state to ABR_DOWNLOAD_NETWORK_UNAVAILABLE");
        }
    }
    m_isNetworkAvailable = available;

    if (!m_isNetworkAvailable && !m_networkLossSeen) {
        m_networkLossSeen = true;
    }

    if (m_isNetworkAvailable) {
        m_conditionNetworkAvailable.notify_one();
    }
    else {
        m_conditionNetworkUnavailable.notify_one();
    }
}

void networkLossStorage::resetNetworkLossSeen() {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    m_networkLossSeen = false;
}

bool networkLossStorage::wasNetworkLossSeen() const {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    return m_networkLossSeen;
}

bool networkLossStorage::waitForUnavailable(DurationMs timeout) {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    m_conditionNetworkUnavailable.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_false(m_isNetworkAvailable));
    return m_isNetworkAvailable;
}

bool networkLossStorage::waitForAvailable(DurationMs timeout) {
    porting::mutex::scoped_lock lock(m_lockNetworkStatus);
    m_conditionNetworkAvailable.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(m_isNetworkAvailable));
    return m_isNetworkAvailable;
}

bool WaitForNetworkUnavailable(int timeoutSec) {
    bool networkAvailable = networkLossStorage::instance()->isNetworkAvailable();
    if (networkAvailable) {
        // network is available, wait for change to unavailable
        LOG_MESSAGE("waiting for ABR_DOWNLOAD_NETWORK_UNAVAILABLE: max time to wait: " + porting::lexical_cast<porting::string>(timeoutSec * 1000) + "ms");
        networkAvailable = networkLossStorage::instance()->waitForUnavailable(timeoutSec * 1000);
    }
    if (!networkAvailable) {
        LOG_MESSAGE("got ABR_DOWNLOAD_NETWORK_UNAVAILABLE");
    }
    else {
        LOG_MESSAGE("didn't get ABR_DOWNLOAD_NETWORK_UNAVAILABLE");
    }
    return !networkAvailable;
}

bool WaitForNetworkAvailable(int timeoutSec) {
    bool networkAvailable = networkLossStorage::instance()->isNetworkAvailable();
    if (!networkAvailable) {
        // network is unavailable, wait for change to available
        LOG_MESSAGE("waiting for NETWORK_AVAILABLE: max time to wait: " + porting::lexical_cast<porting::string>(timeoutSec * 1000) + "ms");
        networkAvailable = networkLossStorage::instance()->waitForAvailable(timeoutSec * 1000);
    }

    if (networkAvailable) {
        LOG_MESSAGE("got NETWORK_AVAILABLE");
    }
    else {
        LOG_MESSAGE("didn't get NETWORK_AVAILABLE");
    }
    return networkAvailable;
}

/**
* find the end point for the current line such that the string (start, end) can be used for parsing
* last line in buffer is not required to end with a '\n' character
* call in loop with new start point = old end point + 1 until NULL is returned to find all lines in buffer
* @param[in] start buffer start point and start of the current line
* @param[in] maximum end-of-buffer iterator point, no line shall extend beyond this point
* @returns NULL if there is no line data or the end point of the current line
*/
char* M3U8Parser_findLineEnd(char* start, char* maximum) {
    char *result = maximum;
    char *temp = start;
    if (start >= maximum) {
        result = NULL;
    }
    else {
        while (temp < maximum) {
            if (*temp == '\n') {
                result = temp;
                break;
            }
            ++temp;
        }
    }
    return result;
}


void DownloadRecorderCommon::recordSuccess(const porting::string& url) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_recordedDownloads.push_back(porting::make_pair(url, DOWNLOADED));
}

void DownloadRecorderCommon::recordFailure(const porting::string& url) {
    porting::mutex::scoped_lock lock(m_mutex);
    m_recordedDownloads.push_back(porting::make_pair(url, NOT_DOWNLOADED));
}

int DownloadRecorderCommon::getDownloadCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url) {
            count++;
        }
    }
    return count;
}
int DownloadRecorderCommon::getSuccessCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url && detail->second == DOWNLOADED) {
            count++;
        }
    }
    return count;
}
int DownloadRecorderCommon::getFailureCount(const porting::string& url) const {
    int count = 0;
    porting::mutex::scoped_lock lock(m_mutex);
    DetailsVector::const_iterator detail;
    for (detail = m_recordedDownloads.begin(); detail != m_recordedDownloads.end(); ++detail) {
        if (detail->first == url && detail->second == NOT_DOWNLOADED) {
            count++;
        }
    }
    return count;
}

const DetailsVector& DownloadRecorderCommon::getDetailsVector() const {
    return m_recordedDownloads;
}


// -----------------------------DownloadResponseHeaderProxy-----------------------------

int DownloadResponseHeaderProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue,
    ABR_HEADER_PARSE_STATUS previousStatus) {
    int retVal = previousStatus;
    for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        retVal = static_cast< DownloadResponseHeaderProxy *>(i->get())->execute(downloadHandle, responseHeader, responseValue, previousStatus);
        previousStatus = (ABR_HEADER_PARSE_STATUS)retVal;
    }
    return retVal;
}

DownloadResponseHeaderProxy::~DownloadResponseHeaderProxy() {}

// -----------------------------ResponseHeaderProxy-----------------------------

ResponseHeaderProxy::ResponseHeaderProxy(UrlRedirectionHeaderInterface &redirection, bool ivOverride, bool disc) :
    m_redirection(redirection),
    m_triggerIvOverride(ivOverride),
    m_newIv("0x0123456789ABCDEF"),
    m_triggerDiscontinuity(disc),
    m_discFlag("1") {}

int ResponseHeaderProxy::execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue, ABR_HEADER_PARSE_STATUS previousStatus)
{
    int returnVal = previousStatus;
    if (strcmp("Location", responseHeader) == 0) {
        const char* newLocation = m_redirection.getLocationHeader(downloadHandle);
        if (newLocation != NULL) {
            if (responseValue != NULL) {
                *responseValue = newLocation;
            }
            returnVal = ABR_HEADER_PRESENT;
        }
        else {
            returnVal = ABR_HEADER_MISSING;
        }
    }
    else if (m_triggerIvOverride && (strcmp("X-VGConnect-IV", responseHeader) == 0)) {
        if (m_counter == 1) {
            // give a dummy new IV
            if (responseValue != NULL) {
                *responseValue = m_newIv.c_str();
                returnVal = ABR_HEADER_PRESENT;
            }
            else {
                returnVal = ABR_HEADER_MISSING;
            }
        }
        else {
            returnVal = ABR_HEADER_MISSING;
        }
        ++m_counter;
    }
    else if (m_triggerDiscontinuity && (strcmp("X-HN-Discontinuity", responseHeader) == 0)) {
        if (m_counter == 1) {
            if (responseValue != NULL) {
                *responseValue = m_discFlag.c_str();
                returnVal = ABR_HEADER_PRESENT;
            }
            else {
                returnVal = ABR_HEADER_MISSING;
            }
        }
        else {
            returnVal = ABR_HEADER_MISSING;
        }
        ++m_counter;
    }
    return returnVal;
}

ResponseHeaderProxy::~ResponseHeaderProxy() {}

// -----------------------------ComponentTestsGetResponseHeader-----------------------------

int ComponentTestsGetResponseHeader::execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue, ABR_HEADER_PARSE_STATUS previousStatus) {
    return DoAbrAsyncGetResponseHeader(downloadHandle, responseHeader, responseValue);
}

ComponentTestsGetResponseHeader::~ComponentTestsGetResponseHeader() {}


// -----------------------------AsyncRequestDetails-----------------------------
AsyncRequestDetails::AsyncRequestDetails(MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail)
    : m_url(requestDetail->objectUrl)
    , m_startPosition(requestDetail->startPosition)
    , m_requestSize(requestDetail->requestSize)
    , m_contentEncoding(requestDetail->contentEncoding)
    , m_type(type)
    , m_memoryPool(memoryPoolType)
{
}

const porting::string& AsyncRequestDetails::getUrl() const {
    return m_url;
}

abr_uint64_t AsyncRequestDetails::getStartPosition() const {
    return m_startPosition;
}

abr_uint64_t AsyncRequestDetails::getRequestSize() const {
    return m_requestSize;
}

HttpCompressionRequirement AsyncRequestDetails::getContentEncoding() const {
    return m_contentEncoding;
}

OBJECT_TYPE AsyncRequestDetails::getObjectType() const {
    return m_type;
}

MemoryPoolType AsyncRequestDetails::getMemoryPoolType() const {
    return m_memoryPool;
}

// -----------------------------ChainedAsyncRequest-----------------------------

bool ChainedAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    return (m_nextInChain) ? m_nextInChain->responseReceived(request, arrivedTime, handle, statusCode) : true;
}

void ChainedAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (m_nextInChain) {
        m_nextInChain->dataReceived(request, arrivedTime, handle, objectData, status);
    }
}

void ChainedAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (m_nextInChain) {
        m_nextInChain->transferComplete(request, arrivedTime, handle, reason);
    }
}

// -----------------------------OriginalAsyncRequest-----------------------------

OriginalAsyncRequest::OriginalAsyncRequest(ITransferHandler *handler)
    : m_originalHandler(handler)
{
}

ChainedAsyncRequest::Ptr OriginalAsyncRequest::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<OriginalAsyncRequest> newRequest(new OriginalAsyncRequest(m_originalHandler));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool OriginalAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (m_originalHandler->responseReceived(handle, statusCode, arrivedTime) > 0) {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
    else {
        return false;
    }
}
void OriginalAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    m_originalHandler->dataReceived(handle, objectData, status, arrivedTime);
    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}
void OriginalAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    m_originalHandler->transferComplete(handle, reason, arrivedTime);
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

// -----------------------------InterceptingAsyncRequest-----------------------------

InterceptingAsyncRequest::InterceptingAsyncRequest(MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail)
    : AsyncRequestDetails(memoryPoolType, type, requestDetail)
    , m_originalRequest(reinterpret_cast<abr::ITransferHandler*>(requestDetail->context))
{
}

void InterceptingAsyncRequest::assignRequestChain(ChainedAsyncRequest::PtrList& before, ChainedAsyncRequest::PtrList& after) {
    // generate a linked list of actions to perform with data received
    // the original request comes from the ABR Client and goes in the middle of the list
    ChainedAsyncRequest::Ptr current;
    ChainedAsyncRequest::Ptr next;
    for (ChainedAsyncRequest::PtrList::reverse_iterator it = after.rbegin(); it != after.rend(); ++it) {
        current = (*it)->cloneForNewRequest(next);
        next = current;
    }

    current = m_originalRequest.cloneForNewRequest(next);
    next = current;

    for (ChainedAsyncRequest::PtrList::reverse_iterator it = before.rbegin(); it != before.rend(); ++it) {
        current = (*it)->cloneForNewRequest(next);
        next = current;
    }
    m_requestChain = current;
}

InterceptingAsyncRequest::~InterceptingAsyncRequest() {}

DOWNLOAD_REQUEST_DETAIL InterceptingAsyncRequest::makeDetail() {
    DOWNLOAD_REQUEST_DETAIL newDetail;
    newDetail.context = this;
    newDetail.objectUrl = getUrl().c_str();
    newDetail.startPosition = getStartPosition();
    newDetail.requestSize = getRequestSize();
    newDetail.contentEncoding = getContentEncoding();
    return newDetail;
}

size_t InterceptingAsyncRequest::responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime) {
    return m_requestChain->responseReceived(this, arrivedTime, handle, statusCode) ? 1 : 0;
}

void InterceptingAsyncRequest::dataReceived(ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status, const AbsoluteTimeValue arrivedTime) {
    m_requestChain->dataReceived(this, arrivedTime, handle, objectData, status);
}

void InterceptingAsyncRequest::transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
    m_requestChain->transferComplete(this, arrivedTime, handle, reason);
    // self-destruct
    delete this;
}

// -----------------------------ChainedAsyncDownloadRecorder-----------------------------

ChainedAsyncDownloadRecorder::ChainedAsyncDownloadRecorder(porting::shared_ptr<DownloadRecorderCommon> recorder) : m_recorder(recorder), m_statusCode(0)
{
}

ChainedAsyncRequest::Ptr ChainedAsyncDownloadRecorder::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<ChainedAsyncDownloadRecorder> newRequest(new ChainedAsyncDownloadRecorder(m_recorder));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool ChainedAsyncDownloadRecorder::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    m_statusCode = statusCode;
    return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
}

void ChainedAsyncDownloadRecorder::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (reason == ABR_ASYNC_RESULT_COMPLETE && m_statusCode >= 200 && m_statusCode < 300) {
        m_recorder->recordSuccess(request->getUrl());
    }
    else {
        m_recorder->recordFailure(request->getUrl());
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

// -----------------------------AsyncIssueHttpRequestProxy-----------------------------

void AsyncIssueHttpRequestProxy::linkPoolToHandle(const MemoryPoolType memoryPoolType, ABR_HTTP_HANDLE handle) {
    m_handleType[handle] = memoryPoolType;
}
void AsyncIssueHttpRequestProxy::unlinkHandle(ABR_HTTP_HANDLE handle) {
    m_handleType.erase(m_handleType.find(handle));
}

ABR_ASYNC_ACTION_RESULT AsyncIssueHttpRequestProxy::startRequest(ABR_HTTP_HANDLE handle, MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail) {
    return ABR_ASYNC_ACTION_INVALID_HANDLE;
}

ABR_ASYNC_ACTION_RESULT AsyncIssueHttpRequestProxy::execute(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail) {
    ABR_ASYNC_ACTION_RESULT retVal = ABR_ASYNC_ACTION_INVALID_HANDLE;
    for (CallbackProxyContainer::iterator i = m_proxies.begin(); i != m_proxies.end(); ++i) {
        retVal = static_cast< AsyncIssueHttpRequestProxy *>(i->get())->startRequest(handle, m_handleType[handle], type, requestDetail);
    }
    return retVal;
}

AsyncIssueHttpRequestProxy::~AsyncIssueHttpRequestProxy() {}

// -----------------------------ComponentTestsAsyncIssueHttpRequest-----------------------------


ABR_ASYNC_ACTION_RESULT ComponentTestsAsyncIssueHttpRequest::startRequest(ABR_HTTP_HANDLE handle, MemoryPoolType memoryPoolType, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail) {

    InterceptingAsyncRequest *interceptRequest = new InterceptingAsyncRequest(memoryPoolType, type, requestDetail);
    interceptRequest->assignRequestChain(m_beforeOriginalChain, m_afterOriginalChain);
    DOWNLOAD_REQUEST_DETAIL interceptDetail = interceptRequest->makeDetail();

    ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_INVALID_HANDLE;
    if (memcmp(requestDetail->objectUrl, "http", 4) == 0) {
        result = DoAbrAsyncIssueHttpRequest(handle, type, &interceptDetail);
    }
    else if (memcmp(requestDetail->objectUrl, "file://", 7) == 0) {
        result = DoAbrAsyncIssueLocalHttpRequest(handle, type, &interceptDetail);
    }
    else {
        result = DoAbrAsyncIssueLocalHttpRequest(handle, type, &interceptDetail);
    }

    if (result != ABR_ASYNC_ACTION_PENDING) {
        delete interceptRequest;
    }
    return result;
}

ABR_ASYNC_ACTION_RESULT ComponentTestsAsyncIssueHttpRequest::execute(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetail) {
    return ABR_ASYNC_ACTION_INVALID_HANDLE;
}

void ComponentTestsAsyncIssueHttpRequest::addDownloadRecorder(porting::shared_ptr<DownloadRecorderCommon> recorder) {
    porting::shared_ptr<ChainedAsyncDownloadRecorder> recordRequest(new ChainedAsyncDownloadRecorder(recorder));
    appendChainedAsyncRequestAfterAbr(recordRequest);
}

void ComponentTestsAsyncIssueHttpRequest::appendChainedAsyncRequestBeforeAbr(ChainedAsyncRequest::Ptr request) {
    m_beforeOriginalChain.push_back(request);
}

void ComponentTestsAsyncIssueHttpRequest::appendChainedAsyncRequestAfterAbr(ChainedAsyncRequest::Ptr request) {
    m_afterOriginalChain.push_back(request);
}

ComponentTestsAsyncIssueHttpRequest::~ComponentTestsAsyncIssueHttpRequest() {}

// -----------------------------LivePlaylistAsyncRequest-----------------------------

LivePlaylistAsyncRequest::LivePlaylistAsyncRequest(ProxyTimer &timer,
    int numSegments,
    int segmentsBeforeSequenceJump,
    int sequenceJumpAmount,
    Primitive<int> *internalDiscontinuityCounter,
    bool *internalDiscontinuityCounterReset,
    bool simulatePlaylistAdvance,
    int simulatePlaylistAdvanceAmount,
    int simulatePlaylistAdvanceDelay,
    unsigned int *currentLiveSegmentId)
    : m_timer(timer)
    , m_numberOfSegments(numSegments)
    , m_segmentsBeforeSequenceJump(segmentsBeforeSequenceJump)
    , m_sequenceJumpAmount(sequenceJumpAmount)
    , m_internalDiscontinuityCounter(internalDiscontinuityCounter)
    , m_internalDiscontinuityCounterReset(internalDiscontinuityCounterReset)
    , m_simulatePlaylistAdvance(simulatePlaylistAdvance)
    , m_simulatePlaylistAdvanceAmount(simulatePlaylistAdvanceAmount)
    , m_simulatePlaylistAdvanceDelay(simulatePlaylistAdvanceDelay)
    , m_currentLiveSegmentId(currentLiveSegmentId)
{}

ChainedAsyncRequest::Ptr LivePlaylistAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<LivePlaylistAsyncRequest> newRequest(new LivePlaylistAsyncRequest(m_timer, m_numberOfSegments, m_segmentsBeforeSequenceJump, m_sequenceJumpAmount, m_internalDiscontinuityCounter, m_internalDiscontinuityCounterReset, m_simulatePlaylistAdvance, m_simulatePlaylistAdvanceAmount, m_simulatePlaylistAdvanceDelay, m_currentLiveSegmentId));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

void LivePlaylistAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (request->getObjectType() == INTERMEDIATE_BUFFER) {
        if (objectData != NULL) {
            if (!m_dataReceived) {
                m_initialArrivalTime = arrivedTime;
            }
            m_dataReceived = true;
            m_playlist.insert(m_playlist.end(), reinterpret_cast<char*>(objectData->data), reinterpret_cast<char*>(objectData->data + objectData->dataByteCount));
        }
        // doesn't tell original requester about received data
    }
    else {
        // segment data, can't modify
        ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
    }
}
void LivePlaylistAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (m_dataReceived && (reason == ABR_ASYNC_RESULT_COMPLETE)) {
        // generate new playlist and deliver it
        ABR_HTTP_TRANSFER_PIECE piece;
        porting::string newPlaylist = convertPlaylist();
        piece.data = reinterpret_cast<unsigned char*>(&newPlaylist[0]);
        piece.dataByteCount = newPlaylist.size();
        ChainedAsyncRequest::dataReceived(request, m_initialArrivalTime, handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING);
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

porting::string LivePlaylistAsyncRequest::convertPlaylist()
{
    porting::string resultDocument;

    int targetDuration = 0;
    int version = 0;
    float total_duration = 0;
    porting::vector<segment> segments;

    char *objectDataStart = &m_playlist[0];
    char *objectDataEnd = objectDataStart + m_playlist.size();

    char *lineStart = objectDataStart;
    char *lineEnd = M3U8Parser_findLineEnd(lineStart, objectDataEnd);
    int total_segments = 0;
    bool isUrl = false;
    porting::string firstKey;
    while (lineEnd != NULL) {
        if (strncmp(lineStart, "#EXTINF", strlen("#EXTINF")) == 0) {
            isUrl = true;
            float duration = 0;
            porting::string temp(lineStart, lineEnd);
            std::sscanf(temp.c_str(), "#EXTINF:%f,", &duration);
            total_duration += duration;
            segments.push_back(segment());
            segments[total_segments].segment_duration = duration;
            segments[total_segments].accumulated_duration = total_duration;
        }
        else {
            if (isUrl) {
                isUrl = false;
                segments[total_segments].segment_uri.assign(lineStart, lineEnd);
                ++total_segments;
            }
            else if (strncmp(lineStart, "#EXT-X-TARGETDURATION", strlen("#EXT-X-TARGETDURATION")) == 0) {
                std::sscanf(lineStart, "#EXT-X-TARGETDURATION:%d", &targetDuration);
            }
            else if (strncmp(lineStart, "#EXT-X-VERSION", strlen("#EXT-X-VERSION")) == 0) {
                std::sscanf(lineStart, "#EXT-X-VERSION:%d", &version);
            }
            else if (strncmp(lineStart, "#EXT-X-KEY", strlen("#EXT-X-KEY")) == 0) {
                if (firstKey.empty()) {
                    firstKey.assign(lineStart, lineEnd);
                }
            }
        }
        lineStart = lineEnd + 1;
        lineEnd = M3U8Parser_findLineEnd(lineStart, objectDataEnd);
    }

    if (total_segments > 0) {
        float currentTime = m_timer.elapsedSec();
        float restrictedTime = std::fmod(currentTime, total_duration);
        int overall_sequence = (int)(currentTime / total_duration) * total_segments;

        int firstSegment = -1;
        for (int i = 0; i < total_segments; ++i) {
            if (restrictedTime < segments[i].accumulated_duration) {
                firstSegment = i;
                break;
            }
        }

        resultDocument += porting::string("#EXTM3U\n");
        resultDocument += porting::string("#EXT-X-TARGETDURATION:") + porting::lexical_cast<porting::string>(targetDuration) + porting::string("\n");
        if (version > 0) {
            resultDocument += porting::string("#EXT-X-VERSION:") + porting::lexical_cast<porting::string>(version) + porting::string("\n");
        }
        abr::UtcTimeInstant referenceTimestamp;
        abr::UtcTimeInstant timestamp;
        if (generateProgramDateTag(referenceTimestamp)) {
            if (!referenceTimestamp.isValid()) {
                //Derived didn't specify so initialise to value provided in the constructor.
                referenceTimestamp = porting::uint64_t(0);
            }
            timestamp = m_timer.elapsedMilli();
            timestamp += referenceTimestamp;
            resultDocument += porting::string("#EXT-X-PROGRAM-DATE-TIME:") + timestamp.toString() + "\n";
        }
        int segId = m_startSegmentId = firstSegment;
        int sequenceJumpAmount = 0;
        if (m_segmentsBeforeSequenceJump != 0 && firstSegment >= m_segmentsBeforeSequenceJump) {
            if (m_internalDiscontinuityCounterReset != NULL &&
                m_internalDiscontinuityCounter != NULL &&
                !(*m_internalDiscontinuityCounterReset)) { // Let's reset the counter, so we only track discontinuities after sequence jump.
                *m_internalDiscontinuityCounter = 0;
                *m_internalDiscontinuityCounterReset = true;
            }
            sequenceJumpAmount = m_sequenceJumpAmount;
        }
        else if (m_simulatePlaylistAdvance && firstSegment > m_simulatePlaylistAdvanceDelay) {
            sequenceJumpAmount += m_simulatePlaylistAdvanceAmount;
            segId += m_simulatePlaylistAdvanceAmount;
        }

        resultDocument += porting::string("#EXT-X-MEDIA-SEQUENCE:") + porting::lexical_cast<porting::string>(overall_sequence + firstSegment + sequenceJumpAmount) + porting::string("\n");
        if (!firstKey.empty()) {
            resultDocument += firstKey + porting::string("\n");
        }
        int segmentsRemaining = m_numberOfSegments;


        LOG_MESSAGE("M3u8 media sequence " + porting::lexical_cast<porting::string>(overall_sequence + firstSegment) + " to " + porting::lexical_cast<porting::string>(overall_sequence + firstSegment + segmentsRemaining - 1));
        LOG_MESSAGE("M3u8 segments " + porting::lexical_cast<porting::string>(firstSegment) + " to " + porting::lexical_cast<porting::string>((firstSegment + segmentsRemaining - 1) % total_segments));
        DurationMs durationIn = 0;
        while (segmentsRemaining > 0) {

            if (timeForGap(segId - m_startSegmentId)) {
                // add another dateTag, with the time moved on m_gapSizeMs
                resultDocument += porting::string("#EXT-X-DISCONTINUITY\n");
                abr::UtcTimeInstant newTimestamp = timestamp + (durationIn * MILLISECONDS_IN_SECOND) + gapSize();
                resultDocument += porting::string("#EXT-X-PROGRAM-DATE-TIME:") + newTimestamp.toString() + "\n";
            }

            char durationBuf[25];
            if (version > 2) {
                snprintf(durationBuf, 25, "%.2f", segments[segId].segment_duration);
            }
            else {
                snprintf(durationBuf, 25, "%d", static_cast<int>(segments[segId].segment_duration));
            }
            durationIn += segments[segId].segment_duration;
            resultDocument += porting::string("#EXTINF:") + porting::string(durationBuf) + porting::string(",seq ") + porting::lexical_cast<porting::string>(overall_sequence + segId) + porting::string("\n");
            resultDocument += segments[segId].segment_uri + porting::string("\n");
            if (++segId >= total_segments) {
                resultDocument += porting::string("#EXT-X-DISCONTINUITY\n");
                segId = 0;
                overall_sequence += total_segments;
            }
            --segmentsRemaining;
        }
        if (m_currentLiveSegmentId != NULL) {
            *m_currentLiveSegmentId = segId - 3;
        }

        // trailing key tag - eg ABRE
        if (!firstKey.empty()) {
            resultDocument += firstKey + porting::string("\n");
        }

        LOG_MESSAGE(" ----------- Generated M3U8:\n" + resultDocument);
    }
    else {
        m_timer.start();

        resultDocument.assign(m_playlist.begin(), m_playlist.end());
    }
    return resultDocument;
}

bool LivePlaylistAsyncRequest::timeForGap(int segCount) {
    return false;
};

DurationMs LivePlaylistAsyncRequest::gapSize() {
    return 0;
};

bool LivePlaylistAsyncRequest::generateProgramDateTag(abr::UtcTimeInstant &timestamp) const { return false; }

// -----------------------------LivePlaylistUtcAsyncRequest-----------------------------

LivePlaylistUtcAsyncRequest::LivePlaylistUtcAsyncRequest(ProxyTimer& timer, int numSegments, UtcTimeInstant timestamp)
    : LivePlaylistAsyncRequest(timer, numSegments)
    , m_timestamp(timestamp)
{}

bool LivePlaylistUtcAsyncRequest::generateProgramDateTag(abr::UtcTimeInstant &timestamp) const {
    bool result(false);
    if (m_timestamp.isValid()) {
        timestamp = m_timestamp;
        result = true;
    }
    return result;
}

ChainedAsyncRequest::Ptr LivePlaylistUtcAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<LivePlaylistUtcAsyncRequest> newRequest(new LivePlaylistUtcAsyncRequest(m_timer, m_numberOfSegments, m_timestamp));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

// -----------------------------LivePlaylistUtcWithGapAsyncRequest-----------------------------

LivePlaylistUtcWithGapAsyncRequest::LivePlaylistUtcWithGapAsyncRequest(ProxyTimer& timer, int numSegments, UtcTimeInstant timestamp, DurationMs gapSizeMs, int gapOffset)
    : LivePlaylistUtcAsyncRequest(timer, numSegments, timestamp)
    , m_gapSizeMs(gapSizeMs)
    , m_positionForGap(gapOffset)
{
}

ChainedAsyncRequest::Ptr LivePlaylistUtcWithGapAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<LivePlaylistUtcWithGapAsyncRequest> newRequest(new LivePlaylistUtcWithGapAsyncRequest(m_timer, m_numberOfSegments, m_timestamp, m_gapSizeMs, m_positionForGap));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool LivePlaylistUtcWithGapAsyncRequest::timeForGap(int segCount) {
    return segCount == m_positionForGap;
}

DurationMs LivePlaylistUtcWithGapAsyncRequest::gapSize() {
    return m_gapSizeMs;
}

// -----------------------------EventPlaylistAsyncRequest-----------------------------

EventPlaylistAsyncRequest::EventPlaylistAsyncRequest(ProxyTimer &timer, DurationMs startingDuration)
    : m_timer(timer)
    , m_startingDuration(startingDuration)
{}

ChainedAsyncRequest::Ptr EventPlaylistAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<EventPlaylistAsyncRequest> newRequest(new EventPlaylistAsyncRequest(m_timer, m_startingDuration));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

void EventPlaylistAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (request->getObjectType() == INTERMEDIATE_BUFFER) {
        if (objectData != NULL) {
            if (!m_dataReceived) {
                m_initialArrivalTime = arrivedTime;
            }
            m_dataReceived = true;
            m_playlist.insert(m_playlist.end(), reinterpret_cast<char*>(objectData->data), reinterpret_cast<char*>(objectData->data + objectData->dataByteCount));
        }
        // doesn't tell original requester about received data
    }
    else {
        // segment data, can't modify
        ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
    }
}
void EventPlaylistAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (m_dataReceived && (reason == ABR_ASYNC_RESULT_COMPLETE)) {
        // generate new playlist and deliver it
        ABR_HTTP_TRANSFER_PIECE piece;
        porting::string newPlaylist = convertPlaylist();
        piece.data = reinterpret_cast<unsigned char*>(&newPlaylist[0]);
        piece.dataByteCount = newPlaylist.size();
        ChainedAsyncRequest::dataReceived(request, m_initialArrivalTime, handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING);
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

bool EventPlaylistAsyncRequest::generateProgramDateTag(abr::UtcTimeInstant &timestamp) const { return false; }

porting::string EventPlaylistAsyncRequest::convertPlaylist()
{
    porting::string resultDocument;

    int targetDuration = 0;
    int version = 0;
    float total_duration = 0;
    porting::vector<segment> segments;

    char *objectDataStart = &m_playlist[0];
    char *objectDataEnd = objectDataStart + m_playlist.size();

    char *lineStart = objectDataStart;
    char *lineEnd = M3U8Parser_findLineEnd(lineStart, objectDataEnd);
    int total_segments = 0;
    bool isUrl = false;
    porting::string firstKey;
    while (lineEnd != NULL) {
        if (strncmp(lineStart, "#EXTINF", strlen("#EXTINF")) == 0) {
            isUrl = true;
            float duration = 0;
            porting::string temp(lineStart, lineEnd);
            std::sscanf(temp.c_str(), "#EXTINF:%f,", &duration);
            total_duration += duration;
            segments.push_back(segment());
            segments[total_segments].segment_duration = duration;
            segments[total_segments].accumulated_duration = total_duration;
        }
        else {
            if (isUrl) {
                isUrl = false;
                segments[total_segments].segment_uri.assign(lineStart, lineEnd);
                ++total_segments;
            }
            else if (strncmp(lineStart, "#EXT-X-TARGETDURATION", strlen("#EXT-X-TARGETDURATION")) == 0) {
                std::sscanf(lineStart, "#EXT-X-TARGETDURATION:%d", &targetDuration);
            }
            else if (strncmp(lineStart, "#EXT-X-VERSION", strlen("#EXT-X-VERSION")) == 0) {
                std::sscanf(lineStart, "#EXT-X-VERSION:%d", &version);
            }
            else if (strncmp(lineStart, "#EXT-X-KEY", strlen("#EXT-X-KEY")) == 0) {
                if (firstKey.empty()) {
                    firstKey.assign(lineStart, lineEnd);
                }
            }
        }
        lineStart = lineEnd + 1;
        lineEnd = M3U8Parser_findLineEnd(lineStart, objectDataEnd);
    }

    if (total_segments > 0) {
        resultDocument += porting::string("#EXTM3U\n");
        resultDocument += porting::string("#EXT-X-TARGETDURATION:") + porting::lexical_cast<porting::string>(targetDuration) + porting::string("\n");
        if (version > 0) {
            resultDocument += porting::string("#EXT-X-VERSION:") + porting::lexical_cast<porting::string>(version) + porting::string("\n");
        }
        abr::UtcTimeInstant referenceTimestamp;
        if (generateProgramDateTag(referenceTimestamp)) {
            if (!referenceTimestamp.isValid()) {
                //Derived didn't specify so initialise to value provided in the constructor.
                referenceTimestamp = porting::uint64_t(0);
            }
            abr::UtcTimeInstant timestamp = m_timer.elapsedMilli();
            timestamp += referenceTimestamp;
            resultDocument += porting::string("#EXT-X-PROGRAM-DATE-TIME:") + timestamp.toString() + "\n";
        }
        resultDocument += porting::string("#EXT-X-MEDIA-SEQUENCE:0\n");
        resultDocument += porting::string("#EXT-X-PLAYLIST-TYPE:EVENT\n");
        if (!firstKey.empty()) {
            resultDocument += firstKey + porting::string("\n");
        }

        const DurationMs timeInPlaylist = m_startingDuration + m_timer.elapsedMilli();
        DurationMs timeAccumulated = 0;
        size_t segId = 0;
        while (timeAccumulated < timeInPlaylist && segId < segments.size()) {
            char durationBuf[25];
            if (version > 2) {
                snprintf(durationBuf, 25, "%.2f", segments[segId].segment_duration);
            }
            else {
                snprintf(durationBuf, 25, "%d", static_cast<int>(segments[segId].segment_duration));
            }
            resultDocument += porting::string("#EXTINF:") + porting::string(durationBuf) + porting::string(",seq ") + porting::lexical_cast<porting::string>(segId) + porting::string("\n");
            resultDocument += segments[segId].segment_uri + porting::string("\n");
            timeAccumulated += static_cast<DurationMs>(1000 * segments[segId].segment_duration);
            ++segId;
        }

        // trailing key tag - eg ABRE
        if (!firstKey.empty()) {
            resultDocument += firstKey + porting::string("\n");
        }

        if (segId == segments.size()) {
            resultDocument += porting::string("#EXT-X-ENDLIST\n");
        }

        LOG_MESSAGE(" ----------- Generated M3U8:\n" + resultDocument);
    }
    else {
        m_timer.start();

        resultDocument.assign(m_playlist.begin(), m_playlist.end());
    }
    return resultDocument;
}

// -----------------------------NetworkLossAsyncRequest-----------------------------

NetworkLossAsyncRequest::NetworkLossAsyncRequest(ProxyTimer &timer, DurationMs networkLossStart, DurationMs networkLossEnd)
    : m_timer(timer)
    , m_networkLossStart(networkLossStart)
    , m_networkLossEnd(networkLossEnd)
{}

ChainedAsyncRequest::Ptr NetworkLossAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<NetworkLossAsyncRequest> newRequest(new NetworkLossAsyncRequest(m_timer, m_networkLossStart, m_networkLossEnd));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool NetworkLossAsyncRequest::inNetworkLossRange() const {
    const DurationMs elapsed = m_timer.elapsedMilli();
    return (elapsed >= m_networkLossStart) && (elapsed <= m_networkLossEnd);
}

bool NetworkLossAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (inNetworkLossRange()) {
        m_reportNetworkLoss = true;
        m_cancelledRequest = true;
        return false;
    }
    else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

void NetworkLossAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (!m_cancelledRequest) {
        if (inNetworkLossRange()) {
            // is this accurate?
            // expect http client to report this as a failure/timeout instead?
            m_cancelledRequest = true;
            AbrAsyncFreeMultipleObjectData(handle, request->getObjectType(), objectData, 1);
            AbrAsyncCancelHttpRequest(handle);
        }
        else {
            ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
        }
    }
    else {
        AbrAsyncFreeMultipleObjectData(handle, request->getObjectType(), objectData, 1);
    }
}

void NetworkLossAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    ABR_ASYNC_RESULT finalReason = reason;
    if (m_reportNetworkLoss) {
        networkLossStorage::instance()->setNetworkState(false);
        finalReason = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
    }
    else if (m_cancelledRequest) {
        networkLossStorage::instance()->setNetworkState(false);
        finalReason = ABR_ASYNC_RESULT_CANCELLED;
    }
    else {
        networkLossStorage::instance()->setNetworkState(true);
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, finalReason);
}

// -----------------------------NetworkLossTriggerBySegmentAsyncRequest-----------------------------

NetworkLossTriggerBySegmentAsyncRequest::NetworkLossTriggerBySegmentAsyncRequest(ProxyTimer &timer, porting::string fileName, DurationMs downTime)
    : m_timer(timer)
    , m_fileNameToTrigger(fileName)
    , m_downPeriodMs(downTime)
{}

ChainedAsyncRequest::Ptr NetworkLossTriggerBySegmentAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<NetworkLossTriggerBySegmentAsyncRequest> newRequest(new NetworkLossTriggerBySegmentAsyncRequest(m_timer, m_fileNameToTrigger, m_downPeriodMs));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool NetworkLossTriggerBySegmentAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if ((m_timer.realElapsedMilli() < m_downPeriodMs) && request->getUrl().find(m_fileNameToTrigger) != std::string::npos) {
        m_reportNetworkLoss = true;
        m_cancelledRequest = true;
        m_timer.start();
        return false;
    }
    else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

void NetworkLossTriggerBySegmentAsyncRequest::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (!m_cancelledRequest) {
        if ((m_timer.realElapsedMilli() < m_downPeriodMs) && request->getUrl().find(m_fileNameToTrigger) != std::string::npos) {
            // is this accurate?
            // expect http client to report this as a failure/timeout instead?
            m_cancelledRequest = true;
            m_timer.start();
            AbrAsyncFreeMultipleObjectData(handle, request->getObjectType(), objectData, 1);
            AbrAsyncCancelHttpRequest(handle);
        }
        else {
            ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
        }
    }
    else {
        AbrAsyncFreeMultipleObjectData(handle, request->getObjectType(), objectData, 1);
    }
}

void NetworkLossTriggerBySegmentAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    ABR_ASYNC_RESULT finalReason = reason;
    if (m_reportNetworkLoss) {
        networkLossStorage::instance()->setNetworkState(false);
        finalReason = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
    }
    else if (m_cancelledRequest) {
        networkLossStorage::instance()->setNetworkState(false);
        finalReason = ABR_ASYNC_RESULT_CANCELLED;
    }
    else {
        networkLossStorage::instance()->setNetworkState(true);
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, finalReason);
}

// -----------------------------DelayResponseReceivedInAsyncRequest-----------------------------

DelayResponseReceivedInAsyncRequest::DelayResponseReceivedInAsyncRequest(const DurationMs delayMs)
    : m_delayMs(delayMs) {}

ChainedAsyncRequest::Ptr DelayResponseReceivedInAsyncRequest::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<DelayResponseReceivedInAsyncRequest> newRequest(new DelayResponseReceivedInAsyncRequest(m_delayMs));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool DelayResponseReceivedInAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    AbsoluteTimeValue newArrivedTime = arrivedTime;
    if (request->getObjectType() == MEMORY_POOL) { // if a segment download
        porting::sleep(m_delayMs);
        newArrivedTime += m_delayMs;
    }
    return ChainedAsyncRequest::responseReceived(request, newArrivedTime, handle, statusCode);
}

void DelayResponseReceivedInAsyncRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    // We dont really care how long this takes, but we dont want it to be instantaneous as that's unrealistic
    porting::sleep(50);
    AbsoluteTimeValue newArrivedTime = arrivedTime + 50;
    ChainedAsyncRequest::transferComplete(request, newArrivedTime, handle, reason);
}

// -----------------------------ExtractByteRangesFromPlaylist-----------------------------

ExtractByteRangesFromPlaylist::ExtractByteRangesFromPlaylist(ByteRangeMap *map, porting::string *data) :
    m_map(map), m_unprocessedData(data) {}

ChainedAsyncRequest::Ptr ExtractByteRangesFromPlaylist::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<ExtractByteRangesFromPlaylist> newRequest(new ExtractByteRangesFromPlaylist(m_map, m_unprocessedData));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool ExtractByteRangesFromPlaylist::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
}

void ExtractByteRangesFromPlaylist::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (m_map != NULL) {
        porting::string url = request->getUrl();
        porting::string data(objectData->data, objectData->data + objectData->dataByteCount);
        data = (*m_unprocessedData) + data; // Add unprocessed data from previous dataReceived call
        porting::string tag = "#EXT-X-BYTERANGE:";
        size_t tagPos = data.find(tag);

        if (tagPos != porting::string::npos) { // There are byteranges in this playlist, let's save them
            porting::string cropped = data.substr(tagPos);
            ByteRanges br;
            porting::string previousSegment = "";
            bool abandon = false; // Flag to show that the range information is incomplete and should not be saved
            while (cropped.find(tag) != porting::string::npos && !abandon) {
                cropped = cropped.substr(cropped.find(tag));
                (*m_unprocessedData) = cropped;

                tagPos = cropped.find(tag);
                size_t atPos = cropped.find("@");
                size_t newLinePos = cropped.find("\n");
                porting::string rangeLength = "";
                porting::string rangeOffset = "";
                porting::string segment = "";

                if (tagPos != porting::string::npos && atPos != porting::string::npos && newLinePos != porting::string::npos) {
                    rangeLength.append(cropped, tagPos + tag.length(), atPos - (tagPos + tag.length()));
                    rangeOffset.append(cropped, atPos + 1, newLinePos - atPos - 1);
                    porting::string croppedTemp = cropped.substr(newLinePos + 1);
                    size_t newLinePosTemp = croppedTemp.find("\n");
                    if (newLinePosTemp != porting::string::npos) {
                        segment.append(croppedTemp, 0, newLinePosTemp);
                    }
                    else { // Range information is incomplete, do not save.
                        abandon = true;
                    }
                    if (previousSegment.compare("") == 0) {
                        previousSegment = segment;
                    }
                }
                else { // Range information is incomplete, do not save.
                    abandon = true;
                }

                if (segment.compare(previousSegment) == 0 && !abandon) {
                    br.push_back(porting::pair<abr_uint64_t, abr_uint64_t>(atoi(rangeLength.c_str()), atoi(rangeOffset.c_str())));
                }
                else {
                    // We started a new segment. Save what we accumulated for the previous one first.
                    ByteRangeMap::iterator it = m_map->find(previousSegment);
                    if (it != m_map->end()) {
                        for (ByteRanges::iterator brIt = br.begin(); brIt != br.end(); ++brIt) {
                            (*it).second.push_back(*brIt);
                        }
                    }
                    else {
                        m_map->insert(porting::pair<porting::string, ByteRanges>(previousSegment, br));
                    }

                    br.clear();

                    // If we already had byteranges for this segment, let's save those first
                    ByteRangeMap::iterator iter = m_map->find(segment);
                    if (iter != m_map->end()) {
                        br.insert(br.end(), iter->second.begin(), iter->second.end());
                        m_map->erase(iter);
                    }

                    if (!abandon) {
                        br.push_back(porting::pair<abr_uint64_t, abr_uint64_t>(atoi(rangeLength.c_str()), atoi(rangeOffset.c_str())));
                    }

                    previousSegment = segment;
                }

                cropped = cropped.substr(newLinePos + 1);

                if (cropped.find(tag) == porting::string::npos && br.size() > 0) { // This was the last entry, let's save what we have already
                    ByteRangeMap::iterator it = m_map->find(segment);
                    if (it != m_map->end()) {
                        for (ByteRanges::iterator brIt = br.begin(); brIt != br.end(); ++brIt) {
                            (*it).second.push_back(*brIt);
                        }
                    }
                    else {
                        m_map->insert(porting::pair<porting::string, ByteRanges>(segment, br));
                    }
                }
            }
        }
    }

    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}

void ExtractByteRangesFromPlaylist::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

// -----------------------------CheckRequestedByteRangesProxy-----------------------------

CheckRequestedByteRangesProxy::CheckRequestedByteRangesProxy(porting::map<porting::string, ByteRanges> *byteRangesMap, bool *rangeTooShort)
    : m_byteRangesMap(byteRangesMap)
    , m_rangeTooShort(rangeTooShort)
{}

void CheckRequestedByteRangesProxy::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    abr_uint64_t size = request->getRequestSize();
    abr_uint64_t start = request->getStartPosition();
    porting::string url = request->getUrl();
    if (size > 0 && m_byteRangesMap != NULL) { // ignore playlist requests
        size_t hlsTestPos = url.find("HLS_test-");
        if (hlsTestPos != porting::string::npos) {
            porting::string croppedUrl = url.substr(hlsTestPos);

            bool found = false;
            porting::map<porting::string, ByteRanges>::iterator byteRanges = m_byteRangesMap->find(croppedUrl);
            if (byteRanges != m_byteRangesMap->end()) {
                for (porting::vector<porting::pair<abr_uint64_t, abr_uint64_t> >::iterator byteRange = byteRanges->second.begin();
                    !found && byteRange != byteRanges->second.end();
                    ++byteRange) {

                    if (byteRange->second > start &&
                        (byteRange->first + byteRange->second) <= (start + size)) {
                        found = true;
                    }
                }

                if (!found) {
                    if (m_rangeTooShort != NULL) {
                        (*m_rangeTooShort) = true;
                    }
                }
            }
        }
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

void CheckRequestedByteRangesProxy::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}

ChainedAsyncRequest::Ptr CheckRequestedByteRangesProxy::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<CheckRequestedByteRangesProxy> newRequest(new CheckRequestedByteRangesProxy(m_byteRangesMap, m_rangeTooShort));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

// -----------------------------RecordDownloadedPlaylistsProxy-----------------------------

RecordDownloadedPlaylistsProxy::RecordDownloadedPlaylistsProxy(porting::map<porting::string, int> *downloadedPlaylists, int *counter, bool *playlistsSeen, int expectedPlaylistNumber) :
    m_downloadedPlaylists(downloadedPlaylists), m_playlistCounter(counter), m_playlistsSeen(playlistsSeen), m_expectedPlaylistsNumber(expectedPlaylistNumber) {};

void RecordDownloadedPlaylistsProxy::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    porting::string url = request->getUrl();
    if (m_downloadedPlaylists != NULL && request->getRequestSize() == 0) { // we are only interested in playlist requests
        porting::map<porting::string, int>::iterator it = m_downloadedPlaylists->find(url);
        if (it == m_downloadedPlaylists->end()) {
            m_downloadedPlaylists->insert(porting::pair<porting::string, unsigned int>(url, 1));
        }
        else {
            (*it).second++;
        }
        (*m_playlistCounter)++;
        if ((*m_playlistCounter) >= m_expectedPlaylistsNumber) {
            (*m_playlistsSeen) = true;
        }
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

void RecordDownloadedPlaylistsProxy::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}

ChainedAsyncRequest::Ptr RecordDownloadedPlaylistsProxy::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<RecordDownloadedPlaylistsProxy> newRequest(new RecordDownloadedPlaylistsProxy(m_downloadedPlaylists, m_playlistCounter, m_playlistsSeen, m_expectedPlaylistsNumber));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool RecordDownloadedPlaylistsProxy::waitUntilPlaylistsSeen(DurationMs timeout) {
    porting::mutex::scoped_lock lock(m_playlistsLock);
    m_playlistsCondition.timed_wait(lock, porting::milliseconds(timeout), porting::make_until_true(*m_playlistsSeen));
    return (*m_playlistsSeen);
}

// -----------------------------ChangeDataForSegment-----------------------------

ChangeDataForSegment::ChangeDataForSegment(porting::string url, porting::string dataPath)
    : m_urlToChange(url)
    , m_segToLoadAndSend(dataPath) {}

ChainedAsyncRequest::Ptr ChangeDataForSegment::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<ChangeDataForSegment> newRequest(new ChangeDataForSegment(*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

void ChangeDataForSegment::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    // If request matches url, send equivalent portion of local file instead
    if (request->getUrl() == m_urlToChange) {
        if (m_offset == 0) {
            LOG_MESSAGE("Replacing " + request->getUrl());
        }
        porting::vector<char> vPortion;
        const char padChar = 'X';
        vPortion.resize(objectData->dataByteCount, padChar);

        std::ifstream file;
        file.open(m_segToLoadAndSend.c_str(), std::ios_base::binary);
        if (!file.fail()) {
            file.seekg(0, std::ios::end);
            std::streampos length(file.tellg());
            if (length) {
                file.seekg(m_offset, std::ios::beg);
                file.read(&vPortion[0], static_cast<std::size_t>(objectData->dataByteCount));
                m_offset += objectData->dataByteCount;
            }
        }
        else {
            LOG_WARNING("Cannot open file " + m_segToLoadAndSend + " to replace segment. Filling with '" + padChar + "' instead");
        }
        memcpy(objectData->data, &vPortion[0], objectData->dataByteCount);
    }
    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}

// -----------------------------ObjectNotFoundOnFileName-----------------------------


ObjectNotFoundOnFileName::ObjectNotFoundOnFileName(porting::string fileName, int* notFoundCounter) :
    m_fileNameToNotFind(fileName),
    m_notFoundCounter(notFoundCounter)
{}

ChainedAsyncRequest::Ptr ObjectNotFoundOnFileName::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<ObjectNotFoundOnFileName> newRequest(new ObjectNotFoundOnFileName(*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool ObjectNotFoundOnFileName::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (request->getUrl().find(m_fileNameToNotFind) != std::string::npos) {
        *m_notFoundCounter += 1;
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, 404);
    }
    else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

ObjectNotFoundOnFileName::ObjectNotFoundOnFileName(const ObjectNotFoundOnFileName& copy) :
    m_fileNameToNotFind(copy.m_fileNameToNotFind),
    m_notFoundCounter(copy.m_notFoundCounter)
{}

// -----------------------------GenericRetrievalErrorProxy-----------------------------

GenericRetrievalErrorProxy::GenericRetrievalErrorProxy(porting::string fileName, int httpErrorType, DurationMs downTime, retrievalFailureStateHolder* state) :
    m_fileNameToTrigger(fileName),
    m_httpErrorToSend(httpErrorType),
    m_downPeriodMs(downTime),
    m_state(state)
{}

ChainedAsyncRequest::Ptr GenericRetrievalErrorProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<GenericRetrievalErrorProxy> newRequest(new GenericRetrievalErrorProxy(*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool GenericRetrievalErrorProxy::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (!m_state->m_triggered && request->getUrl().find(m_fileNameToTrigger) != std::string::npos) {
        m_state->m_triggered = true;
        m_state->m_recoveryTime = porting::getMillisecondCounter() + m_downPeriodMs;
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, m_httpErrorToSend);
    } if (m_state->m_triggered && downPeriodActive()) {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, m_httpErrorToSend);
    }
    else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

bool GenericRetrievalErrorProxy::downPeriodActive() {
    return m_state->m_recoveryTime > porting::getMillisecondCounter();
}


GenericRetrievalErrorProxy::GenericRetrievalErrorProxy(const GenericRetrievalErrorProxy& copy) :
    m_fileNameToTrigger(copy.m_fileNameToTrigger),
    m_httpErrorToSend(copy.m_httpErrorToSend),
    m_downPeriodMs(copy.m_downPeriodMs),
    m_state(copy.m_state)
{}


RedirectionUpdateProxy::RedirectionUpdateProxy(porting::shared_ptr<UrlRedirectionHeaderInterface> redirector) : m_redirector(redirector) {}

RedirectionUpdateProxy::Ptr RedirectionUpdateProxy::cloneForNewRequest(Ptr nextInList) {
    porting::shared_ptr<RedirectionUpdateProxy> newRequest(new RedirectionUpdateProxy(*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}
    
bool RedirectionUpdateProxy::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (m_redirector->setLastDownloadLocation(request->getUrl(), handle)) {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, 307);
    } else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

RedirectionUpdateProxy::RedirectionUpdateProxy(const RedirectionUpdateProxy& copy)
: m_redirector(copy.m_redirector)
{
}



// -----------------------------WebVTTBlockProxy-----------------------------

void WebVTTBlockProxy::eraseCaptions(char **objectData, unsigned long *objectDataLength) {
    // validate objectDataLength and objectData
    if (objectDataLength != NULL && *objectDataLength > 0 && objectData != NULL && *objectData != NULL) {
        // find first blank line
        const char * blankLine = strstr(*objectData, "\n\n");
        const char * blankLineWin = strstr(*objectData, "\r\n\r\n");
        // calculate length up to first blank line
        unsigned long newLength = (blankLine != NULL) ? (blankLine - *objectData + 2) : *objectDataLength;
        unsigned long newLengthWin = (blankLineWin != NULL) ? (blankLineWin - *objectData + 4) : *objectDataLength;
        // tell caller the length is shorter than the real length
        *objectDataLength = porting::min(newLength, newLengthWin);
    }
    else {
        LOG_WARNING("Failed to erase Captions on empty WebVTT object");
    }
}

// -----------------------------WebVTTBlockingSecondSubtitleWaitInterface-----------------------------

WebVTTBlockingSecondSubtitleWaitInterface::~WebVTTBlockingSecondSubtitleWaitInterface() {}

// -----------------------------WebVTTAsyncBlockProxy-----------------------------

WebVTTAsyncBlockProxy::WebVTTAsyncBlockProxy() {
}

WebVTTAsyncBlockProxy::~WebVTTAsyncBlockProxy() {
}

void WebVTTAsyncBlockProxy::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    if (request->getObjectType() == MEMORY_POOL && isWebVTTRequest(request)) {
        if (objectData != NULL) {
            if (!m_dataReceived) {
                m_initialArrivalTime = arrivedTime;
            }
            m_dataReceived = true;
            m_caption.insert(m_caption.end(), reinterpret_cast<char*>(objectData->data), reinterpret_cast<char*>(objectData->data + objectData->dataByteCount));
            m_pieces.push_back(*objectData);
        }
        // doesn't tell original requester about received data
    }
    else {
        // segment data, can't modify
        ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
    }
}

void WebVTTAsyncBlockProxy::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (request->getObjectType() == MEMORY_POOL && isWebVTTRequest(request)) {
        if (eraseCaptionsInThisWebVTT()) {
            unsigned long dataLength = m_caption.size();
            char *object = &m_caption[0];
            eraseCaptions(&object, &dataLength);
            if (dataLength != m_caption.size()) {
                unsigned long count = 0;
                porting::list<ABR_HTTP_TRANSFER_PIECE> toBeFreed;
                porting::vector<ABR_HTTP_TRANSFER_PIECE>::iterator eraseStart = m_pieces.end();
                for (porting::vector<ABR_HTTP_TRANSFER_PIECE>::iterator piece = m_pieces.begin(); piece != m_pieces.end(); ++piece) {
                    if (count >= dataLength) {
                        toBeFreed.push_front(*piece);
                        if (eraseStart == m_pieces.end()) {
                            eraseStart = piece;
                        }
                    }
                    else {
                        for (unsigned long pos = 0; pos < piece->dataByteCount; ++pos) {
                            if (count >= dataLength) {
                                piece->data[pos] = 0;
                            }
                            ++count;
                        }
                    }
                }

                if (!toBeFreed.empty()) {
                    porting::vector<ABR_HTTP_TRANSFER_PIECE> freedData(toBeFreed.begin(), toBeFreed.end());
                    AbrAsyncFreeMultipleObjectData(handle, MEMORY_POOL, &freedData[0], freedData.size());
                    m_pieces.erase(eraseStart, m_pieces.end());
                }
            }
        }

        for (porting::vector<ABR_HTTP_TRANSFER_PIECE>::iterator piece = m_pieces.begin(); piece != m_pieces.end(); ++piece) {
            ABR_HTTP_TRANSFER_PIECE objectData = *piece;
            porting::vector<ABR_HTTP_TRANSFER_PIECE>::iterator next = piece;
            ++next;
            ChainedAsyncRequest::dataReceived(request, m_initialArrivalTime, handle, &objectData,
                (next == m_pieces.end()) ? ABR_ASYNC_PROGRESS_IO_PENDING : ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME);
        }
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}
    
bool WebVTTAsyncBlockProxy::isWebVTTRequest(const AsyncRequestDetails* request) const {
    const porting::string& url = request->getUrl();
    return (url.find(".vtt") != porting::string::npos) || (url.find(".webvtt") != porting::string::npos);
}

// -----------------------------WebVTTAsyncBlockingEveryOtherProxySharedState-----------------------------

WebVTTAsyncBlockingEveryOtherProxySharedState::WebVTTAsyncBlockingEveryOtherProxySharedState(bool firstIsEmpty)
    : makeEmpty(firstIsEmpty) {
}

// -----------------------------WebVTTAsyncBlockingEveryOtherProxy-----------------------------

WebVTTAsyncBlockingEveryOtherProxy::WebVTTAsyncBlockingEveryOtherProxy(bool firstIsEmpty)
    : m_state(new WebVTTAsyncBlockingEveryOtherProxySharedState(firstIsEmpty))
{
}

ChainedAsyncRequest::Ptr WebVTTAsyncBlockingEveryOtherProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxy> newRequest(new WebVTTAsyncBlockingEveryOtherProxy(m_state));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}
WebVTTAsyncBlockingEveryOtherProxy::WebVTTAsyncBlockingEveryOtherProxy(porting::shared_ptr<WebVTTAsyncBlockingEveryOtherProxySharedState>& otherState)
    : m_state(otherState)
{}

bool WebVTTAsyncBlockingEveryOtherProxy::eraseCaptionsInThisWebVTT() {
    bool eraseThisCaption = m_state->makeEmpty;
    m_state->makeEmpty = !m_state->makeEmpty;
    return eraseThisCaption;
}

// -----------------------------WebVTTAsyncBlockingSecondSubtitleSharedState-----------------------------

WebVTTAsyncBlockingSecondSubtitleSharedState::WebVTTAsyncBlockingSecondSubtitleSharedState()
    : m_counter(0)
    , m_subtitlesBlocked(false)
{
}

// -----------------------------WebVTTAsyncBlockingSecondSubtitleDownloadProxy-----------------------------

WebVTTAsyncBlockingSecondSubtitleDownloadProxy::WebVTTAsyncBlockingSecondSubtitleDownloadProxy() : m_state(new WebVTTAsyncBlockingSecondSubtitleSharedState)
{}

    ChainedAsyncRequest::Ptr WebVTTAsyncBlockingSecondSubtitleDownloadProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleDownloadProxy> newRequest(new WebVTTAsyncBlockingSecondSubtitleDownloadProxy(m_state));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool WebVTTAsyncBlockingSecondSubtitleDownloadProxy::waitUntilSubtitlesBlocked(porting::milliseconds timeoutMs) {
    porting::mutex::scoped_lock l(m_state->m_mutex);
    return m_state->m_condition.timed_wait(l, timeoutMs, porting::make_until_true(m_state->m_subtitlesBlocked));
}
WebVTTAsyncBlockingSecondSubtitleDownloadProxy::WebVTTAsyncBlockingSecondSubtitleDownloadProxy(porting::shared_ptr<WebVTTAsyncBlockingSecondSubtitleSharedState>& otherState)
    : m_state(otherState)
{}

bool WebVTTAsyncBlockingSecondSubtitleDownloadProxy::eraseCaptionsInThisWebVTT() {
    porting::mutex::scoped_lock l(m_state->m_mutex);
    ++m_state->m_counter;
    if (m_state->m_counter == 2) {
        m_state->m_subtitlesBlocked = true;
        m_state->m_condition.notify_all();
    }
    return (m_state->m_counter == 2);
}

// -----------------------------WaitableProxy-----------------------------

void WaitableProxy::downloadSeen() {
    porting::mutex::scoped_lock l(m_mutex);
    m_downloadSeen = true;
    m_condition.notify_all();
}

void WaitableProxy::waitDownload() {
    porting::mutex::scoped_lock l(m_mutex);
    m_downloadSeen = false;
    ASSERT_TRUE(m_condition.timed_wait(l, porting::milliseconds(20000), porting::make_until_true(m_downloadSeen))) <<
        "Failed to see a manifest downloaded position";
    // Sleep an extra little bit to ensure the manifest is processed.
    porting::sleep(500);
}

// -----------------------------WaitableAsyncPlaylistRequest-----------------------------

WaitableAsyncPlaylistRequest::WaitableAsyncPlaylistRequest(const porting::shared_ptr<WaitableProxy>& proxy) : m_waitableProxy(proxy) {}

ChainedAsyncRequest::Ptr WaitableAsyncPlaylistRequest::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<WaitableAsyncPlaylistRequest> newRequest(new WaitableAsyncPlaylistRequest(m_waitableProxy));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}
void WaitableAsyncPlaylistRequest::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    if (request->getObjectType() == INTERMEDIATE_BUFFER) {
        m_waitableProxy->downloadSeen();
    }
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

// -----------------------------AsyncBlockDownloadProxy-----------------------------

AsyncBlockDownloadProxy::AsyncBlockDownloadProxy() {
}

AsyncBlockDownloadProxy::~AsyncBlockDownloadProxy() {
}

bool AsyncBlockDownloadProxy::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if (blockThisRequest(request)) {
        // pretend the requested object is not available
        LOG_MESSAGE("AsyncBlockDownloadProxy: blocked " + request->getUrl());
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, 404);
    }
    else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}

// -----------------------------BlockingEveryOtherAudioAsyncState-----------------------------

    BlockingEveryOtherAudioAsyncState::BlockingEveryOtherAudioAsyncState(bool firstIsEmpty)
        : makeEmpty(firstIsEmpty)
    {
    }

    bool BlockingEveryOtherAudioAsyncState::blockUri(const porting::string& uri) {
        bool blocked = false;
        for (porting::list<porting::string>::const_iterator blockedUri = m_blockedUris.begin(); blockedUri != m_blockedUris.end(); ++blockedUri) {
            if (*blockedUri == uri) {
                blocked = true;
                makeEmpty = false;
                break;
            }
        }

        if (!blocked) {
            if (makeEmpty) {
                m_blockedUris.insert(m_blockedUris.end(), uri);
                blocked = true;
            }
            makeEmpty = !makeEmpty;
        }
        return blocked;
    }

// -----------------------------BlockingEveryOtherAudioAsyncProxy-----------------------------
    
BlockingEveryOtherAudioAsyncProxy::BlockingEveryOtherAudioAsyncProxy(porting::shared_ptr<BlockingEveryOtherAudioAsyncState>& state)
    : m_state(state)
{
}

BlockingEveryOtherAudioAsyncProxy::BlockingEveryOtherAudioAsyncProxy(bool firstIsEmpty)
    : m_state(new BlockingEveryOtherAudioAsyncState(firstIsEmpty))
{
}

ChainedAsyncRequest::Ptr BlockingEveryOtherAudioAsyncProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<BlockingEveryOtherAudioAsyncProxy> newRequest(new BlockingEveryOtherAudioAsyncProxy(m_state));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool BlockingEveryOtherAudioAsyncProxy::blockThisRequest(const AsyncRequestDetails* request)
{
    bool blocked = false;
    if (request->getObjectType() == MEMORY_POOL && request->getMemoryPoolType() == AudioMemoryPool) {
        // this is a segment request from the audio pool
        blocked = m_state->blockUri(request->getUrl());
    }
    return blocked;
}

// -----------------------------BlockingNthAudioAsyncState-----------------------------

bool BlockingNthAudioAsyncState::blockUri(const porting::string& uri, const size_t blockNum) {
    bool blocked = false;
    if (m_blockedUri == uri) {
        // blocked this uri before, block it again
        blocked = true;
    }
    else {
        if (m_blockedUri.empty()) {
            // not blocked anything yet
            if (m_uriTracker.upper_bound(uri) == m_uriTracker.end()) {
                m_uriTracker.insert(uri);
                if (m_uriTracker.size() == blockNum) { // block this one
                    blocked = true;
                    m_blockedUri = uri;
                    // now we have found the blocked URI we don't need the uri tracker any more
                    m_uriTracker.clear();
                }
            }
        }
    }
    return blocked;
}

// -----------------------------BlockingNthAudioAsyncProxy-----------------------------

BlockingNthAudioAsyncProxy::BlockingNthAudioAsyncProxy(porting::shared_ptr<BlockingNthAudioAsyncState>& state)
        : m_state(state)
    {}

BlockingNthAudioAsyncProxy::BlockingNthAudioAsyncProxy(int noToBlock)
    : m_state(new BlockingNthAudioAsyncState)
    , m_noToBlock(noToBlock)
{}

ChainedAsyncRequest::Ptr BlockingNthAudioAsyncProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<BlockingNthAudioAsyncProxy> newRequest(new BlockingNthAudioAsyncProxy(m_state));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool BlockingNthAudioAsyncProxy::blockThisRequest(const AsyncRequestDetails* request) {
    bool blocked = false;
    if (request->getObjectType() == MEMORY_POOL && request->getMemoryPoolType() == AudioMemoryPool) {
        // this is a segment request from the audio pool
        blocked = m_state->blockUri(request->getUrl(), m_noToBlock);
    }
    return blocked;
}

// -----------------------------BlockingVideoAsyncState-----------------------------

BlockingVideoAsyncState::BlockingVideoAsyncState(unsigned int min, unsigned int max)
    : m_min(min)
    , m_max(max)
    , m_counter(1) {
}

bool BlockingVideoAsyncState::blockUri() {
    bool blocked = false;
    if (m_counter >= m_min && (m_counter <= m_max || m_max == -1)) {
        // Block the given video chunks
        blocked = true;
    }
    m_counter++;
    return blocked;
}

// -----------------------------BlockingVideoAsyncProxy-----------------------------

BlockingVideoAsyncProxy::BlockingVideoAsyncProxy(porting::shared_ptr<BlockingVideoAsyncState>& state)
    : m_state(state)
{
}

BlockingVideoAsyncProxy::BlockingVideoAsyncProxy(unsigned int min, unsigned int max)
    : m_state(new BlockingVideoAsyncState(min, max))
{
}

ChainedAsyncRequest::Ptr BlockingVideoAsyncProxy::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<BlockingVideoAsyncProxy> newRequest(new BlockingVideoAsyncProxy(m_state));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool BlockingVideoAsyncProxy::blockThisRequest(const AsyncRequestDetails* request) {
    bool blocked = false;
    if (request->getObjectType() == MEMORY_POOL && request->getMemoryPoolType() == VideoMemoryPool) {
        // this is a segment request from the video pool
        blocked = m_state->blockUri();
    }
    return blocked;
}

// -----------------------------CatchPlaylistDownloadProxy------------------------

ChainedAsyncRequest::Ptr CatchPlaylistDownload::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<CatchPlaylistDownload> newRequest(new CatchPlaylistDownload(m_url, m_count));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

void CatchPlaylistDownload::dataReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_HTTP_TRANSFER_PIECE *objectData, ABR_ASYNC_TRANSFER_PROGRESS status) {
    ChainedAsyncRequest::dataReceived(request, arrivedTime, handle, objectData, status);
}

void CatchPlaylistDownload::transferComplete(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason) {
    ChainedAsyncRequest::transferComplete(request, arrivedTime, handle, reason);
}

bool CatchPlaylistDownload::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
    if(request->getUrl() == m_url && m_count) {
        (*m_count)++;
    }
    return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
}

} // abr

#include "ABR.h"
#include "Frameworks/CallbackChecker.h"
#include "Frameworks/CallbackProxySingleton.h"
#include <time.h>
#include "RedirectionHelpers.h"
#include "UtcTimeInstant.h"

namespace abr {

class networkLossStorage {
public:
    static networkLossStorage* instance() {
        if (!nls) {
            nls = new networkLossStorage();
        }
        return nls;
    }
    ~networkLossStorage() {
        if(nls) {
            delete nls;
        }
    }

    bool isNetworkAvailable() const {
        return m_isNetworkAvailable;
    }

    void setNetworkState(bool available) {
        m_isNetworkAvailable = available;
        if (!m_isNetworkAvailable && !m_networkLossSeen) {
            m_networkLossSeen = true;
        }
    }

    void resetNetworkLossSeen() {
        m_networkLossSeen = false;
    }

    bool wasNetworkLossSeen() const {
        return m_networkLossSeen;
    }
private:
    networkLossStorage() {}
    networkLossStorage(networkLossStorage &n) : m_isNetworkAvailable(n.isNetworkAvailable()) {}
    Primitive<bool, true> m_isNetworkAvailable;
    static networkLossStorage* nls;
    Primitive<bool, false> m_networkLossSeen;
};

// need to be able to cancel downloads if they are pending and we claim they have failed
extern "C" {
void DoAbrCancelDownload(ABR_HTTP_HANDLE downloadHandle);
} // extern "C"

/**
 * Content DownloadProxy implementation that simulates network unavailable errors
 */
struct NetworkLossDownloadProxy : public DownloadProxy {
private:
    const time_t m_startTime;
    const int m_networkLossStart;
    const int m_networkLossEnd;
public:
    NetworkLossDownloadProxy(time_t startTime, int networkLossStart, int networkLossEnd)
        : m_startTime(startTime)
        , m_networkLossStart(networkLossStart)
        , m_networkLossEnd(networkLossEnd)
    {
        networkLossStorage::instance()->resetNetworkLossSeen();
    }

    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                     const char* const objectURI,
                                     ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                     const abr_uint64_t* byteRangeOffset = NULL,
                                     const abr_uint64_t* byteRangeLength = NULL,
#endif
                                     enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        const time_t now = time(0) - m_startTime;
        if (now > m_networkLossStart && now < m_networkLossEnd) { // simulate network loss
            networkLossStorage::instance()->setNetworkState(false); // this will also set networkLossStorage::instance()->m_wasNetworkLossSeen to true.
            if(previousStatus == ABR_DOWNLOAD_IO_PENDING) {
                DoAbrCancelDownload(downloadHandle);
            }
            return ABR_DOWNLOAD_NETWORK_UNAVAILABLE;
        } else {
            networkLossStorage::instance()->setNetworkState(true);
            return previousStatus;
        }
    }

    ~NetworkLossDownloadProxy() {}
};

/**
 * DownloadObjectProxy implementation that simulates network unavailable errors
 * use same startTime and (networkLossStart, networkLossEnd) values as NetworkLossDownloadProxy to ensure content and manifest downloads have same network status
 * other proxy classes should check previousStatus to see if network unavailablity is being simulated 
 * functions provided for waiting for network state change in tests
 */
struct NetworkLossDownloadObjectProxy : public DownloadObjectProxy {
private:
    porting::condition m_conditionNetworkUnavailable;
    porting::condition m_conditionNetworkAvailable;
    porting::mutex m_lockNetworkStatus;

    const time_t m_startTime;
    const int m_networkLossStart;
    const int m_networkLossEnd;
    bool* m_manifestReloadedAfterNetworkLoss;
public:
    NetworkLossDownloadObjectProxy(time_t startTime, int networkLossStart, int networkLossEnd, bool* manifestReloadedAfterNetworkLoss = NULL)
        : m_startTime(startTime)
        , m_networkLossStart(networkLossStart)
        , m_networkLossEnd(networkLossEnd)
        , m_manifestReloadedAfterNetworkLoss(manifestReloadedAfterNetworkLoss)
    {
        if (m_manifestReloadedAfterNetworkLoss != NULL) {
            (*m_manifestReloadedAfterNetworkLoss) = false;
        }
        networkLossStorage::instance()->resetNetworkLossSeen();
    }

    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE)
    {
        porting::mutex::scoped_lock lockUnavailable(m_lockNetworkStatus);
        const time_t now = time(0) - m_startTime;
        if (now > m_networkLossStart && now < m_networkLossEnd) { // simulate network loss
            if (networkLossStorage::instance()->isNetworkAvailable()) {
                LOG_MESSAGE("Set network state to  ABR_DOWNLOAD_NETWORK_UNAVAILABLE ");
                // signal unavailability
                m_conditionNetworkUnavailable.notify_one();
                networkLossStorage::instance()->setNetworkState(false); // this will also set networkLossStorage::instance()->m_wasNetworkLossSeen to true.
            }
            if(previousStatus == ABR_DOWNLOAD_IO_PENDING) {
                DoAbrCancelDownload(downloadHandle);
            }
            LOG_MESSAGE("ABR_DOWNLOAD_NETWORK_UNAVAILABLE :" +
                        porting::lexical_cast<porting::string>(m_networkLossStart) +
                        " (" + porting::lexical_cast<porting::string>(now) + ") " +
                        porting::lexical_cast<porting::string>(m_networkLossEnd));
            return ABR_DOWNLOAD_NETWORK_UNAVAILABLE;
        } else {
            if (!networkLossStorage::instance()->isNetworkAvailable()) {
                LOG_MESSAGE("Set network state to NETWORK_AVAILABLE ");
                // signal availability
                m_conditionNetworkAvailable.notify_one();
                networkLossStorage::instance()->setNetworkState(true);
            }
            if (m_manifestReloadedAfterNetworkLoss != NULL && networkLossStorage::instance()->wasNetworkLossSeen() && !(*m_manifestReloadedAfterNetworkLoss)) {
                (*m_manifestReloadedAfterNetworkLoss) =  true;
            }
            LOG_MESSAGE("ABR_DOWNLOAD_COMPLETE :" +
                        porting::lexical_cast<porting::string>(m_networkLossStart) +
                        " (" + porting::lexical_cast<porting::string>(now) + ") " +
                        porting::lexical_cast<porting::string>(m_networkLossEnd));
            return previousStatus;
        }
    }

    ~NetworkLossDownloadObjectProxy() {}

    bool waitForNetworkUnavailable(int timeoutSec) {
        porting::mutex::scoped_lock lock(m_lockNetworkStatus);
        const time_t startWait = time(0);
        while(networkLossStorage::instance()->isNetworkAvailable() && difftime(time(0), startWait) < timeoutSec) {
            // network is available, wait for change to unavailable
            LOG_MESSAGE("waiting for ABR_DOWNLOAD_NETWORK_UNAVAILABLE :" +
                        porting::lexical_cast<porting::string>(startWait-m_startTime) +
                        " (" + porting::lexical_cast<porting::string>(difftime(time(0), startWait)) + ") max time to wait:" +
                        porting::lexical_cast<porting::string>(timeoutSec));
            m_conditionNetworkUnavailable.timed_wait(lock, porting::milliseconds(1000));
        }
        return !networkLossStorage::instance()->isNetworkAvailable();
    }

    bool waitForNetworkAvailable(int timeoutSec) {
        porting::mutex::scoped_lock lock(m_lockNetworkStatus);
        const time_t startWait = time(0);
        while(!networkLossStorage::instance()->isNetworkAvailable() && difftime(time(0), startWait) < timeoutSec) {
            // network is unavailable, wait for change to available
            LOG_MESSAGE("waiting for NETWORK_AVAILABLE :" +
                        porting::lexical_cast<porting::string>(startWait-m_startTime) +
                        " (" + porting::lexical_cast<porting::string>(difftime(time(0), startWait)) + ") max time to wait:" +
                        porting::lexical_cast<porting::string>(timeoutSec));
            m_conditionNetworkAvailable.timed_wait(lock, porting::milliseconds(1000));
        }
        return networkLossStorage::instance()->isNetworkAvailable();
    }
};

/**
 * DownloadObjectProxy implementation that converts static PTR manifests into live PTR based on current time
 */
struct PointerFileReloadProxy : DownloadObjectProxy { /* Will be called when pointer file needs to be reloaded. */
private:
    const int m_numberOfSegments;
    time_t lastPointerReloadTime;
    bool pointerFileDataSet;
    porting::string startText;
    porting::string endText;
    int startSegment, endSegment;
    int segmentDuration;
public:
    PointerFileReloadProxy(time_t startTime, int numberOfSegments)
        : m_numberOfSegments(numberOfSegments)
        , lastPointerReloadTime(startTime - 50000) // force first pointer file to be updated
        , pointerFileDataSet(false)
        , startSegment(0)
        , endSegment(0)
        , segmentDuration(0)
    {
        LOG_MESSAGE( " ----------- proxy PointerFileReloadProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);

    virtual int getStartSegmentId() { return startSegment; }

    ~PointerFileReloadProxy() {}
};

/**
* DownloadObjectProxy implementation that converts static M3U8 manifests into live M3U8 based on current time
*/
struct M3U8ReloadProxy : DownloadObjectProxy { /* Will be called when m3u8 needs to be reloaded. */
protected:
    const time_t m_initialTime;
    const int m_numberOfSegments;
    int m_startSegmentId;

    struct segment {
        float accumulated_duration;
        float segment_duration;
        porting::string segment_uri;
    };
public:
    M3U8ReloadProxy(time_t startTime, int numberOfSegments) : 
        m_initialTime(startTime), 
        m_numberOfSegments(numberOfSegments),
        m_startSegmentId(0) {
        LOG_MESSAGE( " ----------- proxy M3U8ReloadProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);

    virtual int getStartSegmentId() { return m_startSegmentId; }
    virtual bool generateProgramDateTag(abr::UtcTimeInstant &timestamp) const { return false; }

    ~M3U8ReloadProxy() {}
};

struct M3U8UtcReloadProxy : public M3U8ReloadProxy {
    M3U8UtcReloadProxy(const abr::UtcTimeInstant &referenceUtcTime, time_t startTime, int numberOfSegments) : M3U8ReloadProxy(startTime, numberOfSegments),
        m_referenceUtcTime(referenceUtcTime) {
    }

    virtual bool generateProgramDateTag(abr::UtcTimeInstant &timestamp) const { 
        timestamp = m_referenceUtcTime;
        return true; 
    }
private:
    const abr::UtcTimeInstant m_referenceUtcTime;
};

/**
 * DownloadObjectProxy implementation that converts static M3U8 manifests into live M3U8. This proxy will stop updating the manifest after a number of reloads.
 */
struct M3U8ReloadProxyStopAdvancingManifest : M3U8ReloadProxy { /* Will be called when m3u8 needs to be reloaded. */
private:
    const char * m_masterManifestUri;
    int m_reloadsToDo;
    porting::string m_previousData;
    bool m_saw2000Bitrate;
    bool m_saw128After2000;
public:
    M3U8ReloadProxyStopAdvancingManifest(time_t startTime, int numberOfSegments, int reloadsToDo, const char * masterManifestUri) :
                                        M3U8ReloadProxy(startTime, numberOfSegments),
                                        m_masterManifestUri(masterManifestUri),
                                        m_reloadsToDo(reloadsToDo),
                                        m_saw2000Bitrate(false),
                                        m_saw128After2000(false) {}

    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);

    bool sawBitrateDrop() {
        return m_saw128After2000;
    }

    ~M3U8ReloadProxyStopAdvancingManifest() {}
};

/**
* DownloadObjectProxy implementation that adds second EXT-X-KEY tag after the first and then every 3rd EXT-X-KEY tag
* Since most playlists have only one EXT-X-KEY tag this extra feature goes unused, but fairly closely replicates the 
* rate that SSP is expected to add duplicate key tags.
*/
struct M3U8DuplicateKeyProxy : DownloadObjectProxy { /* Will be called when m3u8 needs to be reloaded. */
private:
    const int duplicateEveryX;
public:
    M3U8DuplicateKeyProxy() : duplicateEveryX(3) {
        LOG_MESSAGE( " ----------- proxy M3U8DuplicateKeyProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
    ~M3U8DuplicateKeyProxy() {}
};

/**
* DownloadObjectProxy implementation that adds #EXT-X-ENDLIST tag to the end of the manifest.
* This simulates the situation when a GROWING VOD changes into a VOD asset.
*/
struct M3U8AddEndTagProxy : DownloadObjectProxy {
private:
    int m_counter;
public:
    M3U8AddEndTagProxy() : m_counter(0) {
        LOG_MESSAGE( " ----------- proxy M3U8AddEndTagProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
    ~M3U8AddEndTagProxy() {}
};

struct M3U8AddPlaylistTypeProxy : DownloadObjectProxy {
private:
    bool m_typeIsEvent;
public:
    M3U8AddPlaylistTypeProxy(const bool type) : m_typeIsEvent(type) { // takes true for type:EVENT and false for type:VOD
        LOG_MESSAGE( " ----------- proxy M3U8AddPlaylistTypeProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
    ~M3U8AddPlaylistTypeProxy() {}
};

struct M3U8VODToEventProxy : DownloadObjectProxy {
private:
    const DurationMs m_startingDuration;
    AbsoluteTimeValue m_startTime;
    bool m_started;
public:
    M3U8VODToEventProxy(const DurationMs startDuration) : m_startingDuration(startDuration), m_startTime(0), m_started(false) { // takes true for type:EVENT and false for type:VOD
        LOG_MESSAGE( " ----------- proxy M3U8VODToEventProxy" );
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
    ~M3U8VODToEventProxy() {}
};

enum DownloadResult {
    DOWNLOADED,
    NOT_DOWNLOADED
};
// A vector is used in order to store the successful and failed
// downloads in order according to when the download callbacks are called.
typedef porting::vector<porting::pair<porting::string, DownloadResult> > DetailsVector;

/// Storage to record number of successful and failed downloads
struct DownloadRecorderCommon {
private:
    DetailsVector m_recordedDownloads;
     /// mutex to protect map from multiple thread accesses
    mutable porting::mutex m_mutex;
public:

    void recordSuccess(const porting::string& url);
    void recordFailure(const porting::string& url);
    
    int getDownloadCount(const porting::string& url) const;
    int getSuccessCount(const porting::string& url) const;
    int getFailureCount(const porting::string& url) const;

    const DetailsVector& getDetailsVector() const;
};
/**
* DownloadObjectProxy implementation that records which manifest URLs are used for download and how many times they are downloaded
*/
struct DownloadRecorderProxy : DownloadObjectProxy { /* Will be called when m3u8 needs to be reloaded. */
private:
    porting::shared_ptr<DownloadRecorderCommon> m_data;
public:
    DownloadRecorderProxy() : m_data(new DownloadRecorderCommon()) {
        LOG_MESSAGE( " ----------- proxy DownloadRecorderProxy" );
    }
    DownloadRecorderProxy(porting::shared_ptr<DownloadRecorderCommon> data) : m_data(data) {
        LOG_MESSAGE( " ----------- proxy DownloadRecorderProxy" );
    }
    ~DownloadRecorderProxy() {}

    int execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE)
    {
        porting::string url(objectURI);
        LOG_MESSAGE( " ----------- Recording download of: " + url.c_str()  + " status " + porting::lexical_cast<porting::string>(previousStatus) );
        if(previousStatus == ABR_DOWNLOAD_COMPLETE) {
            m_data->recordSuccess(url);
        } else if (previousStatus != ABR_DOWNLOAD_IO_PENDING) {
            m_data->recordFailure(url);
        }
        return previousStatus;
    }

    porting::shared_ptr<DownloadRecorderCommon> getCommonData() const { return m_data; }
};

struct DownloadContentRecorderProxy : DownloadProxy {
private:
    porting::shared_ptr<DownloadRecorderCommon> m_data;
public:
    DownloadContentRecorderProxy() : 
        m_data(new DownloadRecorderCommon()) {
        LOG_MESSAGE( " ----------- proxy DownloadContentRecorderProxy" );
    }
    DownloadContentRecorderProxy(porting::shared_ptr<DownloadRecorderCommon> data) : m_data(data) {
        LOG_MESSAGE( " ----------- proxy DownloadContentRecorderProxy" );
    }
    ~DownloadContentRecorderProxy() {}

    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                    const char* const objectURI,
                                    ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                    const abr_uint64_t* byteRangeOffset = NULL,
                                    const abr_uint64_t* byteRangeLength = NULL,
#endif
                                    enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        porting::string url(objectURI);
        LOG_MESSAGE( " ----------- Recording download of: " + url.c_str()  + " status " + porting::lexical_cast<porting::string>(previousStatus) );
        if(previousStatus == ABR_DOWNLOAD_COMPLETE || previousStatus == ABR_DOWNLOAD_IO_PENDING) {
            m_data->recordSuccess(url);
        } else {
            m_data->recordFailure(url);
        }
        return previousStatus;
    }

    porting::shared_ptr<DownloadRecorderCommon> getCommonData() const { return m_data; }
};

/**
 * Construct correct VOD to Live proxy for given manifest url. eg. m3u8 or ptr
 * @param[in] startTime Zero time for live point, manifest generated based on seconds since this timepoint
 * @param[in] numberOfSegments Number of segments to include in a manifest
 * @param[in] uri Source URI for manifest download
 * @returns Shared pointer to DownloadObjectProxy cast to CallbackProxy
 */
porting::shared_ptr<CallbackProxy> getVodToLiveManifestProxy(const time_t startTime, const int numberOfSegments, const porting::string& uri);

/**
 * Construct correct VOD to Live proxy for given manifest url. eg. m3u8 or ptr
 * @param[in] startTime Zero time for live point, manifest generated based on seconds since this timepoint
 * @param[in] numberOfSegments Number of segments to include in a manifest
 * @param[in] uri Source URI for manifest download
 * @returns pointer to a DownloadObjectProxy
 */
DownloadObjectProxy *getVodToLiveManifestDownloadObjectProxy(const time_t startTime, const int numberOfSegments, const porting::string& uri);

struct ComponentTestsDownloadCyclicObject : public DownloadProxy {

    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                     const char* const objectURI,
                                     ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                     const abr_uint64_t* byteRangeOffset = NULL,
                                     const abr_uint64_t* byteRangeLength = NULL,
#endif
                                     enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
    ~ComponentTestsDownloadCyclicObject();
};

struct DownloadRewriterProxy : DownloadProxy {
    UrlRewriterInterface &m_rewriter;

    DownloadRewriterProxy(UrlRewriterInterface& rewriter);

#ifdef ABR_BYTE_RANGE_SUPPORTED
    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                     const char* const objectURI,
                                     ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                     const abr_uint64_t* byteRangeOffset = NULL,
                                     const abr_uint64_t* byteRangeLength = NULL,
#endif
                                     enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);
#else
    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, enum ABR_DOWNLOAD_STATUS previousStatus);
#endif

    ~DownloadRewriterProxy();
};

struct ComponentTestsDownloadObject : public DownloadObjectProxy {
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus);

    ~ComponentTestsDownloadObject();
};

struct DownloadObjectRewriterProxy : DownloadObjectProxy {
    UrlRewriterInterface &m_rewriter;

    DownloadObjectRewriterProxy(UrlRewriterInterface &rewriter);

    int execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus);

    ~DownloadObjectRewriterProxy();
};


#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

struct ResponseHeaderProxy : DownloadResponseHeaderProxy {
    UrlRedirectionHeaderInterface &m_redirection;

    ResponseHeaderProxy(UrlRedirectionHeaderInterface &redirection);

    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue, ABR_HEADER_PARSE_STATUS previousStatus);

    ~ResponseHeaderProxy();
};
#endif

struct DownloadObjectRedirectorProxy : DownloadObjectProxy {
    UrlRedirectionHeaderInterface &m_header;
public:
    DownloadObjectRedirectorProxy(UrlRedirectionHeaderInterface &header);

    int execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, char **objectData, unsigned long *objectDataLength, enum ABR_DOWNLOAD_STATUS previousStatus);

    ~DownloadObjectRedirectorProxy();
};

struct DownloadRedirectorProxy : DownloadProxy {
    UrlRedirectionHeaderInterface &m_header;

    DownloadRedirectorProxy(UrlRedirectionHeaderInterface &header);

    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                     const char* const objectURI,
                                     ABR_CIRCULAR_BUFFER_ENTRY *objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                     const abr_uint64_t* byteRangeOffset = NULL,
                                     const abr_uint64_t* byteRangeLength = NULL,
#endif
                                     enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE);

    ~DownloadRedirectorProxy();
};

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

struct ComponentTestsResponseHeader : public DownloadResponseHeaderProxy {
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue, ABR_HEADER_PARSE_STATUS previousStatus);

    ~ComponentTestsResponseHeader();
};
#endif

struct ComponentTestsContinueDownloadCyclicObject : public ContinueDownloadProxy {
    enum ABR_DOWNLOAD_STATUS execute (ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize, enum ABR_DOWNLOAD_STATUS previousStatus);
};

struct ComponentTestsFreeCyclicObjectData : public CallbackProxy2<void (*)(ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY* ), ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY*> {
    void execute (ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData);
};



}

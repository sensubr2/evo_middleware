/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "FakeWebServer.h"
#include "FakeWebContent.h"

namespace abr {
    namespace test {

        IContentProvider::Ptr WebServerBase::findDownloader(const std::string& url) {
            if (m_overrideStatusCode == 302 || m_overrideStatusCode == 303 || m_overrideStatusCode == 307 || m_overrideStatusCode == 308) {
                IContentProvider::Ptr result(new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(m_overrideStatusCode));
                reinterpret_cast<ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>*>(result.get())->addCustomHeader("Location", "/self_heal.html");
                m_overrideStatusCode = 0;
                return result;
            } else if (m_overrideStatusCode > 400) {
                return IContentProvider::Ptr(new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(m_overrideStatusCode));
            } else {
                DownloadMap::iterator target = m_downloads.end();
                if (m_missingSegments.find(url) != m_missingSegments.end()) {
                    // ignoring request, blacklisted
                } else {
                    for (DownloadMap::iterator it = m_downloads.begin(); it != m_downloads.end(); ++it) {
                        if (url.find(it->first) == 0) {
                            // first match is the most specific match
                            target = it;
                            break;
                        }
                    }
                }
                if (target == m_downloads.end()) {
                    return IContentProvider::Ptr(new ErrorContentProvider<ABR_ASYNC_RESULT_CANCELLED>(404));
                } else {
                    ++target->second.requestCount;
                    return target->second.provider;
                }
            }
        }
        
        porting::uint32_t WebServerBase::getHitCount(const std::string& url) {
            porting::uint32_t result(0);
            if(m_missingSegments.find(url) == m_missingSegments.end()) {
                for(DownloadMap::iterator it = m_downloads.begin(); it != m_downloads.end(); ++it) {
                    if(url.find(it->first) == 0) {
                        result = it->second.requestCount;
                        break;
                    }
                }
            }
            return result;
        }
            
        struct PoolHandle
        {
            AsyncWebServer* owner;
            Primitive<bool> active;
            ActiveDownloadObject::Ptr activeDownload;

            PoolHandle(AsyncWebServer* o = NULL) : owner(o) {}

            bool hasActiveData() const {
                return activeDownload && activeDownload->transferInProgress();
            }

            bool addDownloadBits(porting::int64_t bits) {
                return hasActiveData() && activeDownload->doTransfer(bits);
            }
        };

        AsyncWebServer::ClientPool::ClientPool(AsyncWebServer* server) {
            for (int i = 0; i < PoolCount; ++i) {
                poolHandle[i] = new PoolHandle(server);
            }
        }
        AsyncWebServer::ClientPool::~ClientPool() {
            for (int i = 0; i < PoolCount; ++i) {
                delete poolHandle[i];
                poolHandle[i] = NULL;
            }
        }

        AsyncWebServer::AsyncWebServer(EventExecutor* ee, ICheckDownloadUrl *checkUrl)
            : m_executor(ee)
            , m_checkDownloadUrl(checkUrl)
            , m_currentNetworkBandwidth(Mbps(100))
        {
            setActiveClient(0);
        }
        
        AsyncWebServer::~AsyncWebServer() {
        }

        void AsyncWebServer::setActiveClient(size_t id) {
            while (id >= m_clients.size()) {
                m_clients.push_back(porting::shared_ptr<ClientPool>(new ClientPool(this)));
            }
            m_activeClient = static_cast<int>(id);
        }

        void AsyncWebServer::setNetworkLatency(DurationMs latency) {
            LOG_LOW("Configuring network latency to " + porting::lexical_cast<porting::string>(latency) + " ms");
            m_networkLatency = latency;
        }

        DurationMs AsyncWebServer::getNetworkLatency() const {
            return m_networkLatency;
        }
        
        void AsyncWebServer::setDownloadRate(BitsPerSecond rate) {
            LOG_LOW("Changing network bandwidth to " + porting::lexical_cast<porting::string>(rate) + " bps");
            m_currentNetworkBandwidth = rate;
        }
        
        BitsPerSecond AsyncWebServer::getDownloadRate() const {
            return m_currentNetworkBandwidth;
        }
        
        /*
         * Have total bandwidth available, how do we split it between multiple parallel downloads?
         *
         * Each simulation step is one millisecond
         * At the start of the step, divide the current network bandwidth (bits/s -> bits/ms) by the number of active downloads (after response received call made, data to be delivered)
         * For each download, add the number of bits from the network to the download bucket, if the total number of bits accumulated reaches the target block size or the end of content
         * then queue dataReceived event for this simulation step
         */
        void AsyncWebServer::step() {
            int activeDownloads = beginStep();

            for (size_t id = 0; id < m_clients.size(); ++id) {
                stepClient(id, activeDownloads);
            }
        }

        int AsyncWebServer::beginStep() {
            int activeDownloads = 0;

            for (size_t id = 0; id < m_clients.size(); ++id) {
                for (int i = 0; i < ClientPool::PoolCount; ++i) {
                    if (m_clients[id]->poolHandle[i]->hasActiveData()) {
                        ++activeDownloads;
                    }
                }
            }
            return activeDownloads;
        }
        void AsyncWebServer::stepClient(size_t id, int activeDownloads) {
            if (activeDownloads > 0) {
                if (m_currentNetworkBandwidth >= 0) {
                    // split the available bandwidth between the current downloads
                    // rounding errors here are assumed to be small
                    // one tick every 1ms
                    const porting::int64_t bitsPerTick = (m_currentNetworkBandwidth) / 1000;
                    const porting::int64_t bitsPerDownload = bitsPerTick / activeDownloads;
                    for (int i = 0; i < ClientPool::PoolCount; ++i) {
                        if (m_clients[id]->poolHandle[i]->addDownloadBits(bitsPerDownload)) {
                            ActiveDownloadObject::queueDataReceived(m_clients[id]->poolHandle[i]->activeDownload);
                        }
                    }
                } else {
                    for (int i = 0; i < ClientPool::PoolCount; ++i) {
                        if (m_clients[id]->poolHandle[i]->hasActiveData()) {
                            ActiveDownloadObject::queueNetworkError(m_clients[id]->poolHandle[i]->activeDownload);
                        }
                    }
                }
            }
        }

        void ActiveDownloadObjectFinishedDownload(ABR_HTTP_HANDLE downloadHandle) {
            PoolHandle* handle = reinterpret_cast<PoolHandle*>(downloadHandle);
            if(handle != NULL) {
                handle->activeDownload.reset();
            }
        }

        
        ABR_HTTP_HANDLE AsyncWebServer::createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) {
            if(supportedUsage != NULL) {
                *supportedUsage = m_usage;
            }
            PoolHandle* handle = NULL;
            switch(memoryPoolType)
            {
            case VideoMemoryPool:
                handle = m_clients[m_activeClient]->poolHandle[0];
                break;
            case AudioMemoryPool:
                handle = m_clients[m_activeClient]->poolHandle[1];
                break;
            case SubtitleMemoryPool:
                handle = m_clients[m_activeClient]->poolHandle[2];
                break;
            default:
                break;
            };
            if(handle != NULL) {
                EXPECT_FALSE(handle->active) << "Multiple calls to create handles for the same pool!";
                handle->active = true;
                return reinterpret_cast<ABR_HTTP_HANDLE>(handle);
            } else {
                return ABR_INVALID_HTTP_HANDLE;
            }
        }

        ABR_ASYNC_ACTION_RESULT AsyncWebServer::destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle)  {
            PoolHandle* handle = reinterpret_cast<PoolHandle*>(downloadHandle);
            EXPECT_NE(static_cast<PoolHandle*>(NULL), handle);
            ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_INVALID_HANDLE;
            if(handle != NULL) {
                EXPECT_TRUE(handle->active) << "Multiple calls to destroy handles for the same pool!";
                handle->active = false;
                result = ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
            }
            return result;
        }

        ABR_ASYNC_ACTION_RESULT AsyncWebServer::freeAsyncMultipleObjectData(ABR_HTTP_HANDLE downloadHandle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
            EXPECT_EQ(MEMORY_POOL, type) << "Should only free memory pool allocations";

            if(type == MEMORY_POOL) {
                for(size_t i = 0; i < objectCount; ++i) {
                    delete [] objectData[i].data;
                }
            }
            return ABR_ASYNC_ACTION_COMPLETED_IMMEDIATELY;
        }

        /**
         * Simple parser for urls
         * Extracts key-value pairs from url into separate structure
         * Format is: "url?key=value&key=value"
         * No support for '&' or '=' characters inside key or value
         */
        class UrlParser
        {
            std::string m_url;
            bool m_hasQueryString;
            std::map<std::string, std::string> m_queryValues;

            enum ParseState
            {
                QUERY_KEY,
                QUERY_EQUALS,
                QUERY_VALUE,
                QUERY_NEXT_KEY
            };

            struct QueryParsing
            {
                std::string::size_type keyStart;
                std::string::size_type keyEnd;
                std::string::size_type valueStart;
                std::string::size_type valueEnd;
                
                ParseState state;

                QueryParsing(std::string::size_type startPos)
                    : keyStart(startPos)
                    , keyEnd(startPos)
                    , valueStart(std::string::npos)
                    , valueEnd(std::string::npos)
                    , state(QUERY_KEY)
                {}

                bool parse(std::string::size_type pos, char ch) {
                    bool getQuery = false;
                    switch(ch)
                    {
                    case '=':
                        state = QUERY_EQUALS;
                        break;
                    case '&':
                        getQuery = true;
                        break;
                    default:
                        switch(state)
                        {
                        case QUERY_KEY:
                            ++keyEnd;
                            break;
                        case QUERY_EQUALS:
                            valueStart = pos;
                            valueEnd = valueStart;
                            state = QUERY_VALUE;
                            break;
                        case QUERY_VALUE:
                            ++valueEnd;
                            break;
                        case QUERY_NEXT_KEY:
                            keyStart = pos;
                            keyEnd = keyStart;
                            valueStart = std::string::npos;
                            valueEnd = std::string::npos;
                            state = QUERY_KEY;
                            break;
                        }
                        break;
                    }
                    return getQuery;
                }

                bool endOfParse() {
                    bool getQuery = true;
                    switch(state)
                    {
                    case QUERY_KEY:
                        ++keyEnd;
                        break;
                    case QUERY_EQUALS:
                        break;
                    case QUERY_VALUE:
                        ++valueEnd;
                        break;
                    case QUERY_NEXT_KEY:
                        getQuery = false;
                        break;
                    }
                    return getQuery;
                }
            };

            void getKeyValue(const std::string& url, QueryParsing& query) {
                std::string key = url.substr(query.keyStart, query.keyEnd - query.keyStart);
                std::string value = (query.valueStart != std::string::npos) ? url.substr(query.valueStart, query.valueEnd - query.valueStart) : std::string();
                m_queryValues[key] = value;
                query.state = QUERY_NEXT_KEY;
            }

        public:
            UrlParser(const char *objectUrl) {
                std::string url = objectUrl;
                std::string::size_type queryPos = url.find('?');
                if(queryPos != std::string::npos) {
                    m_url = url.substr(0, queryPos);
                    m_hasQueryString = true;

                    QueryParsing query(queryPos + 1);
                    for(queryPos = query.keyStart; queryPos < url.size(); ++queryPos) {
                        if(query.parse(queryPos, url[queryPos])) {
                            getKeyValue(url, query);
                        }                        
                    }
                    if(query.endOfParse()) {
                        getKeyValue(url, query);
                    }
                } else {
                    m_url = url;
                    m_hasQueryString = false;
                }
            }

            const std::string& getUrl() const { return m_url; }

            bool hasQueryString() const { return m_hasQueryString; }

            bool hasKey(const std::string& key) const { return m_queryValues.find(key) != m_queryValues.end(); }

            const std::string& getValue(const std::string& key) const {
                static std::string empty;
                std::map<std::string, std::string>::const_iterator it = m_queryValues.find(key);
                return (it != m_queryValues.end()) ? it->second : empty;
            }
        };

        ABR_ASYNC_ACTION_RESULT AsyncWebServer::issueAsyncHttpRequest(ABR_HTTP_HANDLE downloadHandle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
            PoolHandle* handle = reinterpret_cast<PoolHandle*>(downloadHandle);
            EXPECT_NE(static_cast<PoolHandle*>(NULL), handle);
            ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_INVALID_HANDLE;
            if(handle != NULL) {
                EXPECT_EQ(static_cast<ActiveDownloadObject*>(NULL), handle->activeDownload.get());
                if (handle->activeDownload.get() == NULL) {
                    result = ABR_ASYNC_ACTION_PENDING;
                    if (m_checkDownloadUrl->expectedDownload(requestDetails->objectUrl, requestDetails->startPosition, requestDetails->requestSize) != Bad) {
                        UrlParser parser(requestDetails->objectUrl);
                        // Find the download for this url
                        IContentProvider::Ptr obj = findDownloader(parser.getUrl());
                        handle->activeDownload = ActiveDownloadObject::queueDownloadStart(obj, m_executor, this, downloadHandle, type, requestDetails);
                        // If we have a query string, take the values and use them as HTTP Headers
                        if (parser.hasQueryString()) {
                            const std::string licenseHeader = "X-VGDRM-License";
                            if (parser.hasKey(licenseHeader)) {
                                std::string license = parser.getValue(licenseHeader);
                                handle->activeDownload->setHeader(licenseHeader, license);
                            }
                            if (parser.hasKey("pts")) {
                                std::string pts = parser.getValue("pts");
                                handle->activeDownload->setHeader("X-VGDRM-PTS", pts);
                            }
                        }

                        porting::string url = parser.getUrl();
                        if (m_downloadTimingExpectations.size() > 0) {
                            bool found = false;
                            for (unsigned int i = 0; i < m_downloadTimingExpectations.size() && !found; i++) {
                                AbsoluteTimeValue currentTime = m_executor->get();
                                AbsoluteTimeValue expectedTime = m_downloadTimingExpectations[i].expectedTime;
                                if (currentTime == expectedTime ||
                                    (currentTime > expectedTime && (currentTime - expectedTime) < 10) ||
                                    (expectedTime > currentTime && (expectedTime - currentTime) < 10)) {

                                    if (url.find(m_downloadTimingExpectations[i].urlEnd) == (url.length() - m_downloadTimingExpectations[i].urlEnd.length())) {
                                        m_downloadTimingExpectations[i].satisfied = true;
                                        found = true;
                                    }
                                }
                            }
                        }
                    } else {
                        LOG_LOW("Unexpected download: " + requestDetails->objectUrl);
                        ActiveDownloadObject::doDownloadComplete(downloadHandle, requestDetails->context, ABR_ASYNC_RESULT_SERVER_UNREACHABLE, m_executor->get());
                    }
                } else {
                    LOG_LOW("Unexpected download: " + requestDetails->objectUrl);
                    ActiveDownloadObject::doDownloadComplete(downloadHandle, requestDetails->context, ABR_ASYNC_RESULT_SERVER_UNREACHABLE, m_executor->get());
                }
            }
            return result;
        }

        ABR_HEADER_PARSE_STATUS AsyncWebServer::getResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const headerField, const char ** const responseValue) {
            PoolHandle* handle = reinterpret_cast<PoolHandle*>(downloadHandle);
            EXPECT_NE(static_cast<PoolHandle*>(NULL), handle);
            ABR_HEADER_PARSE_STATUS result = ABR_HEADER_MISSING;
            if(handle != NULL) {
                result = handle->activeDownload->getHeader(headerField, responseValue);
            }
            return result;
        }

        ABR_ASYNC_ACTION_RESULT AsyncWebServer::updateAsyncDataReceived(ABR_HTTP_HANDLE downloadHandle) {
            // should we do more here?
            return ABR_ASYNC_ACTION_PENDING;
        }

        ABR_ASYNC_ACTION_RESULT AsyncWebServer::cancelAsyncHttpRequest(ABR_HTTP_HANDLE downloadHandle) {
            PoolHandle* handle = reinterpret_cast<PoolHandle*>(downloadHandle);
            EXPECT_NE(static_cast<PoolHandle*>(NULL), handle);
            ABR_ASYNC_ACTION_RESULT result = ABR_ASYNC_ACTION_INVALID_HANDLE;
            if(handle != NULL && handle->activeDownload) {
                handle->activeDownload->cancel(handle->activeDownload);
                result = ABR_ASYNC_ACTION_PENDING;
            }
            return result;
        }

        void AsyncWebServer::overrideUsage(int newVal) {
            m_usage = newVal;
        }
    } // namespace test
} // namespace abr

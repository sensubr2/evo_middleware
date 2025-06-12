/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FAKEWEBSERVER_H
#define FAKEWEBSERVER_H

#include "AsyncEventTestFramework.h"
#include "FakeAsyncDownloadRequest.h"
#include "HttpAsyncDownloadCallback.h"

namespace abr {

    inline BitsPerSecond Mbps(porting::int64_t mbps) { return static_cast<BitsPerSecond>(1000000 * mbps); }
    inline BitsPerSecond Mbps(int mbps) { return static_cast<BitsPerSecond>(1000000 * mbps); }
    inline BitsPerSecond Mbps(double mbps) { return static_cast<BitsPerSecond>(1000000 * mbps); }
    inline BitsPerSecond Kbps(porting::int64_t kbps) { return static_cast<BitsPerSecond>(1000 * kbps); }
    inline BitsPerSecond Kbps(int kbps) { return static_cast<BitsPerSecond>(1000 * kbps); }
    inline BitsPerSecond Kbps(double kbps) { return static_cast<BitsPerSecond>(1000 * kbps); }

    namespace test {
        /**
         * Comparison object that sorts longer strings before shorter strings
         */
        struct SortLongestStringFirst {
            bool operator()(const std::string& a, const std::string& b) const {
                if(a.size() > b.size()) {
                    return true;
                } else if(a.size() == b.size()) {
                    return a < b;
                } else {
                    return false;
                }
            }
        };

        /**
         * Structure to hold data about download entry
         */
        struct DownloadInfo {
            IContentProvider::Ptr provider;
            porting::uint32_t requestCount;

            DownloadInfo(IContentProvider::Ptr contentProvider)
                : provider(contentProvider)
                , requestCount(0)
            {}
        };

        struct DownloadTimingExpectation {
            Primitive<AbsoluteTimeValue, 0> expectedTime;
            porting::string urlEnd;
            Primitive<bool, false> satisfied;

            DownloadTimingExpectation(AbsoluteTimeValue time, porting::string url)
                : expectedTime(time)
                , urlEnd(url) {}
        };

        class WebServerBase
        {
            typedef std::map<std::string, DownloadInfo, SortLongestStringFirst> DownloadMap;
            DownloadMap m_downloads;
            typedef std::set<porting::string> SegSet;
            SegSet m_missingSegments;
            Primitive<bool, true> m_sendContentLength;
            Primitive<int, 0> m_overrideStatusCode;
        public:
            porting::vector<DownloadTimingExpectation> m_downloadTimingExpectations;
            virtual void setNetworkLatency(DurationMs latency) = 0;
            virtual DurationMs getNetworkLatency() const = 0;
            virtual void setDownloadRate(BitsPerSecond rate) = 0;
            virtual BitsPerSecond getDownloadRate() const = 0;
            /// Moves the network simulation along by 1ms, delivering some proportion of the network bandwidth to all active downloads
            virtual void step() = 0;

            void setMissingSegments(const SegSet& segs) {
                m_missingSegments = segs;
            }

            void setServerConfigNoContentLength() {
                m_sendContentLength = false;
            }
            bool serverSendsContentLength() const {
                return m_sendContentLength;
            }
            void setServerOverrideStatus(int statusCode) {
                m_overrideStatusCode = statusCode;
            }

            void addDownload(porting::string urlMatch, IContentProvider::Ptr object) {
                DownloadInfo info(object);
                SegSet::iterator iter = m_missingSegments.find(urlMatch);
                if (iter == m_missingSegments.end()) {
                    m_downloads.insert(m_downloads.end(), DownloadMap::value_type(urlMatch.c_str(), info));
                }
            }

            void addDownloadTimingExpectation(const DownloadTimingExpectation &e) {
                 m_downloadTimingExpectations.push_back(e);
            }

            bool checkDownloadTimings() {
                bool allSatisfied = true;
                if (m_downloadTimingExpectations.size() > 0) {
                    for (unsigned int i = 0; i < m_downloadTimingExpectations.size() && allSatisfied; i++) {
                        if (!m_downloadTimingExpectations[i].satisfied) {
                            allSatisfied = false;
                        }
                    }
                }
                return allSatisfied;
            }

            IContentProvider::Ptr findDownloader(const std::string& url);

            porting::uint32_t getHitCount(const std::string& url);
        };

        struct PoolHandle;
        /**
         * Class that simulates all network interactions
         * Provides simulation of network bandwidth limits, spreading a per-millisecond allowance across all active downloads
         */
        class AsyncWebServer : public WebServerBase, public ::HttpAsyncDownloadClient
        {
            friend void ActiveDownloadObjectFinishedDownload(ABR_HTTP_HANDLE downloadHandle);

            EventExecutor* m_executor;
            ICheckDownloadUrl* m_checkDownloadUrl;
            BitsPerSecond m_currentNetworkBandwidth;
            Primitive<DurationMs, 50> m_networkLatency;

            struct ClientPool : private porting::noncopyable
            {
                static const int PoolCount = 3;
                PoolHandle* poolHandle[PoolCount];

                ClientPool(AsyncWebServer* server);
                ~ClientPool();
            };
            porting::vector<porting::shared_ptr<ClientPool> > m_clients;
            Primitive<int> m_activeClient;
            Primitive<int> m_usage;
        public:
            AsyncWebServer(EventExecutor* ee, ICheckDownloadUrl *checkUrl);
            ~AsyncWebServer();

            /**
             * Support multiple client sessions
             * @param id Number of the current client session 0-N
             * Mainly affects createAsyncHttpContentDownload, which will return handles for the currently active client
             */
            void setActiveClient(size_t id);

            // WebServerBase
            virtual void setNetworkLatency(DurationMs latency);
            virtual DurationMs getNetworkLatency() const;
            virtual void setDownloadRate(BitsPerSecond rate);
            virtual BitsPerSecond getDownloadRate() const;
            /**
             * Moves the network simulation along by 1ms, delivering some proportion of the network bandwidth to all active downloads
             * Equivalent to:
             *   int downloads = beginStep();
             *   for(int id = 0; id < m_clients.size(); ++id){ stepClient(id, downloads); }
             */
            virtual void step();

            /**
             * @returns total number of active downloads across all clients
             */
            virtual int beginStep();
            /**
             * Moves the network simulation along for the given client
             * @param id Client identifier 0-N
             * @param activeDownloads Number of downloads reported by beginStep()
             */
            virtual void stepClient(size_t id, int activeDownloads);

            void overrideUsage(int newVal);

            // HttpAsyncDownloadClient
            
            virtual ABR_HTTP_HANDLE createAsyncHttpContentDownload(const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage);
            virtual ABR_ASYNC_ACTION_RESULT destroyAsyncHttpContentDownload(ABR_HTTP_HANDLE downloadHandle);
            virtual ABR_ASYNC_ACTION_RESULT issueAsyncHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails);
            virtual ABR_HEADER_PARSE_STATUS getResponseHeader(ABR_HTTP_HANDLE handle, const char *const headerField, const char ** const responseValue);
            virtual ABR_ASYNC_ACTION_RESULT updateAsyncDataReceived(ABR_HTTP_HANDLE handle);
            virtual ABR_ASYNC_ACTION_RESULT cancelAsyncHttpRequest(ABR_HTTP_HANDLE handle);
            virtual ABR_ASYNC_ACTION_RESULT freeAsyncMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount);

        };

    } // namespace test
} //namespace abr

#endif // FAKEWEBSERVER_H

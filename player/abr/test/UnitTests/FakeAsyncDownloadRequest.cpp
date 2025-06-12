/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "FakeAsyncDownloadRequest.h"
#include "FakeWebServer.h"
#include "ITransferHandler.h"

namespace abr {
    namespace test {

        porting::string ActiveDownloadObject::getContentLength(const IContentProvider::Ptr& contentProvider, abr_uint64_t requestSize) {
            const abr_uint64_t totalContentLength = contentProvider->getContentLength();
            if(totalContentLength == 0) {
                return porting::string();
            } else {
                abr_uint64_t contentLength = totalContentLength;
                if(requestSize != 0) {
                    if(requestSize < totalContentLength) {
                        contentLength = requestSize;
                    }
                }
                return porting::lexical_cast<porting::string>(contentLength);
            }
        }

        ActiveDownloadObject::ActiveDownloadObject(const IContentProvider::Ptr& contentProvider, EventExecutor* ee, const WebServerBase* webServer, ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails)
            : m_contentProvider(contentProvider)
            , m_executor(ee)
            , m_handle(handle)
            , m_context(requestDetails->context)
            , m_allocateData(type == MEMORY_POOL)
            , m_objectUrl(requestDetails->objectUrl)
            , m_startPosition(requestDetails->startPosition)
            , m_requestSize(requestDetails->requestSize)
            , m_alreadyProvided(0)
        {
            if (webServer->serverSendsContentLength()) {
                setHeader("Content-Length", getContentLength(contentProvider, requestDetails->requestSize).c_str());
            }
            m_contentProvider->setExtraHeaders(*this);
            // hacky log message to help LogParser script generate nice graphs
            LOG_MILESTONE("Making callback AbrAsyncIssueHttpRequest(01234567, "
                + porting::lexical_cast<porting::string>(m_handle)
                + ((type == MEMORY_POOL) ? porting::string(", MEMORY_POOL") : porting::string(", INTERMEDIATE_BUFFER"))
                );
        }

        struct TriggerResponseReceived : public Event
        {
            ActiveDownloadObject::Ptr m_download;

            TriggerResponseReceived(const ActiveDownloadObject::Ptr& download, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_download(download)
            {}

            virtual void operator()() {
                m_download->responseReceived(m_download);
            }
        };

        struct TriggerTransferComplete : public Event
        {
            ActiveDownloadObject::Ptr m_download;

            TriggerTransferComplete(const ActiveDownloadObject::Ptr& download, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_download(download)
            {}

            virtual void operator()() {
                m_download->transferComplete(m_download);
            }
        };

        struct TriggerDataReceived : public Event
        {
            ActiveDownloadObject::Ptr m_download;

            TriggerDataReceived(const ActiveDownloadObject::Ptr& download, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_download(download)
            {}

            virtual void operator()() {
                m_download->dataReceived(m_download);
            }
        };

        ActiveDownloadObject::Ptr ActiveDownloadObject::queueDownloadStart(const IContentProvider::Ptr& contentProvider, EventExecutor* ee, const WebServerBase * webServer, ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
            IContentProvider::Ptr clonedProvider = contentProvider ? contentProvider->clone() : contentProvider;
            AbsoluteTimeValue responseTime = ee->get() + webServer->getNetworkLatency();

            if(clonedProvider) {
                clonedProvider->startingDownloadRequest(ee->get(), requestDetails->objectUrl);
                if (clonedProvider->noLatency()) {
                    // errors have shorter response times!
                    responseTime = ee->get() + 1;
                }
            }

            porting::shared_ptr<ActiveDownloadObject> download(new ActiveDownloadObject(clonedProvider, ee, webServer, handle, type, requestDetails));
            porting::shared_ptr<TriggerResponseReceived> response(new TriggerResponseReceived(download, responseTime));
            ee->addEvent(response);
            return download;
        }

        void ActiveDownloadObject::queueDataReceived(const Ptr& download) {
            porting::shared_ptr<TriggerDataReceived> update(new TriggerDataReceived(download, download->m_executor->get()));
            download->m_executor->addEvent(update);
        }

        void ActiveDownloadObject::queueNetworkError(const ActiveDownloadObject::Ptr& download) {
            if(!download->m_complete && !download->m_cancelled) {
                porting::shared_ptr<TriggerTransferComplete> response(new TriggerTransferComplete(download, download->m_executor->get()));
                download->m_networkError = true;
                download->m_cancelled = true;
                download->m_executor->addEvent(response);
            }
        }

        void ActiveDownloadObject::requestDataBlock(const Ptr& self, int byteCount) {
            if(requestTransferOfBlock(8 * byteCount)) {
                // Immediately receive some more data
                queueDataReceived(self);
            } else {
                // data will be transferred at a later time once the network bandwidth simulation indicates it should
            }
        }
        
        void ActiveDownloadObject::responseReceived(const ActiveDownloadObject::Ptr& self) {
            // do AbrAsyncHttpResponseReceived
            if (!m_cancelled) {
                const int statusCode = m_contentProvider ? m_contentProvider->getResponseStatusCode() : 0;
                const size_t blockSize = reinterpret_cast<abr::ITransferHandler*>(m_context)->responseReceived(m_handle, statusCode, m_executor->get());
                const size_t contentBlockSize = m_contentProvider ? m_contentProvider->getNextPieceSize(m_startPosition, m_requestSize, m_alreadyProvided) : 0;
                if(blockSize == 0 || contentBlockSize == 0) {
                    porting::shared_ptr<TriggerTransferComplete> response(new TriggerTransferComplete(self, m_executor->get()));
                    m_cancelled = true;
                    m_executor->addEvent(response);
                } else {
                    requestDataBlock(self, contentBlockSize);
                }
            }
        }

        void ActiveDownloadObject::setHeader(const std::string& headerField, const std::string& headerValue) {
            m_headers[headerField] = headerValue;
        }

        ABR_HEADER_PARSE_STATUS ActiveDownloadObject::getHeader(const std::string& headerField, const char ** const responseValue) {
            std::map<std::string, std::string>::const_iterator it = m_headers.find(headerField);
            if(it != m_headers.end()) {
                if(responseValue != NULL) {
                    *responseValue = it->second.c_str();
                }
                return ABR_HEADER_PRESENT;
            } else {
                return ABR_HEADER_MISSING;
            }
        }

        void ActiveDownloadObject::dataReceived(const ActiveDownloadObject::Ptr& self) {
            const AbsoluteTimeValue now =  m_executor->get();
            // do AbrAsyncHttpDataReceived
            if(m_contentProvider) {
                ABR_HTTP_TRANSFER_PIECE piece = m_contentProvider->getNextPiece(m_allocateData, m_startPosition, m_requestSize, m_alreadyProvided);
                reinterpret_cast<abr::ITransferHandler*>(m_context)->dataReceived(m_handle, &piece, ABR_ASYNC_PROGRESS_IO_PENDING, now);

                m_alreadyProvided += piece.dataByteCount;
                if(m_contentProvider->gotAllData(m_requestSize, m_alreadyProvided)) {
                    porting::shared_ptr<TriggerTransferComplete> response(new TriggerTransferComplete(self, now));
                    m_executor->addEvent(response);
                } else {
                    const size_t contentBlockSize = m_contentProvider->getNextPieceSize(m_startPosition, m_requestSize, m_alreadyProvided);
                    requestDataBlock(self, contentBlockSize);
                }
            } else {
                porting::shared_ptr<TriggerTransferComplete> response(new TriggerTransferComplete(self, now));
                m_executor->addEvent(response);
            }
        }

        void ActiveDownloadObject::cancel(const ActiveDownloadObject::Ptr& self) {
            if(!m_complete && !m_cancelled) {
                porting::shared_ptr<TriggerTransferComplete> response(new TriggerTransferComplete(self, m_executor->get()));
                m_cancelled = true;
                m_executor->addEvent(response);
            }
        }

        void ActiveDownloadObject::doDownloadComplete(ABR_HTTP_HANDLE downloadHandle, ABR_HTTP_REQUEST_CONTEXT context, ABR_ASYNC_RESULT result, AbsoluteTimeValue now) {
            //do AbrAsyncTransferComplete
            reinterpret_cast<abr::ITransferHandler*>(context)->checkTransferComplete();
            reinterpret_cast<abr::ITransferHandler*>(context)->transferComplete(downloadHandle, result, now);
        }

        porting::string getResultString(ABR_ASYNC_RESULT result) {
            switch(result)
            {
            case ABR_ASYNC_RESULT_COMPLETE:
                return "ABR_ASYNC_RESULT_COMPLETE";
            case ABR_ASYNC_RESULT_CANCELLED:
                return "ABR_ASYNC_RESULT_CANCELLED";
            case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
                return "ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE";
            case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
                return "ABR_ASYNC_RESULT_SERVER_UNREACHABLE";
            case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
                return "ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED";
            case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
                return "ABR_ASYNC_RESULT_PROXY_UNREACHABLE";
            default:
                return "ABR_ASYNC_RESULT_UNKNOWN";
            }
        };

        void ActiveDownloadObject::transferComplete(const ActiveDownloadObject::Ptr& self) {
            if(!m_complete) {
                // hacky log message to help LogParser script generate nice graphs
                const ABR_ASYNC_RESULT transferResult = m_cancelled ? ( m_networkError ? ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE : ABR_ASYNC_RESULT_CANCELLED ) : 
                    (m_contentProvider ? m_contentProvider->getTransferResult() : ABR_ASYNC_RESULT_SERVER_UNREACHABLE);
                LOG_MILESTONE("Received call AbrAsyncTransferComplete(01234567, "
                    + porting::lexical_cast<porting::string>(m_handle)
                    + ", abcd, " + getResultString(transferResult) + ")"
                    );
                doDownloadComplete(m_handle, m_context, transferResult, m_executor->get());
                // not queued for any further events so unregister from webserver, will trigger self-destruction
                ActiveDownloadObjectFinishedDownload(m_handle);
                m_complete = true;
            }
        }
    } // namespace test
} // namespace abr

/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "CopyTransferHandler.h"
#include "ContentEvents.h"

namespace abr {

    CopyTransferHandler::CopyTransferHandler(const HttpHandleWrapper::Ptr& handle, porting::auto_ptr<TimeoutModel> model, IEventQueue& eventQueue, IDocumentRequesterProgressNotificator* notificator, porting::uint64_t maximumAllowedDownloadSize, porting::shared_ptr<porting::vector<porting::string> > additionaPrivateHeaders)
        // The CopyTransferHandler will never be used in fetching iframes, so pass in generic values
        : TransferHandler(handle, model, trick_mode::TrickModeConfiguration(), 1000)
        , m_eventQueue(eventQueue)
        , m_progressNotificator(notificator)
        , m_maximumSupportedDocumentSize(maximumAllowedDownloadSize)
        , m_additionalPrivateHeaders(additionaPrivateHeaders)
    {
        m_downloadObjectType = ABR_DOWNLOAD_MANIFEST;
    }

    bool CopyTransferHandler::processSuccessful(ABR_HTTP_HANDLE handle, const AbsoluteTimeValue arrivedTime) {
        bool downloadAllowed = true;
        porting::string contentLength;
        porting::string headerValue;

        if(getResponseHeader(CONTENT_LENGTH, contentLength)) {
            long expectedDownloadSize = porting::lexical_cast<long>(contentLength);
            m_contentLength = expectedDownloadSize;
            if (m_contentLength > m_maximumSupportedDocumentSize) {
                LOG_ERROR("Download is too large, maximum allowed is " + porting::lexical_cast<porting::string>(m_maximumSupportedDocumentSize)
                          + ", content length is " + porting::lexical_cast<porting::string>(m_contentLength)
                          + ", replacing original status code " + porting::lexical_cast<porting::string>(m_lastStatusCode) + " with ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY");
                m_lastStatusCode = RepresentAbrStatus::asHttpStatus(ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY);
                downloadAllowed = false;
            } else {
                m_document.reserve(expectedDownloadSize);
            }
        }

        if (m_additionalPrivateHeaders) {
            for (porting::vector<porting::string>::const_iterator iterHeaders = m_additionalPrivateHeaders->begin(); iterHeaders != m_additionalPrivateHeaders->end(); ++iterHeaders) {
                if(getResponseHeader(iterHeaders->c_str(), headerValue)) {
                    if (!headerValue.empty()) {
                        if (!m_customPrivateHeaders) {
                            // Because make_shared is not exposed through porting we have to create the vector on a local shared pointer
                            // and then assign it the global rather do it all in one operation. If we're lucky the compiler might
                            // optimise this anyway!
                            porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > privateHeaders (new porting::vector<porting::pair<porting::string, porting::string> >);
                            m_customPrivateHeaders = privateHeaders;
                        }
                        m_customPrivateHeaders->push_back(porting::make_pair(*iterHeaders, headerValue));
                        headerValue.clear();
                    }
                }
            }
        }

        return downloadAllowed;
    }

    bool CopyTransferHandler::beginTransfer(const AbsoluteTimeValue& currentTime) {
        m_combinedDataByteCount = 0;
        m_textValidator.reset();
        m_customPrivateHeaders.reset();

        ABR_ASYNC_ACTION_RESULT ret = issueRequest(currentTime, INTERMEDIATE_BUFFER, HttpCompressionGzip);
        if(ret != ABR_ASYNC_ACTION_PENDING) {
            LOG_ERROR("Failed to issue request (got result=" + porting::lexical_cast<porting::string>(ret) + ") triggering download failure");
            transferComplete(m_httpClientHandle->getHttpHandle(), ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE, currentTime);
        }
        return (ret == ABR_ASYNC_ACTION_PENDING);
    }

    bool CopyTransferHandler::failTransfer(const AbsoluteTimeValue& currentTime, ABR_ASYNC_RESULT reason, const int statusCode) {
        if (m_transferInProgress) {
            LOG_ERROR("This handler has alredy been initialized and is in progress, cannot begin again");
        } else {
            LOG_ERROR("Request to trigger download failure");
            m_textValidator.reset();
            prepareForNewRequest(currentTime, HttpCompressionIdentity);
            if (reason == ABR_ASYNC_RESULT_CANCELLED) {
                m_lastStatusCode = statusCode;
            }
            transferComplete(m_httpClientHandle->getHttpHandle(), reason, currentTime);
        }
        return !m_transferInProgress;
    }

    void CopyTransferHandler::dataReceived(ABR_HTTP_HANDLE handle,
                                            ABR_HTTP_TRANSFER_PIECE *objectData,
                                            ABR_ASYNC_TRANSFER_PROGRESS status,
                                            const AbsoluteTimeValue arrivedTime) {
        // Local copy of objectData->dataByteCount, set if objectData is not NULL
        size_t dataByteCount = 0;
        if(objectData != NULL) {
            dataByteCount = objectData->dataByteCount;
            if(m_lastStatusCode == 0) {
                // This indicates the HttpClient is broken in some way,
                // all http requests should provide headers before any data is received
                LOG_ASSERT_ALWAYS("Got data before response headers were received - ignoring");
            } else if (!m_expectResponse) {
                LOG_WARNING("Got data when we rejected the response - ignoring");
            } else {
                // don't count space as allocated?
                const char * const data = reinterpret_cast<const char * const>(objectData->data);
                porting::uint64_t newLength = m_document.size() + objectData->dataByteCount;
                const bool documentTooLarge = (newLength > m_maximumSupportedDocumentSize);

                if (!documentTooLarge && !m_textValidator.addData(data, data + dataByteCount)) {
                    m_document.insert(m_document.end(), data, data + dataByteCount);
                } else {
                    if (documentTooLarge) {
                        // Overlarge document
                        // trigger failure that results in ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY
                        LOG_ERROR("Download is too large, maximum allowed is " + porting::lexical_cast<porting::string>(m_maximumSupportedDocumentSize) 
                                  + ", received " + porting::lexical_cast<porting::string>(newLength) + " so far"
                                  +", replacing original status code " + porting::lexical_cast<porting::string>(m_lastStatusCode) + " with ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY");
                        m_lastStatusCode = RepresentAbrStatus::asHttpStatus(ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY);
                    } else {
                        // binary data or invalid unicode or embedded nulls
                        // trigger failure that results in ABR_STATUS_POINTER_FILE_CORRUPT
                        LOG_ERROR("Detected invalid text data, replacing original status code " + porting::lexical_cast<porting::string>(m_lastStatusCode) + " with ABR_STATUS_POINTER_FILE_CORRUPT");
                        m_lastStatusCode = RepresentAbrStatus::asHttpStatus(ABR_STATUS_POINTER_FILE_CORRUPT);
                    }
                    porting::shared_ptr<ECancelSingleTransfer> event(new ECancelSingleTransfer(m_httpClientHandle->getPool(), m_httpClientHandle->getCurrentRequestId()));
                    m_eventQueue.queueEvent(event);

                    m_expectResponse = false;
                    m_document.clear();
                }
            }
        }
        m_totalDownloadedSize += dataByteCount;
        m_combinedDataByteCount += dataByteCount;
        // check timeout
        if (status != ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME) {
            if(m_timeoutModel->dataReceived(arrivedTime, m_combinedDataByteCount)) {
                LOG_ERROR("Timing out");
                porting::shared_ptr<ECancelSingleTransfer> event(new ECancelSingleTransfer(m_httpClientHandle->getPool(), m_httpClientHandle->getCurrentRequestId()));
                m_eventQueue.queueEvent(event);
            }
            m_combinedDataByteCount = 0;
        } else {
            m_combinedDataByteCount = dataByteCount;
        }
    }

    void CopyTransferHandler::transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
        BitsPerSecond transferRate = 0;
        ABR_ASYNC_RESULT finalReason = TransferHandler::transferFinished(reason, arrivedTime, transferRate);
        
        if(!m_location.empty()) {
            // update requester with new location
            porting::shared_ptr<ETransferRedirected> event(
                new ETransferRedirected(m_httpClientHandle->getPool(), m_location, m_httpClientHandle, this)
                );
            m_eventQueue.queueEvent(event);
        } else {
            if (!m_document.empty()) {
                if (m_textValidator.endOfData()) {
                    // ending with broken unicode
                    // trigger failure that results in ABR_STATUS_POINTER_FILE_CORRUPT
                    LOG_ERROR("Detected invalid text data at end of file, replacing original status code " + porting::lexical_cast<porting::string>(m_lastStatusCode) + " with ABR_STATUS_POINTER_FILE_CORRUPT");
                    m_document.clear();
                    m_lastStatusCode = RepresentAbrStatus::asHttpStatus(ABR_STATUS_POINTER_FILE_CORRUPT);
                    reason = ABR_ASYNC_RESULT_CANCELLED;
                }
            }
            if(finalReason == ABR_ASYNC_RESULT_COMPLETE) {
                // update requester with document
                porting::shared_ptr<EDocumentTransferComplete> event(
                    new EDocumentTransferComplete(m_httpClientHandle->getPool(), arrivedTime, m_lastStatusCode, urlState(), m_document, m_progressNotificator)
                    );
                m_eventQueue.queueEvent(event);
            } else {
                // update requester with failure
                porting::shared_ptr<EDocumentTransferFailed> event(
                    new EDocumentTransferFailed(m_httpClientHandle->getPool(), arrivedTime, finalReason, m_lastStatusCode, urlState(), m_progressNotificator)
                    );
                m_eventQueue.queueEvent(event);
            }
        }
        m_document.clear();
    }
} // namespace abr // LCOV_EXCL_LINE

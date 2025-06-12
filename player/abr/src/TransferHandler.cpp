/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "TransferHandler.h"
#include "ContentEvents.h"

namespace abr {

    const char * const TransferHandler::CONTENT_LENGTH = "Content-Length";
    const char * const TransferHandler::LOCATION = "Location";
    const char * const TransferHandler::DATE = "Date";
    const char * const TransferHandler::LAST_MODIFIED = "Last-Modified";
    const char * const TransferHandler::X_BITRATE = "X-Bitrate";
    const char * const TransferHandler::X_VGDRM_License = "X-VGDRM-License";
    const char * const TransferHandler::X_VGDRM_PTS = "X-VGDRM-PTS";
    const char * const TransferHandler::X_VGConnect_IV = "X-VGConnect-IV";
    const char * const TransferHandler::X_HN_Discontinuity = "X-HN-Discontinuity";

    bool TransferHandler::getResponseHeader(const char * const headerName, porting::string& headerValue) {
        bool result = false;
        const char *value = NULL;
        if(ABR_HEADER_PRESENT == m_httpClientHandle->getResponseHeader(headerName, &value)) {
            headerValue.assign(value);
            result = true;
        } else {
            headerValue.clear();
        }
        return result;
    }

    bool TransferHandler::processRedirection(ABR_HTTP_HANDLE handle, const int statusCode) {
        switch(statusCode) {
        case 301: // Moved Permanently
        case 302: // Found
        case 303: // See Other
        case 307: // Temporary Redirect
        case 308: // Permanent Redirect
            // get redirect location
            if(!getResponseHeader(LOCATION, m_location) || m_location.empty()) {
                LOG_ERROR("Got redirect response code but no redirect location!");
            }
            break;
        case 304: // Not Modified
        case 305: // Use Proxy
        default:
            break;
        }
        return false;
    }

    bool TransferHandler::filterStatusCode(const AbsoluteTimeValue& arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {
        bool continueTransfer = false;
        if(statusCode >= 100 && statusCode <= 199) {
            // Informational
            continueTransfer = true;
        } else if(statusCode >= 200 && statusCode <= 299) {
            // Successful
            continueTransfer = processSuccessful(handle, arrivedTime);
        } else if(statusCode >= 300 && statusCode <= 399) {
            // Redirection
            continueTransfer = processRedirection(handle, statusCode);
        } else if(statusCode >= 400 && statusCode <= 499) {
            // Client Error
            continueTransfer = false;
        } else if(statusCode >= 500 && statusCode <= 599) {
            // Server Error
            continueTransfer = false;
        } else {
            // Unknown Error
            continueTransfer = false;
        }
        if(continueTransfer && m_timeoutModel->restartAndCheckTimeout(arrivedTime, m_expectedDownloadSize)) {
            LOG_ERROR("Timing out");
            continueTransfer = false;
        }
        return continueTransfer;
    }

    size_t TransferHandler::responseReceived(ABR_HTTP_HANDLE handle, const int statusCode, const AbsoluteTimeValue arrivedTime) {
        // We cavalierly mix up the handle from the callback and the handle we used in the original request
        // They should be the same handle, but lets make sure
        LOG_ASSERT(handle == m_httpClientHandle->getHttpHandle(), "Response received with unexpected handle");
        m_lastStatusCode = statusCode;
        m_requestLatency = arrivedTime - m_startTime;
        // In trick modes, if we are spending over half our desired frame retrieval time doing nothing log that we have a latancy issue
        if (m_trickmode.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME && m_requestLatency > m_minTimeBetweenIframes / 2) {
            LOG_WARNING("Large latency of " + porting::lexical_cast<porting::string>(m_requestLatency) + " can impact trick mode performance");
        }
        if (!getResponseHeader(DATE, m_dateHeader)) {
            LOG_LOW("Header 'DATE' is not found.");
        }
        if (!getResponseHeader(LAST_MODIFIED, m_lastModifiedHeader)) {
            LOG_LOW("Header 'LAST_MODIFIED' is not found.");
        }
        if (filterStatusCode(arrivedTime, handle, statusCode)) {
            m_expectResponse = true;
            return m_blockSize;
        } else {
            m_expectResponse = false;
            return 0;
        }
    }

    void TransferHandler::prepareForNewRequest(const AbsoluteTimeValue currentTime, HttpCompressionRequirement compression) {
        m_location.clear();
        m_dateHeader.clear();
        m_lastModifiedHeader.clear();
        if (m_customPrivateHeaders) {
            m_customPrivateHeaders->clear();
        }
        m_transferInProgress = true;
        m_lastStatusCode = 0;
        m_expectResponse = false;
        m_contentLength = 0;
        m_expectedDownloadSize = 0;
        m_totalDownloadedSize = 0;
        m_startTime = currentTime;
        m_requestLatency = 0;
        m_compressionRequested = (compression == HttpCompressionGzip);
        m_internalCancelFragmentSizeIssue = false;
    }

    ABR_ASYNC_ACTION_RESULT TransferHandler::issueRequest(const AbsoluteTimeValue currentTime, OBJECT_TYPE type, HttpCompressionRequirement compression) {
        prepareForNewRequest(currentTime, compression);

        startingNewRequest();

        DOWNLOAD_REQUEST_DETAIL request = {NULL};
        request.context = reinterpret_cast<ABR_HTTP_REQUEST_CONTEXT>(static_cast<ITransferHandler*>(this));
        request.objectUrl = m_redirectionState.m_tokenisedUri.c_str();
        request.startPosition = m_redirectionState.m_byteRange.getOffset();
        request.requestSize = m_redirectionState.m_byteRange.getLength();
        request.initialPadding = m_redirectionState.m_byteRange.getPadding();
        request.contentEncoding = compression;
        request.referenceId = !m_redirectionState.m_referenceId.empty() ? m_redirectionState.m_referenceId.c_str() : NULL;
        request.requestType = m_downloadObjectType;
        return m_httpClientHandle->issueAsyncHttpRequest(type, &request);
    }

    ABR_ASYNC_RESULT TransferHandler::transferFinished(ABR_ASYNC_RESULT reason, AbsoluteTimeValue finishedTime, BitsPerSecond &transferRate) {
        LOG_ASSERT(m_transferInProgress, "Got transfer finished notification but there was no transfer in progress?");
        m_transferInProgress = false;

        LOG_MESSAGE("Request completed (reason: " + porting::lexical_cast<porting::string>(reason) + ", status code: " + porting::lexical_cast<porting::string>(m_lastStatusCode) + "), total data received: " + porting::lexical_cast<porting::string>(m_totalDownloadedSize)
            + ((m_expectedDownloadSize > 0 && m_expectedDownloadSize != m_totalDownloadedSize) ?
                (porting::string(" (expected: ") + porting::lexical_cast<porting::string>(m_expectedDownloadSize) + porting::string(")")): porting::string(""))
            + ", elapsed time: " + porting::lexical_cast<porting::string>(m_timeoutModel->elapsed(finishedTime))
            + ", initial latency: " + porting::lexical_cast<porting::string>(m_requestLatency)
            + (!m_dateHeader.empty() ? (porting::string(", Date header: ") +  m_dateHeader) : porting::string(""))
            + (!m_lastModifiedHeader.empty() ? (porting::string(", Last-Modified header: ") + m_lastModifiedHeader) : porting::string("")));

        ABR_ASYNC_RESULT finalReason = reason;
        switch (reason)
        {
        case ABR_ASYNC_RESULT_COMPLETE:
        {
            bool failRequest = false;
            if (m_lastStatusCode == 0) {
                LOG_ERROR("Got transfer complete before response headers were received");
                failRequest = true;
            } else if (!m_expectResponse) {
                LOG_LOW("Requested cancellation");
                failRequest = true;
            } else if ((m_lastStatusCode == 203) && (m_totalDownloadedSize == 0)) {
                // seen with transparant proxy within Cisco network
                LOG_WARNING("Received 203 (Non-Authoritative Information) response with no data, not trustworth");
                failRequest = true;
            } else if (m_contentLength > 0 && (m_totalDownloadedSize != m_contentLength)) {
                if (!m_compressionRequested) {
                    LOG_ERROR("Content-Length listed " + porting::lexical_cast<porting::string>(m_contentLength) + " bytes but received " + porting::lexical_cast<porting::string>(m_totalDownloadedSize) + " bytes");
                    failRequest = true;
                } else {
                    // If the server sent us compressed data, the Content-Length header should be smaller than the decompressed content
                    // We require the HttpClient to decompress the data for us so the download size should always be larger
                    // We could calculate the compression ratio here to see how much it helps
                    // Note that only playlists and manifests are requested with compression, so it does not affect bandwidth calculations
                    LOG_MESSAGE("Asked for compression: Content-Length listed " + porting::lexical_cast<porting::string>(m_contentLength) + " bytes but received " + porting::lexical_cast<porting::string>(m_totalDownloadedSize) + " bytes");
                }
            }

            if (!failRequest && m_redirectionState.m_byteRange.isValid()) {
                if (m_totalDownloadedSize != m_redirectionState.m_byteRange.getLength()) {
                    // presumably possible if the original byte-range didn't match the available content
                    LOG_WARNING("Http Server providing different length than requested? " + porting::lexical_cast<porting::string>(m_totalDownloadedSize) + " instead of " + porting::lexical_cast<porting::string>(m_redirectionState.m_byteRange.getLength()))
                }
            }

            if(failRequest) {
                LOG_WARNING("Unexpected success response, converting to 500");
                finalReason = ABR_ASYNC_RESULT_CANCELLED;
                m_lastStatusCode = 500;
            }
            break;
        }
        case  ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
        case  ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
        case  ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
        {
            if (m_lastStatusCode != 0) {
                if (m_lastStatusCode < 300) {
                    LOG_WARNING("Unexpected completion reason after response headers received, converting to cancelled");
                    finalReason = ABR_ASYNC_RESULT_CANCELLED;
                } else {
                    LOG_WARNING("Unexpected completion reason after response headers received");
                }
            }
            break;
        }
        case  ABR_ASYNC_RESULT_CANCELLED:
        case  ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
        default:
            break;
        }

        if (finalReason == ABR_ASYNC_RESULT_COMPLETE) {
            transferRate = m_timeoutModel->transferComplete(finishedTime, m_totalDownloadedSize, m_requestLatency);
        }

        return finalReason;
    }

    bool TransferHandler::isTimeoutRequired(const AbsoluteTimeValue& arrivedTime) {
        return (m_transferInProgress && !m_timeoutModel->isRequestPaused() && m_timeoutModel->timeout(arrivedTime, m_totalDownloadedSize, m_expectedDownloadSize));
    }

    DurationMs TransferHandler::checkTimeout(const AbsoluteTimeValue& arrivedTime) {
        DurationMs timeUntilTimeout = -1;
        /* If the request is paused then we don't want to keep
         * kicking our timeout model since no data will be draining out of our
         * buffer so we can take as long as we want to complete a transfer. */
        if(m_transferInProgress && !m_timeoutModel->isRequestPaused()) {
            if(m_timeoutModel->timeout(arrivedTime, m_totalDownloadedSize, m_expectedDownloadSize)) {
                LOG_ERROR("Timing out");
                m_httpClientHandle->cancelAsyncHttpRequest();
                timeUntilTimeout = -1;
            } else {
                timeUntilTimeout = m_timeoutModel->timeUntilTimeout(arrivedTime);
            }
        }
        return timeUntilTimeout;
    }

    porting::string TransferHandler::getResponseTime() {
        return m_dateHeader;
    }

    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > TransferHandler::getCustomPrivateHeaders() {
        return m_customPrivateHeaders;
    }

    void TransferHandler::deliveryModeChanged(ABR_DELIVERY_MODE newDeliveryMode) {
        m_deliveryMode = newDeliveryMode;
    }

} // namespace abr // LCOV_EXCL_LINE

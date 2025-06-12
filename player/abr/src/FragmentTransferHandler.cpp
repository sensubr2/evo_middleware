/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "FragmentTransferHandler.h"
#include "ContentEvents.h"

namespace abr {

    FragmentTransferHandler::FragmentTransferHandler(const HttpHandleWrapper::Ptr& handle,
                                                        porting::auto_ptr<TimeoutModel> model,
                                                        IEventQueue& eventQueue,
                                                        IFragmentRequesterProgressNotificator* requesterProgressNotificator,
                                                        PreprocessInfo preprocesInfo,
                                                        trick_mode::TrickModeConfiguration& trickmode,
                                                        DurationMs minTimeBetweenIframes,
                                                        ABR_DELIVERY_MODE deliveryMode)
                                                        : TransferHandler(handle, model, trickmode, minTimeBetweenIframes, deliveryMode)
                                                        , m_eventQueue(eventQueue)
                                                        , m_requesterProgressNotificator(requesterProgressNotificator)
                                                        , m_preProcessInfo(preprocesInfo)
    {
        m_downloadObjectType = ABR_DOWNLOAD_MEDIA_SEGMENT;
    }

    bool FragmentTransferHandler::beginTransfer(const AbsoluteTimeValue& currentTime) {
        ABR_ASYNC_ACTION_RESULT ret = ABR_ASYNC_ACTION_INVALID_HANDLE;
        if (m_transferInProgress) {
            LOG_ERROR("This handler has alredy been initialized and is in progress, cannot begin again");
        } else {
            m_xbitrate = 0;
            ret = issueRequest(currentTime, MEMORY_POOL, HttpCompressionIdentity);
            if(ret != ABR_ASYNC_ACTION_PENDING) {
                LOG_ERROR("Failed to issue request (got result=" + porting::lexical_cast<porting::string>(ret) + ") triggering download failure");
                transferComplete(m_httpClientHandle->getHttpHandle(), ABR_ASYNC_RESULT_CANCELLED, 0);
            }
        }
        return (ret == ABR_ASYNC_ACTION_PENDING);
    }

    bool FragmentTransferHandler::failTransfer(const AbsoluteTimeValue& currentTime, ABR_ASYNC_RESULT reason, const int statusCode) {
        if (m_transferInProgress) {
            LOG_ERROR("This handler has alredy been initialized and is in progress, cannot begin again");
        } else {
            LOG_ERROR("Request to trigger download failure");
            prepareForNewRequest(currentTime, HttpCompressionIdentity);
            if (reason == ABR_ASYNC_RESULT_CANCELLED) {
                m_lastStatusCode = statusCode;
            }
            transferComplete(m_httpClientHandle->getHttpHandle(), reason, currentTime);
        }
        return !m_transferInProgress;
    }

    bool FragmentTransferHandler::processSuccessful(ABR_HTTP_HANDLE handle, const AbsoluteTimeValue arrivedTime) {
        // Called on HTTP thread(s)
        bool ret = false;
        bool contentLengthCheck = true;
        if (m_transferInProgress) {
            // HttpClient will choose it's own size based on localiser requirements
            // Suggesting 2KB as a reasonable minimum, PCShow will pick larger size as localiser minimum is larger than this
            m_blockSize = 2048;

            porting::string contentLengthStr;
            if(getResponseHeader(CONTENT_LENGTH, contentLengthStr)) {
                const long contentLength = porting::lexical_cast<long>(contentLengthStr);
                if((m_redirectionState.m_byteRange.getLength() > 0) && (contentLength != static_cast<long>(m_redirectionState.m_byteRange.getLength()))) {
                    LOG_WARNING("Http Server providing different length than requested? " + porting::lexical_cast<porting::string>(contentLength) + " instead of " + porting::lexical_cast<porting::string>(m_redirectionState.m_byteRange.getLength()))
                    /// @TODO Servers are allowed to ignore range requests, but we are probably not handling that gracefully. If we requested more than exists, servers will truncate to available length.
                }
                m_expectedDownloadSize = contentLength;
                m_contentLength = contentLength;
                LOG_MESSAGE("Requesting download of " + porting::lexical_cast<porting::string>(m_expectedDownloadSize) + " byte fragment in blocks of " + porting::lexical_cast<porting::string>(m_blockSize) + " bytes");
                size_t bufferSize = m_httpClientHandle->getMaxBufferSize();
                float threshold = (float)(m_httpClientHandle->getPayloadThreshold()) / 100.0f;
                float resultant_size = threshold * (float)bufferSize;
                if ((threshold != 0) && ((float)m_contentLength > resultant_size)) {
                    LOG_MESSAGE("Cancelling Download of " + m_redirectionState.toString() + " Content-Length: " + porting::lexical_cast<porting::string>(m_contentLength) + " greater than threshold value of: " + porting::lexical_cast<porting::string>(resultant_size));
                    m_internalCancelFragmentSizeIssue = true;
                    porting::shared_ptr<ECancelSingleTransfer> timeoutEvent(new ECancelSingleTransfer(m_httpClientHandle->getPool(), m_httpClientHandle->getCurrentRequestId()));
                    m_eventQueue.queueEvent(timeoutEvent);
                    contentLengthCheck = false;
                    ret = false;
                }
            } else {
                if(m_redirectionState.m_byteRange.getLength() > 0) {
                    LOG_MESSAGE("Requesting download of unknown size - asked to get " + porting::lexical_cast<porting::string>(m_redirectionState.m_byteRange.getLength()) + " byte fragment in blocks of " + porting::lexical_cast<porting::string>(m_blockSize) + " bytes");
                    m_expectedDownloadSize = static_cast<long>(m_redirectionState.m_byteRange.getLength());
                } else {
                    LOG_MESSAGE("Requesting download of unknown fragment size in blocks of " + porting::lexical_cast<porting::string>(m_blockSize) + " bytes");
                }
            }
            if(contentLengthCheck) {
                // Get the bitrate
                porting::string bitrateStr;
                if(getResponseHeader(X_BITRATE, bitrateStr)) {
                    m_xbitrate = porting::lexical_cast<int>(bitrateStr);
                }
                // Get the license from CSM
                porting::string license;
                if(getResponseHeader(X_VGDRM_License, license)) {
                    // header must be passed through to DRM system
                    const porting::string vgdrm_license = porting::string(X_VGDRM_License) + porting::string(":") + license;
                    LOG_MESSAGE("Found License header");
                    m_vgdrm_license.reset(new CsmLicense(vgdrm_license));
                }
                // Get the PTS
                porting::string ptsStr;
                if(getResponseHeader(X_VGDRM_PTS, ptsStr)) {
                    ABR_PTS_90_KHZ ptsVal = porting::lexical_cast<ABR_PTS_90_KHZ>(ptsStr);
                    LOG_MESSAGE("Found PTS header, using PTS value: " + porting::lexical_cast<porting::string>(ptsVal));
                    m_preProcessInfo.setReferencePts(ptsVal);
                }
                porting::string ivStr;
                const unsigned int ivPreamble = 2; // "0x"
                if(getResponseHeader(X_VGConnect_IV, ivStr) && ivStr.size() >= ivPreamble) {
                    // IV format defined as "0x<iv>", here we want the "0x"
                    const unsigned char* ivCstr = reinterpret_cast<const unsigned char*>(ivStr.c_str());
                    crypt::InitializationVector iv(
                        IntType<crypt::InitializationVector::IV_ENCODING_HEX>(),
                        porting::make_pair(ivCstr, ivStr.length()));
                    LOG_MESSAGE("Found IV Override header in http request");
                    m_preProcessInfo.setIV(iv, true); // we must override the current value
                    m_ivOverride = iv;
                }
                porting::string discNotification;
                if(getResponseHeader(X_HN_Discontinuity, discNotification)) {
                    LOG_MESSAGE("Found Home Network Discontinuity header in http request");
                    m_httpDiscontinuityRaised = true;
                }
                ret = true;
            }
        } else {
            LOG_ERROR("This handler has not been initialized...");
        }
        if(contentLengthCheck) {
            // initialise for the first piece of data to arrive
            m_fragmentBytes = 0;
            m_thisIsTheFirstPieceReceived = true;
        }
        return ret;
    }

    void FragmentTransferHandler::dataReceived(ABR_HTTP_HANDLE handle, 
                                                ABR_HTTP_TRANSFER_PIECE *objectData, 
                                                ABR_ASYNC_TRANSFER_PROGRESS status, 
                                                const AbsoluteTimeValue arrivedTime) {
        // Called on HTTP thread(s)
        bool valid = true;
        if (objectData != NULL) {
            if (m_lastStatusCode == 0) {
                // This indicates the HttpClient is broken in some way,
                // all http requests should provide headers before any data is received
                LOG_ASSERT_ALWAYS("Got data before response headers were received - ignoring");
                m_httpClientHandle->freeAsyncMultipleObjectData(MEMORY_POOL, objectData, 1);
                valid = false;
            } else if (!m_expectResponse) {
                LOG_WARNING("Got data when we rejected the response - ignoring");
                m_httpClientHandle->freeAsyncMultipleObjectData(MEMORY_POOL, objectData, 1);
                valid = false;
            } else if (!m_transferInProgress) {
                // transfer has been cancelled or never initiated, if we receive any data, we store them to be able to call free
                // over those pointers. now is not clear who is going to do so, this object or the non-existing-yet "fragment"
                LOG_WARNING("Receiving data from a completed request - ignoring");
                m_httpClientHandle->freeAsyncMultipleObjectData(MEMORY_POOL, objectData, 1);
                valid = false;
            } else {
                m_fragment.push_back(*objectData);
            }
            m_totalDownloadedSize += objectData->dataByteCount;
        }
        if (valid) {
            if(objectData != NULL) {
                // Mark the next pieces' sectionInfo flags apart from the first one's as ABR_MIDDLE_ENCRYPTED_SECTION.
                // The final piece's flag will be set to ABR_LAST_ENCRYPTED_SECTION when EFragmentTransferComplete event occurs.
                if(!m_thisIsTheFirstPieceReceived) {
                    m_preProcessInfo.applySectionInfoFlag(ABR_MIDDLE_ENCRYPTED_SECTION);
                }

                // there can only be one active call to asyncPreprocess, so we store the execution context to be able
                // to continue the execution when preprocess is complete.
                PreprocessContext ctx(m_httpClientHandle->getPool(),
                                        m_requesterProgressNotificator,
                                        *objectData,
                                        m_preProcessInfo,
                                        0,
                                        m_preProcessInfo.getStreamID(),
                                        -1);
                // queue event for this piece
                porting::shared_ptr<EFragmentPieceReceived> event(new EFragmentPieceReceived(ctx));
                m_eventQueue.queueEvent(event);
                m_thisIsTheFirstPieceReceived = false;
                    
                m_fragmentBytes += objectData->dataByteCount;
                if(status != ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME) {
                    // update timeout model
                    if(m_timeoutModel->dataReceived(arrivedTime, m_fragmentBytes)) {
                        LOG_LOW("Timing out");
                        porting::shared_ptr<ECancelSingleTransfer> timeoutEvent(new ECancelSingleTransfer(ctx.m_pool, m_httpClientHandle->getCurrentRequestId()));
                        m_eventQueue.queueEvent(timeoutEvent);
                    }
                    m_fragmentBytes = 0;
                }

                // Now resize the initialization vector
                // Copy end of chunk to use next time.
                if(objectData->dataByteCount >= abr::crypt::AES_128_CYPHER_BLOCK_LENGTH) {
                    const unsigned long offsetFromEnd = (objectData->dataByteCount - abr::crypt::AES_128_CYPHER_BLOCK_LENGTH);
                    m_preProcessInfo.setIV(objectData->data+offsetFromEnd, abr::crypt::AES_128_CYPHER_BLOCK_LENGTH);
                } else {
                    LOG_ERROR("Not enough data to get IV for preprocessing");
                }
            } else {
                switch(status) {
                case ABR_ASYNC_PROGRESS_IO_PENDING:
                    {
                        const DurationMs pauseDuration = m_timeoutModel->requestContinuing(arrivedTime);
                        (void)pauseDuration; // variable is logging only, but we want to make the requestContinuing call always
                        LOG_MESSAGE("More space is available after " + porting::lexical_cast<porting::string>(pauseDuration) + "ms, continuing the Download");
                        // check for timeouts, don't update the transfer rate
                        if (isTimeoutRequired(arrivedTime)) {
                            LOG_LOW("Timing out");
                            porting::shared_ptr<ECancelSingleTransfer> timeoutEvent(new ECancelSingleTransfer(m_httpClientHandle->getPool(), m_httpClientHandle->getCurrentRequestId()));
                            m_eventQueue.queueEvent(timeoutEvent);
                        }
                    }
                    break;
                case ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE:
                    {
                        LOG_MESSAGE("No space is available, waiting for space to continue");
                        // check for timeouts, don't update the transfer rate
                        // check must be done before the request is marked as paused because we disable timing out while paused
                        if (isTimeoutRequired(arrivedTime)) {
                            LOG_LOW("Timing out");
                            porting::shared_ptr<ECancelSingleTransfer> timeoutEvent(new ECancelSingleTransfer(m_httpClientHandle->getPool(), m_httpClientHandle->getCurrentRequestId()));
                            m_eventQueue.queueEvent(timeoutEvent);
                        }
                        m_timeoutModel->requestPaused(arrivedTime);
                    }
                    break;
                default:
                    break;
                }
            }
        }
    }
        
    void FragmentTransferHandler::transferComplete(ABR_HTTP_HANDLE handle, ABR_ASYNC_RESULT reason, const AbsoluteTimeValue arrivedTime) {
            
        const bool transferWasActive = m_transferInProgress;

        if(m_timeoutModel->isRequestPaused()) {
            const DurationMs pauseDuration = m_timeoutModel->requestContinuing(arrivedTime);
            (void)pauseDuration; // variable is logging only, but we want to make the requestContinuing call always
            LOG_MESSAGE("Finished transfer while paused, paused for " + porting::lexical_cast<porting::string>(pauseDuration) + "ms");
        }

        BitsPerSecond transferRate = 0;
        const ABR_ASYNC_RESULT finalReason = TransferHandler::transferFinished(reason, arrivedTime, transferRate);

        if(m_httpClientHandle->isCircular()) {
            /*
            * If we know the HTTP Client is providing circular buffer semantics then we can optimise the fragments
            * By combining adjancent fragments into a single piece we can reduce the number of calls to free data
            * This could be done at an earlier point to reduce the number of async preprocess calls but
            * testing showed the delivery thread being blocked by calls to free these pieces when chunks were discarded
            * and this stalled playback.
            *
            * If the HTTP Client is not providing circular buffer semantics this optimisation does not take place,
            * so the calls to free data need to be fast!
            */
            porting::vector<ABR_HTTP_TRANSFER_PIECE> combinedFragments;
            if(!m_fragment.empty()) {
                porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator piece = m_fragment.begin();
                combinedFragments.push_back(*piece);
                ++piece;
                for(; piece != m_fragment.end(); ++piece) {
                    if(combinedFragments.back().data + combinedFragments.back().dataByteCount == piece->data) {
                        combinedFragments.back().dataByteCount += piece->dataByteCount;
                    } else {
                        combinedFragments.push_back(*piece);
                    }
                }
                LOG_LOW("Combined " + porting::lexical_cast<porting::string>(m_fragment.size()) + " pieces into " + porting::lexical_cast<porting::string>(combinedFragments.size()));
                m_fragment = combinedFragments;
            }
        }
            
        if (!transferWasActive) {
            LOG_ERROR("A already Complete transfer cannot call transferComplete");

            if(!m_fragment.empty()) {
                LOG_ERROR("Freeing data for already Complete Transfer!");
                m_httpClientHandle->freeFragmentReverse(m_fragment);
            }
        } else {
            if(!m_location.empty()) {
                // update requester with new location
                porting::shared_ptr<ETransferRedirected> event(
                    new ETransferRedirected(m_httpClientHandle->getPool(), m_location, m_httpClientHandle, this)
                    );
                m_eventQueue.queueEvent(event);

                if(!m_fragment.empty()) {
                    LOG_ERROR("Freeing data for redirected Transfer!");
                    m_httpClientHandle->freeFragmentReverse(m_fragment);
                }
            } else {
                if(finalReason == ABR_ASYNC_RESULT_COMPLETE) {
                    // update requester with fragment
                    porting::shared_ptr<EFragmentTransferComplete> event(
                        new EFragmentTransferComplete(
                            m_httpClientHandle->getPool(), arrivedTime, m_httpClientHandle, urlState(), m_lastStatusCode, m_fragment, transferRate, m_xbitrate, m_requesterProgressNotificator, m_vgdrm_license, m_ivOverride, m_httpDiscontinuityRaised)
                        );
                    m_eventQueue.queueEvent(event);
                } else {
                    // update requester with failure
                    porting::shared_ptr<EFragmentTransferFailed> event(
                        new EFragmentTransferFailed(m_httpClientHandle->getPool(), arrivedTime, m_httpClientHandle, urlState(), finalReason, m_lastStatusCode, m_fragment, transferRate, m_requesterProgressNotificator, m_vgdrm_license, m_internalCancelFragmentSizeIssue)
                        );
                    m_eventQueue.queueEvent(event);

                    // m_fragment is not freed here, event handles it for us
                }
            }
        }
        m_fragment.clear();
    }

} // namespace abr // LCOV_EXCL_LINE


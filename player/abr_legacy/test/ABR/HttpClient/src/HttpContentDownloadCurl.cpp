/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "HttpContentDownloadInternal.h"
#include "HttpCurlUtils.h"
#include "DownloadHandles.h"
#ifdef CURL_STATICLIB
#include "Multi.h"
#include "SystemCounter.h"
#include "Store.h"

using namespace abr::curl;

ABR_DOWNLOAD_STATUS getAbrResultForCurlCode(const CURL_STATUS status, const CURLcode c, const long responseCode) {
    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    bool useCurlCode = false;

    switch (status)
    {
    case abr::curl::CURL_STATUS_OK:
        result = ABR_DOWNLOAD_COMPLETE;
        break;
    case abr::curl::CURL_STATUS_PENDING:
        result = ABR_DOWNLOAD_IO_PENDING;
        break;
    case abr::curl::CURL_STATUS_TIMEOUT:
        result = ABR_DOWNLOAD_TIMEOUT;
        break;
    case abr::curl::CURL_STATUS_ERROR:
        useCurlCode = true;
        break;
    default:
        useCurlCode = true;
        break;
    }

    if (useCurlCode) {
        switch(c) {
            case CURLE_OK:
                result = ABR_DOWNLOAD_COMPLETE;
                break;
            case CURLE_HTTP_RETURNED_ERROR:
                result = (responseCode < 500) ? ABR_DOWNLOAD_OBJECT_NOT_FOUND : ABR_DOWNLOAD_SERVER_ERROR;
                break;
            case CURLE_COULDNT_CONNECT:
                result = ABR_DOWNLOAD_NOT_CONNECTED;
                break;
            case CURLE_URL_MALFORMAT:
                result = ABR_DOWNLOAD_MALFORMED_URI;
                break;
            case CURLE_ABORTED_BY_CALLBACK:
                result = ABR_DOWNLOAD_CANCELLED;
                break;
            case CURLE_OPERATION_TIMEDOUT:
                result = ABR_DOWNLOAD_TIMEOUT;
                break;
            case CURLE_OUT_OF_MEMORY:
                result = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
                break;
            case CURLE_TOO_MANY_REDIRECTS:
                result = ABR_DOWNLOAD_REDIRECTED;
                break;
            default:
                break; // Boo :(
        }
    }
    return result;
}

/**
 * Ensure that a shared pointer is reset when this object goes out of scope.
 */
template<typename T>
class ScopedReset {
public:
    ScopedReset(abr::porting::shared_ptr<T> &t) : _t(t) {
    }
    ~ScopedReset() {
        _t = abr::porting::shared_ptr<T>();
    }
private:
    abr::porting::shared_ptr<T> &_t;
};


extern "C" {

ABR_HTTP_HANDLE DoAbrCreateHttpContentDownload(ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    return handlesCreateHandle(maximumMemoryPoolSize);
}

void DoAbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    handlesDestroyHandle(h);
}

void DoAbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    GetFromHttpHandle<SyncHandle>(downloadHandle)->m_timeout = millisecondTimeout;
}

void CheckToReset(ABR_CIRCULAR_BUFFER_ENTRY *objectData, SyncHandle *h, int result) {
    // Keep the circular buffer entry updated if the easy handle is valid.
    if(h->m_easy.get()) {
        h->m_circularBuffer.updateCircularBufferEntry(*objectData);
        //If the result is final (good or bad), it's time to kill the easy handle and close the deal with the circular buffer
    if(result != ABR_DOWNLOAD_IO_PENDING && result != ABR_DOWNLOAD_TIMEOUT) {
        h->m_easy.reset();
            if(result == ABR_DOWNLOAD_COMPLETE) {
                h->m_circularBuffer.finaliseDownload();
            } else {
                h->m_circularBuffer.cancelDownloadInProgress();
    }
        }
    }
}

ABR_DOWNLOAD_STATUS DoAbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != NULL) {
        if (h->m_easy.get()) {
            result = ABR_DOWNLOAD_IO_PENDING;
            const unsigned long startingAmount = (objectData->buff_length + objectData->buff_aux_length);
            abr::SystemCounter counter(0);
            abr::ElapsedSystemTime timer(counter);
            do {
                const unsigned long loopAmount = objectData->buff_length;

                bool wantUpdate = true;
                {
                    // Make sure we don't allow a CancelDownload operation to be processed in the middle of a serviceIoRequest
                    abr::porting::mutex::scoped_lock lock(h->m_mutex);

                    // Cancel the download if flagged to do so
                    if (h->m_continueDownload == 0) {
                        result = ABR_DOWNLOAD_CANCELLED;
                    } else {
                        // Otherwise continue with it
                        CURLcode curlCode = CURLE_OK;
                        long responseCode = 0;
                        CURL_STATUS reqResult = CURL_STATUS_OK;
                        reqResult = h->m_multi.serviceIoRequest(timeoutMs,curlCode,responseCode);

                        // Catch an out-of-memory condition
                        if (h->m_outOfMemory) {
                            result = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
                        } else {
                            result = getAbrResultForCurlCode(reqResult, curlCode, responseCode);
                        }
                    }
                    CheckToReset(objectData, h, result);
                    //re-evaluate whether to continue download in case servicing the IO request changed anything
                    wantUpdate = (h->m_continueDownload != 0);
                }

                if(wantUpdate) {
                    throttle(objectData->buff_length - loopAmount);
                    timer.mark();
                }
            } while ((result == ABR_DOWNLOAD_IO_PENDING || result == ABR_DOWNLOAD_TIMEOUT)
                && static_cast<int>(timer.mark()) < timeoutMs
                && (objectData->buff_length + objectData->buff_aux_length) < (startingAmount + maximumTransferAmount));

            *objectSize = h->m_circularBuffer.getCurrentDownloadExpectedSize();
        } else if(h->m_wasCancelled) {
            result = ABR_DOWNLOAD_CANCELLED;
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }

    return result;
}

int DoAbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    int available = -1;
    if(h != NULL) {
        if(h->m_easy.get()) {
            double result = 0.0;
            if(h->m_easy->getResult<CURLINFO_CONTENT_LENGTH_DOWNLOAD>(&result) && result > 0) {
                *objectSize = static_cast<ABR_DOWNLOAD_OBJECT_SIZE>(result);
                available = 1;
            }
        }
    }
    return available;
}



/**
 * The CURLOPT_WRITEFUNCTION to use for circular buffer downloads
 */
size_t copyToCircularBuffer(char *ptr, size_t size, size_t nmemb, void *downloadHandle) {
    //Note: the mutex is already held by this thread from the DoAbrContinueDownloadCyclicObject() call that will trigger this
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != NULL) {
        // Get the object size if not done
        if (h->m_circularBuffer.getCurrentDownloadExpectedSize() == 0) {
            ABR_DOWNLOAD_OBJECT_SIZE objectSize = 0;
            ::AbrGetPendingDownloadCyclicObjectSize(downloadHandle, &objectSize);
            h->m_circularBuffer.setCurrentDownloadExpectedSize(objectSize);
        }

        // Add this wodge of content to our circular buffer
        if (!h->m_circularBuffer.addContent(ptr, size * nmemb)) {
            h->m_outOfMemory = true;
            h->m_continueDownload = 0;
        }

        return h->m_continueDownload == 1 ? size * nmemb : 0;
    } else {
        return 0;
    }
}

/**
 * The CURLOPT_WRITEFUNCTION to use for contiguous buffer downloads
 */
size_t copyToContiguousBuffer(char *ptr, size_t size, size_t nmemb, void *downloadHandle) {
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != NULL) {
        // Get the object size if not done
        if (h->m_contiguousBuffer.getCurrentDownloadExpectedSize() == 0) {
            ABR_DOWNLOAD_OBJECT_SIZE size = 0;
            ::AbrGetPendingDownloadCyclicObjectSize(downloadHandle, &size);
            h->m_contiguousBuffer.setCurrentDownloadExpectedSize(size);
        }

        // Add this wodge of content to our circular buffer
        if (!h->m_contiguousBuffer.addContent(ptr, size * nmemb)) {
            h->m_outOfMemory = true;
            h->m_continueDownload = 0;
        }

        return h->m_continueDownload == 1 ? size * nmemb : 0;
    } else {
        return 0;
    }
}




ABR_DOWNLOAD_STATUS DoAbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle,
                              const char* const objectURI,
                              ABR_CIRCULAR_BUFFER_ENTRY* objectData
#ifdef ABR_BYTE_RANGE_SUPPORTED
                              , const abr_uint64_t* byteRangeOffset,
                              const abr_uint64_t* byteRangeLength
#endif
                              ) {

    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != 0) {
        if(objectURI != 0) {
            // Make sure we don't allow a CancelDownload operation to be processed in the middle of a serviceIoRequest
            abr::porting::mutex::scoped_lock lock(h->m_mutex);

            if(h->m_easy.get() == 0) {
                // Make sure the circular buffer is initialised for a new download
                h->m_circularBuffer.initialiseDownloadPoint();

                h->m_outOfMemory = false;
                h->m_continueDownload = 1;
                h->m_wasCancelled = false;

                //Create an easy handle, add it to the multi and try to perform
                //Don't set a timeout, as the request will not complete in this call (it is non-blocking)
                //the caller must repeatedly call AbrContinueDownloadCyclicObject() and can specify a timeout there.
                createBasicEasyGetRequest(objectURI, downloadHandle, copyToCircularBuffer, headersReceivedCallback, NULL);


#ifdef ABR_BYTE_RANGE_SUPPORTED
                if (byteRangeOffset != NULL && byteRangeLength != NULL) {
                    setRequestRange(downloadHandle, *byteRangeOffset, *byteRangeLength);
                }
#endif

                h->m_multi.add(h->m_easy);
                CURLcode curlCode;
                CURL_STATUS status;
                long responseCode;
                status = h->m_multi.performIoRequest(curlCode,responseCode);
                result =  getAbrResultForCurlCode(status,curlCode,responseCode);
                LOG_MESSAGE("Creating easy " + abr::porting::lexical_cast<abr::porting::string>(h->m_easy.get()) + " for " + abr::porting::string(objectURI));
                CheckToReset(objectData, h, result);
            }
        } else {
            result = ABR_DOWNLOAD_MALFORMED_URI;
        }
    }

    return result;
}

void DoAbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    SyncHandle *h = handlesFindHandle(*objectData);
    if (h) {
        //take lock to ensure that cancel does not interfere with free
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        h->m_circularBuffer.freeContent(*objectData);
    } else {
        LOG_ERROR("DoAbrFreeCyclicObjectData: Unable to find handle corresponding to objectData");
    }
}

int DoAbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != NULL) {
        if(objectURI != NULL) {
            h->m_outOfMemory = false;
            h->m_continueDownload = 1;
            h->m_wasCancelled = false;

            // Make sure the contiguous buffer is reset for a new download (because it isn't really circular and the API doesn't allow the document to wrap)
            h->m_contiguousBuffer.reset();
            h->m_contiguousBuffer.initialiseDownloadPoint();

            //This function can just block so create a ScopedReset to ensure the handle is gone when this function exits.
            ScopedReset<Easy> resetter(h->m_easy);

            //Create a basic request and set the timeout.
            createBasicEasyGetRequest(objectURI, downloadHandle, copyToContiguousBuffer, headersReceivedCallback, NULL);

#if LIBCURL_VERSION_MAJOR > 7 || LIBCURL_VERSION_MINOR > 15
            *h->m_easy << EasyOptionSetter<CURLOPT_TIMEOUT_MS, long>(h->m_timeout);
#else
            *h->m_easy << EasyOptionSetter<CURLOPT_TIMEOUT, long>(h->m_timeout / 1000);
#endif
            //Perform the transfer and if it succeeds store the results
            CURL_STATUS res;
            CURLcode curlCode;
            long response;
            res = h->m_easy->perform(curlCode,response);
            result = getAbrResultForCurlCode(res,curlCode,response);
            if (result == ABR_DOWNLOAD_COMPLETE) {

                // Set the download results
                ABR_CIRCULAR_BUFFER_ENTRY entry;
                h->m_contiguousBuffer.updateCircularBufferEntry(entry);
                h->m_contiguousBuffer.finaliseDownload();
                *objectData = entry.p_buff;
                *objectDataLength = entry.buff_length;
            }
        } else {
            result = ABR_DOWNLOAD_MALFORMED_URI;
        }
    }

    return result;
}

void DoAbrFreeObjectData(ABR_SESSION session, char *objectData) {
    SyncHandle *h = handlesFindHandle(objectData);
    if (h) {
        //Only option available is to reset() as we don't have the size (remember, the use of circular buffer here is bizarre given that the returned data cannot wrap!)
        h->m_contiguousBuffer.reset();
    } else {
        LOG_ERROR("DoAbrFreeObjectData: Unable to find handle corresponding to objectData");
    }
}

void DoAbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    //This function may be called either from the I/O servicing thread (the one calling DoAbrContinueDownloadCyclicObject()) or the application thread.
    //The former case requires no locking as the caller is guaranteed to be serialised in one thread.
    //The latter requires locking as a transfer may be in progress when the application thread attempts to cancel.
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h != NULL) {
        // Ensure that we can't cancel on the application thread while a serviceIoRequest is in progress
        abr::porting::mutex::scoped_lock lock(h->m_mutex);

        // Flag the download to be cancelled
        h->m_continueDownload = 0;
        h->m_wasCancelled = true;

        if (h->m_easy.get() != 0) {
            if (h->m_multi.remove(h->m_easy)) {
                h->m_easy.reset();
            }
        }

        //As neither threading case can now further service the I/O (because the easy handle is gone), it is always safe to discard the in-flight transfer here.
        h->m_circularBuffer.cancelDownloadInProgress();
    }
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

ABR_HEADER_PARSE_STATUS DoAbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    ABR_HEADER_PARSE_STATUS result = ABR_HEADER_MISSING;

    if (findHeader(downloadHandle,responseHeader,responseValue)) {
        result = ABR_HEADER_PRESENT;
    }
    return result;
}
#endif

} // Extern "C"

#endif //CURL_STATICLIB


/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef CURL_STATICLIB
#include "HttpCurlUtils.h"
#include "InternalHandle.h"
#include "Multi.h"
#include "Globals.h"
#include "SystemCounter.h"
#include "Helpers.h"

// Add HTTPCLIENT_ENABLE_SPAM to preprocessor defines to get detailed logging of HTTP traffic

using namespace abr::curl;

Globals _theCurlGlobalEntity;

/**
 * Copy header name and Value to the handle data structure.
 * @param[in] ptr headers data
 * @param[in] size The size of the data retrieved
 * @param[in] downloadHandle The download handle
 */
size_t copyHeaderValues(const char *ptr, size_t len, InternalHandle *handle)
{
    if(len > 2) { // ignore blank lines
        const char *headerStart = ptr;
        const char *headerEnd = ptr + len - 2; // skip end-of-line marker CRLF

        // skip trailing whitespace at end of header value
        while(headerEnd != headerStart) {
            if(*headerEnd == ' ' || *headerEnd == '\t') {
                --headerEnd; 
            } else {
                break;
            }
        }

        const char *nameStart = headerStart;
        const char *nameEnd = headerEnd;
        const char *value = headerEnd;

        // find colon indicating end of header name
        const char *pos = headerStart;
        while(pos != headerEnd) {
            if(nameEnd == headerEnd) {
                if(*pos == ':') {
                    nameEnd = pos;
                    value = pos + 1;
                }
            }
            ++pos;
        }

        // skip trailing whitespace at start of header value
        while(value != headerEnd) {
            if(*value == ' ' || *value == '\t') {
                ++value; 
            } else {
                break;
            }
        }

        // record header if it has a separate name and value
        if(nameEnd != headerEnd) {
            handle->m_headers.push_back(abr::porting::make_pair(
                abr::porting::string(nameStart, nameEnd - nameStart),
                abr::porting::string(value, headerEnd - value)));
        }
    }
    return len;
}

/**
 * The CURLOPT_HEADERFUNCTION to use
 */
size_t headersReceivedCallback(char *ptr, size_t size, size_t nmemb, void *downloadHandle) {
    size_t res = 0; // end download by default
    InternalHandle* h = reinterpret_cast<InternalHandle*>(downloadHandle);
    if(h != NULL) {
        size_t dataSize = size*nmemb;
        if (strcmp(ptr,"\r\n") == 0) {
            // this is the last headers line, trigger the notification to the user.
            LOG_LOW("End of headers received");
            long statusCode = 0;
            h->m_easy->getResult<CURLINFO_RESPONSE_CODE>(&statusCode);
            if(h->headersComplete(statusCode)) {
                // continue download
                h->startingDataTransfer();
                res = dataSize;
            }
        } else {
            res = copyHeaderValues(ptr, dataSize, h);
        }
    }

    return res;
}

size_t headersReceivedThreadedCallback(char *ptr, size_t size, size_t nmemb, void *downloadHandle) {
    size_t res = 0; // end download by default
    InternalHandle* h = reinterpret_cast<InternalHandle*>(downloadHandle);
    if(h != NULL) {
        abr::porting::mutex::scoped_lock lock(h->m_mutex);
        if(h->m_easy) {
            size_t dataSize = size*nmemb;
            if (strcmp(ptr,"\r\n") == 0) {
                // this is the last headers line, trigger the notification to the user.
                LOG_LOW("End of headers received");
                long statusCode = 0;
                h->m_easy->getResult<CURLINFO_RESPONSE_CODE>(&statusCode);
                if(h->headersCompleteLocked(lock, statusCode)) {
                    // continue download
                    h->startingDataTransfer();
                    res = dataSize;
                }
            } else {
                res = copyHeaderValues(ptr, dataSize, h);
            }
        } else {
            // easy has been reset, request is being cancelled
            LOG_LOW("request cancelled while headers arrived");
        }
    }
    return res;
}

///Helpers to get log level in and out of curl user data
#define DEBUG_DATA_FROM_LOG_LEVEL(x) reinterpret_cast<void *>(static_cast<ptrdiff_t>(x))
#define LOG_LEVEL_FROM_DEBUG_DATA(x) static_cast<int>(reinterpret_cast<ptrdiff_t>(x))
/**
 * The CURLOPT_DEBUGFUNCTION to use
 * Logs curl info and header messages
 */
int curlLoggingFunc(CURL *handle,
                    curl_infotype type,
                    char *data,
                    size_t size,
                    void *userptr) 
{
    static const abr::porting::string s_infotype[CURLINFO_END] = { "* ", "< ", "> ", "{ ", "} ", "{ ", "} " };

    switch(type)
    {
    case CURLINFO_TEXT:
    case CURLINFO_HEADER_IN:
    case CURLINFO_HEADER_OUT:
        {
            size_t dataSize = size;
            // filter out CR LF characters at end of line
            if(data != NULL && size > 0) {
                if(data[dataSize-1] == '\n') {
                    --dataSize;
                }
                if((dataSize > 0) && (data[dataSize-1] == '\r')) {
                    --dataSize;
                }
            }
            // see if we have anything left
            if(dataSize > 0) {
                abr::porting::string message(data, dataSize);
                abr::porting::string removedCRmessage;
                // filter out CR characters from log message
                removedCRmessage.reserve(message.size());
                for(size_t i = 0; i < message.size(); ++i) {
                    if(message[i] != '\r') {
                        removedCRmessage += message[i];
                    }
                }
#ifdef ABR_ENABLE_LOGGING
                USE_ABR_LOGGER(LOG_LEVEL_FROM_DEBUG_DATA(userptr), s_infotype[type] + removedCRmessage);
#endif
            }
        }
        break;
    default:
        // do nothing
        break;
    };

    return 0;
}

bool issueHeadRequest(const char *const objectUrl) {
    abr::curl::LogCurlVersion();

    Easy e;
    e 
        << EasyOptionSetter<CURLOPT_DEBUGFUNCTION, void *>(reinterpret_cast<void*>(curlLoggingFunc))
        << EasyOptionSetter<CURLOPT_DEBUGDATA, void *>(DEBUG_DATA_FROM_LOG_LEVEL(ABR_LOG_MESSAGE))
        << EasyBoolOptionSetter<CURLOPT_VERBOSE, true>()
        << EasyBoolOptionSetter<CURLOPT_NOSIGNAL, true>()
        << EasyBoolOptionSetter<CURLOPT_FAILONERROR, true>()
        << EasyOptionSetter<CURLOPT_FOLLOWLOCATION, long>(1) // follow redirects automatically
        << EasyOptionSetter<CURLOPT_URL, const char *>(objectUrl)
        << EasyBoolOptionSetter<CURLOPT_NOBODY, true>();

    CURLcode curlCode;
    long statusCode = 0;

    //As the easy handle is configured to fail on error and follow redirection, I am assuming that a success code from libcurl is good enough
    return CURL_STATUS_OK == e.perform(curlCode, statusCode);
}

/**
 * Easy factory function.
 */
void createBasicEasyGetRequest(const char *const objectURI, ABR_HTTP_HANDLE downloadHandle, CurlWriteFunc curlWriteFunc, 
                               CurlWriteFunc curlHeaderFunc, void *userData)
{
    Easy *easy = new Easy;

    void *writeData = userData;
    if (writeData == NULL) {
        writeData = downloadHandle;
    }

    *easy
        << EasyOptionSetter<CURLOPT_DEBUGFUNCTION, void *>(reinterpret_cast<void*>(curlLoggingFunc))
        << EasyOptionSetter<CURLOPT_DEBUGDATA, void *>(DEBUG_DATA_FROM_LOG_LEVEL(ABR_LOG_TRACE))
#if defined(HTTPCLIENT_ENABLE_SPAM)
        << EasyBoolOptionSetter<CURLOPT_VERBOSE, true>()
#else
        << EasyBoolOptionSetter<CURLOPT_VERBOSE, false>()
#endif
        << EasyBoolOptionSetter<CURLOPT_NOSIGNAL, true>()
        << EasyBoolOptionSetter<CURLOPT_FAILONERROR, true>()
        << EasyOptionSetter<CURLOPT_FOLLOWLOCATION, long>(1) // follow redirects automatically
        << EasyOptionSetter<CURLOPT_MAXREDIRS, long>(0) // but really fail with CURLE_TOO_MANY_REDIRECTS on any redirect attempt
        << EasyOptionSetter<CURLOPT_URL, const char *>(objectURI);

    if (curlWriteFunc != NULL) {
        *easy 
            << EasyOptionSetter<CURLOPT_WRITEFUNCTION, void *>(reinterpret_cast<void*>(curlWriteFunc))
            << EasyOptionSetter<CURLOPT_WRITEDATA, void *>(writeData);
    } 

    if(curlHeaderFunc != NULL) {
        *easy
            << EasyOptionSetter<CURLOPT_HEADERFUNCTION, void *>(reinterpret_cast<void*>(curlHeaderFunc))
            << EasyOptionSetter<CURLOPT_HEADERDATA, void *>(writeData);
        // download headers only
        if (curlWriteFunc == NULL) {
            *easy  << EasyBoolOptionSetter<CURLOPT_NOBODY, true>();
        }
    } else if (curlWriteFunc == NULL){
        // if both callbacks are null it means that we want to handle reading the data ourselves. 
        *easy << EasyOptionSetter<CURLOPT_CONNECT_ONLY, long>(1);
    }

    // Set private value to the owning handle so we can easily get to it from the Curl handle
    *easy << EasyOptionSetter<CURLOPT_PRIVATE, void *>(downloadHandle);

    // insert easy into http handle and get ready for a download
    InternalHandle *h = reinterpret_cast<InternalHandle*>(downloadHandle);
    h->m_easy.reset(easy);
    h->m_version += 1;
    h->m_headers.clear();
}

void setRequestRange(ABR_HTTP_HANDLE downloadHandle, abr::porting::uint64_t  offset, abr::porting::uint64_t size)
{
    InternalHandle *h = reinterpret_cast<InternalHandle*>(downloadHandle);
    Easy *easy = h->m_easy.get();

    const abr_uint64_t byteRangeEnd = offset + size - 1; // In http standard end is inclusive, so we need the -1
    abr::porting::string range = abr::porting::lexical_cast<abr::porting::string>(offset) + "-" + abr::porting::lexical_cast<abr::porting::string>(byteRangeEnd);
    *easy << EasyOptionSetter<CURLOPT_RANGE,const char *>(range.c_str());
}

void setBufferSize(ABR_HTTP_HANDLE downloadHandle,unsigned long size)
{
    InternalHandle *h = reinterpret_cast<InternalHandle*>(downloadHandle);
    Easy *easy = h->m_easy.get();

    *easy << EasyOptionSetter<CURLOPT_BUFFERSIZE, long>(size);
}

bool findHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    bool found = false;
    InternalHandle *h = reinterpret_cast<InternalHandle*>(downloadHandle);
    if (h) {
        if(!h->m_headers.empty()) {
            for(abr::porting::list<abr::porting::pair<abr::porting::string, abr::porting::string> >::reverse_iterator header = h->m_headers.rbegin(); header != h->m_headers.rend(); ++header) {
                // match header names case-insensitively to match rfc7230 section 3.2
                if(::_stricmp(header->first.c_str(), responseHeader) == 0) {
                    if(responseValue != NULL) {
                        *responseValue = header->second.c_str();
                    }
                    found = true;
                    break;
                }
            }
        } else {
            LOG_ERROR("findHeader: No headers seen");
        }
    } else {
        LOG_ERROR("findHeader: Unable to find handle corresponding to downloadHandle");
    }
    return found;
}

namespace abr {
namespace curl {
bool CompressionSupported() {
    const curl_version_info_data* data = ::curl_version_info(CURLVERSION_NOW);
    return (data->features & CURL_VERSION_LIBZ) == CURL_VERSION_LIBZ;
}
bool IPv6Supported() {
    const curl_version_info_data* data = ::curl_version_info(CURLVERSION_NOW);
    return (data->features & CURL_VERSION_IPV6) == CURL_VERSION_IPV6;
}
bool HttpsSupported() {
    const curl_version_info_data* data = ::curl_version_info(CURLVERSION_NOW);
    return (data->features & CURL_VERSION_SSL) == CURL_VERSION_SSL;
}
void LogCurlVersion() {
    static bool logOnce = false;
    if (!logOnce) {
        logOnce = true;
        LOG_MILESTONE("HttpClient: using " + curl_version());
        if (CompressionSupported()) {
            LOG_MILESTONE("HttpClient: Have gzip compression support");
        }
        if (IPv6Supported()) {
            LOG_MILESTONE("HttpClient: Have IPv6 support");
        }
        if (HttpsSupported()) {
            LOG_MILESTONE("HttpClient: Have HTTPS/SSL/TLS support");
        }
    }
}
} //namespace curl
} //namespace abr

#endif


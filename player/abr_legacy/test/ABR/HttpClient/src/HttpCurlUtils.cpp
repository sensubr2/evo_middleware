/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifdef CURL_STATICLIB
#include "HttpCurlUtils.h"
#include "InternalHandle.h"
#include "Multi.h"
#include "Globals.h"
#include "SystemCounter.h"
#include "Helpers.h"

//#define HTTPCLIENT_ENABLE_SPAM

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
            if(h->headersComplete()) {
                // continue download
                res = dataSize;
            }
        } else {
            res = copyHeaderValues(ptr, dataSize, h);
        }
    }

    return res;
}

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

                LOG_LOW(s_infotype[type] + removedCRmessage);
            }
        }
        break;
    default:
        // do nothing
        break;
    };

    return 0;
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
        << EasyOptionSetter<CURLOPT_DEBUGDATA, void *>(downloadHandle)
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

bool findHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char **responseValue) {
    bool found = false;
    InternalHandle *h = reinterpret_cast<InternalHandle*>(downloadHandle);
    if (h) {
        if(!h->m_headers.empty()) {
            for(abr::porting::list<abr::porting::pair<abr::porting::string, abr::porting::string> >::reverse_iterator header = h->m_headers.rbegin(); header != h->m_headers.rend(); ++header) {
                if(strcmp(header->first.c_str(), responseHeader) == 0) {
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
} //namespace curl
} //namespace abr

#endif


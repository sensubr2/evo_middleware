/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CONTENTCOMMONTYPES_H
#define CONTENTCOMMONTYPES_H

#include "PortableObjects.h"
#include "AbrCommon.h"
#include "HttpHandleWrapper.h"
#include "PCR.h"
#include "Primitive.h"

// Common typedefs and forward declarations

namespace abr {

    typedef porting::vector<MemoryPoolType> MemoryPoolList;
    static const MemoryPoolList MemoryPoolTypes = porting::list_of<MemoryPoolType>(VideoMemoryPool)(AudioMemoryPool)(SubtitleMemoryPool);

    /**
     * Helper to convert between ABR_STREAM_TYPE and MemoryPoolType
     * @param streamType One of ABR_STREAM_VIDEO, ABR_STREAM_AUDIO or ABR_STREAM_SUBTITLE
     * @returns equivalent memory pool type - VideoMemoryPool, AudioMemoryPool or SubtitleMemoryPool
     */
    MemoryPoolType StreamTypeToMemoryPoolType(ABR_STREAM_TYPE streamType);

    /**
     * Helper to convert between MemoryPoolType and ABR_STREAM_TYPE
     * @param poolType One of VideoMemoryPool, AudioMemoryPool or SubtitleMemoryPool
     * @returns equivalent stream type - ABR_STREAM_VIDEO, ABR_STREAM_AUDIO or ABR_STREAM_SUBTITLE
     */
    ABR_STREAM_TYPE MemoryPoolTypeToStreamType(MemoryPoolType poolType);

    enum PtsSource { PTS_UNKNOWN, PTS_FROM_PREPROCESS, PTS_FROM_CONTENT, PTS_FROM_POSITION };

    struct Pts90KHzValue
    {
        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> pts;
        Primitive<PtsSource, PTS_UNKNOWN>  source;

        void set(ABR_PTS_90_KHZ value, PtsSource valueSource) { pts = value; source = valueSource; }
        void reset() { pts.reset(); source.reset(); }

        Pts90KHzValue() {}
        Pts90KHzValue(ABR_PTS_90_KHZ value, PtsSource valueSource) { set(value, valueSource); }
        Pts90KHzValue(const Pts90KHzValue& other) : pts(other.pts), source(other.source) {}
        Pts90KHzValue& operator=(const Pts90KHzValue& other) {
            pts = other.pts;
            source = other.source;
            return *this;
        }

        iso13818_1::PCR asPCR() const {
            return iso13818_1::PCR(pts, 0);
        }
    };
    bool comparable(const Pts90KHzValue& a, const Pts90KHzValue& b);

    /**
     * At some points we want to use ABR_STATUS codes but only have HTTP status code arguments
     * This is a helper to smuggle ABR_STATUS codes through HTTP status code values
     * ConvertHttpStatusToAbrStatus knows how to undo this and return the specified ABR_STATUS
     */
    struct RepresentAbrStatus {
        /// HTTP status codes are in range 100-599, we apply a fixed offset for ABR_STATUS messages
        static const int AbrStatusOffset = 10000;

        static int asHttpStatus(ABR_STATUS status) {
            return AbrStatusOffset + status;
        }
        static bool inHttpStatus(int status_code) {
            return status_code >= AbrStatusOffset;
        }
        static ABR_STATUS fromHttpStatus(int status_code) {
            return static_cast<ABR_STATUS>(status_code - AbrStatusOffset);
        }
    };


    template<bool IsPlaylist, bool IsMasterPlaylist = false>
    class ConvertHttpStatusToAbrStatus
    {
        const ABR_ASYNC_RESULT m_reason;
        const int m_statusCode;

        ABR_STATUS getProxyUnreachable() const {
            return IsPlaylist ? ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED : ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED;
        }

        ABR_STATUS getDnsLookupFailed() const {
            return ABR_STATUS_MALFORMED_URI;
        }

        ABR_STATUS getNetworkUnavailable() const {
            return IsPlaylist ? ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION : ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
        }

        ABR_STATUS getServerUnreachable() const {
            return IsPlaylist ? ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION : ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
        }

        // Map Http Status codes to ABR status codes
        // See https://tools.ietf.org/html/rfc7231#section-6
        ABR_STATUS getHttpError() const {
            // NOT_FOUND / NOT_AVAILABLE status is likely to trigger a retry
            // Where possible, a more specific status should be used to skip retries and inform the user
            ABR_STATUS status = (IsPlaylist ? ABR_STATUS_POINTER_NOT_FOUND : ABR_STATUS_OBJECT_NOT_AVAILABLE);
            if (RepresentAbrStatus::inHttpStatus(m_statusCode)) {
                // Smuggling real status in HTTP status code, extract it
                status = RepresentAbrStatus::fromHttpStatus(m_statusCode);
            } else {
                if (m_statusCode < 300) {
                    // timeout
                    // either before we got any response, or during the transfer
                    // assumes we always continue the transfer if the status code is in informational or successful categories?
                    status = (IsPlaylist ? ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT : ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT);
                } else if (m_statusCode >= 300 && m_statusCode < 400) {
                    // Redirection
                    // Handled by TransferHandler, if we get here then the redirection failed
                } else if (m_statusCode >= 400 && m_statusCode < 500) {
                    // Client Error
                    switch (m_statusCode)
                    {
                    case 401: // Unauthorized
                    case 403: // Forbidden
                        status = (IsPlaylist ? ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED : ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED);
                        break;
                    case 407: // Proxy Authentication Required
                        status = (IsPlaylist ? ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED : ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED);
                        break;
                    case 408: // Request Timeout
                        // server rejected our request because we took too long, unlikely to occur?
                        status = (IsPlaylist ? ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT : ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT);
                        break;
                    case 404: // Not Found
                        status = (IsPlaylist ? (IsMasterPlaylist ? ABR_STATUS_POINTER_NOT_FOUND : ABR_STATUS_POINTER_FILE_CORRUPT) : ABR_STATUS_OBJECT_NOT_AVAILABLE);
                        break;
                    case 414: // URI Too Long
                    case 415: // Unsupported Media Type
                        // redirection loop, or bad starting URI
                        status = ABR_STATUS_MALFORMED_URI;
                        break;
                    default:
                        break;
                    }
                } else {
                    // Server Error
                    switch (m_statusCode)
                    {
                    case 504: // Gateway Timeout
                        status = (IsPlaylist ? ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT : ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT);
                        break;
                    default:
                        break;
                    }
                }
            }
            return status;
        }

    public:
        ConvertHttpStatusToAbrStatus(ABR_ASYNC_RESULT reason, int HttpStatusCode)
            : m_reason(reason)
            , m_statusCode(HttpStatusCode)
        {}

        operator ABR_STATUS() const { return getStatus(); }

        ABR_STATUS getStatus() const {
            ABR_STATUS sc;
            switch(m_reason) {
            case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
                sc = getProxyUnreachable();
                break;
            case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
                sc = getDnsLookupFailed();
                break;
            case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
                sc = getServerUnreachable();
                break;
            case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
                sc = getNetworkUnavailable();
                break;
            case ABR_ASYNC_RESULT_CANCELLED: // No problem with download.  We asked for it to be cancelled.
                sc = getHttpError();
                break;
            case ABR_ASYNC_RESULT_COMPLETE:  // No problem with download.
            default:
                sc = ABR_STATUS_NOT_A_PROBLEM;
                break;
            }
            return sc;
        }
    };

    struct ContentState;
    struct Action;

    class Event;

    /**
     * Stores a porting::promise, but adds an empty/null state not provided by porting::promise
     * Allows easier management of a promise than using a raw pointer
     */
    template<typename T>
    class OptionalPromise
    {
        porting::auto_ptr< porting::promise<T> > m_promise;
    public:
        /// @returns true if a promise has been stored and not yet retrieved
        bool hasPromise() const { return m_promise.get() != NULL; }

        /**
         * Constructor
         * @post hasPromise() == false
         */
        OptionalPromise() {}

        /**
         * Destructor
         * The promise should have been extracted before this is call is made as the promise will not be completed
         * Uncompleted promises lead to broken code...
         * @pre hasPromise() == false
         */
        ~OptionalPromise() {
            if(hasPromise()) {
                // error, should have been removed
                LOG_ERROR("OptionalPromise destroyed without retrieving Promise, expect hangs");
                m_promise.reset();
            }
        }

        /**
         * Passes ownership of the promise into this object, no other promise should be stored here already
         * @param[in] promise Promise to store in this object
         * @pre hasPromise() == false
         * @post hasPromise() == true
         * @returns true if the promise was stored
         */
        bool setPromise(porting::promise<T>& promise) {
            bool stored = false;
            if(!hasPromise()) {
                m_promise.reset(new porting::promise<T>());
                m_promise->swap(promise);
                stored = true;
            } else {
                LOG_ERROR("OptionalPromise can't store Promise, already has Promise, expect hangs");
            }
            return stored;
        }

        /**
         * Passes ownership of the promise out of this object
         * @param[out] promise Promise to receive the stored promise from this object, must be an empty promise on input!
         * @pre hasPromise() == true
         * @post hasPromise() == false
         */
        void releasePromise(porting::promise<T>& promise) {
            if(hasPromise()) {
                promise.swap(*m_promise);
                m_promise.reset();
            } else {
                LOG_WARNING("OptionalPromise can't retrieve Promise, no Promise stored");
            }
        }

        /**
         * Swaps stored promise with another OptionalPromise
         * Ownership of promise is moved to other OptionalPromise
         * Prefer this to sequences of setPromise/releasePromise as this call preserves the empty OptionalPromise state
         * @param[in/out] o Other OptionalPromise
         */
        void swap(OptionalPromise<T>& o) {
            porting::promise<T>* temp = m_promise.release();
            m_promise = o.m_promise;
            o.m_promise.reset(temp);
        }
    };
}

#endif // CONTENTCOMMONTYPES_H

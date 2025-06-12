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

#ifndef __HTTP_INTERNAL_HANDLE_H__
#define __HTTP_INTERNAL_HANDLE_H__

#include "HttpTypesAll.h"
#include "Easy.h"
#include "PortableObjects.h"
#include "Primitive.h"

namespace abr {
namespace curl {
 
    /// selector to differentiate between sync and async handles
    enum INTERNAL_HANDLE_TYPE {
        SYNC_PRIVATE_HANDLE,
        ASYNC_PRIVATE_HANDLE
    };

    /**
     * Common base for sync and async handles
     */
    struct InternalHandle
    {
        INTERNAL_HANDLE_TYPE m_handleType;

        /// intrusive reference counting implementation (so we can pass raw pointers about and still ref count)

        /// reference counting for this handle
        abr::porting::mutex m_refMutex;
        Primitive<int, 1> m_refCount;
        /// increments ref count
        void addRef() {
            abr::porting::mutex::scoped_lock lock(m_refMutex);
            ++m_refCount;
        }
        /// decreases ref count, destroys if zero reached
        void removeRef() {
            abr::porting::mutex::scoped_lock lock(m_refMutex);
            if(--m_refCount == 0) {
                lock.unlock();
                delete this;
            }
        }

        /// Mutex for this handle
        abr::porting::mutex m_mutex;
        /// Curl easy object for this handle
        abr::curl::Easy::Ptr m_easy;
        /// flag to say the transfer is paused
        Primitive<bool, false> m_isPaused;
        /// Http response header data
        abr::porting::list<abr::porting::pair<abr::porting::string, abr::porting::string> > m_headers;
        /// Parent session for callbacks
        ABR_SESSION m_session;
        
        /// Constructor
        InternalHandle(INTERNAL_HANDLE_TYPE type) : m_handleType(type), m_session(NULL) {}
        /// Destructor
        virtual ~InternalHandle() {}

        /// Conversion to external type
        ABR_HTTP_HANDLE toHandle() { return reinterpret_cast<ABR_HTTP_HANDLE>(this); }

        /**
         * Called once end of headers detected, can access m_headers and see all header values now
         * @returns true to continue the transfer, or false to cancel
         */
        virtual bool headersComplete() { return true; }
        /**
         * Called for each new piece of data received
         * @param[in] piece data buffer details
         * @returns length to continue the transfer, or 0 to cancel
         */
        virtual size_t dataReceived(ABR_HTTP_TRANSFER_PIECE piece) { return 0; }
        /**
         * Called once transfer is complete (or cancelled)
         * @param status Code from Curl indicating why the transfer is complete
         */
        virtual void transferComplete(CURLcode status) {}
        /**
         * Called if transfer is resumed after pausing
         * @returns true if transfer needs to be restarted
         */
        virtual bool transferContinuing() {
            porting::mutex::scoped_lock lock(m_mutex);
            bool wasPaused = m_isPaused;
            m_isPaused = false;
            return wasPaused;
        }
    };

    /**
     * Helper function to convert from InternalHandle to SyncHandle or AsyncHandle
     * @param handle Handle to convert
     * @returns converted handle or NULL if handle is not of correct type
     */
    template<typename T>
    T* GetFromInternal(InternalHandle *handle) {
        if(handle != NULL && handle->m_handleType == T::RequiredType) {
            return static_cast<T*>(handle);
        }
        return NULL;
    }

    /**
     * Helper function to convert from ABR_HTTP_HANDLE to SyncHandle or AsyncHandle
     * @param handle Handle to convert
     * @returns converted handle or NULL if handle is not of correct type
     */
    template<typename T>
    T* GetFromHttpHandle(ABR_HTTP_HANDLE handle) {
        return GetFromInternal<T>(reinterpret_cast<InternalHandle*>(handle));
    }

}   // namespace curl
}   // namespace abr

#endif  // __HTTP_INTERNAL_HANDLE_H__

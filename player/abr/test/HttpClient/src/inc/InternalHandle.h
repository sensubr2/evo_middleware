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
    private:
        /// reference counting for this handle
        abr::porting::mutex m_refMutex;
        Primitive<int, 1> m_refCount;
    protected:
        virtual void selfDestruct() = 0;
    public:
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
                selfDestruct();
            }
        }
    public:
        /// @TODO: reconsider locking behaviours

        /// Mutex for this handle
        mutable abr::porting::mutex m_mutex;
        /// Curl easy object for this handle
        abr::curl::Easy::Ptr m_easy;
        /// counter to distinguish different requests
        Primitive<unsigned int> m_version;
        /// flag to say the transfer is paused
        Primitive<bool, false> m_isPaused;
        /// Http response header data
        abr::porting::list<abr::porting::pair<abr::porting::string, abr::porting::string> > m_headers;
        /// Parent session for callbacks
        ABR_SESSION m_session;
    public:
        /// Constructor
        InternalHandle(INTERNAL_HANDLE_TYPE type) : m_handleType(type), m_session(NULL) {}
        /// Destructor
        virtual ~InternalHandle() {}

        /// Conversion to external type
        ABR_HTTP_HANDLE toExternalHandle() { return reinterpret_cast<ABR_HTTP_HANDLE>(this); }

        /**
         * Called once end of headers detected, can access m_headers and see all header values now
         * @param[in] statusCode Http Status Code
         * @returns true to continue the transfer, or false to cancel
         */
        virtual bool headersComplete(long statusCode) { return true; }
        /**
         * Same as headersComplete() but called while m_mutex is held.
         * Called once end of headers detected, can access m_headers and see all header values now
         * @param[in] lock Lock that is held.
         * @param[in] statusCode Http Status Code
         * @returns true to continue the transfer, or false to cancel
         */
        virtual bool headersCompleteLocked(abr::porting::mutex::scoped_lock &lock, long statusCode) { return headersComplete(statusCode); }
        /**
         * Called after headersComplete() returns true, chance to initialise before dataReceived() is called.
         */
        virtual void startingDataTransfer() {}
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
        /**
         * @returns true if the transfer has been paused
         */
        bool isPaused() const {
            porting::mutex::scoped_lock lock(m_mutex);
            return m_isPaused;
        }
        /**
         * Once the transfer has completed, this will return false
         * @param version Checks that handle has not been changed since the request was made
         * @returns true if the Curl transfer handle is valid
         */
        bool isActive(unsigned int version) const {
            porting::mutex::scoped_lock lock(m_mutex);
            return (m_version == version) && m_easy;
        }

        /**
         * @param version Checks that handle has not been changed since the request was made
         * @returns true if the Version check passes
         */
        bool isSameVersion(unsigned int version) const {
            porting::mutex::scoped_lock lock(m_mutex);
            return (m_version == version);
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

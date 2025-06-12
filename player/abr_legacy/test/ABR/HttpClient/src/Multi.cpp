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

#include "Multi.h"
#include "AbrCommon.h"

namespace abr {
    namespace curl {

        /// helper to create a timeval struct
        static timeval millisecondsToTimeval(long milliseconds) {
            timeval ret = {0,0};
            ret.tv_sec = milliseconds / 1000;
            ret.tv_usec = (milliseconds % 1000) * 1000;
            return ret;
        }
        /**
         * @return A timeout that is capped at 1s
         */
        static timeval calculateSelectTimeout(CURLM *handle, const int cap) {
            long millis = 0;
            ::curl_multi_timeout(handle, &millis);
            //do not apply a negative timeout
            if(millis < 0 || millis > cap) {
                millis = cap;
            }
            return millisecondsToTimeval(millis);
        }

        Multi::Multi() : m_multi(::curl_multi_init()) {}

        Multi::~Multi() { ::curl_multi_cleanup(m_multi); }

        void Multi::add(const Easy::Ptr& handle) {
            m_queuedHandles.push_back(handle);
            ::curl_multi_add_handle(m_multi, handle->getPrivateHandle());
        }

        bool Multi::remove(CURL* handle) {
            porting::list<Easy::Ptr>::iterator it = m_queuedHandles.begin();
            for(; it != m_queuedHandles.end(); ++it) {
                if((*it)->getPrivateHandle() == handle) {
                    break;
                }
            }

            CURLMcode rc = ::curl_multi_remove_handle(m_multi, handle);

            const bool found = (it != m_queuedHandles.end());
            if(found) {
                m_queuedHandles.erase(it);
            } else {
                LOG_ERROR("Removed handle from multi, but we couldn't find it in our internal list: " 
                    + abr::porting::lexical_cast<abr::porting::string>(handle) 
                    + " rc: " + abr::porting::lexical_cast<abr::porting::string>(rc));
                rc = CURLM_OK;
            }
            return found;
        }

        bool Multi::remove(const Easy::Ptr& easy) {
            return remove(easy->getPrivateHandle());
        }

        int Multi::perform() {
            int runningHandles = 0;
            while(::curl_multi_perform(m_multi, &runningHandles) == CURLM_CALL_MULTI_PERFORM) {
                // repeat call
            }
            return runningHandles;
        }

        CURL_STATUS Multi::waitForActivity(long maxTimeoutMs) {
            CURL_STATUS result = CURL_STATUS_ERROR;
            fd_set r, w, e;
            int maxDescriptors = -1;

            FD_ZERO(&r);
            FD_ZERO(&w);
            FD_ZERO(&e);

            timeval timeout = calculateSelectTimeout(m_multi, maxTimeoutMs);

            // get the sockets for waiting in the select
            CURLMcode mode = ::curl_multi_fdset(m_multi, &r, &w, &e, &maxDescriptors);
            if(mode == CURLM_OK) {
                if(maxDescriptors >= 0) {
                    int rc;
                    // :select takes a NUll pointer to indicate no timeout, not just the value 0, like NDS_ABR and cURL
                    rc = ::select(maxDescriptors + 1, &r, &w, &e, (maxTimeoutMs > 0 ? &timeout : NULL));

                    switch (rc) {
                    case -1:// error
                        break;
                    case 0: // timeout
                        result = CURL_STATUS_TIMEOUT;
                        break;
                    default: // there is data to handle
                        result = CURL_STATUS_OK;
                        break;
                    }
                }
            }
            return result;
        }

        CURLMsg* Multi::getMsg() {
            int messagesRemaining = 0;
            return ::curl_multi_info_read(m_multi, &messagesRemaining);
        }

        CURL_STATUS Multi::serviceIoRequest(const int timeoutMs, CURLcode &curlResult, long &responseCode) {
            if(waitForActivity(timeoutMs) == CURL_STATUS_ERROR) {
                abr::porting::sleep(timeoutMs);
            }
            return performIoRequest(curlResult, responseCode);
        }

        CURL_STATUS Multi::performIoRequest(CURLcode &curlResult, long &responseCode) {
            CURL_STATUS result = CURL_STATUS_PENDING;
            curlResult = CURLE_OK;
            responseCode = 0;

            perform();
            CURLMsg *msg;
            while((msg = getMsg())) {
                if(msg->msg == CURLMSG_DONE) {
                    curlResult = msg->data.result;
                    ::curl_easy_getinfo(msg->easy_handle, CURLINFO_RESPONSE_CODE, &responseCode);
                    if (curlResult == CURLE_OK) {
                        result = CURL_STATUS_OK;
                    } else {
                        result = CURL_STATUS_ERROR;
                    }
                    remove(msg->easy_handle);
                    break;
                }
            }
            return result;
        }

    } //namespace curl
} //namespace abr

#endif //CURL_STATICLIB

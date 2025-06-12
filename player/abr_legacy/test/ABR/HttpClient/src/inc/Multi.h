/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef __MULTI_H__
#define __MULTI_H__

#ifdef CURL_STATICLIB

#include "Easy.h"

namespace abr {
namespace curl {

/**
 * Simple wrapper for a CURL multi handle.
 */
class Multi
{
public:
	/**
	 * Constructor.
	 */
    Multi();
	/**
	 * Destructor.
	 */
    ~Multi();
    /**
     * Associate the easy instance with this object.
     * @param[in] easy The instance to associate with the object.
     */
    void add(const Easy::Ptr& handle);
    /**
     * Remove association with this object.
     * @param[in] handle The instance to disassociate with the object.
     * @return True if the instance matched the internal list of active handles
     */
    bool remove(CURL* handle);
    /**
     * Remove association with this object.
     * @param[in] easy The instance to disassociate with the object.
     * @return True if the instance matched the internal list of active handles
     */ 
    bool remove(const Easy::Ptr& easy);
    
    /**
     * Attempt to perform work on the associated easy instances.
     * @return Number of active incomplete handles.
     */
    int perform();
    
    /**
     * Block up to a maximum of the timeout specified waiting for work to be ready to be done.
     * Does not call perform.
     * @param[in] timeoutMs Maximum time to wait (in milliseconds).
     * @return CURL_STATUS_TIMEOUT if wait timed out, CURL_STATUS_OK if there is work to be done, or CURL_STATUS_ERROR.
     */
    CURL_STATUS waitForActivity(long maxTimeoutMs);

    /**
     * Gets any queued completion messages.
     * @return Message from Multi queue, or NULL if nothing queued.
     */
    CURLMsg* getMsg();
    
    /**
     * Block upto a maximum of the timeout specified and call perform() if work is ready to be done.
     * Automatically completes one transfer, parallel requests should use perform(), waitForActivity() and getMsg() directly.
     * @param[in] timeoutMs Maximum time to wait (in milliseconds).
     * @param[out] curlResult Result code for the completed transfer
     * @param[out] responseCode HTTP response code for the completed transfer
     * @return CURL_STATUS_OK if something completed, or CURL_STATUS_PENDING if nothing completed or CURL_STATUS_TIMEOUT if timeout was reached
     */
    CURL_STATUS serviceIoRequest(const int timeoutMs, CURLcode &curlResult, long &responseCode);
    
    /**
     * Attempt to perform work on the associated easy instance.
     * Automatically completes one transfer, parallel requests should use perform(), waitForActivity() and getMsg() directly.
     * @param[out] curlResult Result code for the completed transfer
     * @param[out] responseCode HTTP response code for the completed transfer
     * @return CURL_STATUS_OK if something completed, or CURL_STATUS_PENDING if nothing completed or CURL_STATUS_TIMEOUT if timeout was reached
     */
    CURL_STATUS performIoRequest(CURLcode &curlResult, long &responseCode);
private:
	///The multi handle managed by this class.
    CURLM *const m_multi;
    ///The current requests
    porting::list<Easy::Ptr> m_queuedHandles;
};

} //namespace curl
} //namespace abr

#endif //CURL_STATICLIB


#endif //__MULTI_H__

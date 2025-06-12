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
 * $Id: //depot/_Core/Latest/Streaming/PublishingPoint/Easy.h#1 $
 */

#ifndef __EASY_H__
#define __EASY_H__

#ifdef CURL_STATICLIB

#include "Helpers.h"

namespace abr {
namespace curl {
/// internal status codes for performing curl operations
enum CURL_STATUS
{
    CURL_STATUS_OK,
    CURL_STATUS_PENDING,
    CURL_STATUS_TIMEOUT,
    CURL_STATUS_ERROR
};
/**
 * Wrapper for libcurl's easy handle.
 */
class Easy : private abr::porting::noncopyable {
public:
    typedef abr::porting::shared_ptr<Easy> Ptr;
    /**
     * Constructor.
     */
    Easy();
    /**
     * Destructor.
     */
    ~Easy();
    /**
     * Used to apply and chain options on this handle.
     * @param[in] option The option to set.
     * @return this.
     */
    Easy &operator << (const OptionSetter &option);
    /**
     * Examine the outcome (of identifier I, type T) of a transfer.
     * @param[out] data The outcome requested.
     * @return true if this information could be retrieved.
     */
    template<CURLINFO I, typename T>
    bool getResult(T *data) const {
        return CURLE_OK == ::curl_easy_getinfo(getPrivateHandle(), I, data);
    }
    /**
     * Run the transfer.
     * This function shall only return once the transfer is complete.
     * @param[out] curlCode Curl status code for transfer
     * @param[out] response HTTP response code for transfer
     * @return CURL_STATUS_OK if successful otherwise CURL_STATUS_ERROR
     */
    CURL_STATUS perform(CURLcode &curlCode, long &response) const;
    /**
    * Let Multi see the handle.
    */
    CURL *getPrivateHandle() const;

private:
    /**
    * The handle.
    */
    CURL *_handle;
};

} //namespace curl
} //namespace abr
#endif //CURL_STATICLIB

#endif //__EASY_H__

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
 * $Id: //depot/_Core/Latest/Streaming/PublishingPoint/Easy.cpp#1 $
 */

#include "Easy.h"
#ifdef CURL_STATICLIB

namespace abr {
namespace curl {

Easy::Easy() 
: _handle(::curl_easy_init()) {
}

Easy::~Easy() {
	::curl_easy_cleanup(_handle);
}

Easy &Easy::operator <<(const abr::curl::OptionSetter &option) {
	option.setOption(_handle);
	return *this;
}

CURL *Easy::getPrivateHandle() const {
	return _handle;
}

CURL_STATUS Easy::perform(CURLcode &curlCode,long &response) const {
    CURL_STATUS status = CURL_STATUS_ERROR;

    curlCode = ::curl_easy_perform(_handle);
    response = 0;
    ::curl_easy_getinfo(_handle, CURLINFO_RESPONSE_CODE, &response);
    if (curlCode == CURLE_OK) {
        status = CURL_STATUS_OK;
    }
    return status;
}


} //namespace curl
} //namespace abr

#endif //CURL_STATICLIB

/*
 * Copyright (c) 2013: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef ABR_INCLUDE_INTERNAL_URL_BUILDER
#include "TestUrlBuilder.h"

namespace abr {
    static UrlBuilder* nextBuilder = NULL;

    // If a custom UrlBuilder has been created in a test it is given to the client library
    // otherwise a default UrlBuilder is given to the client library
    UrlBuilder* UrlBuilderFactory::CreateUrlBuilder(ABR_USER_DATA user_data) {
        UrlBuilder* result = NULL;
        if(nextBuilder == NULL) {
            result = new UrlBuilder;
        } else {
            result = nextBuilder;
            nextBuilder = NULL;
        }
        return result;
    };

    TestUrlBuilder::Helper::Helper() : builder(new TestUrlBuilder) {
        nextBuilder = builder;
    }
    TestUrlBuilder::Helper::~Helper() {
        // if nextBuilder has not already been provided to client library, delete here
        delete nextBuilder;
        nextBuilder = NULL;
    }
}
#endif

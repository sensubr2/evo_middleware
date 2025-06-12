/*
 * Copyright (c) Synamedia. All rights reserved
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

/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "UrlBuilder.h"

namespace abr {
    UrlBuilder* UrlBuilderFactory::CreateUrlBuilder(ABR_USER_DATA user_data) {
        return new UrlBuilder();
    }
}; // namespace abr // LCOV_EXCL_LINE

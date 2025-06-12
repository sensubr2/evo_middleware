/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef URLBUILDERTEST_H
#define URLBUILDERTEST_H

#include "UrlBuilder.h"

#include "gtest/gtest.h"

namespace abr {

class UrlBuilderTest : public ::testing::Test {
public:
    UrlBuilder m_urlBuilder;
};

} // namespace abr

#endif

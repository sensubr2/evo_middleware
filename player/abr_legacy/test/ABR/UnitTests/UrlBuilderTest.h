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

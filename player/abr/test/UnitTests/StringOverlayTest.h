/*
 * Copyright (c) 2013: NDS Limited 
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
#ifndef STRINGOVERLYTEST_H
#define STRINGOVERLYTEST_H

#include "gtest/gtest.h"

namespace abr {

    class StringOverlayTest : public ::testing::Test {
    public:
    StringOverlayTest();

    // TEST STRINGS
    porting::string noComma;
    StringOverlay noCommaSo;

    porting::string comma;
    StringOverlay commaSo;

    porting::string commaQuote;
    StringOverlay commaQuoteSo;

    porting::string realLifeExample;
    StringOverlay realLifeExampleSo;

    porting::string absoluteUrl;
    StringOverlay absoluteUrlSo;
};

}

#endif

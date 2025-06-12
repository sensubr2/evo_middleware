/*
 * Copyright (c) 2012: NDS Limited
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
#ifndef PMTPARSERTEST_H
#define PMTPARSERTEST_H

#include "AbrCommon.h"

#include "gtest/gtest.h"

namespace abr {

class PmtParserTest : public ::testing::Test {
protected:

    porting::vector<ABR_STREAM_DETAIL> m_streamCollection;

    void checkExpectedStreams(abr::porting::vector<ABR_STREAM_DETAIL> & streamCollection,
                              ABR_STREAM_DETAIL* expected_results,
                              int expected_size) const;
};

}

#endif


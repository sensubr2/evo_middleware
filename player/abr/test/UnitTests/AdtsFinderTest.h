/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef ADTSFINDERTEST_H
#define ADTSFINDERTEST_H

#include "AdtsFinder.h"
#include "gtest/gtest.h"

namespace abr {
namespace demux {

    class AdtsFinderTest : public ::testing::Test {
    public:
        void generatePts(porting::auto_ptr<AdtsFinder>& adtsFinder, const iso13818_1::PCR &firstPTS, const iso13818_1::PCR *pts, abr::porting::vector<iso13818_1::PES *> &frames);
        unsigned int getSize(porting::auto_ptr<AdtsFinder>& adtsFinder);
        void onCompletedPes(porting::auto_ptr<AdtsFinder>& adtsFinder, const iso13818_1::PCR *pts);
    };

} // demux
} // abr

#endif

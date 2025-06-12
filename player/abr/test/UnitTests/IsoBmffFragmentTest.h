/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef ISOBMFFFRAGMENTTEST_H
#define ISOBMFFFRAGMENTTEST_H

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "IsoBmffFragment.h"

namespace iso14496_12 {
    class IsobmffFragmentTest : public ::testing::Test
    {
    public:
        void setIDRs(IsoBmffFragment& f, porting::vector<IDRFrameEntry>& idrs);

    };
} // iso14496_12

#endif //ISOBMFFFRAGMENTTEST_H

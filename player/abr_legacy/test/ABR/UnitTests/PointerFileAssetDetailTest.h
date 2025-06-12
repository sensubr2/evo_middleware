#ifndef POINTERFILEASSETDETAILTEST_H
#define POINTERFILEASSETDETAILTEST_H

#include "PointerFileAssetDetail.h"

#include "gtest/gtest.h"

namespace abr {

class PointerFileAssetDetailTest : public ::testing::Test {
protected:

    bool isAtVirtualLivePoint(PointerFileAssetDetail pfAssetDetail);
};

} // namespace abr

#endif

#ifndef PORTABLEOBJECTSNOSTLTEST_H
#define PORTABLEOBJECTSNOSTLTEST_H

#ifdef ABR_NO_STL

#include "gtest/gtest.h"

namespace abr {

namespace porting {

template <typename T>
class PortableObjectsNoStlTest : public ::testing::Test {
protected:

};

} // namespace porting

} // namespace abr

#endif

#endif

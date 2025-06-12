#ifndef PORTABLEOBJECTSNOBOOSTTEST_H
#define PORTABLEOBJECTSNOBOOSTTEST_H

#ifdef ABR_NO_BOOST

#include "ABR.h"

#include "AbrCommon.h"
#include "StructorCounter.h"
#include "Tester.h"

#include "gtest/gtest.h"


namespace abr{
namespace porting{

/** Typedef for instantiation and destruction counting class. */
typedef test::StructorCounter<test::CheckCallCount<test::CheckNoLeak<> > > BoostStructorCounter;

/** Test class for boost replacement libraries, such as shared_ptr. */
class PortableObjectsNoBoostTest : public ::testing::Test {
protected :
    template <typename T>
    unsigned int getRefCount(abr::porting::shared_ptr<T> * ptr);

    unsigned int getConstructCount(abr::porting::shared_ptr<BoostStructorCounter> * ptr);
};

} //porting
} //abr

#endif

#endif


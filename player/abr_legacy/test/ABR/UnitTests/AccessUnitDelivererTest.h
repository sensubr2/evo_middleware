#ifndef ACCESSUNITDELIVERERTEST_H
#define ACCESSUNITDELIVERERTEST_H

#include "gtest/gtest.h"

#include "AccessUnitDeliverer.h"

namespace abr {

class TSSegmentParser;

class AccessUnitDelivererTest : public ::testing::Test {
public:
    void deliverStreamingReady(deliverer::demux::AccessUnitDeliverer &deliverer, deliverer::demux::AccessUnitSegment::LIST &segList);
    // function to take the place of the stream selection callback
    void selectStreams(abr::TSSegmentParser *parser);

};

} // namespace abr

#endif //ACCESSUNITDELIVERERTEST_H

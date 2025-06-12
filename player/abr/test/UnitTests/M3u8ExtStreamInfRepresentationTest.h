/*
 * Copyright (c) Synamedia. All rights reserved
 */


#ifndef M3U8EXTSTREAMINFREPRESENTATIONTEST_H
#define M3U8EXTSTREAMINFREPRESENTATIONTEST_H

#include "M3u8ExtStreamInfRepresentation.h"

#include "gtest/gtest.h"

namespace abr {
namespace m3u8 {

class M3u8ExtStreamInfRepresentationTest : public ::testing::Test {
public:
    porting::string getAudioCodec(porting::auto_ptr<M3u8ExtStreamInfRepresentation>& rep);
    porting::string getVideoCodec(porting::auto_ptr<M3u8ExtStreamInfRepresentation>& rep);
};

} // m3u8
} // abr

#endif

/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef POINTERFILEPARSERTEST_H
#define POINTERFILEPARSERTEST_H

#include "PointerFileParser.h"
#include "DeliveryMode.h"

#include "DummyDownloadCallback.h"
#include "DummyTimeoutPolicy.h"

#include "gtest/gtest.h"

namespace abr {

class PointerFileParserTest : public ::testing::Test {
    
protected:
	static DummyDownloadCallback dummyDownloadCallback;
	static DummyTimeoutPolicy dummyTimeoutPolicy;

	void getFullSubChannelDetails(PointerFileParser * pfp, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChans);
    bool didParseSubChannelStructureSucceed(PointerFileParser * pfp);
    bool parseSubChannelStructure(PointerFileParser * pfp);
    int getSubChannelStructure(PointerFileParser * pfp);
    void setSubChannelStructure(PointerFileParser * pfp, int value);
    porting::string generateSubChannelStructure(PointerFileParser * pfp, const unsigned long chunkNumber) const;
    bool readFile(const std::string &path, porting::vector<char> &doc);

};

}

#endif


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
#ifndef DASHSEGMENTTEMPLATETEST_H
#define DASHSEGMENTTEMPLATETEST_H

#include "DashSegmentTemplate.h"
#include "UsefulAssert.h"

#include "gtest/gtest.h"

namespace abr {

namespace dash {

class DashSegmentTemplateTest : public ::testing::Test {
public:
    DashSegmentTemplateTest();
protected:

    DashSegmentTemplate m_dashSegmentTemplate;

    void setMedia(const porting::string &str);

};


}   // namespace dash

}   // namespace abr

#endif


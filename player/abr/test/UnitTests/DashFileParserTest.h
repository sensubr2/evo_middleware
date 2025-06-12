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
#ifndef DASHFILEPARSERTEST_H
#define DASHFILEPARSERTEST_H

#include "DashSegmentInfo.h"
#include "DashMPD.h"
#include "DashFileParser.h"
#include "DashAdaptationSetID.h"
#include "gtest/gtest.h"

#include "MockCallbacks.h"
#include "UtcTimeInstant.h"

namespace abr {

porting::string utcTimeInstantToResponseTime(UtcTimeInstant &instant);
void getMpdFilesInDir(const porting::string &directory, porting::vector<porting::string> &mpdList, bool prefixDirectory=false);
porting::string reformPeriodId(porting::string targetPeriodId);

namespace dash {


class DashFileParserBase {
protected:
    static porting::string test_path;

    bool compareStringWithFile(porting::string actualResult, porting::string expectedResultFile);
    // Create new fileparser and parse given file
    porting::auto_ptr<FileParserBase> parseMPDTestFile(porting::string name);
    // Parse given file with existing fileparser
    void parseMPDTestFile(porting::string name, porting::auto_ptr<FileParserBase>& fileParser);
};


class DashFileParserTest : public DashFileParserBase, public ::testing::TestWithParam<const char *> {
public:
    ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;
    DashAdaptationSetID getDefaultAdaptationSet(porting::shared_ptr<dash::DashFileParser>& parser);
    unsigned int getSegmentInfoForSegmentIndexRange(porting::shared_ptr<dash::DashFileParser> parser,
                                                    const porting::string label,
                                                    const unsigned long start, const unsigned long end,
                                                    IndexToSegmentInfoMap &segmentInfoMap,
                                                    const size_t limit) const;
};

struct FileTestParam {
    porting::string filename;
    bool isValid;

    FileTestParam() : filename(), isValid(false) {}
    FileTestParam(const porting::string& f, bool v) : filename(f), isValid(v) {}
    FileTestParam( const FileTestParam& o) : filename(o.filename), isValid(o.isValid) {}
};

class DashInvalidParsingTest : public DashFileParserBase, public ::testing::TestWithParam<FileTestParam> {
};
} // namespace dash
} // namespace abr

#endif

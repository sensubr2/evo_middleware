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
#ifndef M3U8CONTENTLOADERTEST_H
#define M3U8CONTENTLOADERTEST_H

#include "DummyTimeoutPolicy.h"
#include "EncryptionMethod.h"
#include "M3u8ContentLoader.h"
#include "ConsumerCallback.h"
#include "SystemCounter.h"
#include "M3u8Tag.h"
#include "GtestHelper.h"
#include "gtest/gtest.h"
#include "M3u8DocumentBuilder.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

struct M3u8ContentLoaderUnitTestersStarterPack {

    static porting::shared_ptr<ByteRangeUri> m_defaultFileDetails;

    M3u8ContentLoaderUnitTestersStarterPack(
        const porting::vector<char> &doc,
        porting::shared_ptr<ByteRangeUri> fileDetails = m_defaultFileDetails,
        ABR_SESSION_TYPE sessionType = ABR_SESSION_TYPE_PLAYBACK,
        porting::shared_ptr<M3u8MediaSourceSet> lastMediaSourceSet = porting::shared_ptr<M3u8MediaSourceSet>()) :
        m_systemCounter(0),
        m_tagMap(M3u8Tag::createTagMap()),
        m_contentLoader(doc, fileDetails, m_tagMap, porting::shared_ptr<DateRanges>(new DateRanges), lastMediaSourceSet
    ) {
        m_contentLoader();
    }

    SystemCounter m_systemCounter;
    DummyTimeoutPolicy m_timeoutPolicy;
    M3u8Tag::TagMapType m_tagMap;
    M3u8ContentLoader m_contentLoader;
};


struct M3u8ContentLoaderExtUnitTestersStarterPack {

    M3u8ContentLoaderExtUnitTestersStarterPack(
        const porting::vector<char> &doc,
        porting::shared_ptr<ByteRangeUri> fileDetails = M3u8ContentLoaderUnitTestersStarterPack::m_defaultFileDetails) :
        m_systemCounter(0),
        m_tagMap(M3u8Tag::createTagMap()),
        m_contentLoader(doc, fileDetails, m_tagMap, porting::shared_ptr<DateRanges>(new DateRanges)) {
        m_contentLoader();
    }

    SystemCounter m_systemCounter;
    DummyTimeoutPolicy m_timeoutPolicy;
    M3u8Tag::TagMapType m_tagMap;
    M3u8ContentLoaderExt m_contentLoader;
};

class M3u8ContentLoaderTest : public ::testing::Test {
public:
    void checkErrMsgStatus(M3u8ContentLoaderUnitTestersStarterPack * t, bool errors, bool messages);
    void checkErrWarnMsgStatus(M3u8ContentLoaderUnitTestersStarterPack * t, bool errors, bool warnings, bool messages);
    void checkErrWarnMsgStatus(M3u8ContentLoaderExtUnitTestersStarterPack * t, bool errors, bool warnings, bool messages);
    void checkVersion(M3u8ContentLoaderUnitTestersStarterPack * t, int version);
    void checkVersion(M3u8ContentLoaderExtUnitTestersStarterPack * t, int version);
    bool rangesWithEndOnNextOverlap(M3u8ContentLoaderUnitTestersStarterPack * t);
    porting::shared_ptr<DateRanges>& getDateRanges(M3u8ContentLoaderUnitTestersStarterPack * t);
private:
};

class M3u8ContentLoaderLineEndingTest
    : public M3u8ContentLoaderTest,
      public ::testing::WithParamInterface<const M3u8DocumentBuilder::LineEndingType *> {
};

class M3u8ContentLoaderWithBoolTest
    : public M3u8ContentLoaderTest,
      public ::testing::WithParamInterface<bool> {
};

class M3u8ContentLoaderHistoryTest
    : public M3u8ContentLoaderTest {
public:
    struct ExpectedValues {
        porting::string relativeUrl;
        unsigned long   seq;
        DurationMs      duration;
        UtcTimeInstant  startUtcPoint;

        void check(const M3u8MediaSource &mediaSource);
    };
    void checkAll(size_t expectedCount, ExpectedValues expectedValues[], const porting::shared_ptr<M3u8MediaSourceSet> mediaSources);
};

} // namespace m3u8

} // namespace abr

#endif

#endif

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
#include "M3u8ContentLoaderTest.h"
#include "IntType.h"
#include "M3u8ExtMediaRepresentation.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

porting::shared_ptr<ByteRangeUri> M3u8ContentLoaderUnitTestersStarterPack::m_defaultFileDetails(new ByteRangeUri(
    make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

void M3u8ContentLoaderTest::checkErrMsgStatus(M3u8ContentLoaderUnitTestersStarterPack * t, bool errors, bool messages)
{
    EXPECT_EQ(errors, t->m_contentLoader.m_errorHandler.m_errorOccurred);
    EXPECT_EQ(messages, t->m_contentLoader.m_errorHandler.m_messageOccurred);
}

void M3u8ContentLoaderTest::checkErrWarnMsgStatus(M3u8ContentLoaderUnitTestersStarterPack * t, bool errors, bool warnings, bool messages)
{
    EXPECT_EQ(errors, t->m_contentLoader.m_errorHandler.m_errorOccurred);
    EXPECT_EQ(warnings, t->m_contentLoader.m_errorHandler.m_warningOccurred);
    EXPECT_EQ(messages, t->m_contentLoader.m_errorHandler.m_messageOccurred);
}

void M3u8ContentLoaderTest::checkErrWarnMsgStatus(M3u8ContentLoaderExtUnitTestersStarterPack * t, bool errors, bool warnings, bool messages)
{
    EXPECT_EQ(errors, t->m_contentLoader.m_errorHandler.m_errorOccurred);
    EXPECT_EQ(warnings, t->m_contentLoader.m_errorHandler.m_warningOccurred);
    EXPECT_EQ(messages, t->m_contentLoader.m_errorHandler.m_messageOccurred);
}


void M3u8ContentLoaderTest::checkVersion(M3u8ContentLoaderUnitTestersStarterPack * t, int version)
{
    EXPECT_EQ(version, t->m_contentLoader.m_versionNumber);
}

void M3u8ContentLoaderTest::checkVersion(M3u8ContentLoaderExtUnitTestersStarterPack * t, int version)
{
    EXPECT_EQ(version, t->m_contentLoader.m_versionNumber);
}

bool M3u8ContentLoaderTest::rangesWithEndOnNextOverlap(M3u8ContentLoaderUnitTestersStarterPack * t) {
    return t->m_contentLoader.rangesWithEndOnNextOverlap();
}

porting::shared_ptr<DateRanges>& M3u8ContentLoaderTest::getDateRanges(M3u8ContentLoaderUnitTestersStarterPack * t) {
    return t->m_contentLoader.m_dateRanges;
}

void M3u8ContentLoaderHistoryTest::checkAll(size_t expectedCount, ExpectedValues expectedValues[], const porting::shared_ptr<M3u8MediaSourceSet> mediaSources) {
    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(expectedCount, mediaSources->size());

    unsigned int idx = 0;

    if (mediaSources.get())
    {
        for (M3u8MediaSourceSet::const_iterator mediaSourceIter = mediaSources->begin();
             mediaSourceIter != mediaSources->end(); ++mediaSourceIter, ++idx)
        {
            expectedValues[idx].check(*mediaSourceIter);
        }
    }
}

void M3u8ContentLoaderHistoryTest::ExpectedValues::check(const M3u8MediaSource &mediaSource) {
    EXPECT_STREQ(relativeUrl.c_str(), static_cast<const porting::string &>(mediaSource.m_uriDetails->getRelativeUri()).c_str());
    EXPECT_EQ(seq, mediaSource.m_mediaSequenceNo);
    EXPECT_EQ(duration, mediaSource.m_durationMs);
    EXPECT_EQ(startUtcPoint, mediaSource.m_utcAsEpochMs);
}

TEST_P(M3u8ContentLoaderLineEndingTest, testLineEndings) {

    const M3u8DocumentBuilder::LineEndingType * p_lineEndings = GetParam();

    M3u8DocumentBuilder doc;

    doc.setLineEndingType(p_lineEndings[0]);
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:10,");

    doc.setLineEndingType(p_lineEndings[1]);
    doc
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testLineEndings");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }


    EXPECT_EQ(ABR_ASSET_TYPE_VOD, t.m_contentLoader.getAssetType());
    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(1), mediaSources->size());

    EXPECT_STREQ("http://localhost/file1.ts", static_cast<const porting::string &>(mediaSources->front().m_uriDetails->getAbsoluteUri()).c_str());
    EXPECT_STREQ("file1.ts", static_cast<const porting::string &>(mediaSources->front().m_uriDetails->getRelativeUri()).c_str());
    EXPECT_EQ(10000, mediaSources->front().m_durationMs);
    EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), mediaSources->front().m_decryptionKey.get());
    EXPECT_EQ(crypt::ENCRYPTION_METHOD_NONE, mediaSources->front().m_decryptionKey->m_encryptionMethod);
    EXPECT_TRUE(mediaSources->front().m_decryptionKey->m_initializationVector.empty());
    EXPECT_TRUE(mediaSources->front().m_decryptionKey->m_keyUri.empty());
}

const M3u8DocumentBuilder::LineEndingType endings[4][2] =
    {{M3u8DocumentBuilder::LINE_ENDING_UNIX, M3u8DocumentBuilder::LINE_ENDING_UNIX},
     {M3u8DocumentBuilder::LINE_ENDING_WINDOWS, M3u8DocumentBuilder::LINE_ENDING_WINDOWS},
     {M3u8DocumentBuilder::LINE_ENDING_UNIX, M3u8DocumentBuilder::LINE_ENDING_WINDOWS},
     {M3u8DocumentBuilder::LINE_ENDING_WINDOWS, M3u8DocumentBuilder::LINE_ENDING_UNIX}};
INSTANTIATE_TEST_CASE_P(UnixAndWindows, M3u8ContentLoaderLineEndingTest, ::testing::Values(endings[0], endings[1], endings[2], endings[3]));

TEST_F(M3u8ContentLoaderTest, testAssetDurationReporting) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:9.2,")
        ("file1.ts")
        ("#EXTINF:8.5,")
        ("file1.ts")
        ("#EXTINF:9.1,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testAssetDurationReporting");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }

    EXPECT_EQ(ABR_ASSET_TYPE_VOD, t.m_contentLoader.getAssetType());
    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<const M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(3), mediaSources->size());

    porting::vector<DurationMs> durationMsValues = porting::list_of<unsigned long>(9200)(8500)(9100);

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        EXPECT_EQ(durationMsValues[count], (*mediaSources)[count].m_durationMs);
    }
}

TEST_F(M3u8ContentLoaderTest, testSourceExtTag) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-SOURCE:\"http://media.example.com/main.m3u8\"")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720")
        ("3000.m3u8")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderExtUnitTestersStarterPack t(doc);

    M3u8RepresentationSet representations =  t.m_contentLoader.getRepresentations();
    EXPECT_EQ(porting::string("http://media.example.com/main.m3u8"),representations.getRemoteUri());
}


TEST_F(M3u8ContentLoaderTest, testRemoteExtTag) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:1")
        ("#EXT-X-REMOTE:DURATION=9.5,URI=\"1000/segment1.ts\"")
        ("#EXT-X-REMOTE:DURATION=9.5,URI=\"1000/segment2.ts\"")
        ("#EXT-X-REMOTE:DURATION=9.5,URI=\"1000/segment3.ts\"")
        ("#EXT-X-REMOTE:DURATION=9.5,URI=\"1000/segment4.ts\"")
        ("#EXT-X-REMOTE:DURATION=9.5,URI=\"1000/segment5.ts\"")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderExtUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testAssetDurationReporting");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }


    porting::shared_ptr<M3u8MediaSourceSet>  sourceSet = t.m_contentLoader.getMediaSources();

    M3u8MediaSource::RemoteInfo values[5] = {
        {9500,porting::shared_ptr<Uri>(new Uri("1000/segment1.ts"))},
        {9500,porting::shared_ptr<Uri>(new Uri("1000/segment2.ts"))},
        {9500,porting::shared_ptr<Uri>(new Uri("1000/segment3.ts"))},
        {9500,porting::shared_ptr<Uri>(new Uri("1000/segment4.ts"))},
        {9500,porting::shared_ptr<Uri>(new Uri("1000/segment5.ts"))}
    };
    ASSERT_EQ(5u,sourceSet->size());
    unsigned int n = 0;
    for (M3u8MediaSourceSet::iterator it = sourceSet->begin(); it != sourceSet->end();++it,++n) {
        EXPECT_EQ(values[n].m_durationMs,it->m_durationMs);
        EXPECT_TRUE(it->m_uriDetails->getAbsoluteUri().empty());
        EXPECT_TRUE(it->m_uriDetails->getRelativeUri().empty());
        EXPECT_EQ(UTC_INSTANT_INDEFINITE,it->m_utcAsEpochMs);
        EXPECT_EQ(n+1,it->m_mediaSequenceNo);
        EXPECT_EQ(values[n].m_durationMs,it->m_remoteInfo.m_durationMs);
        EXPECT_EQ(porting::string(*values[n].m_uri),porting::string(*it->m_remoteInfo.m_uri));
    }
}


TEST_F(M3u8ContentLoaderTest, testRejectInvalidDocuments) {

    M3u8DocumentBuilder doc;

    doc
        ("<!DOCTYPE html>")
        ("<html>")
        ("<body>")
        ("<h1>Router problem fixed!</h1>")
        ("</body>")
        ("</html>");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // Message should have been raised here.
    // No #EXTM3U or #EXTINF before first non-tag
    {
        SCOPED_TRACE("testRejectInvalidDocuments");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtM3uEnablesExtendedTags) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:9,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // Message should have been raised here.
    // Since we are ignoring EXT-X-* tags, we should have defaulted to version 1.
    {
        SCOPED_TRACE("testExtM3uEnablesExtendedTags");
        checkErrWarnMsgStatus(&t, false, false, true);
        checkVersion(&t, 1);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtInfTagMustPrecedeUris) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // Error should have been raised here.
    {
        SCOPED_TRACE("testExtInfTagMustPrecedeUris");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_P(M3u8ContentLoaderWithBoolTest, testDurationMustBeDecimalIntegralInV2OrEarlier) {
    bool isError = GetParam();

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:2");

    if (isError) {
        doc("#EXTINF:9.0,");
    } else {
        doc("#EXTINF:9,");
    }

    doc
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // Error should have been raised here.
    {
        SCOPED_TRACE("testDurationMustBeDecimalIntegralInV2OrEarlier");
        checkErrWarnMsgStatus(&t, isError, false, false);
    }
}

INSTANTIATE_TEST_CASE_P(GoodAndBad, M3u8ContentLoaderWithBoolTest, ::testing::Bool());

TEST_F(M3u8ContentLoaderTest, testExtXTargetDurationMustAppearOnce) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:9.2,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // An error should be raised for missing EXT-X-TARGETDURATION.
    {
        SCOPED_TRACE("testExtXTargetDurationMustAppearOnce");
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXTargetDurationParameterMustBeInteger) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:10.1")
        ("#EXTINF:9.2,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // An error should be raised for non-integer EXT-X-TARGETDURATION.
    {
        SCOPED_TRACE("testExtXTargetDurationParameterMustBeInteger");
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXTargetDurationMustBeEqualOrGreaterThanMaximumExtInf) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXTINF:10.5,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // The EXTINF duration of each media segment in the Playlist
    // file, when rounded to the nearest integer, MUST be less than or equal
    // to the target duration.

    // An error should be raised for high EXT-X-TARGETDURATION.
    {
        SCOPED_TRACE("testExtXTargetDurationMustBeEqualOrGreaterThanMaximumExtInf larger");
        checkErrWarnMsgStatus(&t, false, true, false);
    }

    M3u8DocumentBuilder doc2;

    doc2
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXTINF:10.4,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2);

    // The EXTINF duration of each media segment in the Playlist
    // file, when rounded to the nearest integer, MUST be less than or equal
    // to the target duration.

    // No problems, rounding extinf duration down and it is equal to target duration.
    {
        SCOPED_TRACE("testExtXTargetDurationMustBeEqualOrGreaterThanMaximumExtInf equal");
        checkErrWarnMsgStatus(&t2, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXMediaSequenceStartsAtId0IfNotSpecified) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXMediaSequenceStartsAtId0IfNotSpecified");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, t.m_contentLoader.getAssetType());
    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(3), mediaSources->size());

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(count, (*mediaSources)[count].m_mediaSequenceNo);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXMediaSequenceStartsAtSpecifiedValue) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:5")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXMediaSequenceStartsAtSpecifiedValue");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, t.m_contentLoader.getAssetType());
    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const  porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(3), mediaSources->size());

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(count + 5, (*mediaSources)[count].m_mediaSequenceNo);
    }
}

TEST_F(M3u8ContentLoaderTest, testStickyExtXKey) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"key.txt\",IV=0x11223344556677008899AABBCCDDEEFF")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testStickyExtXKey");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 3);
    }
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, t.m_contentLoader.getAssetType());
    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(3), mediaSources->size());

    const crypt::DecryptionKey *lastPtr = 0;
    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), (*mediaSources)[count].m_decryptionKey.get());

        if (lastPtr == 0) {
            lastPtr = (*mediaSources)[count].m_decryptionKey.get();
        } else {
            EXPECT_EQ((*mediaSources)[count].m_decryptionKey.get(), lastPtr);
        }

        unsigned char key[16] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x00, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
        crypt::InitializationVector comparisonKey(
            IntType<crypt::InitializationVector::IV_ENCODING_RAW>(),
            porting::make_pair(static_cast<const unsigned char *>(key), 16));
        EXPECT_EQ(crypt::ENCRYPTION_METHOD_AES_128, lastPtr->m_encryptionMethod);
        EXPECT_STREQ("http://localhost/key.txt", lastPtr->m_keyUri.operator const abr::porting::string &().c_str());
        EXPECT_EQ(comparisonKey, lastPtr->m_initializationVector);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXKeyMethodOfNoneForbidsUriAndIvParameters) {
    for (int count = 0; count < 5; ++count) {
        M3u8DocumentBuilder doc;

        doc
            ("#EXTM3U")
            ("#EXT-X-TARGETDURATION:10")
            ("#EXT-X-VERSION:3");

        switch (count) {
            case 0:
                doc("#EXT-X-KEY:METHOD=NONE");
                break;
            case 1:
                doc("#EXT-X-KEY:METHOD=NONE,");
                break;
            case 2:
                doc("#EXT-X-KEY:METHOD=NONE,IV=0x11223344556677008899AABBCCDDEEFF");
                break;
            case 3:
                doc("#EXT-X-KEY:METHOD=NONE,URI=\"key.txt\"");
                break;
            case 4:
                doc("#EXT-X-KEY:METHOD=NONE,SOME=unknown,PARAMETERS=added");
                break;
        }

        doc
            ("#EXTINF:10,")
            ("file1.ts")
            ("#EXTINF:10,")
            ("file1.ts")
            ("#EXTINF:10,")
            ("file1.ts")
            ("#EXT-X-ENDLIST");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXKeyMethodOfNoneForbidsUriAndIvParameters");
            checkErrWarnMsgStatus(&t, false, (count > 1), false);
        }
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXKeyMethodOfAES128UriMandatory) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-KEY:METHOD=AES-128,IV=0x11223344556677008899AABBCCDDEEFF")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXKeyMethodOfAES128UriMandatory");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXKeyMethodOfAES128IvOptional) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:324478056") // 0x13572468
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"key.txt\"")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXKeyMethodOfAES128IvOptional");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(2), mediaSources->size());

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), (*mediaSources)[count].m_decryptionKey.get());

        unsigned char key[16] = {
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x13, 0x57, 0x24, static_cast<unsigned char>(0x68 + count)
        };
        crypt::InitializationVector comparisonKey(
            IntType<crypt::InitializationVector::IV_ENCODING_RAW>(),
            porting::make_pair(static_cast<const unsigned char*>(key), 16));
        const crypt::DecryptionKey *currentKey = (*mediaSources)[count].m_decryptionKey.get();
        EXPECT_EQ(crypt::ENCRYPTION_METHOD_AES_128, currentKey->m_encryptionMethod);
        EXPECT_STREQ("http://localhost/key.txt", currentKey->m_keyUri.operator const abr::porting::string &().c_str());
        EXPECT_EQ(comparisonKey, currentKey->m_initializationVector);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXKeySupportsKeyChange) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXTINF:10,")
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"key.txt\",IV=0x00000000000000000000000000000001")
        ("file2.ts")
        ("#EXTINF:10,")
        ("file3.ts")
        ("#EXT-X-KEY:METHOD=NONE")
        ("#EXTINF:10,")
        ("file4.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXKeySupportsKeyChange");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
    ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(4), mediaSources->size());

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), (*mediaSources)[count].m_decryptionKey.get());

        const crypt::DecryptionKey *currentKey = (*mediaSources)[count].m_decryptionKey.get();
        if (count == 0 || count == 3) {
            // Expect encryption method NONE.
            EXPECT_EQ(crypt::ENCRYPTION_METHOD_NONE, currentKey->m_encryptionMethod);
            EXPECT_TRUE(currentKey->m_keyUri.empty());
            EXPECT_TRUE(currentKey->m_initializationVector.empty());
        } else {
            // Expect encryption method AES-128.
            unsigned char key[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
            crypt::InitializationVector comparisonKey(
                IntType<crypt::InitializationVector::IV_ENCODING_RAW>(),
                porting::make_pair(static_cast<const unsigned char *>(key), 16));
            EXPECT_EQ(crypt::ENCRYPTION_METHOD_AES_128, currentKey->m_encryptionMethod);
            EXPECT_STREQ("http://localhost/key.txt", currentKey->m_keyUri.operator const abr::porting::string &().c_str());
            EXPECT_EQ(comparisonKey, currentKey->m_initializationVector);
        }
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXEndListClosesPlaylistButMayAppearAnywhereInTheFile) {
    for (int count = 0; count < 5; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        M3u8DocumentBuilder doc;

        doc("#EXTM3U");

        if (count == 1) {
            doc("#EXT-X-ENDLIST");
        }
        doc
            ("#EXT-X-TARGETDURATION:10")
            ("#EXT-X-VERSION:3");

        if (count == 2) {
            doc("#EXT-X-ENDLIST");
        }

        doc
            ("#EXTINF:10,")
            ("file1.ts")
            ("#EXTINF:10,");

        if (count == 3) {
            doc("#EXT-X-ENDLIST");
        }

        doc
            ("file2.ts")
            ("#EXTINF:10,")
            ("file3.ts")
            ("#EXTINF:10,")
            ("file4.ts");

        if (count == 4) {
            doc("#EXT-X-ENDLIST");
        }

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXEndListClosesPlaylistButMayAppearAnywhereInTheFile");
            checkErrWarnMsgStatus(&t, false, false, false);
        }

        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        EXPECT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        EXPECT_EQ((count == 0 ? ABR_ASSET_TYPE_LIVE : ABR_ASSET_TYPE_VOD), t.m_contentLoader.getAssetType());

        const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations[0].m3u8RepresentationSetItems.front()->getMediaSourceSet();

        ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
        EXPECT_EQ(static_cast<size_t>(4), mediaSources->size());
    }
}

/*
 * This test checks 6 possible cases of events testing the parsing,
 * the asset type and is reload is required or not.
 * It is considered to cover all the possible combinations.
 */
TEST_F(M3u8ContentLoaderTest, ReloadRequiredBasedOnEventTypeAndEndOfTag) {

    struct DocExpectedResults {
        M3u8DocumentBuilder m_doc;
        bool                m_parsingOK;
        ABR_ASSET_TYPE      m_assetType;
        bool                m_isReloadRequired;

        void setExpectedResults(bool parsingOK, ABR_ASSET_TYPE assetType,  bool isReloadRequired) {
            m_parsingOK = parsingOK;
            m_assetType = assetType;
            m_isReloadRequired = isReloadRequired;
        }
    };

    DocExpectedResults docResults[6];

    // EVENT, End Tag
    docResults[0].m_doc("#EXTM3U")
                       ("#EXT-X-PLAYLIST-TYPE:EVENT")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts")
                       ("#EXT-X-ENDLIST");
    docResults[0].setExpectedResults(true, ABR_ASSET_TYPE_VOD, false);

    // EVENT, No End Tag
    docResults[1].m_doc("#EXTM3U")
                       ("#EXT-X-PLAYLIST-TYPE:EVENT")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts");
    docResults[1].setExpectedResults(true, ABR_ASSET_TYPE_GROWING_VOD, true);

    // VOD, End Tag
    docResults[2].m_doc("#EXTM3U")
                       ("#EXT-X-PLAYLIST-TYPE:VOD")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts")
                       ("#EXT-X-ENDLIST");
    docResults[2].setExpectedResults(true, ABR_ASSET_TYPE_VOD, false);

    // VOD, No End Tag
    docResults[3].m_doc("#EXTM3U")
                       ("#EXT-X-PLAYLIST-TYPE:VOD")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts");
    docResults[3].setExpectedResults(true, ABR_ASSET_TYPE_VOD, false);

    // No Type, End Tag
    docResults[4].m_doc("#EXTM3U")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts")
                       ("#EXT-X-ENDLIST");
    docResults[4].setExpectedResults(true, ABR_ASSET_TYPE_VOD, false);

    // No Type, No End Tag
    docResults[5].m_doc("#EXTM3U")
                       ("#EXT-X-TARGETDURATION:10")
                       ("#EXT-X-VERSION:3")
                       ("#EXTINF:10,")
                       ("file1.ts");
    docResults[5].setExpectedResults(true, ABR_ASSET_TYPE_LIVE, true);


    for (int count = 0; count < 6; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);

        M3u8ContentLoaderUnitTestersStarterPack t(docResults[count].m_doc);

        // checking parsing
        ABR_STATUS errorStatus;
        EXPECT_EQ(docResults[count].m_parsingOK, t.m_contentLoader.parsedOk(errorStatus));

        // checking the asset type
        EXPECT_EQ(docResults[count].m_assetType, t.m_contentLoader.getAssetType());

        // checking if reloading is required
        EXPECT_EQ(docResults[count].m_isReloadRequired, t.m_contentLoader.isDynamicallyUpdating());
    }
}

TEST_P(M3u8ContentLoaderWithBoolTest, testExtXStreamInfTagsMayNotAppearMoreThanOnce) {

    bool isError = GetParam();

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000");

    if (isError) {
        doc
            ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000");
    }

    doc
        ("playlist.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStreamInfTagsMayNotAppearMoreThanOnce");
        checkErrWarnMsgStatus(&t, isError, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXStreamInfParameterBandwidthNotOptionalAndDecimalIntegral) {
    for (int count = 0; count < 3; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        M3u8DocumentBuilder doc;
        doc
            ("#EXTM3U");

        switch (count) {
            case 0:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000");
                break;
            case 1:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1");
                break;
            case 2:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=100A000");
                break;
        }

        doc
            ("playlist.m3u8");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        checkErrWarnMsgStatus(&t, (count > 0), false, false);
    }
}


TEST_F(M3u8ContentLoaderTest, testExtXStreamInfParameterProgramIdIsIgnored) {
    /// @TODO: No support in ABR HLS implementation for multiple presentations at present.
    //       At the moment, we will simply ensure that the program ID is ignored
    //       (along with anything else (eg BANANA)
    for (int count = 0; count < 4; ++count) {
        M3u8DocumentBuilder doc;
        doc
            ("#EXTM3U");

        SCOPED_TRACE(testing::Message() << "count = " << count);
        switch (count) {
            case 0:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000");
                break;
            case 1:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1A,BANDWIDTH=1000000");
                break;
            case 2:
                doc("#EXT-X-STREAM-INF:BANDWIDTH=1000000");
                break;
            case 3:
                doc("#EXT-X-STREAM-INF:BANANA=7,BANDWIDTH=1000000");
                break;
        }

        doc
            ("playlist.m3u8");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        checkErrWarnMsgStatus(&t, false, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXStreamInfParameteCodecsRecognition) {

    /// @TODO: ABR doesn't currently verify the format of the codecs parameter conforms to RFC4281 or RFC6381
    // we do recognise audio and video codecs to allow audio-only streams to be filtered out as unplayable
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:BANDWIDTH=1000000,CODECS=\"mp4a.40.2, avc1.4d4015\"")
        ("aac_h264.m3u8")
        ("#EXT-X-STREAM-INF:BANDWIDTH=2000000,CODECS=\"mp4a.40.2\"")
        ("aac_only.m3u8")
        ("#EXT-X-STREAM-INF:BANDWIDTH=3000000,CODECS=\"avc1.4d4015, mp4a.40.2\"")
        ("h264_aac.m3u8")
        ("#EXT-X-STREAM-INF:BANDWIDTH=4000000,CODECS=\"hev1.4d4015, ac-4\"")
        ("h265_ac4.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStreamInfParameteCodecsRecognition");
        checkErrWarnMsgStatus(&t, false, false, false);

        M3u8RepresentationSet set = t.m_contentLoader.getRepresentations();
        EXPECT_EQ(static_cast<size_t>(4), set.size());
        // audio-only subchannels are filtered out of this list
        porting::vector<ABR_SUBCHANNEL_DETAIL> subbchannels = set.getSubchannelCollection(false);
        EXPECT_EQ(static_cast<size_t>(3), subbchannels.size());
    }

}

TEST_F(M3u8ContentLoaderTest, testExtXStreamInfParameterResolutionConformsToNxMFormat) {
    for (int count = 0; count < 5; ++count) {
        M3u8DocumentBuilder doc;
        doc
            ("#EXTM3U");

        SCOPED_TRACE(testing::Message() << "count = " << count);

        switch (count) {
            case 0:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1920x1080");
                break;
            case 1:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1920*1080");
                break;
            case 2:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=ABCxDEF");
                break;
            case 3:
                // Maybe it's 3D :)
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1920x1080x500");
                break;
            case 4:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=-1920x1080");
                break;
            case 5:
                doc("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1920");
                break;
        }

        doc
            ("playlist.m3u8");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        checkErrWarnMsgStatus(&t, false, (count > 0), false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXVersionCannotBeDuplicated) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXVersionCannotBeDuplicated");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testDefaultValueOfVersionIs1) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testDefaultValueOfVersionIs1");
        checkErrWarnMsgStatus(&t, false, false, false);
        checkVersion(&t, 1);
    }
}

TEST_F(M3u8ContentLoaderTest, testIvRequiresPrefixWith0xOr0X) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"key.txt\",IV=11223344556677008899AABBCCDDEEFF")
        ("#EXTINF:10,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testIvRequiresPrefixWith0xOr0X");
        checkErrWarnMsgStatus(&t, false, true, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testFuzz) {
    for (int c = 0; c <= 255; ++c) {
        SCOPED_TRACE(testing::Message() << "c = " << c);
        porting::vector<char> doc;
        doc.reserve(1000);
        for (int count = 0; count < 1000; ++count) {
            doc.push_back(static_cast<char>(c));
        }
        M3u8ContentLoaderUnitTestersStarterPack t(doc);
        // Document should always fail parsing with an error.
        // It *may* also generate a warning for whitespace errors.
        checkErrMsgStatus(&t, true, false);
    }

    // Check handling of very long lines is okay. Add a 1MB length tag.
    porting::vector<char> doc;
    doc.reserve(1000002);
    doc.push_back('#');
    for (int count = 0; count < 1000000; ++count) {
        doc.push_back('X');
    }

    M3u8ContentLoaderUnitTestersStarterPack t(doc);
    // Document should always fail parsing with an error.
    // It *may* also generate a warning for whitespace errors.
    {
        SCOPED_TRACE("testFuzz");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}


TEST_F(M3u8ContentLoaderTest, handeTagExtXMProgramDateTimeTest) {

    M3u8DocumentBuilder doc;
    doc ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:199")
        ("#EXTINF:5.84,seq 199")
        ("1000/000000C7.ts")
        ("#EXTINF:5.76,seq 200")
        ("1000/000000C8.ts")
        ("#EXTINF:4.80,seq 201")
        ("1000/000000C9.ts")
        ("#EXTINF:4.80,seq 202")
        ("1000/000000CA.ts")
        ("#EXTINF:4.80,seq 203")
        ("1000/000000CB.ts")
        ("#EXTINF:4.80,seq 204")
        ("1000/000000CC.ts")
        ("#EXTINF:4.80,seq 205")
        ("1000/000000CD.ts")
        ("#EXTINF:4.80,seq 206")
        ("1000/000000CE.ts")
        ("#EXTINF:4.80,seq 207")
        ("1000/000000CF.ts")
        ("#EXTINF:4.80,seq 208")
        ("1000/000000D0.ts")
        ("#EXTINF:4.80,seq 209")
        ("1000/000000D1.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        UtcTimeInstant firsSegmentInstant("2013-08-27T02:30:29-04:00") ;
        struct ExpectedValues{
            unsigned long seq; /// @TODO change the type
            DurationMs duration;
            UtcTimeInstant startUtcPoint;
        }expectedValues[] = {
            {199,5840,firsSegmentInstant},
            {200,5760,expectedValues[0].startUtcPoint+expectedValues[0].duration},
            {201,4800,expectedValues[1].startUtcPoint+expectedValues[1].duration},
            {202,4800,expectedValues[2].startUtcPoint+expectedValues[2].duration},
            {203,4800,expectedValues[3].startUtcPoint+expectedValues[3].duration},
            {204,4800,expectedValues[4].startUtcPoint+expectedValues[4].duration},
            {205,4800,expectedValues[5].startUtcPoint+expectedValues[5].duration},
            {206,4800,expectedValues[6].startUtcPoint+expectedValues[6].duration},
            {207,4800,expectedValues[7].startUtcPoint+expectedValues[7].duration},
            {208,4800,expectedValues[8].startUtcPoint+expectedValues[8].duration},
            {209,4800,expectedValues[9].startUtcPoint+expectedValues[9].duration},
        };

        porting::shared_ptr<M3u8MediaSourceSet> mediaSources = t.m_contentLoader.getMediaSources();
        unsigned int idx = 0;
        if (mediaSources.get()) {
            for (
                M3u8MediaSourceSet::const_iterator mediaSourceIter = mediaSources->begin();
                mediaSourceIter != mediaSources->end(); ++mediaSourceIter,++idx) {
                EXPECT_EQ(mediaSourceIter->m_mediaSequenceNo,expectedValues[idx].seq);
                EXPECT_EQ(mediaSourceIter->m_durationMs,expectedValues[idx].duration);
                EXPECT_EQ(mediaSourceIter->m_utcAsEpochMs,expectedValues[idx].startUtcPoint);

            }
        }
    }


}

TEST_F(M3u8ContentLoaderTest, handeMultipleTagExtXMProgramDateTimeTest) {

    M3u8DocumentBuilder doc;
    doc ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:199")
        ("#EXTINF:5.84,seq 199")
        ("1000/000000C7.ts")
        ("#EXTINF:5.76,seq 200")
        ("1000/000000C8.ts")
        ("#EXTINF:4.80,seq 201")
        ("1000/000000C9.ts")
        ("#EXTINF:4.80,seq 202")
        ("1000/000000CA.ts")
        ("#EXTINF:4.80,seq 203")
        ("1000/000000CB.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:31:00-04:00")
        ("#EXTINF:4.80,seq 204")
        ("1000/000000CC.ts")
        ("#EXTINF:4.80,seq 205")
        ("1000/000000CD.ts")
        ("#EXTINF:4.80,seq 206")
        ("1000/000000CE.ts")
        ("#EXTINF:4.80,seq 207")
        ("1000/000000CF.ts")
        ("#EXTINF:4.80,seq 208")
        ("1000/000000D0.ts")
        ("#EXTINF:4.80,seq 209")
        ("1000/000000D1.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        UtcTimeInstant firsSegmentInstant("2013-08-27T02:30:29-04:00") ;
        UtcTimeInstant sixthSegmentInstant("2013-08-27T02:31:00-04:00") ;
        struct ExpectedValues{
            unsigned long seq; /// @TODO change the type
            DurationMs duration;
            UtcTimeInstant startUtcPoint;
        }expectedValues[] = {
            {199,5840,firsSegmentInstant},
            {200,5760,expectedValues[0].startUtcPoint+expectedValues[0].duration},
            {201,4800,expectedValues[1].startUtcPoint+expectedValues[1].duration},
            {202,4800,expectedValues[2].startUtcPoint+expectedValues[2].duration},
            {203,4800,expectedValues[3].startUtcPoint+expectedValues[3].duration},
            {204,4800,sixthSegmentInstant},
            {205,4800,expectedValues[5].startUtcPoint+expectedValues[5].duration},
            {206,4800,expectedValues[6].startUtcPoint+expectedValues[6].duration},
            {207,4800,expectedValues[7].startUtcPoint+expectedValues[7].duration},
            {208,4800,expectedValues[8].startUtcPoint+expectedValues[8].duration},
            {209,4800,expectedValues[9].startUtcPoint+expectedValues[9].duration},
        };


        porting::shared_ptr<M3u8MediaSourceSet> mediaSources = t.m_contentLoader.getMediaSources();
        unsigned int idx = 0;
        if (mediaSources.get()) {
            for (
                M3u8MediaSourceSet::const_iterator mediaSourceIter = mediaSources->begin();
                mediaSourceIter != mediaSources->end(); ++mediaSourceIter,++idx) {
                EXPECT_EQ(mediaSourceIter->m_mediaSequenceNo,expectedValues[idx].seq);
                EXPECT_EQ(mediaSourceIter->m_durationMs,expectedValues[idx].duration);
                EXPECT_EQ(mediaSourceIter->m_utcAsEpochMs,expectedValues[idx].startUtcPoint);

            }
        }
    }

}

/// @TODO: The last tag should win if multiple tags apply to the same uri, we should not disallow it
TEST_F(M3u8ContentLoaderTest, handleMultipleTagInSameUrlExtXMProgramDateTimeTest) {

    M3u8DocumentBuilder doc;
    doc ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:30:29-04:00")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:199")
        ("#EXTINF:5.84,seq 199")
        ("1000/000000C7.ts")
        ("#EXTINF:5.76,seq 200")
        ("1000/000000C8.ts")
        ("#EXTINF:4.80,seq 201")
        ("1000/000000C9.ts")
        ("#EXTINF:4.80,seq 202")
        ("1000/000000CA.ts")
        ("#EXTINF:4.80,seq 203")
        ("1000/000000CB.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:31:00-04:00")
        ("#EXT-X-PROGRAM-DATE-TIME:2013-08-27T02:31:00-04:00")
        ("#EXTINF:4.80,seq 204")
        ("1000/000000CC.ts")
        ("#EXTINF:4.80,seq 205")
        ("1000/000000CD.ts")
        ("#EXTINF:4.80,seq 206")
        ("1000/000000CE.ts")
        ("#EXTINF:4.80,seq 207")
        ("1000/000000CF.ts")
        ("#EXTINF:4.80,seq 208")
        ("1000/000000D0.ts")
        ("#EXTINF:4.80,seq 209")
        ("1000/000000D1.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    ABR_STATUS errorStatus;
    ASSERT_FALSE(t.m_contentLoader.parsedOk(errorStatus));
}

TEST_F(M3u8ContentLoaderTest, testUnknownTagsAreParsedAndIgnored) {

    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-NOT_A_REAL_TAG:1")
        ("#EXT-NOT_A_REAL_TAG:4")
        ("#THIS_IS_A_COMMENT:9")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXTINF:9.2,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    ABR_STATUS errorStatus;
    ASSERT_TRUE(t.m_contentLoader.parsedOk(errorStatus));
    // unknown tags generate messages
    checkErrWarnMsgStatus(&t, false, false, true);
}

TEST_F(M3u8ContentLoaderTest, testCaMethodValue) {

    // try out METHOD=CA

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-KEY:METHOD=CA,URI=\"8170110000080c0050569d2e300e31000000f900\"")
        ("#EXTINF:5.12,")
        ("500/00002E6B.ts")
        ("#EXTINF:7.68,")
        ("500/00002E6C.ts")
        ("#EXT-X-KEY:METHOD=CA,URI=\"8070110000080c0050569d2e300e31000000fa00\"")
        ("#EXTINF:5.12,")
        ("500/00002E6D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testInvalidMethodValue");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testVGDRMKeyFormatValue) {

    // try out distinguishing different KEYFORMAT values

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",URI=\"8170110000080c0050569d2e300e31000000f900\"")
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"other_key_uri\"")
        ("#EXTINF:5.12,")
        ("500/00002E6B.ts")
        ("#EXTINF:7.68,")
        ("500/00002E6C.ts")
        ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"BOB-TEST-RANDOM-FORMAT\",URI=\"unsupported_key_version\"")
        ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",URI=\"8070110000080c0050569d2e300e31000000fa00\"")
        ("#EXT-X-KEY:METHOD=AES-128,URI=\"other_key_uri2\"")
        ("#EXTINF:5.12,")
        ("500/00002E6D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testVGDRMKeyFormatValue");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_STREQ("http://localhost/8170110000080c0050569d2e300e31000000f900", t.m_contentLoader.getMediaSources()->front().m_decryptionKey->m_keyUri.toString().c_str());
        EXPECT_STREQ("http://localhost/8070110000080c0050569d2e300e31000000fa00", t.m_contentLoader.getMediaSources()->back().m_decryptionKey->m_keyUri.toString().c_str());

        // check the KeyTag strings match the playlist values and order
        porting::shared_ptr<M3u8MediaSourceSet> sources = t.m_contentLoader.getMediaSources();
        ASSERT_EQ(3u, sources->size());

        crypt::DecryptionKey::KeyTagStrings keyStrings0 = sources->at(0).m_decryptionKey->m_keyTagStrings;
        crypt::DecryptionKey::KeyTagStrings keyStrings1 = sources->at(1).m_decryptionKey->m_keyTagStrings;
        crypt::DecryptionKey::KeyTagStrings keyStrings2 = sources->at(2).m_decryptionKey->m_keyTagStrings;
        ASSERT_EQ(2u, keyStrings0.size());
        ASSERT_EQ(2u, keyStrings1.size());
        ASSERT_EQ(3u, keyStrings2.size());

        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",URI=\"8170110000080c0050569d2e300e31000000f900\"", keyStrings0[0].c_str());
        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,URI=\"other_key_uri\"", keyStrings0[1].c_str());

        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",URI=\"8170110000080c0050569d2e300e31000000f900\"", keyStrings1[0].c_str());
        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,URI=\"other_key_uri\"", keyStrings1[1].c_str());

        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"BOB-TEST-RANDOM-FORMAT\",URI=\"unsupported_key_version\"", keyStrings2[0].c_str());
        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,KEYFORMAT=\"A68129D3-575B-4F1A-9CBA-3223846CF7C3\",URI=\"8070110000080c0050569d2e300e31000000fa00\"", keyStrings2[1].c_str());
        EXPECT_STREQ("#EXT-X-KEY:METHOD=AES-128,URI=\"other_key_uri2\"", keyStrings2[2].c_str());
    }

}

TEST_F(M3u8ContentLoaderTest, testInvalidMethodValue) {

    // try out an invalid value: METHOD=BANANA

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-KEY:METHOD=BANANA,URI=\"8170110000080c0050569d2e300e31000000f900\"")
        ("#EXTINF:5.12,")
        ("500/00002E6B.ts")
        ("#EXTINF:7.68,")
        ("500/00002E6C.ts")
        ("#EXT-X-KEY:METHOD=BANANA,URI=\"8070110000080c0050569d2e300e31000000fa00\"")
        ("#EXTINF:5.12,")
        ("500/00002E6D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testInvalidMethodValue");
        // There should be 1 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testUnsupportedMethodValue) {

    // try out an invalid value: METHOD=UNSUPPORTED

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-KEY:METHOD=UNSUPPORTED,URI=\"8170110000080c0050569d2e300e31000000f900\"")
        ("#EXTINF:5.12,")
        ("500/00002E6B.ts")
        ("#EXTINF:7.68,")
        ("500/00002E6C.ts")
        ("#EXT-X-KEY:METHOD=UNSUPPORTED,URI=\"8070110000080c0050569d2e300e31000000fa00\"")
        ("#EXTINF:5.12,")
        ("500/00002E6D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testUnsupportedMethodValue");
        // There should be 1 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}


TEST_F(M3u8ContentLoaderTest, testValidCodecsValue) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=195023,CODECS=\"avc1.42e00a,mp4a.40.2\",AUDIO=\"audio\"")
        ("playlist.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testValidCodecsValue");
        // There should be 0 errors, 0 warning, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testMissingProgramId) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:BANDWIDTH=195023,CODECS=\"avc1.42e00a,mp4a.40.2\",AUDIO=\"audio\"")
        ("playlist.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testMissingProgramId");
        // There should be 0 errors, 0 warning, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}


TEST_F(M3u8ContentLoaderTest, testExtMediaWebVTTTagParsing)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"http://test/eng/a.m3u8\"")
        ("#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"http://test/fra/a.m3u8\"");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtMediaWebVTTTagParsing");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtIFrameStreamTagParsing)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3560143")
        ("MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/3560143.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=4657984")
        ("MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/4657984.m3u8")
        ("#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3560143,URI=\"MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/iframe_3560143.m3u8\"")
        ("#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=4657984,URI=\"MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/iframe_4657984.m3u8\"");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtIFrameStreamTagParsing");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testWrongQuotes) {
    // test uses non-quote character (0x94) instead of quote character, triggers assert on Windows (Debug only)
    // note that invalid quotes with commas in will break the comma detection and parsing will fail
    // eg something like: CODECS=\x94avc1.42e00a,mp4a.40.2\x94
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=195023,NAME=\x94test\x94")
        ("playlist.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testWrongQuotes");
        // There should be 0 errors, 0 warning, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtIFrameStreamTagRequiresURI)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3560143")
        ("MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/3560143.m3u8")
        ("#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3560143")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=4657984")
        ("MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/4657984.m3u8")
        ("#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=4657984,URI=\"MezzTest1-video~2baec3332f2340a98d0a6110c3949cc3/iframe_4657984.m3u8\"");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtIFrameStreamTagRequiresURI");
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testExtByteRangeTag)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:12")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.2,")
        ("0000000D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtByteRangeTag");
        checkErrWarnMsgStatus(&t, false, false, false);

        porting::shared_ptr<M3u8MediaSourceSet> sources = t.m_contentLoader.getMediaSources();
        ASSERT_FALSE(sources->empty());
        ASSERT_TRUE(t.m_contentLoader.isIFrameOnly());

        M3u8MediaSource& source = sources->front();
        EXPECT_EQ(Uri("0000000C.ts"), source.m_uriDetails->getRelativeUri());
        EXPECT_TRUE(source.m_uriDetails->hasByteRange());
        EXPECT_EQ(0u, source.m_uriDetails->getOffset());
        EXPECT_EQ(18800u, source.m_uriDetails->getLength());

        M3u8MediaSource& source2 = *(sources->begin()+1);
        EXPECT_EQ(Uri("0000000C.ts"), source2.m_uriDetails->getRelativeUri());
        EXPECT_TRUE(source2.m_uriDetails->hasByteRange());
        EXPECT_EQ(18800u, source2.m_uriDetails->getOffset());
        EXPECT_EQ(18800u, source2.m_uriDetails->getLength());

        M3u8MediaSource& source3 = *(sources->begin()+2);
        EXPECT_EQ(Uri("0000000C.ts"), source3.m_uriDetails->getRelativeUri());
        EXPECT_TRUE(source3.m_uriDetails->hasByteRange());
        EXPECT_EQ(245000u, source3.m_uriDetails->getOffset());
        EXPECT_EQ(18800u, source3.m_uriDetails->getLength());

        M3u8MediaSource& source4 = sources->back();
        EXPECT_EQ(Uri("0000000D.ts"), source4.m_uriDetails->getRelativeUri());
        EXPECT_TRUE(source4.m_uriDetails->hasByteRange());
        EXPECT_EQ(0u, source4.m_uriDetails->getOffset());
        EXPECT_EQ(18800u, source4.m_uriDetails->getLength());
    }

}

TEST_F(M3u8ContentLoaderTest, testExtByteRangeTagNoOffset)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:12")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.2,")
        ("0000000D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtByteRangeTagNoOffset");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtByteRangeTagInvalidChars)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:12")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-BYTERANGE:ABC@DEF")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtByteRangeTagInvalidChars");
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testExtByteRangeTagNoOffsetDiffUrl)
{
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:12")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:0.2,")
        ("0000000D.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtByteRangeTagNoOffsetDiffUrl");
        checkErrWarnMsgStatus(&t, true, false, false);
    }

}

TEST_F(M3u8ContentLoaderTest, testFirstNonEmptyNonIFrameRepresentation) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:10")
        ("#EXT-X-VERSION:3")
        ("#EXTINF:9.2,")
        ("file1.ts")
        ("#EXTINF:8.5,")
        ("file1.ts")
        ("#EXTINF:9.1,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);
    M3u8RepresentationSet representationSet = t.m_contentLoader.getDefaultRepresentationSet();

    // Trick speed disabled
    const M3u8Representation* representation = representationSet.getFirstNonEmptyRepresentation(false);
    EXPECT_EQ(M3u8Representation::EXT_STREAM_INF, representation->getType());
    UriPair uriPair = representationSet.getPlaylistUrl("Bitrate/100000000", false);
    EXPECT_STREQ("http://localhost/myplaylist.m3u8",((const abr::porting::string &)(uriPair.absoluteUri)).c_str());
    EXPECT_STREQ("myplaylist.m3u8",((const abr::porting::string &)(uriPair.relativeUri)).c_str());
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSourceSet = representationSet.getMediaSourceSet("Bitrate/100000000", false);
    EXPECT_EQ(3U, mediaSourceSet->size());
    EXPECT_EQ(1, representationSet.getMediaSourceSetSize(false));

    // Trick speed enabled
    EXPECT_EQ(0, representationSet.getFirstNonEmptyRepresentation(true));
    uriPair = representationSet.getPlaylistUrl("Bitrate/100000000", true);
    EXPECT_TRUE(uriPair.absoluteUri.empty());
    EXPECT_TRUE(uriPair.relativeUri.empty());
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSourceSet2 = representationSet.getMediaSourceSet("Bitrate/100000000", true);
    EXPECT_EQ(0U, mediaSourceSet2->size());
    EXPECT_EQ(0, representationSet.getMediaSourceSetSize(true));
}

TEST_F(M3u8ContentLoaderTest, testFirstNonEmptyIFrameRepresentation) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")
        ("#EXT-X-TARGETDURATION:5")
        ("#EXT-X-MEDIA-SEQUENCE:12")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);
    M3u8RepresentationSet representationSet = t.m_contentLoader.getDefaultRepresentationSet(M3u8Representation::EXT_I_FRAME_STREAM_INF);

    // Trick speed enabled
    const M3u8Representation* representation = representationSet.getFirstNonEmptyRepresentation(true);
    EXPECT_EQ(M3u8Representation::EXT_I_FRAME_STREAM_INF, representation->getType());
    UriPair uriPair = representationSet.getPlaylistUrl("Bitrate/100000000", true);
    EXPECT_STREQ("http://localhost/myplaylist.m3u8",((const abr::porting::string &)(uriPair.absoluteUri)).c_str());
    EXPECT_STREQ("myplaylist.m3u8",((const abr::porting::string &)(uriPair.relativeUri)).c_str());
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSourceSet = representationSet.getMediaSourceSet("Bitrate/100000000", true);
    EXPECT_EQ(3U, mediaSourceSet->size());
    EXPECT_EQ(1, representationSet.getMediaSourceSetSize(true));

    // Trick speed disabled
    EXPECT_EQ(0, representationSet.getFirstNonEmptyRepresentation(false));
    uriPair = representationSet.getPlaylistUrl("Bitrate/100000000", false);
    EXPECT_TRUE(uriPair.absoluteUri.empty());
    EXPECT_TRUE(uriPair.relativeUri.empty());
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSourceSet2 = representationSet.getMediaSourceSet("Bitrate/100000000", false);
    EXPECT_EQ(0U, mediaSourceSet2->size());
    EXPECT_EQ(0, representationSet.getMediaSourceSetSize(false));
}

TEST_F(M3u8ContentLoaderTest, testExtXStartTagMaster) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720")
        ("3000.m3u8")
        ("#EXT-X-START:TIME-OFFSET=3.24");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStartTagMaster");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    DurationMs timeOffset = 0;
    EXPECT_TRUE(t.m_contentLoader.getStartOffsetMs(timeOffset));
    EXPECT_EQ(3240, timeOffset);
}

TEST_F(M3u8ContentLoaderTest, testExtXStartTagInvalidNegativeValue) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720")
        ("3000.m3u8")
        ("#EXT-X-START:TIME-OFFSET=3.-24");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStartTagInvalidNegativeValue");
        checkErrWarnMsgStatus(&t, true, false, false);
    }

    DurationMs timeOffset = 0;
    EXPECT_FALSE(t.m_contentLoader.getStartOffsetMs(timeOffset));
}

TEST_F(M3u8ContentLoaderTest, testExtXStartTagWithSpaces) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720")
        ("1000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720")
        ("2000.m3u8")
        ("#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720")
        ("3000.m3u8")
        ("#EXT-X-START:TIME-OFFSET= -3.24");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStartTagWithSpaces");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    DurationMs timeOffset = 0;
    EXPECT_TRUE(t.m_contentLoader.getStartOffsetMs(timeOffset));
    EXPECT_EQ(-3240, timeOffset);
}

TEST_F(M3u8ContentLoaderTest, testExtXStartTagMedia) {
    M3u8DocumentBuilder doc;

    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXTINF:5.00,")
        ("500/00002E6B.ts")
        ("#EXTINF:5.00,")
        ("500/00002E6C.ts")
        ("#EXTINF:5.00,")
        ("500/00002E6D.ts")
        ("#EXTINF:5.00,")
        ("500/00002E6E.ts")
        ("#EXTINF:5.0,")
        ("500/00002E6F.ts")
        ("#EXT-X-START:TIME-OFFSET=-20.0");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXStartTagMedia");
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    DurationMs timeOffset = 0;
    EXPECT_TRUE(t.m_contentLoader.getStartOffsetMs(timeOffset));
    EXPECT_EQ(-20000, timeOffset);
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithIFramesValidVersion) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:5")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-MAP:URI=\"00000113.ts\",BYTERANGE=18800@24500")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXMapTagWithIFramesValidVersion");
            // There should be 0 errors, 0 warnings, 0 messages
            checkErrWarnMsgStatus(&t, false, false, false);

            porting::shared_ptr<M3u8MediaSourceSet> sources = t.m_contentLoader.getMediaSources();
            ASSERT_EQ(3u, sources->size());

            porting::shared_ptr<ByteRangeUri> mediaInitSection1 = sources->at(0).m_mediaInitSectionUriDetails;
            porting::shared_ptr<ByteRangeUri> mediaInitSection2 = sources->at(1).m_mediaInitSectionUriDetails;
            porting::shared_ptr<ByteRangeUri> mediaInitSection3 = sources->at(2).m_mediaInitSectionUriDetails;

            EXPECT_STREQ("00000111.ts", mediaInitSection1->getRelativeUri().toString().c_str());
            EXPECT_STREQ("00000112.ts", mediaInitSection2->getRelativeUri().toString().c_str());
            EXPECT_STREQ("00000113.ts", mediaInitSection3->getRelativeUri().toString().c_str());

            EXPECT_EQ(18800u, mediaInitSection1->getByteRange().getNextStart());
            EXPECT_EQ(0u, mediaInitSection1->getByteRange().getOffset());
            EXPECT_EQ(18800u, mediaInitSection2->getByteRange().getNextStart());
            EXPECT_EQ(0u, mediaInitSection2->getByteRange().getOffset());
            EXPECT_EQ(43300u, mediaInitSection3->getByteRange().getNextStart());
            EXPECT_EQ(24500u, mediaInitSection3->getByteRange().getOffset());
        }
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithIFramesInvalidVersion) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:4")   // version must be at least 5 if EXT-X-MAP is present and IFrames too
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-MAP:URI=\"00000113.ts\",BYTERANGE=18800@24500")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXMapTagWithIFramesInvalidVersion");
            // There should be 1 error, 0 warnings, 0 messages
            checkErrWarnMsgStatus(&t, true, false, false);
        }
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithoutIFramesValidVersion) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("#EXTINF:0.1,")
        ("0000000A.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800")
        ("#EXTINF:2.2,")
        ("0000000B.ts")
        ("#EXT-X-MAP:URI=\"00000113.ts\",BYTERANGE=18800@24500")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXMapTagWithoutIFramesValidVersion");
            // There should be 0 errors, 0 warnings, 0 messages
            checkErrWarnMsgStatus(&t, false, false, false);
        }
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithoutIFramesInvalidVersion) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:5")  // Version must be 6 if EXT-X-MAP is present and IFrames are not.
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("#EXTINF:0.1,")
        ("0000000A.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800")
        ("#EXTINF:2.2,")
        ("0000000B.ts")
        ("#EXT-X-MAP:URI=\"00000113.ts\",BYTERANGE=18800@24500")
        ("#EXTINF:0.1,")
        ("0000000C.ts");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXMapTagWithoutIFramesInvalidVersion");
            // There should be 1 error, 0 warnings, 0 messages
            checkErrWarnMsgStatus(&t, true, false, false);
        }
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithIFramesValidVersionMultipleSources) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:5")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-I-FRAMES-ONLY")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.ts")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800@24500")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000D.ts");

        M3u8ContentLoaderUnitTestersStarterPack t(doc);

        {
            SCOPED_TRACE("testExtXMapTagWithIFramesValidVersionMultipleSources");
            // There should be 0 errors, 0 warnings, 0 messages
            checkErrWarnMsgStatus(&t, false, false, false);

            porting::shared_ptr<M3u8MediaSourceSet> sources = t.m_contentLoader.getMediaSources();
            ASSERT_EQ(4u, sources->size());

            porting::shared_ptr<ByteRangeUri> mediaInitSection1 = sources->at(0).m_mediaInitSectionUriDetails;
            porting::shared_ptr<ByteRangeUri> mediaInitSection2 = sources->at(1).m_mediaInitSectionUriDetails;
            porting::shared_ptr<ByteRangeUri> mediaInitSection3 = sources->at(2).m_mediaInitSectionUriDetails;
            porting::shared_ptr<ByteRangeUri> mediaInitSection4 = sources->at(3).m_mediaInitSectionUriDetails;

            EXPECT_STREQ("00000111.ts", mediaInitSection1->getRelativeUri().toString().c_str());
            EXPECT_STREQ("00000111.ts", mediaInitSection2->getRelativeUri().toString().c_str());
            EXPECT_STREQ("00000111.ts", mediaInitSection3->getRelativeUri().toString().c_str());
            EXPECT_STREQ("00000112.ts", mediaInitSection4->getRelativeUri().toString().c_str());

            EXPECT_EQ(18800u, mediaInitSection1->getByteRange().getNextStart());
            EXPECT_EQ(0u, mediaInitSection1->getByteRange().getOffset());
            EXPECT_EQ(18800u, mediaInitSection2->getByteRange().getNextStart());
            EXPECT_EQ(0u, mediaInitSection2->getByteRange().getOffset());
            EXPECT_EQ(18800u, mediaInitSection3->getByteRange().getNextStart());
            EXPECT_EQ(0u, mediaInitSection3->getByteRange().getOffset());
            EXPECT_EQ(43300u, mediaInitSection4->getByteRange().getNextStart());
            EXPECT_EQ(24500u, mediaInitSection4->getByteRange().getOffset());
    }
}

TEST_F(M3u8ContentLoaderTest, testExtXMapTagWithoutExtInfTag) {

    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-MAP:URI=\"00000111.ts\",BYTERANGE=18800@0")
        ("0000000A.ts")
        ("#EXT-X-MAP:URI=\"00000112.ts\",BYTERANGE=18800")
        ("0000000B.ts")
        ("#EXT-X-MAP:URI=\"00000113.ts\",BYTERANGE=18800@24500")
        ("0000000C.ts");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testExtXMapTagWithoutExtInfTag");
        // There should be errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

/**
 * From spec: "Each fMP4 segment in a media playlist MUST have
 * an EXT-X-MAP tag applied to it."
 */
TEST_F(M3u8ContentLoaderTest, testfMP4SegmentsWithByteRangeWithoutExtXMapTag) {

    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-BYTERANGE:18800@0")
        ("#EXTINF:0.1,")
        ("0000000C.mp4")
        ("#EXT-X-BYTERANGE:18800")
        ("#EXTINF:2.2,")
        ("0000000C.mp4")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000C.mp4")
        ("#EXT-X-BYTERANGE:18800@245000")
        ("#EXTINF:0.1,")
        ("0000000D.mp4");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testfMP4SegmentsWithByteRangeWithoutExtXMapTag");
        // There should be errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

/**
* From spec: "Each fMP4 segment in a media playlist MUST have
* an EXT-X-MAP tag applied to it."
*/
TEST_F(M3u8ContentLoaderTest, testfMP4SegmentsWithoutExtXMapTag) {

    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXTINF:0.1,")
        ("0000000A.m4s")
        ("#EXTINF:0.1,")
        ("0000000B.m4s")
        ("#EXTINF:0.1,")
        ("0000000C.m4s")
        ("#EXTINF:0.1,")
        ("0000000D.m4s");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testfMP4SegmentsWithoutExtXMapTag");
        // There should be errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// Do not count CC media as a unique representation
TEST_F(M3u8ContentLoaderTest, testIgnoringOfCCinStream) {

    M3u8DocumentBuilder doc;
    // Skimmed down source from which bug was raised against:
    // [https://tungsten.aaplimg.com/VOD/bipbop_adv_fmp4_example/master.m3u8]
    doc ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=1265132,BANDWIDTH=1268994,CODECS=\"avc1.64001e,mp4a.40.2\",RESOLUTION=768x432,FRAME-RATE=30.000,CLOSED-CAPTIONS=\"cc1\",AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v4/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=895755,BANDWIDTH=902298,CODECS=\"avc1.64001e,mp4a.40.2\",RESOLUTION=640x360,FRAME-RATE=30.000,CLOSED-CAPTIONS=\"cc1\",AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v3/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=530721,BANDWIDTH=541052,CODECS=\"avc1.640015,mp4a.40.2\",RESOLUTION=480x270,FRAME-RATE=30.000,CLOSED-CAPTIONS=\"cc1\",AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v2/prog_index.m3u8")
        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=75722,BANDWIDTH=77818,CODECS=\"avc1.64001e\",RESOLUTION=768x432,URI=\"v4/iframe_index.m3u8\"")
        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=63522,BANDWIDTH=65091,CODECS=\"avc1.64001e\",RESOLUTION=640x360,URI=\"v3/iframe_index.m3u8\"")
        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=39678,BANDWIDTH=40282,CODECS=\"avc1.640015\",RESOLUTION=480x270,URI=\"v2/iframe_index.m3u8\"")
        ("#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aud1\",LANGUAGE=\"en\",NAME=\"English\",AUTOSELECT=YES,DEFAULT=YES,CHANNELS=\"2\",URI=\"a1/prog_index.m3u8\"")
        ("#EXT-X-MEDIA:TYPE=CLOSED-CAPTIONS,GROUP-ID=\"cc1\",LANGUAGE=\"en\",NAME=\"English\",AUTOSELECT=YES,DEFAULT=YES,INSTREAM-ID=\"CC1\"")
        ("#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"sub1\",LANGUAGE=\"en\",NAME=\"English\",AUTOSELECT=YES,DEFAULT=YES,FORCED=NO,URI=\"s1/en/prog_index.m3u8\"");
    ;

    M3u8ContentLoaderUnitTestersStarterPack t(doc);
    {
        SCOPED_TRACE("testIgnoringOfCCinStream");
        // There should be errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }

    // Perviously, the closed captions X-MEDIA stream that is part of the main streams was being interpreted as a seperate representation.
    // Check this is no longer the case, by seeing how many representations have been detected.
    M3u8RepresentationSet set = t.m_contentLoader.getRepresentations();
    EXPECT_EQ(static_cast<size_t>(8), set.size());
}

// Test general parsing of #EXT-X-DATERANGE tag.
TEST_F(M3u8ContentLoaderTest, testTagDaterange) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:19:00.000\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/2\"")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);

        porting::shared_ptr<DateRanges> dateRanges = getDateRanges(&t);
        EXPECT_EQ(dateRanges->size(), 2U);
        EXPECT_EQ(dateRanges->at(0)->dateRangeTag.size(), 5U);
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("ID") == "pf1");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("CLASS") == "com.cisco.mpeg.sections.for.sky");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("START-DATE") == "2016-10-16T17:18:00.000");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/1");
        EXPECT_EQ(dateRanges->at(1)->dateRangeTag.size(), 5U);
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("ID") == "pf2");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("CLASS") == "com.cisco.mpeg.sections.for.sky");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("START-DATE") == "2016-10-16T17:19:00.000");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/2");

        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.id == "pf1");
        EXPECT_EQ("com.cisco.mpeg.sections.for.sky", dateRanges->at(0)->parsedDetails.className);
        UtcTimeInstant expectedUtc1("2016-10-16T17:18:00.000");
        EXPECT_EQ(expectedUtc1, dateRanges->at(0)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.endOnNext);

        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.id == "pf2");
        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.className == "com.cisco.mpeg.sections.for.sky");
        UtcTimeInstant expectedUtc2("2016-10-16T17:19:00.000");
        EXPECT_EQ(expectedUtc2, dateRanges->at(1)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.endOnNext);
    }
}

// IDs should be unique
TEST_F(M3u8ContentLoaderTest, testTagDaterange_sameIds) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"id1\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:35.000\",DURATION=5.0")
        ("#EXT-X-DATERANGE:ID=\"id1\",CLASS=\"class2\",START-DATE=\"2016-10-16T17:18:50.000\",DURATION=5.0") // same id!
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_endDateBeforeStartDate");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// IDs should be unique
TEST_F(M3u8ContentLoaderTest, testTagDaterange_undefined) {
    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=undefined") // not valid
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_undefined");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}
// END-DATE should be equal or later than START-DATE.
TEST_F(M3u8ContentLoaderTest, testTagDaterange_endDateBeforeStartDate) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:30.000\",END-DATE=\"2016-10-16T17:18:20.000\",X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_endDateBeforeStartDate");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// If a date range is present, there should be at least one PROGRAM-DATE-TIME tag.
TEST_F(M3u8ContentLoaderTest, testTagDaterange_noProgramDateTime) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",END-DATE=\"2016-10-16T17:18:20.000\",DURATION=20.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_noProgramDateTime");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// END-DATE should be START-DATE plus DURATION.
TEST_F(M3u8ContentLoaderTest, testTagDaterange_endIsNotStartPlusDuration) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",END-DATE=\"2016-10-16T17:18:20.000\",DURATION=10.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_endIsNotStartPlusDuration");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// There should be no DURATION, if END-ON-NEXT=YES is present.
TEST_F(M3u8ContentLoaderTest, testTagDaterange_durationWithEndOnNext) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",DURATION=10.0,END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_durationWithEndOnNext");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

// There should be no END-DATE, if END-ON-NEXT=YES is present.
TEST_F(M3u8ContentLoaderTest, testTagDaterange_endDateWithEndOnNext) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",END-DATE=\"2016-10-16T17:18:20.000\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testTagDaterange_endDateWithEndOnNext");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

/**
 * HLS spec:
 * An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST have a
 * CLASS attribute.  Other EXT-X-DATERANGE tags with the same CLASS
 * attribute MUST NOT specify Date Ranges that overlap.
 * In this test ranges do not overlap.
 */
TEST_F(M3u8ContentLoaderTest, RangeWithEndOnNext_rangesInThisClassDoNotOverlap) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:30.000\",END-ON-NEXT=YES")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:25.000\",DURATION=5.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf3\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:35.000\",DURATION=5.0")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("RangeWithEndOnNext_rangesInThisClassDoNotOverlap");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }
}

/**
 * HLS spec:
 * An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST have a
 * CLASS attribute.  Other EXT-X-DATERANGE tags with the same CLASS
 * attribute MUST NOT specify Date Ranges that overlap.
 * In this test ranges overlap.
 */
TEST_F(M3u8ContentLoaderTest, RangeWithEndOnNext_rangesInThisClassOverlap) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:30.000\",END-ON-NEXT=YES")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:25.000\",DURATION=6.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf3\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:35.000\",DURATION=5.0")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("RangeWithEndOnNext_rangesInThisClassOverlap");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

/**
 * HLS spec:
 * An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST have a
 * CLASS attribute.  Other EXT-X-DATERANGE tags with the same CLASS
 * attribute MUST NOT specify Date Ranges that overlap.
 * In this test ranges overlap.
 */
TEST_F(M3u8ContentLoaderTest, RangeWithEndOnNext_rangesInThisClassOverlap2) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:30.000\",END-ON-NEXT=YES")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:25.000\",DURATION=5.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:35.000\",DURATION=10.0")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:36.000\",DURATION=5.0")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("RangeWithEndOnNext_rangesInThisClassOverlap2");
        // There should be 1 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, true, false, false);
    }
}

/**
 * HLS spec:
 * An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST have a
 * CLASS attribute.  Other EXT-X-DATERANGE tags with the same CLASS
 * attribute MUST NOT specify Date Ranges that overlap.
 * In this test ranges do not overlap, but ranges in another class do.
 */
TEST_F(M3u8ContentLoaderTest, RangeWithEndOnNext_rangesInThisClassDoNotOverlap_othersOverlap) {
    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:30.000\",END-ON-NEXT=YES")
        ("#EXT-X-DATERANGE:ID=\"pf2\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:25.000\",DURATION=5.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf3\",CLASS=\"class1\",START-DATE=\"2016-10-16T17:18:35.000\",DURATION=5.0")
        ("#EXT-X-DATERANGE:ID=\"pf4\",CLASS=\"class2\",START-DATE=\"2016-10-16T17:18:25.000\",DURATION=6.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"pf5\",CLASS=\"class2\",START-DATE=\"2016-10-16T17:18:30.000\",DURATION=5.0")
        ("#EXT-X-PROGRAM-DATE-TIME:2016-10-16T17:18:25.000")
        ("#EXTINF:5.0,")
        ("segment1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("RangeWithEndOnNext_rangesInThisClassDoNotOverlap_othersOverlap");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);
    }
}

TEST_F(M3u8ContentLoaderTest, testMultipleAudioGroups) {

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:6")
        ("#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aud1\",LANGUAGE=\"eng\",NAME=\"English\",AUTOSELECT= YES,DEFAULT= YES,URI=\"a1/prog_index.m3u8\"")
        ("#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aud2\",LANGUAGE=\"eng\",NAME=\"English\",AUTOSELECT= YES,DEFAULT= YES,URI=\"a2/prog_index.m3u8\"")
        ("#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"aud3\",LANGUAGE=\"eng\",NAME=\"English\",AUTOSELECT= YES,DEFAULT= YES,URI=\"a3/prog_index.m3u8\"")

        ("#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"sub1\",NAME=\"English\",LANGUAGE=\"eng\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,URI=\"s1/eng/prog_index.m3u8\"")

        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=81002,BANDWIDTH=84112,CODECS=\"avc1.64001e\",RESOLUTION=768x432,URI=\"v3/iframe_index.m3u8\"")
        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=64987,BANDWIDTH=65835,CODECS=\"avc1.64001e\",RESOLUTION=640x360,URI=\"v2/iframe_index.m3u8\"")
        ("#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=41547,BANDWIDTH=42106,CODECS=\"avc1.640015\",RESOLUTION=480x270,URI=\"v1/iframe_index.m3u8\"")

        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=1262552,BANDWIDTH=1276223,CODECS=\"avc1.64001e,mp4a.40.2\",RESOLUTION=768x432,FRAME-RATE=29.970,AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v3/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=893243,BANDWIDTH=904744,CODECS=\"avc1.64001e,mp4a.40.2\",RESOLUTION=640x360,FRAME-RATE=29.970,AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v2/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=527673,BANDWIDTH=538201,CODECS=\"avc1.640015,mp4a.40.2\",RESOLUTION=480x270,FRAME-RATE=29.970,AUDIO=\"aud1\",SUBTITLES=\"sub1\"")
        ("v1/prog_index.m3u8")

        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=1487662,BANDWIDTH=1501333,CODECS=\"avc1.64001e,ac-3\",RESOLUTION=768x432,FRAME-RATE=29.970,AUDIO=\"aud2\",SUBTITLES=\"sub1\"")
        ("v3/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=1118353,BANDWIDTH=1129854,CODECS=\"avc1.64001e,ac-3\",RESOLUTION=640x360,FRAME-RATE=29.970,AUDIO=\"aud2\",SUBTITLES=\"sub1\"")
        ("v2/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=752783,BANDWIDTH=763311,CODECS=\"avc1.640015,ac-3\",RESOLUTION=480x270,FRAME-RATE=29.970,AUDIO=\"aud2\",SUBTITLES=\"sub1\"")
        ("v1/prog_index.m3u8")

        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=1295662,BANDWIDTH=1309333,CODECS=\"avc1.64001e,ec-3\",RESOLUTION=768x432,FRAME-RATE=29.970,AUDIO=\"aud3\",SUBTITLES=\"sub1\"")
        ("v3/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=926353,BANDWIDTH=937854,CODECS=\"avc1.64001e,ec-3\",RESOLUTION=640x360,FRAME-RATE=29.970,AUDIO=\"aud3\",SUBTITLES=\"sub1\"")
        ("v2/prog_index.m3u8")
        ("#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=560783,BANDWIDTH=571311,CODECS=\"avc1.640015,ec-3\",RESOLUTION=480x270,FRAME-RATE=29.970,AUDIO=\"aud3\",SUBTITLES=\"sub1\"")
        ("v1/prog_index.m3u8");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testMultipleAudioGroups");
        // There should be 0 errors, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);

        M3u8RepresentationSet set = t.m_contentLoader.getRepresentations();
        EXPECT_EQ(static_cast<size_t>(10), set.size());

        set.updateAudioCodecs();

        EXPECT_EQ(set[0].absoluteUri.toString(), "http://localhost/a1/prog_index.m3u8");
        EXPECT_EQ(set[0].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[0].m3u8RepresentationSetItems[0]->getLabel(), "Media/audio/eng/16384/0/3/mp4a.40.2");
        M3u8ExtMediaRepresentation *extMediaA1 = static_cast<M3u8ExtMediaRepresentation *>(set[0].m3u8RepresentationSetItems[0].get());
        EXPECT_EQ(extMediaA1->GetExtMediaData().getCodec(), "mp4a.40.2");

        EXPECT_EQ(set[1].absoluteUri.toString(), "http://localhost/a2/prog_index.m3u8");
        EXPECT_EQ(set[1].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[1].m3u8RepresentationSetItems[0]->getLabel(), "Media/audio/eng/16385/0/3/ac-3");
        M3u8ExtMediaRepresentation *extMediaA2 = static_cast<M3u8ExtMediaRepresentation *>(set[1].m3u8RepresentationSetItems[0].get());
        EXPECT_EQ(extMediaA2->GetExtMediaData().getCodec(), "ac-3");

        EXPECT_EQ(set[2].absoluteUri.toString(), "http://localhost/a3/prog_index.m3u8");
        EXPECT_EQ(set[2].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[2].m3u8RepresentationSetItems[0]->getLabel(), "Media/audio/eng/16386/0/3/ec-3");
        M3u8ExtMediaRepresentation *extMediaA3 = static_cast<M3u8ExtMediaRepresentation *>(set[2].m3u8RepresentationSetItems[0].get());
        EXPECT_EQ(extMediaA3->GetExtMediaData().getCodec(), "ec-3");

        EXPECT_EQ(set[3].absoluteUri.toString(), "http://localhost/s1/eng/prog_index.m3u8");
        EXPECT_EQ(set[3].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[3].m3u8RepresentationSetItems[0]->getLabel(), "Media/subs/eng/16387/0/3");

        EXPECT_EQ(set[4].absoluteUri.toString(), "http://localhost/v3/iframe_index.m3u8");
        EXPECT_EQ(set[4].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[4].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/84112");

        EXPECT_EQ(set[5].absoluteUri.toString(), "http://localhost/v2/iframe_index.m3u8");
        EXPECT_EQ(set[5].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[5].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/65835");

        EXPECT_EQ(set[6].absoluteUri.toString(), "http://localhost/v1/iframe_index.m3u8");
        EXPECT_EQ(set[6].m3u8RepresentationSetItems.size(), 1U);
        EXPECT_EQ(set[6].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/42106");

        EXPECT_EQ(set[7].absoluteUri.toString(), "http://localhost/v3/prog_index.m3u8");
        EXPECT_EQ(set[7].m3u8RepresentationSetItems.size(), 3U);
        EXPECT_EQ(set[7].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/1276223");
        EXPECT_EQ(set[7].m3u8RepresentationSetItems[1]->getLabel(), "Bitrate/1501333");
        EXPECT_EQ(set[7].m3u8RepresentationSetItems[2]->getLabel(), "Bitrate/1309333");

        EXPECT_EQ(set[8].absoluteUri.toString(), "http://localhost/v2/prog_index.m3u8");
        EXPECT_EQ(set[8].m3u8RepresentationSetItems.size(), 3U);
        EXPECT_EQ(set[8].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/904744");
        EXPECT_EQ(set[8].m3u8RepresentationSetItems[1]->getLabel(), "Bitrate/1129854");
        EXPECT_EQ(set[8].m3u8RepresentationSetItems[2]->getLabel(), "Bitrate/937854");

        EXPECT_EQ(set[9].absoluteUri.toString(), "http://localhost/v1/prog_index.m3u8");
        EXPECT_EQ(set[9].m3u8RepresentationSetItems.size(), 3U);
        EXPECT_EQ(set[9].m3u8RepresentationSetItems[0]->getLabel(), "Bitrate/538201");
        EXPECT_EQ(set[9].m3u8RepresentationSetItems[1]->getLabel(), "Bitrate/763311");
        EXPECT_EQ(set[9].m3u8RepresentationSetItems[2]->getLabel(), "Bitrate/571311");
    }
}

TEST_F(M3u8ContentLoaderTest, testDateRangeWithoutAllAttributes) {
    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:2")
        ("# start time: 2017-04-24T11:01:32.935459")
        ("# time until first segment: 8.52")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-04-24T11:01:41.455459Z")
        ("#EXT-X-DATERANGE:ID=\"event1\",START-DATE=\"2017-04-24T00:00:01\",X-URI=\"data:application/octet-stream;base64,TvDpALftAAAA=\"")
        ("#EXTINF:4.0,seq 2")
        ("2000_h264/bigbuckbunny2000_h264002.ts?pts=766800")
        ("#EXTINF:3.84,seq 3")
        ("2000_h264/bigbuckbunny2000_h264003.ts?pts=1126800")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testDateRangeWithoutAllAttributes");
        // There should be 0 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);

        porting::shared_ptr<DateRanges> dateRanges = getDateRanges(&t);
        EXPECT_EQ(dateRanges->size(), 1U);
        EXPECT_EQ(dateRanges->at(0)->dateRangeTag.size(), 3U);
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("ID") == "event1");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("START-DATE") == "2017-04-24T00:00:01");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("X-URI") == "data:application/octet-stream;base64,TvDpALftAAAA=");
    }
}

TEST_F(M3u8ContentLoaderTest, testDateRanges) {
    M3u8DocumentBuilder doc;
    doc
    ("#EXTM3U")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-MEDIA-SEQUENCE:2")
        ("# start time: 2017-04-24T11:01:32.935459")
        ("# time until first segment: 8.52")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-04-24T11:01:41.455459Z")
        ("#EXT-X-DATERANGE:ID=\"pf1\",CLASS=\"com.cisco.mpeg.sections.for.sky\",START-DATE=\"2016-10-16T17:18:00.000\",END-DATE=\"2016-10-16T17:18:20.000\",DURATION=20.0,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXTINF:4.0,seq 2")
        ("2000_h264/bigbuckbunny2000_h264002.ts?pts=766800")
        ("#EXTINF:3.84,seq 3")
        ("2000_h264/bigbuckbunny2000_h264003.ts?pts=1126800")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    {
        SCOPED_TRACE("testDateRangeWithoutAllAttributes");
        // There should be 0 error, 0 warnings, 0 messages
        checkErrWarnMsgStatus(&t, false, false, false);

        porting::shared_ptr<DateRanges> dateRanges = getDateRanges(&t);
        EXPECT_EQ(dateRanges->size(), 1U);
        EXPECT_EQ(dateRanges->at(0)->dateRangeTag.size(), 6U);
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("ID") == "pf1");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("CLASS") == "com.cisco.mpeg.sections.for.sky");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("START-DATE") == "2016-10-16T17:18:00.000");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("END-DATE") == "2016-10-16T17:18:20.000");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("DURATION") == "20.0");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/1");
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryOnPlayback) {
    M3u8DocumentBuilder doc;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));
    porting::shared_ptr<M3u8MediaSourceSet> lastMediaSourceSet(new M3u8MediaSourceSet());

    //Test that providing a media source set on parse for a playback session doesn't have any negative effects (should be ignored)

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_PLAYBACK, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryOnPlayback: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    M3u8ContentLoaderUnitTestersStarterPack t2(doc, defaultFileDetails, ABR_SESSION_TYPE_PLAYBACK, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryOnPlayback: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryDuplicatePlaylist) {
    M3u8DocumentBuilder doc;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that parsing the same playlist again with the media source list from the first parse doesn't have any negative effects

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryDuplicatePlaylist: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    M3u8ContentLoaderUnitTestersStarterPack t2(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryDuplicatePlaylist: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryFirstEntryDropped) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if the first entry drops off the playlist

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryFirstEntryDropped: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryFirstEntryDropped: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(4, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryFirstEntryDroppedNewEntryJoined) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if the first entry drops off the playlist and a new entry joins the end

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryFirstEntryDroppedNewEntryJoined: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173929280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112173929280.ts", 311593, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryFirstEntryDroppedNewEntryJoined: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryGap) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there is a gap between the two playlists e.g. in the case that only later playlist was available
    //Different from the case that a discontinuity was explicitly inserted by the HE

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryGap: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311590")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:30Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311590")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173929280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112174289280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172849280.ts", 311590, 4000, UtcTimeInstant("2017-10-25T05:59:30Z")},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173929280.ts", 311593, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112174289280.ts", 311594, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryGap: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryBigGap) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there is a gap between the two playlists e.g. in the case that the session was resumed much further forward in time
    //No optimisation is actually expected to take place
    //Different from the case that a discontinuity was explicitly inserted by the HE

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryBigGap: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:400000")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-26T00:00:00Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 400000")
        ("#EXTINF:4.00,")
        ("4766500/112177169280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112177529280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112177529280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112178249280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112178609280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112177169280.ts", 400000, 4000, UtcTimeInstant("2017-10-26T00:00:00Z")},
        {"4766500/112177529280.ts", 400001, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112177529280.ts", 400002, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112178249280.ts", 400003, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112178609280.ts", 400004, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryBigGap: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryExtInfo) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that a change in EXT info on second parse is picked up correctly

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#EXT-X-DATERANGE:ID=\"eitpf1\",CLASS=\"com.cisco.metadata.eit_pf\",START-DATE=\"2017-10-25T05:55:00.011000Z\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/1\"")
        ("#EXT-X-DATERANGE:ID=\"eitpf2\",CLASS=\"com.cisco.metadata.eit_pf\",START-DATE=\"2017-10-25T06:00:00.007000Z\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/2\"")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryExtInfo: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());

        porting::shared_ptr<DateRanges> dateRanges = getDateRanges(&t);
        EXPECT_EQ(2U, dateRanges->size());
        EXPECT_EQ(5U, dateRanges->at(0)->dateRangeTag.size());
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("ID") == "eitpf1");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("CLASS") == "com.cisco.metadata.eit_pf");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("START-DATE") == "2017-10-25T05:55:00.011000Z");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/1");

        EXPECT_EQ(5U, dateRanges->at(1)->dateRangeTag.size());
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("ID") == "eitpf2");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("CLASS") == "com.cisco.metadata.eit_pf");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("START-DATE") == "2017-10-25T06:00:00.007000Z");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/2");

        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.id == "eitpf1");
        EXPECT_EQ("com.cisco.metadata.eit_pf", dateRanges->at(0)->parsedDetails.className);
        UtcTimeInstant expectedUtc1("2017-10-25T05:55:00.011000Z");
        EXPECT_EQ(expectedUtc1, dateRanges->at(0)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.endOnNext);

        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.id == "eitpf2");
        EXPECT_EQ("com.cisco.metadata.eit_pf", dateRanges->at(1)->parsedDetails.className);
        UtcTimeInstant expectedUtc2("2017-10-25T06:00:00.007000Z");
        EXPECT_EQ(expectedUtc2, dateRanges->at(1)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.endOnNext);
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#EXT-X-DATERANGE:ID=\"eitpf2\",CLASS=\"com.cisco.metadata.eit_pf\",START-DATE=\"2017-10-25T06:00:00.007000Z\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/2\"")
        ("#EXT-X-DATERANGE:ID=\"eitpf3\",CLASS=\"com.cisco.metadata.eit_pf\",START-DATE=\"2017-10-25T06:04:59.007000Z\",END-ON-NEXT=YES,X-URI=\"https://sky.uk/mpeg/sky1/pf/3\"")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173929280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112173929280.ts", 311593, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryExtInfo: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());

        porting::shared_ptr<DateRanges> dateRanges = getDateRanges(&t2);
        EXPECT_EQ(2U, dateRanges->size());
        EXPECT_EQ(5U, dateRanges->at(0)->dateRangeTag.size());
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("ID") == "eitpf2");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("CLASS") == "com.cisco.metadata.eit_pf");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("START-DATE") == "2017-10-25T06:00:00.007000Z");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(0)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/2");

        EXPECT_EQ(5U, dateRanges->at(1)->dateRangeTag.size());
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("ID") == "eitpf3");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("CLASS") == "com.cisco.metadata.eit_pf");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("START-DATE") == "2017-10-25T06:04:59.007000Z");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("END-ON-NEXT") == "YES");
        EXPECT_TRUE(dateRanges->at(1)->dateRangeTag.at("X-URI") == "https://sky.uk/mpeg/sky1/pf/3");

        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.id == "eitpf2");
        EXPECT_EQ("com.cisco.metadata.eit_pf", dateRanges->at(0)->parsedDetails.className);
        EXPECT_EQ(UtcTimeInstant("2017-10-25T06:00:00.007000Z"), dateRanges->at(0)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(0)->parsedDetails.endOnNext);

        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.id == "eitpf3");
        EXPECT_EQ("com.cisco.metadata.eit_pf", dateRanges->at(1)->parsedDetails.className);
        EXPECT_EQ(UtcTimeInstant("2017-10-25T06:04:59.007000Z"), dateRanges->at(1)->parsedDetails.startDate);
        EXPECT_TRUE(dateRanges->at(1)->parsedDetails.endOnNext);
    }
}


TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryDiscontinuityOnFirstParse) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there is a discontinuity which shows up on the first parse

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T06:00:00Z")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, UtcTimeInstant("2017-10-25T06:00:00Z")},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryDiscontinuityOnFirstParse: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T06:00:00Z")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173929280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4000, UtcTimeInstant("2017-10-25T06:00:00Z")},
        {"4766500/112173929280.ts", 311593, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryDiscontinuityOnFirstParse: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryDiscontinuityOnSecondParse) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there is a discontinuity which shows up on the second parse

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryDiscontinuityOnSecondParse: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts")
        ("#EXT-X-DISCONTINUITY")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T06:00:00Z")
        ("#EXTINF:4.00,")
        ("4766500/112173929280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112173929280.ts", 311593, 4000, UtcTimeInstant("2017-10-25T06:00:00Z")},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryDiscontinuityOnSecondParse: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryDurationChanges) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there are changes in the duration of the entries

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.10,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues[0].startUtcPoint + expectedValues[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues[1].startUtcPoint + expectedValues[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues[2].startUtcPoint + expectedValues[2].duration},
        {"4766500/112173569280.ts", 311592, 4100, expectedValues[3].startUtcPoint + expectedValues[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryDurationChanges: pass 1");

        checkErrWarnMsgStatus(&t, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311589")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:26Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311589")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.10,")
        ("4766500/112173569280.ts")
        ("#EXTINF:4.20,")
        ("4766500/112173929280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172489280.ts", 311589, 4000, UtcTimeInstant("2017-10-25T05:59:26Z")},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173569280.ts", 311592, 4100, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112173929280.ts", 311593, 4200, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryDurationChanges: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderHistoryTest, testParserWithHistoryNoMediaSourcesOnFirstParse) {
    M3u8DocumentBuilder doc, doc2;
    porting::shared_ptr<ByteRangeUri> defaultFileDetails(new ByteRangeUri(make_pair(Uri("http://localhost/myplaylist.m3u8"), Uri("myplaylist.m3u8"))));

    //Test that second parsing yields the correct result if there are no media sources in the first parse

    doc
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588");

    M3u8ContentLoaderUnitTestersStarterPack t(doc, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, porting::shared_ptr<M3u8MediaSourceSet>());

    {
        SCOPED_TRACE("testParserWithHistoryNoMediaSourcesOnFirstParse: pass 1");

        //Should get error (no representation/media source data)
        checkErrWarnMsgStatus(&t, true, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t.m_contentLoader.getAssetType());
        EXPECT_EQ(static_cast<size_t>(0), t.m_contentLoader.getMediaSources()->size());
    }

    doc2
    ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:4")
        ("#EXT-X-MEDIA-SEQUENCE:311588")
        ("#EXT-X-PROGRAM-DATE-TIME:2017-10-25T05:59:22Z")
        ("#Generated NRT Playlist")
        ("#Original MSN: 311588")
        ("#EXTINF:4.00,")
        ("4766500/112172129280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172489280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112172849280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173209280.ts")
        ("#EXTINF:4.00,")
        ("4766500/112173569280.ts");

    ExpectedValues expectedValues2[] = {
        {"4766500/112172129280.ts", 311588, 4000, UtcTimeInstant("2017-10-25T05:59:22Z")},
        {"4766500/112172489280.ts", 311589, 4000, expectedValues2[0].startUtcPoint + expectedValues2[0].duration},
        {"4766500/112172849280.ts", 311590, 4000, expectedValues2[1].startUtcPoint + expectedValues2[1].duration},
        {"4766500/112173209280.ts", 311591, 4000, expectedValues2[2].startUtcPoint + expectedValues2[2].duration},
        {"4766500/112173569280.ts", 311592, 4000, expectedValues2[3].startUtcPoint + expectedValues2[3].duration},
    };

    M3u8ContentLoaderUnitTestersStarterPack t2(doc2, defaultFileDetails, ABR_SESSION_TYPE_NRTRECORDING, t.m_contentLoader.getMediaSources());

    {
        SCOPED_TRACE("testParserWithHistoryNoMediaSourcesOnFirstParse: pass 2");

        checkErrWarnMsgStatus(&t2, false, false, false);

        EXPECT_EQ(ABR_ASSET_TYPE_LIVE, t2.m_contentLoader.getAssetType());
        M3u8RepresentationSet representations = t2.m_contentLoader.getDefaultRepresentationSet();
        ASSERT_EQ(static_cast<size_t>(1), representations[0].m3u8RepresentationSetItems.size());

        checkAll(5, expectedValues2, (representations[0].m3u8RepresentationSetItems.front())->getMediaSourceSet());
    }
}

TEST_F(M3u8ContentLoaderTest, testTooManyMediaSources) {
    porting::vector<char> doc = test::loadDocumentFromFile("TestData/m3u8/TooManyMediaSources/manifest.m3u8");
    M3u8ContentLoaderExtUnitTestersStarterPack t(doc);

    // Should get error (Too many media sources found)
    checkErrWarnMsgStatus(&t, true, false, false);

    EXPECT_EQ(static_cast<size_t>(100001), t.m_contentLoader.getMediaSources()->size());
}

TEST_F(M3u8ContentLoaderTest, testNumberConversion) {
    porting::string exampleVal1 = "50";
    StringOverlay overlay(exampleVal1.c_str(), exampleVal1.length());
    DurationNanos nanoVal = 0;
    DurationMs msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(50000, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(50000000000LL, nanoVal);

    EXPECT_STREQ(exampleVal1.c_str(), durationMsToStringSeconds(msVal).c_str());
    EXPECT_STREQ(exampleVal1.c_str(), durationNanosToStringSeconds(nanoVal).c_str());

    porting::string exampleVal2 = "5";
    overlay = StringOverlay(exampleVal2.c_str(), exampleVal2.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5000, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5000000000LL, nanoVal);

    EXPECT_STREQ(exampleVal2.c_str(), durationMsToStringSeconds(msVal).c_str());
    EXPECT_STREQ(exampleVal2.c_str(), durationNanosToStringSeconds(nanoVal).c_str());

    porting::string exampleVal3 = "5.5";
    overlay = StringOverlay(exampleVal3.c_str(), exampleVal3.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5500, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5500000000LL, nanoVal);

    EXPECT_STREQ(exampleVal3.c_str(), durationMsToStringSeconds(msVal).c_str());
    EXPECT_STREQ(exampleVal3.c_str(), durationNanosToStringSeconds(nanoVal).c_str());


    porting::string exampleVal4 = "5.56";
    overlay = StringOverlay(exampleVal4.c_str(), exampleVal4.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5560, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5560000000LL, nanoVal);

    EXPECT_STREQ(exampleVal4.c_str(), durationMsToStringSeconds(msVal).c_str());
    EXPECT_STREQ(exampleVal4.c_str(), durationNanosToStringSeconds(nanoVal).c_str());


    porting::string exampleVal5 = "5.567";
    overlay = StringOverlay(exampleVal5.c_str(), exampleVal5.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5567, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5567000000LL, nanoVal);

    EXPECT_STREQ(exampleVal5.c_str(), durationMsToStringSeconds(msVal).c_str());
    EXPECT_STREQ(exampleVal5.c_str(), durationNanosToStringSeconds(nanoVal).c_str());


    porting::string exampleVal6 = "5.5678";
    overlay = StringOverlay(exampleVal6.c_str(), exampleVal6.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5567, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5567800000LL, nanoVal);

    // note that msVal rounded to 5.567 by parser!
    EXPECT_STREQ(exampleVal6.c_str(), durationNanosToStringSeconds(nanoVal).c_str());


    porting::string exampleVal7 = "5.56789";
    overlay = StringOverlay(exampleVal7.c_str(), exampleVal7.length());
    nanoVal = 0;
    msVal = 0;
    ASSERT_TRUE(durationSecondsToMs(overlay, msVal, true, true));
    EXPECT_EQ(5567, msVal);

    ASSERT_TRUE(durationSecondsToNanos(overlay, nanoVal, true, true));
    EXPECT_EQ(5567890000LL, nanoVal);

    // note that msVal rounded to 5.567 by parser!
    EXPECT_STREQ(exampleVal7.c_str(), durationNanosToStringSeconds(nanoVal).c_str());
}

} // namespace m3u8

} // namespace abr


#endif

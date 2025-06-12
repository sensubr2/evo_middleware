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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT


namespace abr {

namespace m3u8 {

struct M3u8DocumentBuilder {
public:
    void setLineEndingType(const M3u8ContentLoaderTest::LineEndingType lineEndingType) {
        m_lineEndingType = lineEndingType;
    }

    operator porting::vector<char>() {
        return m_doc;
    }

    M3u8DocumentBuilder &operator()(const porting::string &s) {
        append(s);
        switch (static_cast<M3u8ContentLoaderTest::LineEndingType>(m_lineEndingType)) {
            case M3u8ContentLoaderTest::LINE_ENDING_UNIX:
                append("\n");
                break;
            case M3u8ContentLoaderTest::LINE_ENDING_WINDOWS:
                append("\r\n");
                break;
        }
        return *this;
    }

private:
    void append(const porting::string &s) {
        m_doc.reserve(m_doc.size() + s.size());
        for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
            m_doc.push_back(*i);
        }
    }


    Primitive<M3u8ContentLoaderTest::LineEndingType> m_lineEndingType;
    porting::vector<char> m_doc;
};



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

TEST_P(M3u8ContentLoaderLineEndingTest, testLineEndings) {

    const M3u8ContentLoaderTest::LineEndingType * p_lineEndings = GetParam();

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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = (representations.front())->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(1), mediaSources->size());

    EXPECT_STREQ("http://localhost/file1.ts", static_cast<const porting::string &>(mediaSources->front().m_uriDetails->getAbsoluteUri()).c_str());
    EXPECT_STREQ("file1.ts", static_cast<const porting::string &>(mediaSources->front().m_uriDetails->getRelativeUri()).c_str());
    EXPECT_EQ(10000U, mediaSources->front().m_durationMs);
    EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), mediaSources->front().m_decryptionKey.get());
    EXPECT_EQ(crypt::ENCRYPTION_METHOD_NONE, mediaSources->front().m_decryptionKey->m_encryptionMethod);
    EXPECT_TRUE(mediaSources->front().m_decryptionKey->m_initializationVector.empty());
    EXPECT_TRUE(mediaSources->front().m_decryptionKey->m_keyUri.empty());
}

const M3u8ContentLoaderTest::LineEndingType endings[4][2] =
    {{M3u8ContentLoaderTest::LINE_ENDING_UNIX, M3u8ContentLoaderTest::LINE_ENDING_UNIX},
     {M3u8ContentLoaderTest::LINE_ENDING_WINDOWS, M3u8ContentLoaderTest::LINE_ENDING_WINDOWS},
     {M3u8ContentLoaderTest::LINE_ENDING_UNIX, M3u8ContentLoaderTest::LINE_ENDING_WINDOWS},
     {M3u8ContentLoaderTest::LINE_ENDING_WINDOWS, M3u8ContentLoaderTest::LINE_ENDING_UNIX}};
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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<const M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(3), mediaSources->size());

    porting::vector<unsigned long> durationMsValues = porting::list_of<unsigned long>(9200)(8500)(9100);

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
        ("#EXTINF:10.1,")
        ("file1.ts")
        ("#EXT-X-ENDLIST");

    M3u8ContentLoaderUnitTestersStarterPack t(doc);

    // An error should be raised for high EXT-X-TARGETDURATION.
    {
        SCOPED_TRACE("testExtXTargetDurationMustBeEqualOrGreaterThanMaximumExtInf");
        checkErrWarnMsgStatus(&t, false, true, false);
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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const  porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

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
            IntType<crypt::InitializationVector::IV_ENCODING_PLAIN>(),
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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

    ASSERT_NE(static_cast<M3u8MediaSourceSet *>(NULL), mediaSources.get());
    EXPECT_EQ(static_cast<size_t>(2), mediaSources->size());

    for (size_t count = 0; count < mediaSources->size(); ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_NE(static_cast<abr::crypt::DecryptionKey *>(NULL), (*mediaSources)[count].m_decryptionKey.get());

        unsigned char key[16] = {
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00,
            0x13, 0x57, 0x24, 0x68 + count
        };
        crypt::InitializationVector comparisonKey(
            IntType<crypt::InitializationVector::IV_ENCODING_PLAIN>(),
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
    ASSERT_EQ(static_cast<size_t>(1), representations.size());

    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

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
                IntType<crypt::InitializationVector::IV_ENCODING_PLAIN>(),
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
        EXPECT_EQ(static_cast<size_t>(1), representations.size());

        EXPECT_EQ((count == 0 ? ABR_ASSET_TYPE_LIVE : ABR_ASSET_TYPE_VOD), t.m_contentLoader.getAssetType());

        const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = representations.front()->getMediaSourceSet();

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
        EXPECT_EQ(docResults[count].m_parsingOK, t.m_contentLoader.parsedOk());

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
    // TODO: No support in ABR HLS implementation for multiple presentations at present.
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

TEST_F(M3u8ContentLoaderTest, testExtXStreamInfParameteCodecsConformsToRFC4281) {

    // @TODO: ABR doesn't currently verify the format of, or use the value of, the codecs
    //        parameter.  This implementation is currently missing:
    //
    //        Here's the spec to implement the encoding verification:
    //         - http://www.h-online.com/nettools/rfc/rfcs/rfc4281.shtml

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
            unsigned long seq; // TODO change the type
            unsigned long duration;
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
            unsigned long seq; // TODO change the type
            unsigned long duration;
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


TEST_F(M3u8ContentLoaderTest, handeMultipleTagInSameUrlExtXMProgramDateTimeTest) {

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

    ASSERT_FALSE(t.m_contentLoader.parsedOk());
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
    
    ASSERT_TRUE(t.m_contentLoader.parsedOk());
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

    // try out an invalid value: METHOD=SAMPLE-AES

    M3u8DocumentBuilder doc;
    doc
        ("#EXTM3U")
        ("#EXT-X-VERSION:3")
        ("#EXT-X-TARGETDURATION:8")
        ("#EXT-X-MEDIA-SEQUENCE:11231")
        ("#EXT-X-KEY:METHOD=SAMPLE-AES,URI=\"8170110000080c0050569d2e300e31000000f900\"")
        ("#EXTINF:5.12,")
        ("500/00002E6B.ts")
        ("#EXTINF:7.68,")
        ("500/00002E6C.ts")
        ("#EXT-X-KEY:METHOD=SAMPLE-AES,URI=\"8070110000080c0050569d2e300e31000000fa00\"") 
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

} // namespace m3u8

} // namespace abr


#endif

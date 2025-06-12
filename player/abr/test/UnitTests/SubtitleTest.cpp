/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "Chunk.h"
#include "DownloadableSegment.h"
#include "TsSegment.h"
#include "AbrCommon.h"
#include "SubtitleSegmentParser.h"
#include "TrickModeConfiguration.h"
#include "ChunkSegmenter.h"
#include "TextParser.h"
#include "GtestHelper.h"

#include <string.h>

#include "SubtitleTest.h"

namespace abr {

class DummySegmenter : public ChunkSegmenter {
    void generateSegments(Chunk &chunk) {
    }
    virtual void flush() {}
    virtual porting::string getSegmenterName() const { return "DummySegmenter"; };
};

// testing infrastructure
struct subtitleParsingExpectation {
    subtitleParsingExpectation(const porting::string &description,
                               const porting::string &inputText,
                               bool expectSuccessfulParse,
                               bool expectCueValid,
                               ABR_PTS_90_KHZ firstPTS,
                               ABR_PTS_90_KHZ referencePTS) :
        m_description(description),
        m_inputText(inputText),
        m_initSection(""),
        m_expectSuccessfulParse(expectSuccessfulParse),
        m_expectCueValid(expectCueValid),
        m_firstPTS(firstPTS),
        m_referencePTS(referencePTS)
        {}

    subtitleParsingExpectation(const porting::string &description, 
                               const porting::string &inputText, 
                               const porting::string &initSection,
                               bool expectSuccessfulParse, 
                               bool expectCueValid,
                               ABR_PTS_90_KHZ firstPTS, 
                               ABR_PTS_90_KHZ referencePTS) :
        m_description(description),
        m_inputText(inputText),
        m_initSection(initSection),
        m_expectSuccessfulParse(expectSuccessfulParse),
        m_expectCueValid(expectCueValid),
        m_firstPTS(firstPTS),
        m_referencePTS(referencePTS)
        {}

    // a description of the test to be printed if the test fails
    porting::string m_description;

    // the subtitle chunk text to be parsed
    porting::string m_inputText;

    // the subtitle init section text to be parsed
    porting::string m_initSection;

    // indicates if the subtitle text is expected to be parsed successfully
    bool m_expectSuccessfulParse;

    // indicated if cue timestamp was valid
    bool m_expectCueValid;

    // expected PTS time of the PTS to time mapping
    ABR_PTS_90_KHZ m_firstPTS;
    // expected PTS time of the first subtitle
    ABR_PTS_90_KHZ m_referencePTS;
};

// helper function to confirm the expectations of the subtitle parsing tests below
void testSubtitleParsingExpectations (const porting::list<subtitleParsingExpectation> &expectations) {

    // run all our expectations through the test segmenter
    for(porting::list<subtitleParsingExpectation>::const_iterator expectation = expectations.begin(); expectation != expectations.end(); ++expectation) {
       
        porting::vector<char> subtitleBuffer(expectation->m_inputText.begin(), expectation->m_inputText.end());
        porting::shared_ptr<porting::vector<char> > subtitleInitSection(
            new porting::vector<char>(expectation->m_initSection.begin(), expectation->m_initSection.end())
        );
        ScatterCursor sc;
        if (!subtitleBuffer.empty()) {
            sc.addBuffer(reinterpret_cast<const uint8_t*>(&subtitleBuffer[0]), subtitleBuffer.size());
        }
        ABR_CHUNK_INFO chunkInfo = ABR_CHUNK_INFO();
        bool isValid = false;
        bool cueIsValid = false;
        bool isFirstSegment = false;
        DummySegmenter splitter;
        SubtitleSegmentParser parser(splitter, subtitleInitSection);

        // *** This line is where the actual ABR subtitle parsing code gets run ***
        parser.parse(sc, chunkInfo, isValid, cueIsValid, isFirstSegment);

        EXPECT_EQ(expectation->m_expectSuccessfulParse, isValid) << "*** Failed Test: " << expectation->m_description.c_str();
        EXPECT_EQ(expectation->m_expectCueValid, cueIsValid) << "*** Failed Test: " << expectation->m_description.c_str();
        EXPECT_EQ(expectation->m_firstPTS, chunkInfo._firstPTS) << "*** Failed Test: " << expectation->m_description.c_str();
    }
}

/**
 * Need to subvert the parser to return a PTS of my choosing without having to supply a real document!
 */
class DummyParser : public SubtitleSegmentParser {
public:
    DummyParser(ChunkSegmenter &segmenter, const DurationMs ms)
        : SubtitleSegmentParser(segmenter), m_ms(ms) {
    }
    DummyParser(ChunkSegmenter &segmenter, porting::shared_ptr<porting::vector<char> > initSeg, const DurationMs ms) 
        : SubtitleSegmentParser(segmenter, initSeg), m_ms(ms) {
    }
    virtual iso13818_1::PCR getFirstPtsFromParsing() { 
        return iso13818_1::PCR().fromMilliseconds(m_ms); 
    }
    virtual void parse(const ScatterCursor& subtitleCursor,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool &cueIsValid,
                       bool isFirstSegment) {
        return SubtitleSegmentParser::parse(subtitleCursor, segmentInfo, isValid, cueIsValid, isFirstSegment);
    }
    virtual ChunkSegmenter &getSplitter() {
        return SubtitleSegmentParser::getSplitter();
    }
private:
    const DurationMs m_ms;
};

TEST_F(SubtitleTest, testGenerateSegment) {

    // create a testChunk to give to the segmenter
    abr::porting::shared_ptr<SegmentCount> segCounter(new SegmentCount(0, 0, 0));
    DummySegmenter testSegmenter;
    porting::shared_ptr<SegmentParserBase> spb(new DummyParser(testSegmenter, 1000));
    porting::shared_ptr<crypt::DecryptionKey> dk;
    ByteRangeUri uriDetails(make_pair(Uri(""),Uri("")));
    porting::shared_ptr<DownloadableSegment> downloadableSegment(new DownloadableSegment(segCounter, uriDetails, "", 0, "", 0, spb, dk, ABR_STREAM_SUBTITLE));
    porting::shared_ptr<Chunk> testChunk(new Chunk(downloadableSegment, 
                                               Chunk::SEGMENT_SUBTITLE, 
                                               Chunk::REQUIRES_PACING,
                                               trick_mode::TrickModeConfiguration()));
    // Set up some subtitle data to be segmented
    porting::vector<char> subtitleBuffer;
    subtitleBuffer.push_back('A');
    subtitleBuffer.push_back('B');

    Fragment fragment;
    HttpHandleWrapper::Ptr nullHandle;

    ABR_HTTP_TRANSFER_PIECE piece;
    piece.data = reinterpret_cast<unsigned char*>(&subtitleBuffer[0]);
    piece.dataByteCount = subtitleBuffer.size();
    fragment.push_back(piece);

    downloadableSegment->setSegmentData(fragment, nullHandle);

    PreprocessInfo preprocessInfo;
    preprocessInfo.setReferencePts(90000U);
    downloadableSegment->setPreprocessInfo(preprocessInfo);
    /* check that the segmenter generates the delivery segment as 
     * expected when its generateSubtitleSegment method is called */
    testChunk->split();

    // retrieve the generated delivery segment
    porting::vector<DurationMs> chunk_vector = porting::vector<DurationMs>();
    testChunk->getSegmentsPCRInMilliseconds<deliverer::unpaced::TsSegment::LIST>(chunk_vector);

    // there should only be one segment in the list
    EXPECT_EQ(1u, chunk_vector.size());

    // check that we get the 1 second (in milliseconds) out to match the 27000000 PTSs we put in
    if (chunk_vector.size() > 0) {
        EXPECT_EQ((DurationMs)1000, chunk_vector.back());
    }
}

TEST_F(SubtitleTest, testBasicSubtitle) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testBasicSubtitle";

    /* calculating the expected PTS time in this example ...
     * The difference between the first cue time: 00:01:29.000 
     * and the X-TIMESTAMP reference cue time: 00:00:00.000 = 89 seconds
     * Converted to PTS ticks: 89 * 90000 =  8010000
     * Add this on to the number of PTS ticks in the X-Timestamp header:
     * So the expected time in PTS ticks will be 8010000 + 900000 = 8910000
     */
    porting::string subtitleHeader(TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n");

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: subtitle text contains BOM, header, time mapping and subtitles",
        subtitleHeader,
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2: subtitle header in init section",
        "",  // subtitle header empty
        subtitleHeader,  // header in init section
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testSubtitleHeaderValidation) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testSubtitleHeaderValidation";

    porting::string test1Header(TextParser::UTF8_BOM + "invalid\n" +
        "The code should have given up before it gets to this line\n" +
        "because it should only accept the WEBVTT header and whitespace\n" +
        "on the first line\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1a: invalid WebVTT header",
        test1Header,
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1b: invalid WebVTT header with header in init section",
        "",  // subtitle buffer empty
        test1Header,  // header in init section
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero

    porting::string test2Header(TextParser::UTF8_BOM + "some invalid words and then WEBVTT\n" +
        "The code should have given up before it gets to this line\n" +
        "because it should only accept the WEBVTT header and whitespace\n" +
        "on the first line\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2a: invalid WebVTT header",
        test2Header,
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2b: invalid WebVTT header with header in init section",
        "",  // subtitle buffer empty
        test2Header,  // header in init section
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero

    porting::string test3Header(TextParser::UTF8_BOM + "WEBVTT   \n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 3a: A valid WebVTT header with extra whitespace afterwards should be okay",
        test3Header,
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 3b: A valid WebVTT header in init section with extra whitespace afterwards should be okay",
        "",  // subtitle buffer empty
        test3Header,  // header in init section
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    porting::string test4Header(TextParser::UTF8_BOM + "WEBVTT   \n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 4a: A valid WebVTT header with extra whitespace afterwards should be okay",
        test4Header,
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 4b: A valid WebVTT header in init section with extra whitespace afterwards should be okay",
        "",  // subtitle buffer empty
        test4Header,  // header in init section
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    porting::string test5Header(TextParser::UTF8_BOM + "   WEBVTTnon-whitespace\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 5a: A valid WebVTT header with non whitespace text afterward is invalid",
        test5Header,
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 5b: A valid WebVTT header in init section with non whitespace text afterward is invalid",
        "",  // subtitle buffer empty
        test5Header,  // header in init section
        false, // expect the parsing to be unsuccessful
        false, // expecting cue to be invalid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero

    porting::string test6Header(porting::string("WEBVTT\n") +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n");
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 6a: A valid WebVTT header with NO Byte Order Mark should be okay",
        test6Header,
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 6b: A valid WebVTT header in init section with NO Byte Order Mark should be okay",
        "",  // subtitle buffer empty
        test6Header,  // header in init section
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testSubtitleTimeStampVariations) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testSubtitleTimeStampVariations";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: test format hh:mm:ss.sss in the X-TIMESTAMP-MAP metadata header and the cue time",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2: test format mm:ss.sss in the X-TIMESTAMP-MAP metadata header and the cue time",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00.000\n" + 
        "\n" +
        "01:29.000 --> 01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 3: test format ss.sss in the X-TIMESTAMP-MAP metadata header and the cue time",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00.000\n" + 
        "\n" +
        "89.000 --> 91.000 line:75%\n" +
        "English subtitle 15 -Forced- (87.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

     /* calculating the expected PTS time in the test below ...
     * The difference between the first cue time: 6689.555 
     * and the X-TIMESTAMP reference cue time: 6589.000 = 6689.555 - 6589.000 = 100.555
     * Converted to PTS ticks: 100.555 * 90000 =  9049950
     * Add this on to the number of PTS ticks in the X-Timestamp header:
     * So the expected time in PTS ticks is 9049950 + 900000  = 9949950
     */
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 4: test format ssss.sss (more minute digits) in the X-TIMESTAMP-MAP metadata header and the cue time",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:6589.000\n" + 
        "\n" +
        "6689.555 --> 91.000 line:75%\n" +
        "English subtitle 15 -Forced- (87.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        9949950ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

// Some codecs add spaces in the wrong places in the X-TIMESTAMP-MAP tag, we should ignore them.
TEST_F(SubtitleTest, testTimestampTagWithSpaces) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testTimestampTagWithSpaces";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Lots of spaces in the X-TIMESTAMP-MAP tag",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        " X-TIMESTAMP-MAP = MPEGTS : 900000 , LOCAL : 00:00:00.000 \n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testExtraSubtitleHeadersShouldBeIgnored) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testExtraSubtitleHeadersShouldBeIgnored";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: insert an extra header before and after the X-TIMESTAMP-MAP",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "\n" +
        "EXTRA-HEADER=DO_I_MATTER?:hopefully Not\n" + 
        "\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "EXTRA-HEADER=DO_I_MATTER?:hopefully Not\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testCommentLinesShouldBeIgnored) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testCommentLinesShouldBeIgnored";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: insert an NOTE after the X-TIMESTAMP-MAP",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "NOTE 01:02:39.000 --> Technically this is invalid as the cue marker is not allowed here\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testSubtitleVariationsOnCueTimeLocation) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testSubtitleVariationsOnCueTimeLocation";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: Cue time before the X-TIMESTAMP-MAP - should take the next cue time after the header",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "\n" +
        "00:04:49.000 --> 00:04:56.000 line:75%\n" +
        "\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testMalFormedSubtitleCueTimeStamps) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testMalFormedSubtitleCueTimeStamps";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: cue timestamp does not contain a proper arrow operator",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:01:29.000 -> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        false, // expecting cue to be invalid
        900000ULL, // Mapping PTS value found because header is valid
        0ULL)); // invalid parsing results in first PTS set to zero

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2: milliseconds have too many decimal places",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:01:29.0000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        false, // expecting cue to be invalid
        900000ULL, // Mapping PTS value found because header is valid
        0ULL)); // invalid parsing results in first PTS set to zero

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 3: minutes have too many digits",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:000:00.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        false, // expecting parsing to be unsuccessful
        true, // expecting cue to be valid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 4: seconds have too many digits",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:000.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        false, // expecting parsing to be unsuccessful
        true, // expecting cue to be valid
        0ULL, // Mapping PTS value not set because header is invalid
        0ULL)); // invalid parsing results in first PTS set to zero

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testSubtitleOutOfRangeCueTimeStamps) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testSubtitleOutOfRangeCueTimeStamps";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: out of range seconds",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:00:60.000 --> 00:00:60.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expect the parsing to be successful
        false, // expecting cue to be invalid
        900000ULL, // Mapping PTS value found because header is valid
        0ULL)); // invalid parsing results in first PTS set to zero

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2: out of range minutes",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:60:00.000 --> 00:60:00.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expect the parsing to be successful
        false, // expecting cue to be invalid
        900000ULL, // Mapping PTS value found because header is valid
        0ULL)); // invalid parsing results in first PTS set to zero

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 3: an out of range cue time should be ignored and the next one used",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:00:00.000\n" + 
        "\n" +
        "00:60:00.000 --> 00:60:00.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n" +
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value found because header is valid
        8910000ULL)); // expected PTS time of the first subtitle (see testBasicSubtitle)

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, testSubtitleNegativeTimeStampResults) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "testSubtitleNegativeTimeStampResults";

     /* calculating the expected PTS time in the test below ...
     * The difference between the first cue time: 00:01:29.000 
     * and the X-TIMESTAMP reference cue time: 00:02:30.000 = -61 seconds
     * Converted to PTS ticks: -61 * 90000 =  -5490000
     * Add this on to the number of PTS ticks in the X-Timestamp header:
     * So the expected time in PTS ticks would have been -5490000 + 900000  = -4590000
     * The negative value will cause the PTS to wrap
     * The PTS modulo is 8589934592
     * so the returned value will be 8589934592 - 4590000 = 8585344592
     * Negative first PTS values are still valid
     */
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: invalid timestamps: that would result in a negative first PTS value",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:900000,LOCAL:00:02:30.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expect the parsing to be unsuccessful
        true, // expecting cue to be valid
        900000ULL, // Mapping PTS value
        8585344592ULL)); // expected PTS time of the first subtitle

    /* calculating the expected PTS time in the test below ...
     * The difference between the first cue time: 00:01:29.000 
     * and the X-TIMESTAMP reference cue time: 00:02:30.000 = -61 seconds
     * Converted to PTS ticks: -61 * 90000 =  -5490000
     * Add this on to the number of PTS ticks in the X-Timestamp header:
     * So the expected time in PTS ticks is -5490000 + 6000000  = 510000
     * This first PTS value is still positive so remains valid
     */
    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 2: try a negative difference between timestamp header and first cue time",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=MPEGTS:6000000,LOCAL:00:02:30.000\n" + 
        "\n" +
        "00:01:29.000 --> 00:01:31.000 line:75%\n" +
        "English subtitle 15 -Forced- (00:01:27.000)\n" +
        "line:75%\n",
        true, // expect the parsing to be unsuccessful
        true, // expecting cue to be valid
        6000000ULL, // Mapping PTS value
        510000ULL)); // expected PTS time of the first subtitle

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, differentOrderOfPtsIdAndCueTimeId) {
    porting::vector<porting::string> headers;
    porting::list<subtitleParsingExpectation> expectations;
    porting::string testName = "differentOrderOfPtsIdAndCueTimeId";

    expectations.push_back(subtitleParsingExpectation(
        testName + ": Test 1: different Order Of Pts Id And Cue Time Id",
        TextParser::UTF8_BOM + "WEBVTT\n" +
        "X-TIMESTAMP-MAP=LOCAL:00:00:00.000,MPEGTS:2790000\n" + 
        "\n" +
        "00:00:45.216 --> 00:00:47.636\n" +
        "       But the one thing\n" +
        "        I can't change,\n" +
        "\n" +
        "\n" +
        "00:00:47.677 --> 00:00:49.512\n" +
        "         is my opinion!\n",
        true, // expecting parsing to be successful
        true, // expecting cue to be valid
        2790000ULL, // Mapping PTS value
        6859440ULL)); // expected PTS time of the first subtitle

    testSubtitleParsingExpectations(expectations);
}

TEST_F(SubtitleTest, parseAndGenSegsForIsoSubs) {
    porting::vector<char> data;
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/subtitles/init.mp4", data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<char> > initSeg(new (porting::vector<char>)(data));
    data.clear();

    // has default size in tfhd box, no size in trun, single entry in trun
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/subtitles/1.m4s", data)) << "Failed to load  file";

    //prepare data as a circularBufferEntry
    ABR_CIRCULAR_BUFFER_ENTRY cbe;
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = &data[0];
    cbe.buff_length = data.size();

    //prepare as a chunk
    SoftwarePCR pcr;
    IsoBmffSubtitleSegmentSplitter splitter(pcr);
    porting::shared_ptr<SegmentParserBase> segParser(new IsoBmffSegmentParser(initSeg, splitter));
    ABR_CHUNK_INFO info;
    bool b = true;
    segParser->parse(cbe, info, b, b); 
    porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
    porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, ByteRangeUri(), "", 0, "", 0, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_SUBTITLE));
    porting::shared_ptr<Chunk> chunk(new Chunk(dls, Chunk::SEGMENT_SUBTITLE, Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000));

    chunk->split();
    porting::shared_ptr<GroupedSegmentListBase> segmentList = chunk->releaseSegmentsList<deliverer::unpaced::AudioSegment::LIST>(chunk, chunk);
    deliverer::unpaced::AudioSegment::LIST &typedSegmentList = *static_cast<deliverer::unpaced::AudioSegment::LIST*>(segmentList.get());
    ASSERT_TRUE(!typedSegmentList.empty());
}

}   // namespace abr

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

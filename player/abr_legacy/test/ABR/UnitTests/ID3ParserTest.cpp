
#include "ID3ParserTest.h"

#include "ID3TagParser.h"
#include "ID3TagParserDetail.h"

namespace abr {

    ID3ParserTest::ID3ParserTest() {}
    
    // helper to make a circular buffer from a vector
ABR_CIRCULAR_BUFFER_ENTRY makeCircularBuffer(porting::vector<char> &buffer, size_t split = 0) {
    ABR_CIRCULAR_BUFFER_ENTRY entry;
    memset(&entry, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    if(!buffer.empty()) {
        entry.p_buff = &buffer[0];
        if(split > 0 && split < buffer.size()) {
            entry.buff_length = split;
            entry.p_buff_aux = &buffer[split];
            entry.buff_aux_length = buffer.size() - split;
        } else {
            entry.buff_length = buffer.size();
        }
    }
    return entry;
}

// Helper to fill in an ID3 header
void ID3ParserTest::createID3Header(porting::uint8_t version, porting::uint32_t size, bool unsynchronised, bool extendedHeader, bool footer) {
    m_buffer.resize(10);
    memset(&m_buffer[0], 0, m_buffer.size());
    // ID3
    m_buffer[0] = 'I';
    m_buffer[1] = 'D';
    m_buffer[2] = '3';
    // version
    m_buffer[3] = version;
    m_buffer[4] = 0;
    // flags
    m_buffer[5] = (unsynchronised ? 0x80: 0) | (extendedHeader ? 0x40 : 0) | (footer ? 0x10 : 0);
    // size
    m_buffer[6] = ((size >> 21) & 0x7F);
    m_buffer[7] = ((size >> 14) & 0x7F);
    m_buffer[8] = ((size >> 7) & 0x7F);
    m_buffer[9] = (size & 0x7F);
}

// Helper to fill in an ID3 frame
void ID3ParserTest::createID3Frame(const char id[4], porting::uint32_t size, bool unsynchronised) {
    m_buffer.resize(10 + size);
    memset(&m_buffer[0], 0, m_buffer.size());
    // frame id
    m_buffer[0] = id[0];
    m_buffer[1] = id[1];
    m_buffer[2] = id[2];
    m_buffer[3] = id[3];
    // size
    m_buffer[4] = ((size >> 21) & 0x7F);
    m_buffer[5] = ((size >> 14) & 0x7F);
    m_buffer[6] = ((size >> 7) & 0x7F);
    m_buffer[7] = (size & 0x7F);
    // flags
    m_buffer[8] = 0;
    m_buffer[9] = (unsynchronised ? 0x02 : 0);
}
    
// Test that the parser is happy with being provided a 0 byte buffer
TEST_F(ID3ParserTest, testEmpty) {
    
    id3::ID3v2Parser parser;

    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    EXPECT_FALSE(parser.parse(entry));
}

// Successfuly parse a frame where size is 0
TEST_F(ID3ParserTest, testHeaderZeroSize) {
    
    createID3Header(4, 0);

    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Header header;
    EXPECT_TRUE(header.parse(buffer));
    EXPECT_TRUE(header.isValid()); // maybe this should be false, should have one frame in the ID3 tag
    EXPECT_EQ(0U, header.getLength());
}

// Successfuly parse a frame and get size
TEST_F(ID3ParserTest, testHeaderSmallSize) {
    const porting::uint32_t size = 20;
    createID3Header(4, size);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Header header;
    EXPECT_TRUE(header.parse(buffer));
    EXPECT_TRUE(header.isValid());
    EXPECT_EQ(size, header.getLength());
    EXPECT_EQ(size + 10, header.getTotalLength());
    EXPECT_FALSE(header.hasUnsynchronisation());
    EXPECT_FALSE(header.hasFooter());
}

// Successfuly parse a frame where size crosses syncsafe boundaries
TEST_F(ID3ParserTest, testHeaderLargeSize) {
    const porting::uint32_t size = 87562;
    createID3Header(4, size);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Header header;
    EXPECT_TRUE(header.parse(buffer));
    EXPECT_TRUE(header.isValid());
    EXPECT_EQ(size, header.getLength());
    EXPECT_EQ(size + 10, header.getTotalLength());
    EXPECT_FALSE(header.hasUnsynchronisation());
    EXPECT_FALSE(header.hasFooter());
}

// Successfuly parse a frame with unsynchronisation flag set
TEST_F(ID3ParserTest, testHeaderUnsynchronisedFlag) {
    const porting::uint32_t size = 20;
    createID3Header(4, size, true);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Header header;
    EXPECT_TRUE(header.parse(buffer));
    EXPECT_TRUE(header.isValid());
    EXPECT_EQ(size, header.getLength());
    EXPECT_EQ(size + 10, header.getTotalLength());
    EXPECT_TRUE(header.hasUnsynchronisation());
    EXPECT_FALSE(header.hasFooter());
}

// Successfuly parse a tag header with a footer
TEST_F(ID3ParserTest, testHeaderFooterFlag) {
    const porting::uint32_t size = 20;
    createID3Header(4, size, false, false, true);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Header header;
    EXPECT_TRUE(header.parse(buffer));
    EXPECT_TRUE(header.isValid());
    EXPECT_EQ(size, header.getLength());
    EXPECT_EQ(size + 20, header.getTotalLength()); // extra length because of footer
    EXPECT_FALSE(header.hasUnsynchronisation());
    EXPECT_TRUE(header.hasFooter());
}

const char frameStr[] = "APIC";
porting::uint32_t frameId = 0x41504943; // APIC

// Successfuly parse a frame
TEST_F(ID3ParserTest, testFrameSmallSize) {
    const porting::uint32_t size = 20;

    createID3Frame(frameStr, size);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_FALSE(frame.hasUnsynchronisation());
    EXPECT_EQ(frameId, frame.getFrameID());
}

// Successfuly parse a frame where size crosses syncsafe boundaries
TEST_F(ID3ParserTest, testFrameLargeSize) {
    const porting::uint32_t size = 87562;

    createID3Frame(frameStr, size);
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_FALSE(frame.hasUnsynchronisation());
    EXPECT_EQ(frameId, frame.getFrameID());
}

// Successfuly parse a frame and extract data
TEST_F(ID3ParserTest, testFrameGetData) {
    const porting::uint32_t size = 20;

    createID3Frame(frameStr, size);

    for(size_t i = 0; i < size; ++i) {
        m_buffer[10 + i] = 1 + i;
    }
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_FALSE(frame.hasUnsynchronisation());
    EXPECT_EQ(frameId, frame.getFrameID());

    porting::vector<char> data = frame.getFrameData(buffer);
    for(size_t i = 0; i < data.size(); ++i) {
        EXPECT_EQ(static_cast<char>(1 + i), data[i]);
    }
}

// Successfuly parse a frame and extract data that has been unsynchronised
TEST_F(ID3ParserTest, testFrameGetDataUnsynchronised) {
    const porting::uint32_t size = 20;

    createID3Frame(frameStr, size, true);

    m_buffer[10] = (char)0xFF;
    m_buffer[11] = 0x00; // should be removed, avoiding 0xFF 0xF4 sequence
    m_buffer[12] = (char)0xF4;
    m_buffer[13] = (char)0xFF;
    m_buffer[14] = 0x00; // should be removed, avoiding 0xFF 0x00 sequence
    m_buffer[15] = 0x00;
    m_buffer[16] =(char) 0xFF;
    m_buffer[17] = 0x01; // should not be removed
    m_buffer[18] = 0x01;
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_TRUE(frame.hasUnsynchronisation());
    EXPECT_EQ(frameId, frame.getFrameID());

    porting::vector<char> data = frame.getFrameData(buffer);
    EXPECT_EQ(0xFF, static_cast<unsigned char>(data[0]));
    EXPECT_EQ(0xF4, static_cast<unsigned char>(data[1]));
    EXPECT_EQ(0xFF, static_cast<unsigned char>(data[2]));
    EXPECT_EQ(0x00, static_cast<unsigned char>(data[3]));
    EXPECT_EQ(0xFF, static_cast<unsigned char>(data[4]));
    EXPECT_EQ(0x01, static_cast<unsigned char>(data[5]));
    EXPECT_EQ(0x01, static_cast<unsigned char>(data[6]));
}

const char privStr[] = "PRIV";
porting::uint32_t privId = 0x50524956; // PRIV

// Successfuly parse a PRIV frame
TEST_F(ID3ParserTest, testPrivParsing) {
    const porting::uint32_t size = 53;

    createID3Frame(privStr, size, true);

    strcpy(&m_buffer[10], "com.apple.streaming.transportStreamTimestamp");
    m_buffer[55] = 0x00;
    m_buffer[56] = 0x00;
    m_buffer[57] = 0x00;
    m_buffer[58] = 0x00; // Start of PTS is last bit here
    m_buffer[59] = 0x00;
    m_buffer[60] = 0x00;
    m_buffer[61] = 0x00;
    m_buffer[62] = 0x01;
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_TRUE(frame.hasUnsynchronisation());
    EXPECT_EQ(privId, frame.getFrameID());

    id3::detail::ID3v2PRIV privFrame;
    EXPECT_TRUE(privFrame.parse(frame, buffer));
    EXPECT_STREQ("com.apple.streaming.transportStreamTimestamp", privFrame.getOwner().c_str());
    EXPECT_EQ(8U, privFrame.getData().size());
    EXPECT_EQ(1, privFrame.getData()[7]);
}


// Successfuly extract PTS value from PRIV frame
TEST_F(ID3ParserTest, testPtsExtraction) {
    const porting::uint32_t size = 53;

    createID3Frame(privStr, size, true);

    strcpy(&m_buffer[10], "com.apple.streaming.transportStreamTimestamp");
    m_buffer[55] = 0x00;
    m_buffer[56] = 0x00;
    m_buffer[57] = 0x00;
    m_buffer[58] = 0x00; // Start of PTS is last bit here
    m_buffer[59] = 0x00;
    m_buffer[60] = 0x00;
    m_buffer[61] = 0x00;
    m_buffer[62] = 0x01; // PTS value 1
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_TRUE(frame.hasUnsynchronisation());
    EXPECT_EQ(privId, frame.getFrameID());

    id3::detail::ID3v2PRIV privFrame;
    EXPECT_TRUE(privFrame.parse(frame, buffer));
    EXPECT_STREQ("com.apple.streaming.transportStreamTimestamp", privFrame.getOwner().c_str());
    EXPECT_EQ(8U, privFrame.getData().size());
    id3::detail::ID3_TransportStreamTimestamp timestampParser;
    EXPECT_TRUE(timestampParser.parse(privFrame.getOwner(), privFrame.getData()));
    EXPECT_TRUE(timestampParser.getPTS().isValid());
    EXPECT_EQ(1U, timestampParser.getPTS().getBase());
}

// Successfuly extract PTS value from PRIV frame that uses unsynchronisation
TEST_F(ID3ParserTest, testPtsExtractionWithUnsynchronisation) {
    const porting::uint32_t size = 54;

    createID3Frame(privStr, size, true);

    strcpy(&m_buffer[10], "com.apple.streaming.transportStreamTimestamp");
    m_buffer[55] = 0x00;
    m_buffer[56] = 0x00;
    m_buffer[57] = 0x00;
    m_buffer[58] = 0x00; // Start of PTS is last bit here
    m_buffer[59] = 0x01;
    m_buffer[60] = (char)0xFF;
    m_buffer[61] = 0x00;
    m_buffer[62] = (char)0xF4;
    m_buffer[63] = 0x01; // PTS value 33551361 (0x1FFF401)
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);
    ContiguousBuffer buffer(entry);

    id3::detail::ID3v2Frame frame;
    EXPECT_TRUE(frame.parse(buffer));
    EXPECT_TRUE(frame.isValid());
    EXPECT_EQ(size, frame.getLength());
    EXPECT_EQ(size + 10, frame.getTotalLength());
    EXPECT_TRUE(frame.hasUnsynchronisation());
    EXPECT_EQ(privId, frame.getFrameID());

    id3::detail::ID3v2PRIV privFrame;
    EXPECT_TRUE(privFrame.parse(frame, buffer));
    EXPECT_STREQ("com.apple.streaming.transportStreamTimestamp", privFrame.getOwner().c_str());
    EXPECT_EQ(8U, privFrame.getData().size());
    id3::detail::ID3_TransportStreamTimestamp timestampParser;
    EXPECT_TRUE(timestampParser.parse(privFrame.getOwner(), privFrame.getData()));
    EXPECT_TRUE(timestampParser.getPTS().isValid());
    EXPECT_EQ(33551361U, timestampParser.getPTS().getBase());
}

// Successfuly extract PTS value from buffer set up for ID3 tag
TEST_F(ID3ParserTest, testFullParseOfPtsExtractionWithUnsynchronisation) {
    const porting::uint32_t size = 54;

    createID3Frame(privStr, size, true);

    strcpy(&m_buffer[10], "com.apple.streaming.transportStreamTimestamp");
    m_buffer[55] = 0x00;
    m_buffer[56] = 0x00;
    m_buffer[57] = 0x00;
    m_buffer[58] = 0x00; // Start of PTS is last bit here
    m_buffer[59] = 0x01;
    m_buffer[60] = (char)0xFF;
    m_buffer[61] = 0x00;
    m_buffer[62] = (char)0xF4;
    m_buffer[63] = 0x01; // PTS value 33551361 (0x1FFF401)

    porting::vector<char> frameData = m_buffer;

    createID3Header(4, frameData.size(), true);
    m_buffer.insert(m_buffer.end(), frameData.begin(), frameData.end());
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);

    id3::ID3v2Parser parser;
    EXPECT_TRUE(parser.parse(entry));
    EXPECT_EQ(m_buffer.size(), parser.getOffset());

    EXPECT_TRUE(parser.getPTS().isValid());
    EXPECT_EQ(33551361U, parser.getPTS().getBase());
}

/* hls_samples\basic\gear0\fileSequence0.aac (04/04/2013 17:17:26)
   StartOffset: 00000000, EndOffset: 000000B5, Length: 000000B6 */

unsigned char rawData[182] = {
	0x49, 0x44, 0x33, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x50, 0x52,
	0x49, 0x56, 0x00, 0x00, 0x00, 0x35, 0x00, 0x00, 0x63, 0x6F, 0x6D, 0x2E,
	0x61, 0x70, 0x70, 0x6C, 0x65, 0x2E, 0x73, 0x74, 0x72, 0x65, 0x61, 0x6D,
	0x69, 0x6E, 0x67, 0x2E, 0x74, 0x72, 0x61, 0x6E, 0x73, 0x70, 0x6F, 0x72,
	0x74, 0x53, 0x74, 0x72, 0x65, 0x61, 0x6D, 0x54, 0x69, 0x6D, 0x65, 0x73,
	0x74, 0x61, 0x6D, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0D, 0xBB,
	0xA0, 0xFF, 0xF1, 0x5C, 0x80, 0x0D, 0xBF, 0xFC, 0x21, 0x20, 0x03, 0x40,
	0x68, 0x1B, 0xD4, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x38
};

// Successfuly extract PTS value from raw data taken from example AAC file
TEST_F(ID3ParserTest, testFullParseRealAACHeader) {
    
    m_buffer.insert(m_buffer.end(), reinterpret_cast<char*>(rawData), reinterpret_cast<char*>(rawData + sizeof(rawData)));
    
    ABR_CIRCULAR_BUFFER_ENTRY entry = makeCircularBuffer(m_buffer);

    id3::ID3v2Parser parser;
    EXPECT_TRUE(parser.parse(entry));
    EXPECT_EQ(73U, parser.getOffset());

    EXPECT_TRUE(parser.getPTS().isValid());
    EXPECT_EQ(iso13818_1::PCR(270000000), parser.getPTS());
}
}

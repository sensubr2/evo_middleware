#include "PortableObjects.h"
#include "TSSegmentParserTest.h"
#include "Segmenter.h"

namespace abr {
    static const porting::uint8_t pat[] = {
        0x47, 
        0x40, // PUSI + PID(HI)
        0x00, // PAT PID(LO)
        0x10, // Only Payload
        0x00, // Pointer Field
        0x00, // Table ID
        0xB0, // section syntax stuff
        0x0D, // section length
        0x0, 0x0, //ts_id
        0xc3, //flags/version
        0x0, //section number
        0x0, //last section
        0x0, 0x1, //program_id
        0xe0, 0x60, //program_pid
        0xff, 0xff, 0xff, 0xff //bad crc
    };
    static const porting::uint8_t mptsPat[] = {
        0x47, 
        0x40, // PUSI + PID(HI)
        0x00, // PAT PID(LO)
        0x10, // Only Payload
        0x00, // Pointer Field
        0x00, // Table ID
        0xB0, // section syntax stuff
        0x11, // section length
        0x0, 0x0, //ts_id
        0xc3, //flags/version
        0x0, //section number
        0x0, //last section
        0x0, 0x1, //program_id
        0xe0, 0x60, //program_pid
        0x0, 0x2, //2nd program id
        0xe0, 0x61, //and its pid
        0xff, 0xff, 0xff, 0xff //bad crc
    };
    //PMT good enough to check the usage within the ABR client (video on 0x810, audio on 0x811)
    static const porting::uint8_t pmt[] = {
        0x47, 
        0x40, // PUSI + PID(HI)
        0x60, // PMT PID(LO)
        0x10, // Only Payload
        0x00, // Pointer Field
        0x02, // Table ID
        0xB0, // section syntax stuff
        0x17, // section length
        0x0, 0x0, //program_id
        0xc3, //flags/version
        0x0, //section number
        0x0, //last section
        0xe1, 0xFF, //PCR PID
        0xf0, //flags
        0x00, //program_descriptor_loop length
        0x1b, //H264
        0xE8, 0x10, //pid
        0xf0, 0x00, //flag + descriptor loop length
        0x0F, //AAC
        0xE8, 0x11, //pid
        0xF0, 0x00, //flag + loop length
        0xff, 0xff, 0xff, 0xff //bad crc
    };
    //a lovely fake even ecm (don't care about the payload of the section).
    static const porting::uint8_t evenEcm[] = {
        0x47, 
        0x41, // PUSI + PID(HI)
        0xF4, // PAT PID(LO)
        0x10, // Only Payload
        0x00, // Pointer Field
        0x80, // Table ID
        0x70, // section syntax stuff
        0x00, // section length
    };

    static abr::deliverer::paced::Segmenter dummy(iso13818_1::PCR().fromMilliseconds(0));
    
    TSSegmentParserTest::TSSegmentParserTest() :
        m_parser(m_persistContainer, dummy) {
        ::memset(&m_info, 0, sizeof(m_info));
        ::memset(&m_entry, 0, sizeof(m_entry));
    }

    TSSegmentParserTest::~TSSegmentParserTest() {
    }

    void TSSegmentParserTest::generatePat(porting::uint8_t *patPacket, const bool mpts) {
        porting::fill(patPacket, patPacket + iso13818_1::TS_PACKET_SIZE, iso13818_1::STUFFING_BYTE);
        if(mpts) {
            porting::copy(mptsPat, mptsPat + sizeof(mptsPat), patPacket);
        } else {
            porting::copy(pat, pat + sizeof(pat), patPacket);
        }
    }

    void TSSegmentParserTest::generatePmt(porting::uint8_t *pmtPacket) {
        porting::fill(pmtPacket, pmtPacket + iso13818_1::TS_PACKET_SIZE, iso13818_1::STUFFING_BYTE);
        porting::copy(pmt, pmt + sizeof(pmt), pmtPacket);
    }

    void TSSegmentParserTest::generateEcm(porting::uint8_t *ecmPacket, const bool odd) {
        porting::fill(ecmPacket, ecmPacket + iso13818_1::TS_PACKET_SIZE, iso13818_1::STUFFING_BYTE);
        porting::copy(evenEcm, evenEcm + sizeof(evenEcm), ecmPacket);
        if(odd) {
            ecmPacket[5] = 0x81;
        }
    }

    TEST_F(TSSegmentParserTest, checkPatPmtTogether) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];
        generatePat(data);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
        EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
        EXPECT_EQ(data, m_info._pat);
        EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
        EXPECT_EQ(0, m_parser.getEcmTableId());
        //check that this is reflected in the stream collection
        porting::vector<ABR_STREAM_DETAIL> details(m_parser.getPersistData().streamCollection);
        EXPECT_TRUE(m_parser.getPersistData().availabilityHasChanged());
        EXPECT_FALSE(m_parser.getPersistData().selectionHasChanged());
        EXPECT_EQ(2U, details.size());
        //enable both streams, check their pids are returned
        details.front()._isSelected = USE_STREAM;
        details.back()._isSelected = USE_STREAM;
        m_parser.getPersistData().setDetails(details);
        EXPECT_FALSE(m_parser.getPersistData().availabilityHasChanged());
        EXPECT_TRUE(m_parser.getPersistData().selectionHasChanged());
        unsigned short videoPid = 0;
        unsigned short audioPid = 0;
        m_parser.getPids(videoPid, audioPid);
        EXPECT_FALSE(m_parser.getPersistData().availabilityHasChanged());
        EXPECT_FALSE(m_parser.getPersistData().selectionHasChanged());
        EXPECT_EQ(0x810, videoPid);
        EXPECT_EQ(0x811, audioPid);
    }
    TEST_F(TSSegmentParserTest, checkPatPmtPersistTogether) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];
        generatePat(data);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        { // First packet
            m_parser.parse(m_entry, m_info, isValid);
            EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
            EXPECT_EQ(data, m_info._pat);
            EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, m_parser.getEcmTableId());
            //check that this is reflected in the stream collection
            porting::vector<ABR_STREAM_DETAIL> details(m_parser.getPersistData().streamCollection);
            EXPECT_TRUE(m_parser.getPersistData().availabilityHasChanged());
            EXPECT_FALSE(m_parser.getPersistData().selectionHasChanged());
            EXPECT_EQ(2U, details.size());
            //enable both streams, check their pids are returned
            details.front()._isSelected = USE_STREAM;
            details.back()._isSelected = USE_STREAM;
            m_parser.getPersistData().setDetails(details);
            EXPECT_FALSE(m_parser.getPersistData().availabilityHasChanged());
            EXPECT_TRUE(m_parser.getPersistData().selectionHasChanged());
            unsigned short videoPid = 0;
            unsigned short audioPid = 0;
            m_parser.getPids(videoPid, audioPid);
            EXPECT_FALSE(m_parser.getPersistData().availabilityHasChanged());
            EXPECT_FALSE(m_parser.getPersistData().selectionHasChanged());
            EXPECT_EQ(0x810, videoPid);
            EXPECT_EQ(0x811, audioPid);
        }
        { // Second packet (will have same PAT and PMT)
            /* Go back to the well and re-run the same parse - we want to assure
             * that we can detect persistence in the PMT and PAT checksums and
             * return the appropriate PID's
             */
            ::memset(&m_info, 0, sizeof(m_info));
            TSSegmentParser TSParser2(m_persistContainer, dummy);
            TSParser2.parse(m_entry, m_info, isValid);
            EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
            EXPECT_EQ(data, m_info._pat);
            EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, m_parser.getEcmTableId());
            //the availability should not have changed, nor the PIDs
            EXPECT_FALSE(m_parser.getPersistData().availabilityHasChanged());
            unsigned short videoPid = 0;
            unsigned short audioPid = 0;
            m_parser.getPids(videoPid, audioPid);
            EXPECT_EQ(0x810, videoPid);
            EXPECT_EQ(0x811, audioPid);
        }
    }
    TEST_F(TSSegmentParserTest, checkPatPmtSplit) {
        porting::uint8_t patData[iso13818_1::TS_PACKET_SIZE];
        porting::uint8_t pmtData[iso13818_1::TS_PACKET_SIZE];
        generatePat(patData);
        generatePmt(pmtData);
        m_entry.p_buff = reinterpret_cast<char *>(patData);
        m_entry.buff_length = iso13818_1::TS_PACKET_SIZE;
        m_entry.p_buff_aux = reinterpret_cast<char *>(pmtData);
        m_entry.buff_aux_length = iso13818_1::TS_PACKET_SIZE;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
        EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
        EXPECT_EQ(patData, m_info._pat);
        EXPECT_EQ(pmtData, m_info._pmt);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
    }
    TEST_F(TSSegmentParserTest, checkNoPatPid) {
        porting::uint8_t pmtData[iso13818_1::TS_PACKET_SIZE];
        generatePmt(pmtData);
        m_entry.p_buff = reinterpret_cast<char *>(pmtData);
        m_entry.buff_length = iso13818_1::TS_PACKET_SIZE;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "PAT is missing so this should be false";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
        //check that this is reflected in the stream collection
        EXPECT_TRUE(m_parser.getPersistData().streamCollection.empty());
        unsigned short videoPid = 0;
        unsigned short audioPid = 0;
        m_parser.getPids(videoPid, audioPid);
        EXPECT_EQ(0U, videoPid);
        EXPECT_EQ(0U, audioPid);
    }
    TEST_F(TSSegmentParserTest, checkNoPmtPid) {
        porting::uint8_t patData[iso13818_1::TS_PACKET_SIZE];
        generatePat(patData);
        m_entry.p_buff = reinterpret_cast<char *>(patData);
        m_entry.buff_length = iso13818_1::TS_PACKET_SIZE;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "PMT is missing so this should be false";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }
    TEST_F(TSSegmentParserTest, checkInvalidPatSection) {
        porting::uint8_t patData[iso13818_1::TS_PACKET_SIZE];
        generatePat(patData);
        //murder the table ID of the PAT
        patData[5] = 0x6b;
        m_entry.p_buff = reinterpret_cast<char *>(patData);
        m_entry.buff_length = iso13818_1::TS_PACKET_SIZE;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "PAT is missing so this should be false";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }
    TEST_F(TSSegmentParserTest, checkInvalidPmtSection) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];
        generatePat(data);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        //murder the table ID of the PMT
        data[iso13818_1::TS_PACKET_SIZE + 5] = 0x6b;
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "PMT is missing so this should be false";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }
    TEST_F(TSSegmentParserTest, checkMptsFails) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];
        generatePat(data, true);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "didn't know which PMT to use";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }

    TEST_P(TSSegmentParserTestEcmSanity, checkThatEcmsAreOk) {
        const size_t length = iso13818_1::TS_PACKET_SIZE * 3;
        porting::uint8_t data[length];
        generatePat(data);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        generateEcm(data + 2 * iso13818_1::TS_PACKET_SIZE, GetParam());
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = length;
        bool isValid = true;
        m_parser.parse(m_entry, m_info, isValid);
        EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
        EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
        EXPECT_EQ(data, m_info._pat);
        EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
        EXPECT_EQ(GetParam() ? 0x81 : 0x80, m_parser.getEcmTableId());
        EXPECT_EQ(1U, m_info._ecmCount);
        ASSERT_NE((unsigned long *)NULL, m_info._ecmLengths);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._ecmLengths[0]);
        ASSERT_NE((unsigned char **)NULL, m_info._ecms);
        EXPECT_EQ(data + 2 * iso13818_1::TS_PACKET_SIZE, m_info._ecms[0]);
        delete m_info._ecms;
        delete m_info._ecmLengths;
    }

    INSTANTIATE_TEST_CASE_P(oddEvenCheck, TSSegmentParserTestEcmSanity, ::testing::Bool());

}

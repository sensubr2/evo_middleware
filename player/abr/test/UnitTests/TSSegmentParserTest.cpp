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

    // 2 packet PMT, part 1 - not supported
    static const porting::uint8_t twoPacket_pmt1[188] = {
        0x47, 0x40, 0x60, 0x19, 0x00, 0x02, 0xB1, 0x12, 0x1B, 0x1C, 0xC5, 0x00,
        0x00, 0xF5, 0x7C, 0xF0, 0x06, 0x0C, 0x04, 0x80, 0xB4, 0x81, 0x68, 0x24,
        0xF5, 0x7C, 0xF0, 0x40, 0x52, 0x01, 0x0B, 0x0F, 0x04, 0x4F, 0x54, 0x56,
        0x00, 0xFE, 0x04, 0x48, 0x44, 0x56, 0x00, 0x98, 0x0E, 0x04, 0x38, 0x07,
        0x80, 0x00, 0x00, 0x61, 0xA8, 0x01, 0x01, 0x00, 0x3D, 0x09, 0x00, 0x38,
        0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x90, 0x00, 0x00, 0x0E, 0x03, 0xC0, 0x28, 0x55, 0x97, 0x00, 0xE9,
        0x07, 0x10, 0x83, 0x06, 0x41, 0x85, 0x06, 0x41, 0x11, 0xF5, 0x7D, 0xF0,
        0x39, 0x52, 0x01, 0x08, 0x0A, 0x04, 0x65, 0x6E, 0x67, 0x00, 0x0F, 0x04,
        0x4F, 0x54, 0x56, 0x00, 0xFE, 0x04, 0x41, 0x43, 0x33, 0x00, 0x99, 0x0E,
        0x05, 0x00, 0x01, 0x77, 0x00, 0x00, 0x00, 0xBB, 0x80, 0x65, 0x6E, 0x67,
        0x00, 0x02, 0x7C, 0x02, 0x51, 0x00, 0x0E, 0x03, 0xC0, 0x01, 0x1A, 0x97,
        0x00, 0xE9, 0x07, 0x10, 0x83, 0x06, 0x40, 0x85, 0x06, 0x40, 0x11, 0xF5,
        0x7E, 0xF0, 0x39, 0x52, 0x01, 0x07, 0x0A, 0x04, 0x4E, 0x41, 0x52, 0x00,
        0x0F, 0x04, 0x4F, 0x54, 0x56, 0x00, 0xFE, 0x04, 0x41, 0x55, 0x44, 0x32,
        0x99, 0x0E, 0x05, 0x00, 0x01, 0x77, 0x00, 0x00
    };
    // 2 packet PMT, part 2 - not supported
    static const porting::uint8_t twoPacket_pmt2[188] = {
            0x47, 0x00, 0x60, 0x1A, 0x00, 0xBB, 0x80, 0x4E, 0x41, 0x52, 0x00, 0x02,
            0x7C, 0x02, 0x51, 0x00, 0x0E, 0x03, 0xC0, 0x01, 0x1A, 0x97, 0x00, 0xE9,
            0x07, 0x10, 0x83, 0x06, 0x40, 0x85, 0x06, 0x40, 0x06, 0xF5, 0x7F, 0xF0,
            0x1B, 0x52, 0x01, 0x04, 0x56, 0x0A, 0x65, 0x6E, 0x67, 0x10, 0x88, 0x65,
            0x6E, 0x67, 0x08, 0x88, 0x0F, 0x04, 0x4F, 0x54, 0x56, 0x00, 0xFE, 0x04,
            0x53, 0x55, 0x42, 0x00, 0x06, 0xF5, 0x80, 0xF0, 0x19, 0x52, 0x01, 0x05,
            0x59, 0x08, 0x65, 0x6E, 0x67, 0x10, 0x00, 0x01, 0x00, 0x01, 0x0F, 0x04,
            0x4F, 0x54, 0x56, 0x00, 0xFE, 0x04, 0x53, 0x55, 0x42, 0x31, 0x98, 0x29,
            0xF5, 0xD0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
    };

    // PMT with AF stuffing - PMT length = packet length
    static const porting::uint8_t pmt_afStuffed[188] = {
        0x47, 0x40, 0x60, 0x30, 0x8C, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0x00, 0x02, 0xB0, 0x27, 0x41, 0x57, 0xC1, 0x00, 0x00, 0xE0, 0x21,
        0xF0, 0x00, 0x0F, 0xE0, 0x22, 0xF0, 0x0B, 0x0A, 0x04, 0x65, 0x6E, 0x67,
        0x00, 0x0E, 0x03, 0xC0, 0x01, 0x40, 0x1B, 0xE0, 0x21, 0xF0, 0x05, 0x0E,
        0x03, 0xC0, 0x18, 0xD3, 0xD8, 0x4E, 0x40, 0x46
    };


    static abr::deliverer::demux::ChunkTsDemux m_demux(iso13818_1::PCR().fromMilliseconds(0));
    
    TSSegmentParserTest::TSSegmentParserTest() :
        m_parser(m_persistContainer, m_demux) {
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
        m_entry.p_buff = reinterpret_cast<char*>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        bool isFirstSegment = false;

        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
        EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
        EXPECT_EQ(data, m_info._pat);
        EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
        EXPECT_EQ(0, m_parser.getEcmTableId());
        //check that this is reflected in the stream collection
        porting::vector<ABR_STREAM_DETAIL> details(m_parser.getPersistData().streamCollection);
        EXPECT_TRUE(m_parser.availabilityHasChanged());
        EXPECT_EQ(2U, details.size());
        //enable both streams, check their pids are returned
        details.front()._isSelected = USE_STREAM;
        details.back()._isSelected = USE_STREAM;
        m_parser.setDetails(details);
        EXPECT_FALSE(m_parser.availabilityHasChanged());

        unsigned short videoPid = m_demux.getVideoPid();
        unsigned short audioPid = m_demux.getAudioPid();
        EXPECT_FALSE(m_parser.availabilityHasChanged());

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
        bool isFirstSegment = false;
        { // First packet
            m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
            EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
            EXPECT_EQ(data, m_info._pat);
            EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, m_parser.getEcmTableId());
            //check that this is reflected in the stream collection
            porting::vector<ABR_STREAM_DETAIL> details(m_parser.getPersistData().streamCollection);
            EXPECT_TRUE(m_parser.availabilityHasChanged());

            EXPECT_EQ(2U, details.size());
            //enable both streams, check their pids are returned
            details.front()._isSelected = USE_STREAM;
            details.back()._isSelected = USE_STREAM;
            m_parser.setDetails(details);
            EXPECT_FALSE(m_parser.availabilityHasChanged());

            unsigned short videoPid = m_demux.getVideoPid();
            unsigned short audioPid = m_demux.getAudioPid();
            EXPECT_FALSE(m_parser.availabilityHasChanged());

            EXPECT_EQ(0x810, videoPid);
            EXPECT_EQ(0x811, audioPid);
        }
        { // Second packet (will have same PAT and PMT)
            /* Go back to the well and re-run the same parse - we want to assure
             * that we can detect persistence in the PMT and PAT checksums and
             * return the appropriate PID's
             */
            ::memset(&m_info, 0, sizeof(m_info));
            TSSegmentParser TSParser2(m_persistContainer, m_demux);
            TSParser2.parse(m_entry, m_info, isValid, isFirstSegment);
            EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
            EXPECT_EQ(data, m_info._pat);
            EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, m_parser.getEcmTableId());
            //the availability should not have changed, nor the PIDs
            EXPECT_FALSE(m_parser.availabilityHasChanged());

            unsigned short videoPid = m_demux.getVideoPid();
            unsigned short audioPid = m_demux.getAudioPid();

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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
        //check that this is reflected in the stream collection
        EXPECT_TRUE(m_parser.getPersistData().streamCollection.empty());
    }
    TEST_F(TSSegmentParserTest, checkNoPmtPid) {
        porting::uint8_t patData[iso13818_1::TS_PACKET_SIZE];
        generatePat(patData);
        m_entry.p_buff = reinterpret_cast<char *>(patData);
        m_entry.buff_length = iso13818_1::TS_PACKET_SIZE;
        bool isValid = true;
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "didn't know which PMT to use";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }

    TEST_F(TSSegmentParserTest, checkTwoPacketPMTFails) {
        const size_t threePackets = iso13818_1::TS_PACKET_SIZE * 3;
        porting::uint8_t data[threePackets];
        generatePat(data);
        porting::copy(twoPacket_pmt1, twoPacket_pmt1 + sizeof(twoPacket_pmt1), data + iso13818_1::TS_PACKET_SIZE);
        porting::copy(twoPacket_pmt2, twoPacket_pmt2 + sizeof(twoPacket_pmt2), data + 2 * iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = threePackets;
        bool isValid = true;
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
        EXPECT_FALSE(isValid) << "length field indicates PMT is greater than one packet";
        EXPECT_EQ(NULL, m_info._pat);
        EXPECT_EQ(NULL, m_info._pmt);
        EXPECT_EQ(0U, m_info._pmtLength);
        EXPECT_EQ(0U, m_info._patLength);
    }

    TEST_F(TSSegmentParserTest, checkAFStuffingIsOk) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];
        generatePat(data);
        porting::copy(pmt_afStuffed, pmt_afStuffed + sizeof(pmt_afStuffed), data + iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = reinterpret_cast<char *>(data);
        m_entry.buff_length = twoPackets;
        bool isValid = true;
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
        EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
        EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
        EXPECT_EQ(data, m_info._pat);
        EXPECT_EQ(data + iso13818_1::TS_PACKET_SIZE, m_info._pmt);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
        EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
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
        bool isFirstSegment = false;
        m_parser.parse(m_entry, m_info, isValid, isFirstSegment);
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
    }

    TEST_F(TSSegmentParserTest, checkParsingWithInitSegment) {
        const size_t twoPackets = iso13818_1::TS_PACKET_SIZE * 2;
        porting::uint8_t data[twoPackets];;
        generatePat(data);
        generatePmt(data + iso13818_1::TS_PACKET_SIZE);
        m_entry.p_buff = NULL;
        m_entry.buff_length = 0;
        bool isValid = true;
        bool isFirstSegment = false;

        porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>(data, data + twoPackets));

        TSSegmentParser parser(m_persistContainer, m_demux, initSeg);

        { // First packet
            parser.parse(m_entry, m_info, isValid, isFirstSegment); 

            EXPECT_EQ(1, m_info._psiChangedFlag) << "PMT changed so should be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK"; 
            EXPECT_EQ(0, ::memcmp(&(*initSeg)[0], m_info._pat, m_info._patLength));
            EXPECT_EQ(0, memcmp(&(*initSeg)[0] + iso13818_1::TS_PACKET_SIZE, m_info._pmt, m_info._pmtLength));
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, parser.getEcmTableId());
            //check that this is reflected in the stream collection
            porting::vector<ABR_STREAM_DETAIL> details(parser.getPersistData().streamCollection);
            EXPECT_TRUE(parser.availabilityHasChanged());

            EXPECT_EQ(2U, details.size());
            //enable both streams, check their pids are returned
            details.front()._isSelected = USE_STREAM;
            details.back()._isSelected = USE_STREAM;
            parser.setDetails(details);
            EXPECT_FALSE(parser.availabilityHasChanged());

            unsigned short videoPid = m_demux.getVideoPid();
            unsigned short audioPid = m_demux.getAudioPid();
            EXPECT_FALSE(parser.availabilityHasChanged());

            EXPECT_EQ(0x810, videoPid);
            EXPECT_EQ(0x811, audioPid);
        }
        { // Second packet (will have same PAT and PMT)
          /* Go back to the well and re-run the same parse - we want to assure
          * that we can detect persistence in the PMT and PAT checksums and
          * return the appropriate PID's
          */
            ::memset(&m_info, 0, sizeof(m_info));
            TSSegmentParser TSParser2(m_persistContainer, m_demux, initSeg);
            TSParser2.parse(m_entry, m_info, isValid, isFirstSegment);
            EXPECT_EQ(0, m_info._psiChangedFlag) << "PMT hasn't changed so should not be notified";
            EXPECT_TRUE(isValid) << "parser should have parsed PAT and PMT OK";
            EXPECT_EQ(0, memcmp(&(*initSeg)[0], m_info._pat, m_info._patLength));
            EXPECT_EQ(0, memcmp(&(*initSeg)[0] + iso13818_1::TS_PACKET_SIZE, m_info._pmt, m_info._pmtLength));
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._pmtLength);
            EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, m_info._patLength);
            EXPECT_EQ(0, parser.getEcmTableId());
            //the availability should not have changed, nor the PIDs
            EXPECT_FALSE(parser.availabilityHasChanged());

            unsigned short videoPid = m_demux.getVideoPid();
            unsigned short audioPid = m_demux.getAudioPid();

            EXPECT_EQ(0x810, videoPid);
            EXPECT_EQ(0x811, audioPid);
        }
    }

    INSTANTIATE_TEST_CASE_P(oddEvenCheck, TSSegmentParserTestEcmSanity, ::testing::Bool());

}

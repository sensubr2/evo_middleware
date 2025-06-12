#include "TSPacketTest.h"

#include <stdlib.h>

#include "TSPacket.h"

namespace abr {
    
    // Check segmentation wrapping with only a ts packet of space and junk data
    // arrange memory layout so that bytes after ts packet are not accessible (Access Violation)
    // Tests try to process various broken packets to ensure the packet bounds are not exceeded
    TSPacketTest::TSPacketTest() : m_packet(NULL), m_allocator(iso13818_1::TS_PACKET_SIZE) {
        m_packet = m_allocator.get();
        memset(m_packet, iso13818_1::STUFFING_BYTE, iso13818_1::TS_PACKET_SIZE);
        m_packet[0] = iso13818_1::SYNC_BYTE;
    }

    TSPacketTest::~TSPacketTest() {
    }

    TEST_F(TSPacketTest, checkNormalPacket) {
        m_packet[1] = 0x00; // No PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ(m_packet + 4, pkt.getSectionData(size));
        EXPECT_EQ(184U, size);

        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }

    TEST_F(TSPacketTest, checkNormalPAT) {

        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ(m_packet + 5, pkt.getSectionData(size));
        EXPECT_EQ(183U, size);
    }
    
    TEST_F(TSPacketTest, checkPATWithTooLargePointerField) {

        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0xF0; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ((unsigned char*)NULL, pkt.getSectionData(size));
        EXPECT_EQ(0U, size);
    }
    
    TEST_F(TSPacketTest, checkPATWithAdaptationField) {
        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0x00; // AF Length
        m_packet[5] = 0x00; // Pointer Field
        m_packet[6] = 0xB0; // PAT
        m_packet[7] = 20; // PAT (length)

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 5, pkt.getPacketPayload(&size));
        EXPECT_EQ(183U, size);
        EXPECT_EQ(m_packet + 6, pkt.getSectionData(size));
        EXPECT_EQ(182U, size);
    }
    
    TEST_F(TSPacketTest, checkPATWithTooLargeAdaptationField) {
        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xC0; // AF Length
        m_packet[5] = 0x00; // Pointer Field
        m_packet[6] = 0xB0; // PAT
        m_packet[7] = 20; // PAT (length)

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ((unsigned char*)NULL, pkt.getPacketPayload(&size));
        EXPECT_EQ(0U, size);
        EXPECT_EQ((unsigned char*)NULL, pkt.getSectionData(size));
        EXPECT_EQ(0U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, checkVideoPES) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00; 
        m_packet[5] = 0x00; 
        m_packet[6] = 0x01; 
        m_packet[7] = 0xe0; // video
        m_packet[8] = 0x00; // size
        m_packet[9] = 0x00; 
        m_packet[10] = 0x81; // PTS start
        m_packet[11] = 0x80;
        m_packet[12] = 0x05;
        m_packet[13] = 0x21;
        m_packet[14] = 0x00;
        m_packet[15] = 0xcf;
        m_packet[16] = 0x83;
        m_packet[17] = 0x7f;

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ(m_packet + 5, pkt.getSectionData(size));
        EXPECT_EQ(183U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }
    
    TEST_F(TSPacketTest, checkVideoPESSingleByte) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB6; // AF Length
        m_packet[187] = 0x00; 

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 187, pkt.getPacketPayload(&size));
        EXPECT_EQ(1U, size);
        EXPECT_EQ((unsigned char*)NULL, pkt.getSectionData(size));
        EXPECT_EQ(0U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0x00U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, checkVideoPESThreeByte) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB4; // AF Length
        m_packet[185] = 0x00; // start of PES
        m_packet[186] = 0x00;
        m_packet[187] = 0x01;

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 185, pkt.getPacketPayload(&size));
        EXPECT_EQ(3U, size);
        EXPECT_EQ(m_packet + 186, pkt.getSectionData(size));
        EXPECT_EQ(2U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0x00U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, checkVideoPESStreamTypeOnly) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB3; // AF Length
        m_packet[184] = 0x00; // start of PES
        m_packet[185] = 0x00;
        m_packet[186] = 0x01;
        m_packet[187] = 0xe0;

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 184, pkt.getPacketPayload(&size));
        EXPECT_EQ(4U, size);
        EXPECT_EQ(m_packet + 185, pkt.getSectionData(size));
        EXPECT_EQ(3U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, checkVideoPESPartialHeader) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB0; // AF Length
        m_packet[181] = 0x00; 
        m_packet[182] = 0x00; 
        m_packet[183] = 0x01; 
        m_packet[184] = 0xe0; // video
        m_packet[185] = 0x00; // size
        m_packet[186] = 0x00; 
        m_packet[187] = 0x81; // PTS start

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_Both, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 181, pkt.getPacketPayload(&size));
        EXPECT_EQ(7U, size);
        EXPECT_EQ(m_packet + 182, pkt.getSectionData(size));
        EXPECT_EQ(6U, size);
        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }

    TEST_F(TSPacketTest, checkAudioPES) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // audio
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00;
        m_packet[5] = 0x00;
        m_packet[6] = 0x01;
        m_packet[7] = 0xd1; // audio
        m_packet[8] = 0x00; // size
        m_packet[9] = 0x00;
        m_packet[10] = 0x81; // PTS start
        m_packet[11] = 0x80;
        m_packet[12] = 0x05;
        m_packet[13] = 0x21;
        m_packet[14] = 0x00;
        m_packet[15] = 0xcf;
        m_packet[16] = 0x83;
        m_packet[17] = 0x7f;

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ(m_packet + 5, pkt.getSectionData(size));
        EXPECT_EQ(183U, size);

        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xc0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }

    TEST_F(TSPacketTest, checkAudioDVBAC3PES) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // audio
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00;
        m_packet[5] = 0x00;
        m_packet[6] = 0x01;
        m_packet[7] = 0xbd; // private stream 1
        m_packet[8] = 0x00; // size
        m_packet[9] = 0x00;
        m_packet[10] = 0x81; // PTS start
        m_packet[11] = 0x80;
        m_packet[12] = 0x05;
        m_packet[13] = 0x21;
        m_packet[14] = 0x00;
        m_packet[15] = 0xcf;
        m_packet[16] = 0x83;
        m_packet[17] = 0x7f;
        m_packet[18] = 0x0B; // AC-3 sync byte 1
        m_packet[19] = 0x77; // AC-3 sync byte 2

        iso13818_1::TSPacket pkt(m_packet);
        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacket::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        unsigned short size = 0;
        EXPECT_EQ(m_packet + 4, pkt.getPacketPayload(&size));
        EXPECT_EQ(184U, size);
        EXPECT_EQ(m_packet + 5, pkt.getSectionData(size));
        EXPECT_EQ(183U, size);

        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xc0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }
}

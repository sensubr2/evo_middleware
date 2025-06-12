#include "TSPacketTest.h"

#include <stdlib.h>

#include "TSPacketSC.h"
#include "TSPacket.h"

#include <fstream>

namespace abr {

    ScatterCursor makeCursor(const unsigned char* data, int len) {
        ScatterCursor sc;
        sc.addBuffer(data, len);
        return sc;
    }

    TEST_F(TSPacketTest, SCcheckNormalPacket) {
        m_packet[1] = 0x00; // No PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)

        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 4, section.getCurrentAddress());
        EXPECT_EQ(184U, section.getRemainingBytes());
        
        unsigned short size = 0;
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }

    TEST_F(TSPacketTest, SCcheckPtsDts) {
        std::ifstream ifs;
        ifs.open("TestData/LumpyContent_0.ts", std::ios::binary);
        unsigned char* buf = new unsigned char[188];
        if(ifs.is_open()){
            ifs.seekg(0, std::ios::end);
            std::filebuf *fileBuf = ifs.rdbuf();
            ifs.seekg(564, std::ios::beg);

            fileBuf->sgetn((char*)buf, iso13818_1::TS_PACKET_SIZE);
            ifs.close();
        }

        ScatterCursor sc = makeCursor(buf, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());

        unsigned short size = 0;
        unsigned char streamType = 0;
        iso13818_1::PCR pts, dts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, &dts, &pesLength));
        EXPECT_EQ(0x106A4540U, pts.getValue());
        EXPECT_EQ(0x1017DF80U, dts.getValue());
    }

    TEST_F(TSPacketTest, SCcheckNormalPAT) {

        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0x00; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)

        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 5, section.getCurrentAddress());
        EXPECT_EQ(183U, section.getRemainingBytes());
    }
    
    TEST_F(TSPacketTest, SCcheckPATWithTooLargePointerField) {

        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x10; // Only Payload
        m_packet[4] = 0xF0; // Pointer Field
        m_packet[5] = 0xB0; // PAT
        m_packet[6] = 20; // PAT (length)
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ((unsigned char*)NULL, section.getCurrentAddress());
        EXPECT_EQ(0U, section.getRemainingBytes());
    }
    
    TEST_F(TSPacketTest, SCcheckPATWithAdaptationField) {
        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0x00; // AF Length
        m_packet[5] = 0x00; // Pointer Field
        m_packet[6] = 0xB0; // PAT
        m_packet[7] = 20; // PAT (length)
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 5, payload.getCurrentAddress());
        EXPECT_EQ(183U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 6, section.getCurrentAddress());
        EXPECT_EQ(182U, section.getRemainingBytes());
    }
    
    TEST_F(TSPacketTest, SCcheckPATWithTooLargeAdaptationField) {
        m_packet[1] = 0x40; // PUSI
        m_packet[2] = 0x00; // PAT
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xC0; // AF Length
        m_packet[5] = 0x00; // Pointer Field
        m_packet[6] = 0xB0; // PAT
        m_packet[7] = 20; // PAT (length)
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ((unsigned char*)NULL, payload.getCurrentAddress());
        EXPECT_EQ(0U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ((unsigned char*)NULL, section.getCurrentAddress());
        EXPECT_EQ(0U, section.getRemainingBytes());
        
        unsigned short size = 0;
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, SCcheckVideoPES) {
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
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 5, section.getCurrentAddress());
        EXPECT_EQ(183U, section.getRemainingBytes());

        unsigned short size = 0;        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }
    
    TEST_F(TSPacketTest, SCcheckVideoPESSingleByte) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB6; // AF Length
        m_packet[187] = 0x00; 
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 187, payload.getCurrentAddress());
        EXPECT_EQ(1U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ((unsigned char*)NULL, section.getCurrentAddress());
        EXPECT_EQ(0U, section.getRemainingBytes());

        unsigned short size = 0;        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_FALSE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0x00U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, SCcheckVideoPESThreeByte) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB4; // AF Length
        m_packet[185] = 0x00; // start of PES
        m_packet[186] = 0x00;
        m_packet[187] = 0x01;
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 185, payload.getCurrentAddress());
        EXPECT_EQ(3U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 186, section.getCurrentAddress());
        EXPECT_EQ(2U, section.getRemainingBytes());

        unsigned short size = 0;        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0x00U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, SCcheckVideoPESStreamTypeOnly) {
        m_packet[1] = 0x41; // PUSI
        m_packet[2] = 0x00; // video
        m_packet[3] = 0x30; // Both
        m_packet[4] = 0xB3; // AF Length
        m_packet[184] = 0x00; // start of PES
        m_packet[185] = 0x00;
        m_packet[186] = 0x01;
        m_packet[187] = 0xe0;
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 184, payload.getCurrentAddress());
        EXPECT_EQ(4U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 185, section.getCurrentAddress());
        EXPECT_EQ(3U, section.getRemainingBytes());

        unsigned short size = 0;        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }
    
    TEST_F(TSPacketTest, SCcheckVideoPESPartialHeader) {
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
        
        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_Both, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 181, payload.getCurrentAddress());
        EXPECT_EQ(7U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 182, section.getCurrentAddress());
        EXPECT_EQ(6U, section.getRemainingBytes());

        unsigned short size = 0;        
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xe0U, streamType);
        EXPECT_EQ(iso13818_1::PCR(), pts);
        EXPECT_EQ(0U, pesLength);
    }

    TEST_F(TSPacketTest, SCcheckAudioPES) {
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

        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 5, section.getCurrentAddress());
        EXPECT_EQ(183U, section.getRemainingBytes());

        unsigned short size = 0;
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xc0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }

    TEST_F(TSPacketTest, SCcheckAudioDVBAC3PES) {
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

        ScatterCursor sc = makeCursor(m_packet, iso13818_1::TS_PACKET_SIZE);
        iso13818_1::TSPacketSC pkt(sc);

        EXPECT_TRUE(pkt.checkSyncByte());
        EXPECT_EQ(iso13818_1::TSPacketSC::AF_PayloadOnly, pkt.getAdaptationFieldControl());
        ScatterCursor payload = pkt.getPacketPayload();
        EXPECT_EQ(m_packet + 4, payload.getCurrentAddress());
        EXPECT_EQ(184U, payload.getRemainingBytes());
        ScatterCursor section = pkt.getSectionData();
        EXPECT_EQ(m_packet + 5, section.getCurrentAddress());
        EXPECT_EQ(183U, section.getRemainingBytes());

        unsigned short size = 0;
        unsigned char streamType = 0;
        iso13818_1::PCR pts;
        unsigned int pesLength = 0;
        EXPECT_TRUE(pkt.parsePesHeader(&size, &streamType, &pts, NULL, &pesLength));
        EXPECT_EQ(0xc0U, streamType);
        EXPECT_NE(iso13818_1::PCR(), pts);
        EXPECT_EQ(5U, pesLength);
    }
}

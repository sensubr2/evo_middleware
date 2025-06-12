#include "H264PictureFinderTest.h"
#include "TsMock.h"
#include <numeric>

namespace iso14996_10 { namespace test {

#define NAL_HEADER(nalType) 0, 0, 1, nalType

TEST_F(H264PictureFinderTest, doesPushPicture) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    ts.packet(32).pes(pts, iso13818_1::STREAM_TYPE_VIDEO);
    iso13818_1::TSPacket pkt(ts);
    nalFinder.handleTSPacket(pkt, pts, pts);
    std::auto_ptr<iso14996_10::PICTURE> pic;
    if(nalFinder.hasCurrentAccessUnit()) {
        nalFinder.flush();
        pic.reset(nalFinder.getLastAccessUnit());
    }
    EXPECT_TRUE(pic.get() != 0);
}

TEST_F(H264PictureFinderTest, canFindNal) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    unsigned char nal[] = { 0, NAL_HEADER(9), 4, 3, 0 };
    ts.packet(32).pes(pts, iso13818_1::STREAM_TYPE_VIDEO).payload(nal, sizeof(nal));
    iso13818_1::TSPacket pkt(ts);
    nalFinder.handleTSPacket(pkt, pts, pts);
    EXPECT_TRUE(nalFinder.hasCurrentAccessUnit());
    EXPECT_EQ(pts, nalFinder.current()->m_pts);
    EXPECT_EQ(2U, nalFinder.current()->m_nals.size());
    EXPECT_EQ(9, nalFinder.current()->m_nals.back().m_nalTypeByte);
    EXPECT_FALSE(nalFinder.current()->m_nals.back().m_data.empty());
    EXPECT_EQ(3U, nalFinder.current()->m_nals.back().m_data.back()._dataLength);
    EXPECT_EQ(4, nalFinder.current()->m_nals.back().m_data.back()._data[0]);
}

TEST_F(H264PictureFinderTest, canFindNals) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    unsigned char nal[] = { 0, NAL_HEADER(9), 4, 3, 0, NAL_HEADER(8), 7, 6, 5, 4, 3, 2, 1, 0, NAL_HEADER(5), 3, 4, 2, 1 };
    ts.packet(32).pes(pts, iso13818_1::STREAM_TYPE_VIDEO).payload(nal, sizeof(nal));
    iso13818_1::TSPacket pkt(ts);
    nalFinder.handleTSPacket(pkt, pts, pts);
    if(!nalFinder.current()->m_nals.empty()) {
        //remove the PES header
        nalFinder.current()->m_nals.pop_front();
    }
    EXPECT_TRUE(nalFinder.hasCurrentAccessUnit());
    EXPECT_EQ(pts, nalFinder.current()->m_pts);
    EXPECT_EQ(3U, nalFinder.current()->m_nals.size());
    NALS::iterator nalIter = nalFinder.current()->m_nals.begin();
    EXPECT_EQ(9, nalIter->m_nalTypeByte);
    EXPECT_FALSE(nalIter->m_data.empty());
    EXPECT_EQ(4, nalIter->m_data.back()._data[0]);
    EXPECT_EQ(2U, nalIter->m_data.back()._dataLength);
    ++nalIter;
    EXPECT_EQ(8, nalIter->m_nalTypeByte);
    EXPECT_FALSE(nalIter->m_data.empty());
    EXPECT_EQ(7, nalIter->m_data.back()._data[0]);
    EXPECT_EQ(7U, nalIter->m_data.back()._dataLength);
    ++nalIter;
    EXPECT_EQ(5, nalIter->m_nalTypeByte);
    EXPECT_FALSE(nalIter->m_data.empty());
    EXPECT_EQ(3, nalIter->m_data.back()._data[0]);
    EXPECT_EQ(4U, nalIter->m_data.back()._dataLength);
}

static std::size_t getNalSize(iso14996_10::NAL &nal) {
    return iso13818_1::accumulatePayloadLength<std::size_t>(nal.m_data);
}

TEST_F(H264PictureFinderTest, canSpanPackets) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    const iso13818_1::PCR nopts;
    static const unsigned short videoPid = 32;
    unsigned char first[] = { NAL_HEADER(9), 5, 1 };
    unsigned char second[] = { 0, 4, 3, 2, 1 };
    unsigned char third[] = { 42, NAL_HEADER(5), 0, 1, 5 };
    ts.packet(videoPid).pes(pts, iso13818_1::STREAM_TYPE_VIDEO).payload(first, sizeof(first));
    ts.packet(videoPid).payload(second, sizeof(second));
    ts.packet(videoPid).payload(third, sizeof(third));
    //process the 3 packets (only the first has a PTS as they belong to the same frame)
    for(int x=0;x<ts.size();++x) {
        const iso13818_1::TSPacket pkt(ts + (x*iso13818_1::TS_PACKET_SIZE));
        nalFinder.handleTSPacket(pkt, pts, x == 0 ? pts : nopts);
    }
    if(!nalFinder.current()->m_nals.empty()) {
        //remove the PES header
        nalFinder.current()->m_nals.pop_front();
    }
    EXPECT_TRUE(nalFinder.hasCurrentAccessUnit());
    EXPECT_EQ(2U, nalFinder.current()->m_nals.size());
    EXPECT_EQ(8U, getNalSize(nalFinder.current()->m_nals.front()));
    EXPECT_EQ(3U, getNalSize(nalFinder.current()->m_nals.back()));
}

TEST_F(H264PictureFinderTest, canStartCodeSpanPackets) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    const iso13818_1::PCR nopts;
    static const unsigned short videoPid = 32;
    unsigned char first[] = { NAL_HEADER(9), 5, 1, 0, 0 }; 
    unsigned char second[] = { 0, 1, 3, 2, 1, 0, 0 }; //first byte of start code in last packet
    unsigned char third[] = { 1, 42, NAL_HEADER(5), 0, 1, 5, 9, 0, 0, 1 }; //second byte of start code in last packet
    unsigned char fourth[] = { 8, 5, 4, 3, 2, 1, NAL_HEADER(7) }; //entire start code in last packet
    unsigned char fifth[] = { 2 };//entire NAL header in last packet
    ts.packet(videoPid).pes(pts, iso13818_1::STREAM_TYPE_VIDEO).payload(first, sizeof(first));
    ts.packet(videoPid).payload(second, sizeof(second));
    ts.packet(videoPid).payload(third, sizeof(third));
    ts.packet(videoPid).payload(fourth, sizeof(fourth));
    ts.packet(videoPid).payload(fifth, sizeof(fifth));
    //process the 3 packets (only the first has a PTS as they belong to the same frame)
    for(int x=0;x<ts.size();++x) {
        const iso13818_1::TSPacket pkt(ts + (x*iso13818_1::TS_PACKET_SIZE));
        nalFinder.handleTSPacket(pkt, pts, x == 0 ? pts : nopts);
    }

    if(!nalFinder.current()->m_nals.empty()) {
        //remove the PES header
        nalFinder.current()->m_nals.pop_front();
    }
    EXPECT_TRUE(nalFinder.hasCurrentAccessUnit());
    ASSERT_EQ(6U, nalFinder.current()->m_nals.size());
    NALS::iterator nalIter = nalFinder.current()->m_nals.begin();
    EXPECT_EQ(2U, getNalSize(*nalIter));
    EXPECT_EQ(9, nalIter->m_nalTypeByte);
    ++nalIter;
    EXPECT_EQ(2U, getNalSize(*nalIter));
    EXPECT_EQ(3, nalIter->m_nalTypeByte);
    ++nalIter;
    EXPECT_EQ(0U, getNalSize(*nalIter)); // expect to get empty nal data here, triggers warning in H264PictureFinder
    EXPECT_EQ(42, nalIter->m_nalTypeByte);
    ++nalIter;
    EXPECT_EQ(4U, getNalSize(*nalIter));
    EXPECT_EQ(5, nalIter->m_nalTypeByte);
    ++nalIter;
    EXPECT_EQ(5U, getNalSize(*nalIter));
    EXPECT_EQ(8, nalIter->m_nalTypeByte);
    ++nalIter;
    EXPECT_EQ(1U, getNalSize(*nalIter));
    EXPECT_EQ(7, nalIter->m_nalTypeByte);
}

TEST_F(H264PictureFinderTest, doesIgnoreEncryptedPayloads) {
    H264PictureFinder nalFinder;
    iso13818_1::test::TsMock ts;
    const iso13818_1::PCR pts(27000);
    unsigned char nal[] = { 0, NAL_HEADER(9), 4, 3, 0 };
    ts.packet(32).tsc(iso13818_1::TSPacket::TSC_EvenPolarity).pes(pts, iso13818_1::STREAM_TYPE_VIDEO).payload(nal, sizeof(nal));
    iso13818_1::TSPacket pkt(ts);
    nalFinder.handleTSPacket(pkt, pts, pts);
    EXPECT_FALSE(nalFinder.hasCurrentAccessUnit());
}

}}

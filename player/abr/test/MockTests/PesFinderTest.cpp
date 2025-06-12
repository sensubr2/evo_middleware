#include "PesFinderTest.h"
#include "TsMock.h"
#include "PCR.h"

namespace iso13818_1 { namespace test {


TEST_F(PesFinderTest, doesPushPes) {
    PesFinder finder;
    iso13818_1::test::TsMock ts;
    iso13818_1::PCR pts(0);
    ts.packet(32).af(pts).pes(pts, iso13818_1::STREAM_TYPE_AUDIO);
    iso13818_1::TSPacket pkt(ts);
    finder.handleTSPacket(pkt, pts, pts);
    std::auto_ptr<iso13818_1::PES> pes;
    if(finder.hasCurrentAccessUnit()) {
        finder.flush();
        pes.reset(finder.getLastAccessUnit());
    }
    EXPECT_TRUE(pes.get() != 0);
}

TEST_F(PesFinderTest, doesSpanPackets) {
    PesFinder finder;
    iso13818_1::test::TsMock ts;
    iso13818_1::PCR pts(0);
    iso13818_1::PCR pts2(27000);
    iso13818_1::PCR nopts;
    unsigned char fake[] = { 0, 1, 2, 3, 4, 5 };
    unsigned char it[] = {6, 7, 8, 9 };
    //insert two PES headers with payloads spanning two packets
    ts.packet(32).af(pts).pes(pts, iso13818_1::STREAM_TYPE_AUDIO).payload(fake, sizeof(fake)).
        nextPacket(32).payload(it, sizeof(it)).
        nextPacket(32).af(pts2).pes(pts2, iso13818_1::STREAM_TYPE_AUDIO, sizeof(fake) + sizeof(it)).payload(fake, sizeof(fake)).
        nextPacket(32).payload(it, sizeof(it));
    //parse the TS
    for(int x=0;x<ts.size();++x) {
        const iso13818_1::TSPacket pkt(ts + (x*iso13818_1::TS_PACKET_SIZE));
        finder.handleTSPacket(pkt, pts, x % 2 == 0 ? pts : nopts);
    }
    std::auto_ptr<iso13818_1::PES> pes;
    if(finder.hasCurrentAccessUnit()) {
        finder.flush();
        pes.reset(finder.getLastAccessUnit());
    }
    EXPECT_TRUE(pes.get() != 0);
    EXPECT_TRUE(finder.hasCompleteAccessUnit()); /*will still have second unit (sanity check)*/
    EXPECT_EQ(2U, pes->m_data.size());
    EXPECT_EQ(pts, pes->m_pts);
    EXPECT_EQ(sizeof(fake), pes->m_data.front()._dataLength);
    EXPECT_EQ(sizeof(it), pes->m_data.back()._dataLength);
}

}
}

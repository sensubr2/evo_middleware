#include "Decoder.h"
#include "SimpleTsDemuxTest.h"
#include "TsMock.h"

namespace iso13818_1 { namespace test {

class AccessUnitFifoFixture : public iso13818_1::AccessUnitFifo<int> {
};

TEST_F (SimpleTsDemuxTest, heckAccessUnitFifo) {
    AccessUnitFifoFixture fifo;
    //initial state is empty
    EXPECT_FALSE(fifo.hasCompleteAccessUnit());
    EXPECT_FALSE(fifo.hasCurrentAccessUnit());
    EXPECT_EQ(0, fifo.current());
    static const int testValueOne = 1;
    //push one item in, check it gets there but that it is not complete
    *fifo.push() = testValueOne;
    EXPECT_TRUE(fifo.hasCurrentAccessUnit());
    EXPECT_FALSE(fifo.hasCompleteAccessUnit());
    EXPECT_EQ(testValueOne, *fifo.current());

    static const int testValueTwo = 2;
    //push second item in, check it gets there and that the first item is now complete
    *fifo.push() = testValueTwo;
    EXPECT_TRUE(fifo.hasCurrentAccessUnit());
    EXPECT_TRUE(fifo.hasCompleteAccessUnit());
    EXPECT_EQ(testValueTwo, *fifo.current());
    //remove the completed item
    std::auto_ptr<int> first(fifo.getLastAccessUnit());
    EXPECT_TRUE(first.get() != 0);
    EXPECT_EQ(testValueOne, *first);
    EXPECT_FALSE(fifo.hasCompleteAccessUnit());

    *fifo.push() = 0;
    //remove second item
    delete fifo.getLastAccessUnit();

    //push multiple items and check it builds up in the right order
    for(int x=1;x<100;++x) {
        *fifo.push() = x;
    }

    //force the current unit through
    fifo.push(0);

    for(int x=0;x<100;++x) {
        EXPECT_EQ(true, fifo.hasCompleteAccessUnit());
        std::auto_ptr<int> test(fifo.getLastAccessUnit());
        EXPECT_EQ(x, *test);
    }
}

class PacketCounter : public iso13818_1::Decoder {
private:
    int _counter;
public:
    PacketCounter() : _counter(0) {
    }
    virtual void handleTSPacket(const iso13818_1::TSPacket &packet, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts) {
        ++_counter;
    }
    virtual void handleIsoAu(iso14496_12::AccessUnitSample &auSamp, const abr::Chunk& chunk, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts, abr::porting::shared_ptr<iso23001_7::CENC> cenc = abr::porting::shared_ptr<iso23001_7::CENC>()) {
        ++_counter;
    }
    virtual void flush() {
    }
    operator int() const {
        return _counter;
    }
};

TEST_F(SimpleTsDemuxTest,checkVideoPidSelection) {
    PacketCounter counter;
    SimpleTsDemux demux(&counter, 0);
    TsMock ts;
    const unsigned short videoPid1 = 0x20;
    const unsigned short videoPid2 = 0x32;

    ts.packet(videoPid1).pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_VIDEO)
                        .nextPacket(videoPid2)
                        .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_VIDEO);
    for(int x=0;x<32;++x) {
        ts.packet(videoPid1).nextPacket(videoPid2);
    }

    /* Select 2nd videoPid */
    demux.setPids(videoPid2, 0);
    demux.handleTS(ts, static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE));
    EXPECT_EQ((ts.size()/2), counter);
}

TEST_F(SimpleTsDemuxTest,checkAudioPidSelection) {
    PacketCounter counter;
    SimpleTsDemux demux(0, &counter);
    TsMock ts;
    const unsigned short audioPid1 = 0x20;
    const unsigned short audioPid2 = 0x32;

    ts.packet(audioPid1).pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_AUDIO)
                        .nextPacket(audioPid2)
                        .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_AUDIO);
    for(int x=0;x<32;++x) {
        ts.packet(audioPid1).nextPacket(audioPid2);
    }

    /* Select 2nd audioPid */
    demux.setPids(0, audioPid2);
    demux.handleTS(ts, static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE));
    EXPECT_EQ((ts.size()/2), counter);
}

TEST_F(SimpleTsDemuxTest, checkGeneralDemuxBehaviour) {
    PacketCounter videoCounter, audioCounter;
    SimpleTsDemux demux(&videoCounter, &audioCounter);
    TsMock ts;
    const unsigned short videoPid = 0x20;
    const unsigned short audioPid = 0x32;
    demux.setPids(videoPid, audioPid);

    ts.packet(videoPid)
        .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_VIDEO)
        .nextPacket(audioPid)
        .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_AUDIO);
    for(int x=0;x<32;++x) {
        ts.packet(videoPid).nextPacket(audioPid).nextPacket(0x1FFF);
    }
    demux.handleTS(ts, static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE));
    EXPECT_EQ(33, videoCounter);
    EXPECT_EQ(33, audioCounter);
}

class PesCounter : public iso13818_1::Decoder {
private:
    std::vector<iso13818_1::PCR::PCR_BASE_TYPE> _pts;
public:
    PesCounter() {
    }
    virtual void handleTSPacket(const iso13818_1::TSPacket &packet, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts) {
        const iso13818_1::PCR predicted(_pts.size() * 27000);
        if(pcr == predicted) {
            _pts.push_back(pts.getValue());
        }
    }

    virtual void handleIsoAu(iso14496_12::AccessUnitSample &auSamp, const abr::Chunk& chunk, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts, abr::porting::shared_ptr<iso23001_7::CENC> cenc = abr::porting::shared_ptr<iso23001_7::CENC>()) {
    }

    virtual void flush() {
    }
    operator int() const {
        return _pts.size();
    }
};

TEST_F(SimpleTsDemuxTest, checkPesFinder) {
    PesCounter videoCounter, audioCounter;
    SimpleTsDemux demux(&videoCounter, &audioCounter);
    TsMock ts;
    const unsigned short videoPid = 0x20;
    const unsigned short audioPid = 0x32;
    demux.setPids(videoPid, audioPid);

    for(int x = 0;x<32;++x) {
        ts.packet(videoPid)
            .af(iso13818_1::PCR(x * 27000))
            .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_VIDEO)
            .nextPacket(audioPid)
            .pes(iso13818_1::PCR(0), iso13818_1::STREAM_TYPE_AUDIO);
    }
    demux.handleTS(ts, static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE));
    demux.flush();
    EXPECT_EQ(32, videoCounter);
    EXPECT_EQ(32, audioCounter);
}

}}

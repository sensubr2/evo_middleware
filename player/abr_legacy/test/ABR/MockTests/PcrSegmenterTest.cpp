#include "PcrSegmenterTest.h"
#include "PcrSegmenter.h"
#include "Chunk.h"
#include "DownloadableSegment.h"
#include "SegmentCount.h"
#include "Segment.h"
#include "SystemCounter.h"
#include "TsMock.h"
#include "SegmentParserBase.h"

namespace abr { namespace test {

template<typename SegmentType>
size_t groupSize(const abr::GroupedSegmentList<SegmentType> &gsl) {
    size_t count = 0;
    for (typename abr::GroupedSegmentList<SegmentType>::const_iterator i = gsl.begin(); i != gsl.end(); ++i) {
        ++count;
    }
    return count;
}

template<typename SegmentType>
const SegmentType &groupIndex(const abr::GroupedSegmentList<SegmentType> &gsl, size_t index) {
    typename abr::GroupedSegmentList<SegmentType>::const_iterator i = gsl.begin();
    
    while (index) {
        --index;
        ++i;
    }

    return *i;
}

TEST_F(PcrSegmenterTest, checkSegmentationNoWrap) {
    abr::deliverer::paced::TsSegment::LIST segments;
	abr::porting::shared_ptr<abr::SegmentCount> segmentCounter(new abr::SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
    iso13818_1::test::TsMock ts;
    //5 lots of PCRs, remember that first segment comprises everything up to first PCR
    for(int x=0;x<5;++x) {
        ts.packet(0).section(iso13818_1::PAT_TABLE_ID, 1)
            .nextPacket(1).section(iso13818_1::PMT_TABLE_ID, 2)
            .nextPacket(2).nextPacket(3).nextPacket(4).af(iso13818_1::PCR(x * 2700));
    }

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    entry.p_buff = reinterpret_cast<char*>(ts.operator unsigned char *());
    entry.buff_length = static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE);
    entry.buff_aux_length = 0;
    entry.p_buff_aux = 0;
    entry.user_data = 0;

    SystemCounter systemCounter(0);
    ByteRangeUri uriDetails(make_pair(Uri("test"),Uri("test")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
                                            new DownloadableSegment(
                                                0,
                                                segmentCounter,
                                                uriDetails,
                                                "test",
                                                0,
                                                "1000", 
                                                1000000,
                                                porting::shared_ptr<SegmentParserBase>(),
                                                porting::shared_ptr<crypt::DecryptionKey>()));
    porting::shared_ptr<abr::Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entry, 0, 1000000));
    abr::deliverer::paced::PcrSegmenter segmenter;
    segmenter.cut(segments, *chunk);
    EXPECT_EQ(5U, groupSize(segments));
    EXPECT_EQ((9U * iso13818_1::TS_PACKET_SIZE), segments.front().tsLength);
    EXPECT_EQ((5U * iso13818_1::TS_PACKET_SIZE), groupIndex(segments, 1).tsLength);
    EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, segments.back().tsLength);
}

TEST_F(PcrSegmenterTest, checkSegmentationWithWrap) {
    abr::deliverer::paced::TsSegment::LIST segments;
	abr::porting::shared_ptr<abr::SegmentCount> segmentCounter(new abr::SegmentCount(0, 0, SegmentCount::LAST_SEGMENT_NOT_SET));
    iso13818_1::test::TsMock ts;
    //5 lots of PCRs, remember that first segment comprises everything up to first PCR
    for(int x=0;x<5;++x) {
        ts.packet(0).section(iso13818_1::PAT_TABLE_ID, 1)
            .nextPacket(1).section(iso13818_1::PMT_TABLE_ID, 2)
            .nextPacket(2).nextPacket(3).nextPacket(4).af(iso13818_1::PCR(x * 2700));
    }
    iso13818_1::test::TsMock ts2;
    for(int x=0;x<5;++x) {
        ts2.packet(0).nextPacket(1).nextPacket(2).nextPacket(3).nextPacket(4).af(iso13818_1::PCR((x + 5) * 2700));
    }

    ABR_CIRCULAR_BUFFER_ENTRY entry;
    entry.p_buff = reinterpret_cast<char*>(ts.operator unsigned char *());
    entry.buff_length = static_cast<unsigned long>(ts.size() * iso13818_1::TS_PACKET_SIZE);
    entry.p_buff_aux = reinterpret_cast<char*>(ts2.operator unsigned char *());
    entry.buff_aux_length = static_cast<unsigned long>(ts2.size() * iso13818_1::TS_PACKET_SIZE);
    entry.user_data = 0;

    SystemCounter systemCounter(0);
    ByteRangeUri uriDetails(make_pair(Uri("test"),Uri("test")));
    abr::porting::shared_ptr<DownloadableSegment> downloadableSegment(
                                            new DownloadableSegment(
                                                0,
                                                segmentCounter,
                                                uriDetails,
                                                "test",
                                                0,
                                                "1000", 
                                                1000000,
                                                porting::shared_ptr<SegmentParserBase>(),
                                                porting::shared_ptr<crypt::DecryptionKey>()));
    porting::shared_ptr<abr::Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, entry, 0, 1000000));

    abr::deliverer::paced::PcrSegmenter segmenter;
    segmenter.cut(segments, *chunk);
    EXPECT_EQ(11U, groupSize(segments));
    EXPECT_EQ((9U * iso13818_1::TS_PACKET_SIZE), segments.front().tsLength);
    EXPECT_EQ((5U * iso13818_1::TS_PACKET_SIZE), groupIndex(segments, 1).tsLength);
    EXPECT_EQ(iso13818_1::TS_PACKET_SIZE, segments.back().tsLength);
    EXPECT_EQ(groupIndex(segments, 4).pcr, groupIndex(segments, 5).pcr); //<this is the wrap point and the pcr values must be the same (no discontinuity handling)

}


}}

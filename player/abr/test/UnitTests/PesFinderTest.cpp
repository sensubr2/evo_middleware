

#include "PesFinderTest.h"
#include "PortableObjects.h"
#include "DownloadableSegment.h"
#include "IsoBmffFragment.h"


namespace iso13818_1 {

TEST_F(PesFinderTest, IFRAME_breakdown) {
    //CONTROL DATA
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load CENC/_init.uvv";
    abr::porting::shared_ptr<abr::porting::vector<uint8_t> >
                            initSeg(new (abr::porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load CENC/0.uvv";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 3 below seperately but this way will help show the stage of failure (final check indicates prepare failed)
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareAvailableSamples();

    // We will need NAL data from this
    iso14496_12::AccessUnitSample auSamp = m_fragData.begin();
    iso13818_1::PesFinder finder;
    
    // Set up a buffer than contains only a single IFRAME
    ABR_CIRCULAR_BUFFER_ENTRY cbe; 
    memset(&cbe, 0, sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    cbe.p_buff = reinterpret_cast<char*>(&m_data.at(1713+8)); //1713 is the distance to the start of the mdat + 8 the box header details
    cbe.buff_length = 76; // 76 is the size of the first iframe (small as the asset starts with black screen
    
    // Set up the chunk
    abr::porting::shared_ptr<abr::SegmentCount> count(new abr::SegmentCount(0, 1, 1));
    abr::porting::shared_ptr<abr::DownloadableSegment> dls(new abr::DownloadableSegment(count));
    abr::Chunk chunk(dls, abr::Chunk::VIDEO_IFRAME, abr::Chunk::REQUIRES_PACING, cbe, NULL, 0, 1000);

    // build a pes based on the iframe only
    finder.handleIsoAu(auSamp, chunk, iso13818_1::PCR(0), iso13818_1::PCR (0));

    // Check the output is as expected
    iso13818_1::PES* pesMade = finder.current();
    EXPECT_TRUE(pesMade->isIFrame);
    EXPECT_EQ(8UL, pesMade->m_data.size());
    int32_t totalSize = 0;
    for (iso13818_1::TS_PAYLOAD_PORTIONS::iterator iter = pesMade->m_data.begin(); iter != pesMade->m_data.end(); ++iter) {
        totalSize += iter->_dataLength;
    }
    EXPECT_EQ(141, totalSize);

}


}


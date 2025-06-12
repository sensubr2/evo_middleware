/*
 * Copyright (c) 2013: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

/**
*******************************************************************************
 * Unit tests and control for the DASH ISO-BMFF box parser.
 *
 * @file IsoBmffBoxParserTest.cpp
 * @date February 7, 2013
 *
 * $Id: $
 *
*******************************************************************************
 */

#include "IsoBmffBoxParserTest.h"

#ifdef DASH_ISOBMFF_CLASSES

namespace abr {

TEST_F(IsoBmffBoxParserTest, testTheTesterInfrastructure) {
    // Make sure the golden hierarchy is correct
    EXPECT_TRUE(verifyGoldenBoxHierarchy());

    // Make sure we can build a test fragment and identify target boxes
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();
    EXPECT_TRUE(buildTestFragment(testHierarchy));

    if (testHierarchy->isBuilt()) {
        IsoBox *box = NULL;
        uint32_t boxType = MISRA_FRIENDLY_BOXNAME('m', 'o', 'o', 'f');
        EXPECT_TRUE(testHierarchy->findSubBox("moof", box));
        EXPECT_TRUE(boxType == box->readBoxName());

        boxType = MISRA_FRIENDLY_BOXNAME('t', 'r', 'u', 'n');
        EXPECT_TRUE(testHierarchy->findSubBox("trun", box));
        EXPECT_TRUE(boxType == box->readBoxName());
    }

    delete testHierarchy;
}

TEST_F(IsoBmffBoxParserTest, boxTraversalTest){
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-init.mp4", m_data)) << "Failed to load video0-init.mp4";

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));
}


#define CH(x) (char)(x)
TEST_F(IsoBmffBoxParserTest, collectDataFromScatteredBufferTest){
    // load, parse, then validate a video moov/init fragment

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-init.mp4", m_data)) << "Failed to load video0-init.mp4";

    //create a discontinuity by copying some of the fragment data somewhere else
    //in memory.  This dicontinuity happens to occur in the middle of the SPS NAL
    uint8_t* discontinuity = new uint8_t[6];
    memcpy((void*)discontinuity, &m_data[578], 6);

    // pull together a fragment of multiple buffers (with discontinuity)
    iso14496_12::IsoBmffFragment m_initData;
    m_initData.addBuffer(&m_data[0], 578);
    m_initData.addBuffer(&discontinuity[0], 6);
    m_initData.addBuffer(&m_data[584], m_data.size() - 584);

    // SPS data from video0-init.mp4
    const char testSpsPpsSample[] = {
        // SPS data - extracted out of the init segment
        CH(0x00), CH(0x00), CH(0x00), CH(0x22), CH(0x67), CH(0x42), CH(0x80), CH(0x0D),
        CH(0x96), CH(0x56), CH(0x0A), CH(0x0C), CH(0xFC), CH(0xF8), CH(0x0A), CH(0x04),
        CH(0x00), CH(0x00), CH(0x0F), CH(0xA4), CH(0x00), CH(0x03), CH(0xA9), CH(0x83),
        CH(0x88), CH(0x80), CH(0x0A), CH(0xAE), CH(0x00), CH(0x02), CH(0xAB), CH(0x87),
        CH(0xF1), CH(0x8E), CH(0x0E), CH(0xD0), CH(0xA1), CH(0x57),

        // PPS data - also extracted out of the init segment
        CH(0x00), CH(0x00), CH(0x00), CH(0x04), CH(0x68), CH(0xCA), CH(0x8D), CH(0x48)
    };

    EXPECT_TRUE(m_initData.parseFragment());

    //Drill down and find the avcC box
    iso14496_12::IsoBmffBoxGrp boxes;
    iso14496_12::IsoBmffBoxHier hierarchy = porting::list_of<porting::string>
        ("moov")("trak")("mdia")("minf")("stbl")("stsd");
    iso14496_12::Node &parsedHierarchy = m_initData.getParsedHierarchy();
    EXPECT_TRUE(parsedHierarchy.getBoxGrp(hierarchy, boxes));
    iso14496_12::Stsd *stsdBox = (iso14496_12::Stsd *)boxes[0].get();

    if (stsdBox != NULL){
        porting::shared_ptr<iso14496_12::IsoCodec> isoCodec = stsdBox->getIsoCodec();

        if (isoCodec.get() != NULL) {
            // Check that we can successfully collect data accross discontinuities
            uint32_t testDataIdx = 0;

            iso14496_12::ParamSetNalList *paramSetNals = isoCodec->getParamSetNals();
            iso14496_12::ParamSetNalList::iterator nalIter = paramSetNals->begin();
            iso14496_12::ParamSetNalList::iterator nalIterEnd = paramSetNals->end();
            for (; nalIter!=nalIterEnd; ++nalIter) {
                iso14496_12::ScatterCursor nalCursor((*nalIter)->cursor);

                EXPECT_TRUE(nalCursor.getRemainingBytes() <= (sizeof(testSpsPpsSample) - testDataIdx));

                do {
                    iso14496_12::ScatterListEntry contigBlk = nalCursor.getContiguousBlock();
                    EXPECT_TRUE(memcmp(contigBlk.m_basePointer,
                                       &testSpsPpsSample[testDataIdx],
                                       static_cast<size_t>(contigBlk.m_length)) == 0);
                    nalCursor.move(contigBlk.m_length);
                    testDataIdx += static_cast<uint32_t>(contigBlk.m_length);
                } while(nalCursor.getRemainingBytes() > 0);
            }
        }
    }

    delete [] discontinuity;
}


TEST_F(IsoBmffBoxParserTest, parseVideoFragment) {
    // load, parse, then validate an video moov/init fragment
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-init.mp4", m_data)) << "Failed to load video0-init.mp4";

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&(*initSeg)[0],initSeg->size());

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-1.mp4v", m_data)) << "Failed to load video0-1.mp4v";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        // Test and validate default AU data and moof/mdat
        iso14496_12::AccessUnitSample expTfhdDefAu;
        iso14496_12::AccessUnitSample expTrexDefAu;
        expTrexDefAu.size = 0;
        expTrexDefAu.duration = 0;
        expTrexDefAu.flags = 0;
        EXPECT_TRUE(validateDefaultAuData(1, m_fragData, expTfhdDefAu, expTrexDefAu));

        iso14496_12::AccessUnitSample expTrunFields;
        expTrunFields.size = 0;
        expTrunFields.duration = 0;
        expTrunFields.flags = 0;
        expTrunFields.cto = 0;
        EXPECT_TRUE(validateMoofMdatData(m_fragData, expTrunFields));
    }
}


TEST_F(IsoBmffBoxParserTest, parseBBBVideoFragment) {
    // load, parse, then validate an video moov/init fragment
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bunny_8000kbit_dash.mp4", m_data)) << "Failed to load bunny_8000kbit_dash.mp4";

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        uint8_t *buff = &(*initSeg)[0];
        uint32_t len = initSeg->size();
        m_fragData.addBuffer(buff, len);

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bunny_2s1.m4s", m_data)) << "Failed to load bunny_2s1.m4s";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        // Test and validate default AU data and moof/mdat
        iso14496_12::AccessUnitSample expTfhdDefAu;
        iso14496_12::AccessUnitSample expTrexDefAu;
        expTrexDefAu.size = 0;
        expTrexDefAu.duration = 4;
        expTrexDefAu.flags = 0x10000;
        EXPECT_TRUE(validateDefaultAuData(1, m_fragData, expTfhdDefAu, expTrexDefAu));

        iso14496_12::AccessUnitSample expTrunFields;
        expTrunFields.size = 0;
        EXPECT_TRUE(validateMoofMdatData(m_fragData, expTrunFields));
    }
}


TEST_F(IsoBmffBoxParserTest, parseHEVCVideoFragment) {
    // load, parse, then validate an video moov/init fragment
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/HeatCelticsGame7_5000-Init.mp4", m_data)) << "Failed to load HeatCelticsGame7_5000-Init.mp4";

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        uint8_t *buff = &(*initSeg)[0];
        uint32_t len = initSeg->size();
        m_fragData.addBuffer(buff, len);

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/HeatCelticsGame7_5000_1.mp4", m_data)) << "Failed to load HeatCelticsGame7_5000_1.mp4";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        // Test and validate default AU data and moof/mdat
        iso14496_12::AccessUnitSample expTfhdDefAu;
        iso14496_12::AccessUnitSample expTrexDefAu;
        expTrexDefAu.size = 0;
        expTrexDefAu.duration = 0;
        expTrexDefAu.flags = 0;
        EXPECT_TRUE(validateDefaultAuData(1, m_fragData, expTfhdDefAu, expTrexDefAu));

        iso14496_12::AccessUnitSample expTrunFields;
        expTrunFields.size = 0;
        expTrunFields.flags = 0;
        EXPECT_TRUE(validateMoofMdatData(m_fragData, expTrunFields));
    }
}


TEST_F(IsoBmffBoxParserTest, parseAudioFragment) {
    // load, parse, then validate an audio moov/init fragment
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/audio0-init.mp4", m_data)) << "Failed to load audio0-init.mp4";

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

   // load, parse, then validate an audio moof/mdat fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/audio0-1.mp4a", m_data)) << "Failed to load audio0-1.mp4a";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        // Test and validate default AU data and moof/mdat
        iso14496_12::AccessUnitSample expTfhdDefAu;
        iso14496_12::AccessUnitSample expTrexDefAu;
        expTrexDefAu.size = 0;
        expTrexDefAu.duration = 0;
        expTrexDefAu.flags = 0;
        EXPECT_TRUE(validateDefaultAuData(2, m_fragData, expTfhdDefAu, expTrexDefAu));

        iso14496_12::AccessUnitSample expTrunFields;
        expTrunFields.size = 0;
        expTrunFields.duration = 0;
        expTrunFields.flags = 0;
        EXPECT_TRUE(validateMoofMdatData(m_fragData, expTrunFields));
    }
}

TEST_F(IsoBmffBoxParserTest, checkDecryptionPortions) {
    const unsigned char keyId[16] = { 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x10, 0x00, 0x10, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x01 };
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load CENC/_init.uvv";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;

    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load CENC/0.uvv";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 3 below seperately but this way will help show the stage of failure (final check indicates prepare failed)
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareAvailableSamples();

    abr::porting::vector<iso14496_12::SampleEntry> entries;
    m_fragData.getAvailableSamples(entries);
    EXPECT_EQ(48u, entries.size());

    ASSERT_GT(entries.size(), 1u);
    EXPECT_EQ(16u, entries[0].keyId.size());
    EXPECT_EQ(0, memcmp(&entries[0].keyId[0], keyId, 16));
}

TEST_F(IsoBmffBoxParserTest, checkPartialMdatDownloadTest) {
    // will parse segment having partially downloaded mdat box
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/seg_b600k_v_init.m4s", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/seg_b600k_v_n0.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 2 below seperately but this way will help show the stage of failure.
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
}

TEST_F(IsoBmffBoxParserTest, checkDecryptionPortionsCENC) {
    abr::porting::vector<unsigned char> expectedKeyId =
        abr::porting::list_of<unsigned char>(0x1f)(0x72)(0x5b)(0x57)(0xdd)(0xd0)(0x57)(0x79)(0x8f)(0x34)(0x12)(0x90)(0x38)(0xdd)(0x94)(0xb5);

    /// will use 'saio' and 'saiz' boxes to find samples
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/CENC_encrypted_0A52A10CF1CCB42A2E131D6F2C6B09B0.m4s", m_data)) << "Failed to load CENC/CENC_encrypted_0A52A10CF1CCB42A2E131D6F2C6B09B0.m4s";

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 3 below separately but this way will help show the stage of failure (final check indicates prepare failed)
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareAvailableSamples();

    abr::porting::vector<iso14496_12::SampleEntry> entries;
    m_fragData.getAvailableSamples(entries);
    EXPECT_EQ(50u, entries.size());
    ASSERT_FALSE(entries.empty());

    // check key id is set correctly - expected value taken from scanBmff output
    for (size_t i = 0; i < entries.size(); ++i) {
        SCOPED_TRACE(i);
        EXPECT_EQ(expectedKeyId, entries[i].keyId);
    }

    EXPECT_EQ(8u, entries[0].ivSize);
    EXPECT_STREQ("0x9c12312bee9faa76", entries[0].sencSample.m_initializationVector.toString().c_str());
    ASSERT_EQ(2u, entries[0].sencSample._entries.size());
    EXPECT_EQ(5u, entries[0].sencSample._entries[0]._bytesOfClearData);
    EXPECT_EQ(690u, entries[0].sencSample._entries[0]._bytesOfEncryptedData);
    EXPECT_EQ(5u, entries[0].sencSample._entries[1]._bytesOfClearData);
    EXPECT_EQ(68u, entries[0].sencSample._entries[1]._bytesOfEncryptedData);
    EXPECT_EQ((uint32_t)iso14496_12::Schm::cenc, entries[0].m_schemeType);
}

TEST_F(IsoBmffBoxParserTest, checkDecryptionPortionsCENCUnknownScheme) {
    /// will use 'senc' box to find samples, as the scheme name has been corrupted
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/CENC_encrypted_UnknownScheme.m4s", m_data)) << "Failed to load CENC/CENC_encrypted_UnknownScheme.m4s";

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 3 below seperately but this way will help show the stage of failure (final check indicates prepare failed)
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareAvailableSamples();

    abr::porting::vector<iso14496_12::SampleEntry> entries;
    m_fragData.getAvailableSamples(entries);
    EXPECT_EQ(50u, entries.size());
    ASSERT_FALSE(entries.empty());

    EXPECT_EQ(8u, entries[0].ivSize);
    EXPECT_STREQ("0x9c12312bee9faa76", entries[0].sencSample.m_initializationVector.toString().c_str());
    ASSERT_EQ(2u, entries[0].sencSample._entries.size());
    EXPECT_EQ(5u, entries[0].sencSample._entries[0]._bytesOfClearData);
    EXPECT_EQ(690u, entries[0].sencSample._entries[0]._bytesOfEncryptedData);
    EXPECT_EQ(5u, entries[0].sencSample._entries[1]._bytesOfClearData);
    EXPECT_EQ(68u, entries[0].sencSample._entries[1]._bytesOfEncryptedData);

}

/// This test requires the removal of the tftd box requirement to pass
TEST_F(IsoBmffBoxParserTest, DISABLED_checkDecryptionPortionsPIFF) {

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/PIFF_encrypted_DBE99D31F897AF511C8B088CEBF42296.m4s", m_data)) << "Failed to load CENC/PIFF_encrypted_DBE99D31F897AF511C8B088CEBF42296.m4s";

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    // Could just call Parse() instead of the 3 below seperately but this way will help show the stage of failure (final check indicates prepare failed)
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareAvailableSamples();

    abr::porting::vector<iso14496_12::SampleEntry> entries;
    m_fragData.getAvailableSamples(entries);
    EXPECT_EQ(50u, entries.size());
    ASSERT_FALSE(entries.empty());

    EXPECT_EQ(8u, entries[0].ivSize);
    EXPECT_STREQ("0x0000000000000001", entries[0].sencSample.m_initializationVector.toString().c_str());
    ASSERT_EQ(2u, entries[0].sencSample._entries.size());
    EXPECT_EQ(5u, entries[0].sencSample._entries[0]._bytesOfClearData);
    EXPECT_EQ(1u, entries[0].sencSample._entries[0]._bytesOfEncryptedData);
    EXPECT_EQ(5u, entries[0].sencSample._entries[1]._bytesOfClearData);
    EXPECT_EQ(23711u, entries[0].sencSample._entries[1]._bytesOfEncryptedData);

}

TEST_F(IsoBmffBoxParserTest, parseTRUNBox) {
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-init.mp4", m_data)) << "Failed to load video0-init.mp4";

        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;

        m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-1.mp4v", m_data)) << "Failed to load video0-1.mp4v";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());

        uint32_t fragTimescale = m_fragData.getTimescale();
        EXPECT_EQ(fragTimescale, (uint32_t)10000000);
        iso14496_12::IsoBmffBoxGrp moofBoxes;
        iso14496_12::IsoBmffBoxGrp::iterator moofIter;
        iso14496_12::Node &parsedHierarchy = m_fragData.getParsedHierarchy();
        EXPECT_TRUE(parsedHierarchy.getBoxGrp("moof", moofBoxes));
        for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

            iso14496_12::IsoBmffBoxGrp trafBoxes;
            iso14496_12::IsoBmffBoxGrp::iterator trafIter;
            EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
            for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

                iso14496_12::IsoBmffBoxGrp trunBoxes;
                EXPECT_TRUE((*trafIter)->getBoxGrp("trun", trunBoxes));
                EXPECT_TRUE(trunBoxes.size() == 1);
                iso14496_12::Trun &trunBox = *(iso14496_12::Trun *)(trunBoxes[0].get());

                /* Constants employed in these tests are extracted from the known
                 * values that are encoded in the loaded fragment
                 */

                // Verifying basic operation of base-class methods
                {
                    {
                        EXPECT_TRUE(trunBox.getName() == "trun");
                    }
                    {
                        EXPECT_EQ(trunBox.getVersion(), 0U);
                        trunBox.setVersion(123);
                        EXPECT_EQ(trunBox.getVersion(), 123U);
                        trunBox.setVersion(0);
                    }
                    EXPECT_TRUE(trunBox.getCursor().isActive());
                    EXPECT_EQ(trunBox.getHeaderFlags(), 0x0000000000000F01U);
                }

                // Verifying operation of TRUN leaf methods
                {
                    {
                        // This data was extacted from a known-good parse
                        EXPECT_EQ(trunBox.getAuSampleCount(), 60U);
                        EXPECT_EQ(trunBox.getBoxSize(), 980U);
                        EXPECT_EQ(((trunBox.getAuTotalDuration()*1000)/fragTimescale), 2002U);
                    }
                    {
                        iso14496_12::ScatterCursor sampleTable =
                                                     trunBox.getAuSampleTable();
                        EXPECT_TRUE(sampleTable.isActive());
                        EXPECT_EQ(sampleTable.get32(), 0x00051762U);
                    }

                    EXPECT_EQ(trunBox.getFirstSampleFlags(), 0U);

                    /* Run some simple loops to make sure that the TRUN AU
                     * iterator is functioning as expected.  This means that we
                     * need to be able to advance and rewind the iterator, and
                     * that the flags fields are setup, that duration and size
                     * equal the value calculated during box creation.
                     */
                    uint32_t runSumDuration = 0;
                    uint32_t runSumSize = 0;

                    iso14496_12::Trun::AuIterator trunAuIter = trunBox.begin();
                    iso14496_12::Trun::AuIterator trunAuIterEnd = trunBox.end();

                    for (; trunAuIter != trunAuIterEnd; ++trunAuIter) {
                        if (!trunAuIter.size || !trunAuIter.duration ||
                            !trunAuIter.flags || !trunAuIter.cto) {
                            EXPECT_TRUE(false) << "not all expected trun AU entries are set!";
                            break;

                        } else {
                            runSumDuration += trunAuIter.duration();
                            runSumSize     += trunAuIter.size();
                        }
                    }

                    /* Make sure the calculated sum's equal what was done during
                     * box creation
                     */
                    EXPECT_EQ(runSumDuration, trunBox.getAuTotalDuration());
                    EXPECT_EQ(runSumSize, trunBox.getAuTotalBytes());

                    /* Rewind the iterator.
                     */
                    iso14496_12::Trun::AuIterator trunAuIterBegin = trunBox.begin();
                    do {
                        --trunAuIter;
                        runSumDuration -= trunAuIter.duration();
                        runSumSize     -= trunAuIter.size();
                    } while (trunAuIter != trunAuIterBegin);

                    /* Make sure that our count drops back to zero
                     */
                    EXPECT_TRUE(runSumDuration == 0);
                    EXPECT_TRUE(runSumSize == 0);
                }
            }
        }
    }
}



TEST_F(IsoBmffBoxParserTest, testScatterCursor) {
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-init.mp4", m_data)) << "Failed to load video0-init.mp4";

        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;

        m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/video0-1.mp4v", m_data)) << "Failed to load video0-1.mp4v";

        if (m_data.size() > 2890) {
            uint8_t* discontinuity = new uint8_t[6];
            memcpy((void*)discontinuity, &m_data[2864], 6);

            m_fragData.addBuffer(&m_data[0], m_data.size());
            m_fragData.getFragmentCursor().activate();
            iso14496_12::ScatterCursor sc(m_fragData.getFragmentCursor());
            sc.move((*initSeg).size());

            EXPECT_TRUE(testIncrementAndDecrement(sc, &m_data[0], m_data.size()));

            EXPECT_TRUE(m_fragData.parseFragment());
            EXPECT_TRUE(m_fragData.validateFragment());

            EXPECT_TRUE(validateBoxHierarchy(m_fragData));

            uint32_t fragTimescale = m_fragData.getTimescale();
            EXPECT_EQ(fragTimescale, (uint32_t)10000000);
            iso14496_12::IsoBmffBoxGrp moofBoxes;
            iso14496_12::IsoBmffBoxGrp::iterator moofIter;
            iso14496_12::Node &parsedHierarchy = m_fragData.getParsedHierarchy();
            EXPECT_TRUE(parsedHierarchy.getBoxGrp("moof", moofBoxes));
            for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

                iso14496_12::IsoBmffBoxGrp trafBoxes;
                iso14496_12::IsoBmffBoxGrp::iterator trafIter;
                EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
                for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

                    iso14496_12::IsoBmffBoxGrp trunBoxes;
                    EXPECT_TRUE((*trafIter)->getBoxGrp("trun", trunBoxes));
                    EXPECT_TRUE(trunBoxes.size() == 1);
                    iso14496_12::Trun &trunBox = *(iso14496_12::Trun *)(trunBoxes[0].get());


                    // Verifying operation of TRUN leaf methods
                    {
                        {
                            // This data was extacted from a known-good parse
                            EXPECT_EQ(trunBox.getAuSampleCount(), 60U);
                            EXPECT_EQ(trunBox.getBoxSize(), 980);
                            EXPECT_EQ(((trunBox.getAuTotalDuration()*1000)/fragTimescale), 2002U);
                        }
                        {
                            iso14496_12::ScatterCursor sampleTable =
                                                     trunBox.getAuSampleTable();
                            EXPECT_TRUE(sampleTable.isActive());
                            EXPECT_EQ(sampleTable.get32(), 0x00051762U);
                        }

                        EXPECT_TRUE(trunBox.getFirstSampleFlags() == 0);

                        uint32_t runSumDuration = 0;
                        uint32_t runSumSize = 0;

                        iso14496_12::Trun::AuIterator trunAuIter = trunBox.begin();
                        iso14496_12::Trun::AuIterator trunAuIterEnd = trunBox.end();

                        for (; trunAuIter != trunAuIterEnd; ++trunAuIter) {
                            if (!trunAuIter.size  || !trunAuIter.duration ||
                                !trunAuIter.flags || !trunAuIter.cto) {
                                EXPECT_TRUE(false) << "not all expected trun AU entries are set!";
                                break;

                            } else {
                                runSumDuration += trunAuIter.duration();
                                runSumSize     += trunAuIter.size();
                            }
                        }
                        EXPECT_EQ(runSumDuration, trunBox.getAuTotalDuration());
                        EXPECT_EQ(runSumSize, trunBox.getAuTotalBytes());
                    }
                }
            }
        }
    }
}


TEST_F(IsoBmffBoxParserTest, parseComplexFragment) {
    IsoFrag *testHierarchy = buildComplexTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    delete testHierarchy;

    IsoFrag *testHierarchy1 = buildSimpleTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy1));

    iso14496_12::IsoBmffFragment m_fragData1;
    m_fragData1.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData1.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData1));

    delete testHierarchy1;
}


TEST_F(IsoBmffBoxParserTest, parseShortBoxLen) {
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy));

    // Length smaller than actual box size
    {
        // top node
        mangleAndTestBoxLength(testHierarchy, "moof", 510);

        // intermediate node
        mangleAndTestBoxLength(testHierarchy, "traf", 510);

        // leaf node
        mangleAndTestBoxLength(testHierarchy, "trun", 510);
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseInvalidBoxLen) {
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();
    iso14496_12::IsoBmffBoxState failState =
        iso14496_12::BOX_INVALID_BAD_SUBBOX_HEADER;
    uint32_t invLen;


    /* This block tests one path which is associated with "standard" headers
     *  (IsoBox::IsoBoxHdr).  In this case, the box length is smaller than the
     *  header-length.
     */
    {
        EXPECT_TRUE(buildTestFragment(testHierarchy));

        // Length smaller than an iso14496_12::IsoBmffBox::IsoBoxHdr
        invLen = (sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - 1);

        // top node
        mangleAndTestBoxLength(testHierarchy, "moof", invLen, failState);

        // intermediate node
        mangleAndTestBoxLength(testHierarchy, "traf", invLen, failState);

        // leaf node
        mangleAndTestBoxLength(testHierarchy, "trun", invLen, failState);
    }

    /* This block tests a second path associated with the extended header
     *  (IsoBmffBox::IsoBoxExtHdr).  To exercise this path we need to re-craft
     *  our test fragment so that it employs the extended header at top, mid,
     *  and leaf nodes.  Then we can basically re-run the mangleAndTest routines
     *  and the same result should occurr.
     *
     * Length smaller than an IsoBmffBox::IsoBoxExtHdr
     */
    {
        IsoBox *box = NULL;
        EXPECT_TRUE(testHierarchy->findSubBox("moof", box));
        box->setHdrType(IsoBox::EXTENDED_LEN_HDR);
        EXPECT_TRUE(testHierarchy->findSubBox("traf", box));
        box->setHdrType(IsoBox::EXTENDED_LEN_HDR);
        EXPECT_TRUE(testHierarchy->findSubBox("trun", box));
        box->setHdrType(IsoBox::EXTENDED_LEN_HDR);
        testHierarchy->setLengths();

        {
            EXPECT_TRUE(buildTestFragment(testHierarchy));

            invLen = (sizeof(iso14496_12::IsoBmffBox::IsoBoxExtHdr) - 1);

            // top node
            mangleAndTestBoxLength(testHierarchy, "moof", invLen, failState);

            // intermediate node
            mangleAndTestBoxLength(testHierarchy, "traf", invLen, failState);

            // leaf node
            mangleAndTestBoxLength(testHierarchy, "trun", invLen, failState);
        }
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseLongBoxLen) {
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy));

    // length greater than actual box length, not greater than file-size
    {
        // top node
        mangleAndTestBoxLength(testHierarchy, "moof", 31*1024);

        // intermediate node
        mangleAndTestBoxLength(testHierarchy, "traf", 30*1024);

        // leaf node
        mangleAndTestBoxLength(testHierarchy, "trun", 30*1024);
    }

    // length greater than actual file-size
    {
        // top node; For top node like moof, since there is no parent box, the parser would return BOX_INCOMPLETE
        mangleAndTestBoxLength(testHierarchy, "moof", 30*1024*1024, iso14496_12::BOX_INCOMPLETE);

        // intermediate node
        mangleAndTestBoxLength(testHierarchy, "traf", 30*1024*1024);

        // leaf node
        mangleAndTestBoxLength(testHierarchy, "trun", 30*1024*1024);
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseSpecialBoxLengths) {
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();

    /* DASH IsoBmff spec defines two special-case length's:
     *    0: infinite length (consumes to the end of file)
     *    1: extended length field (64-bit)
     */
    {
        // top node
        testSpecialBoxHdrTypes(testHierarchy, "moof", IsoBox::EXTENDED_LEN_HDR);

        // intermediate node
        testSpecialBoxHdrTypes(testHierarchy, "traf", IsoBox::EXTENDED_LEN_HDR);

        // leaf node
        testSpecialBoxHdrTypes(testHierarchy, "trun", IsoBox::EXTENDED_LEN_HDR);
    }

    {
        // top node
        testSpecialBoxHdrTypes(testHierarchy, "mdat", IsoBox::INFINITE_LEN_HDR);

        /* Delete the trailing mdat - this means that the moof box and all it's
         *  subBoxes now abut the end of the frag.  This allows us to naturally
         *  change the boxHdrType without having to fully create special purpose
         *  fragments.
         */
        EXPECT_TRUE(testHierarchy->eraseSubBox("mdat"));

        // deep/nested leaf
        testSpecialBoxHdrTypes(testHierarchy, "tfdt", IsoBox::INFINITE_LEN_HDR);

        // intermediate node
        testSpecialBoxHdrTypes(testHierarchy, "traf", IsoBox::INFINITE_LEN_HDR);

        // top node
        testSpecialBoxHdrTypes(testHierarchy, "moof", IsoBox::INFINITE_LEN_HDR);
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseCornerCaseTests) {
    iso14496_12::IsoBmffBoxState failState =
        iso14496_12::BOX_INVALID_BAD_LENGTH;
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();
    IsoBox *box = NULL;
    EXPECT_TRUE(testHierarchy->findSubBox("trun", box));
    TrunBox *Trun = (TrunBox *)box;

    // Force an underrun on a Trun box
    {
        EXPECT_TRUE(buildTestFragment(testHierarchy));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        uint32_t oldCnt = Trun->readSampleCount();
        Trun->writeSampleCount(oldCnt/2);

        EXPECT_FALSE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.getBoxState() == failState);
        Trun->writeSampleCount(oldCnt);
    }

    // Force a *different* version of an underrun (different path than above)
    {
        Trun->writeBoxLength(sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) + 1);
        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_FALSE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.getBoxState() == failState);
    }

    /* Test the readBoxHeader() failure paths by extending the Node elements by
     *  a smidge less than another header
     */
    {
        EXPECT_TRUE(buildTestFragment(testHierarchy));

        IsoBox *box = NULL;
        uint32_t shrtHdr = sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - 1;
        uint32_t shrtLen = 0;

        // top node
        EXPECT_TRUE(testHierarchy->findSubBox("moof", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "moof", shrtLen, iso14496_12::BOX_INCOMPLETE); // There isnt enough left to even get a header, so incomplete is the best we can do.
        box->writeBoxLength(shrtLen - shrtHdr);

        // intermediate node
        EXPECT_TRUE(testHierarchy->findSubBox("traf", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "traf", shrtLen, iso14496_12::BOX_INCOMPLETE); // There isnt enough left to even get a header, so incomplete is the best we can do.
        box->writeBoxLength(shrtLen - shrtHdr);

            // leaf node
        EXPECT_TRUE(testHierarchy->findSubBox("trun", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "trun", shrtLen, failState);  // As this is the leaf that has been extended, we can detect this.
        box->writeBoxLength(shrtLen - shrtHdr);
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseUnknownBoxName) {
    iso14496_12::IsoBmffBoxGrp moofBoxes;
    iso14496_12::IsoBmffBoxGrp::iterator moofIter;
    iso14496_12::IsoBmffBoxGrp trafBoxes;
    iso14496_12::IsoBmffBoxGrp::iterator trafIter;
    iso14496_12::IsoBmffBoxGrp trunBoxes;
    IsoBox *box = NULL;
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();

    /* These tests are probably pretty shallow - but it's not otherwise clear to
     *  me what we want to be testing.  The net-net is that the parser assumes
     *  that if a box-name isn't known in it's Node table, than it's a
     *  leaf. This means that if I change a current box-name to something known
     *  ... it's just going to be absorbed as a leaf.  For this reason, I'm
     *  going to whittle down the moof box and some children until it's gone.
     *  Each test will check that the parser can deal with embedded and unknown
     *  node's in a known fashion.
     */
    // Mangle a bottom-level leaf node
    {
        EXPECT_TRUE(testHierarchy->findSubBox("tfdt", box));
        box->setBoxName("tdft");
        EXPECT_TRUE(buildTestFragment(testHierarchy));
        iso14496_12::IsoBmffFragment m_fragData1;
        m_fragData1.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData1.parseFragment());

        iso14496_12::Node &parsedHierarchy = m_fragData1.getParsedHierarchy();
        EXPECT_TRUE(parsedHierarchy.getBoxGrp("moof", moofBoxes));
        for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

            EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
            for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

                EXPECT_TRUE((*trafIter)->getBoxGrp("tdft", trunBoxes));
                EXPECT_TRUE(trunBoxes.size() == 1);
            }
        }
    }

    // Mangle a mid-level leaf node
    {
        EXPECT_TRUE(testHierarchy->findSubBox("traf", box));
        box->setBoxName("fart");
        EXPECT_TRUE(buildTestFragment(testHierarchy));
        iso14496_12::IsoBmffFragment m_fragData2;
        m_fragData2.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData2.parseFragment());

        iso14496_12::Node &parsedHierarchy = m_fragData2.getParsedHierarchy();
        EXPECT_TRUE(parsedHierarchy.getBoxGrp("moof", moofBoxes));
        for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

            EXPECT_TRUE((*moofIter)->getBoxGrp("fart", trafBoxes));
        }
    }

    // Mangle a top-level leaf node
    {
        EXPECT_TRUE(testHierarchy->findSubBox("moof", box));
        box->setBoxName("foom");
        EXPECT_TRUE(buildTestFragment(testHierarchy));
        iso14496_12::IsoBmffFragment m_fragData3;
        m_fragData3.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData3.parseFragment());

        iso14496_12::Node &parsedHierarchy = m_fragData3.getParsedHierarchy();
        EXPECT_TRUE(parsedHierarchy.getBoxGrp("foom", moofBoxes));
    }

    delete testHierarchy;
}


TEST_F(IsoBmffBoxParserTest, parseInvalidBoxName) {
    IsoFrag *testHierarchy = buildSimpleTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy));

    // intermediate node
    uint32_t newBoxName = (1)|(2<<8)|(3<<16)|(4<<24);
    mangleAndTestBoxName(testHierarchy, "moof", newBoxName);

    // leaf node
    mangleAndTestBoxName(testHierarchy, "trun", newBoxName);

    delete testHierarchy;
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncrypted) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    int controlDataSampleCount = m_controlData.prepareAvailableSamples();

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t sizeAdded = 0;
    size_t stepSize = m_data.size()/5;
    int totalSampleCount = 0;
    while (sizeAdded < m_data.size()) {
        uint64_t sizeToAdd = porting::min(stepSize, (m_data.size() - sizeAdded));
        m_fragdata.addBuffer(&m_data[sizeAdded], sizeToAdd);
        EXPECT_TRUE(m_fragdata.parseFragment());
        m_fragdata.validateFragment();
        sizeAdded += sizeToAdd;
        int newSampleCount = m_fragdata.prepareAvailableSamples();
        EXPECT_GE(newSampleCount, totalSampleCount);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    EXPECT_EQ(controlDataSampleCount, totalSampleCount);
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncryptedMdatStartedButNoFullSamples) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    int controlDataSampleCount = m_controlData.prepareAvailableSamples();

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t sizeAdded = 0;
    size_t stepSize = m_data.size() - 1783;
    int totalSampleCount = 0;
    while (sizeAdded < m_data.size()) {
        uint64_t sizeToAdd = porting::min(sizeAdded == 0 ? 1783 : stepSize, (m_data.size() - sizeAdded));
        m_fragdata.addBuffer(&m_data[sizeAdded], sizeToAdd);
        EXPECT_TRUE(m_fragdata.parseFragment());
        m_fragdata.validateFragment();
        sizeAdded += sizeToAdd;
        int newSampleCount = m_fragdata.prepareAvailableSamples();
        EXPECT_GE(newSampleCount, totalSampleCount);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    EXPECT_EQ(controlDataSampleCount, totalSampleCount);
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncryptedinTrickModeSingleIDROnlyRequiredDownloaded) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    size_t idrDataSampleCount = m_controlData.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
    EXPECT_EQ(1u, idrDataSampleCount);
    porting::vector<iso14496_12::IDRFrameEntry> controlDataIDRFrames;
    EXPECT_EQ(idrDataSampleCount, m_controlData.getIDRDetails(controlDataIDRFrames));
    size_t controlDataAllSampleCount = m_controlData.prepareAvailableSamples(false);
    EXPECT_EQ(48u, controlDataAllSampleCount);
    porting::vector<iso14496_12::SampleEntry> controlDataAllSamples;
    m_controlData.getAvailableSamples(controlDataAllSamples);
    EXPECT_EQ(controlDataAllSampleCount, controlDataAllSamples.size());
    size_t controlDataIFrameOnlySampleCount = m_controlData.prepareAvailableSamples(true);
    EXPECT_EQ(1u, controlDataIFrameOnlySampleCount);

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t sizeAdded = 0;
    size_t totalSampleCount = 0;
    size_t size[2] = {1783, 17}; // Not enough for the frame, just enough for the first frame, the rest of the file that contains no additional IDRs
    size_t expectedSamples[3] = {               0,                        1,                                1};
    for (int i=0; i < 2; ++i) {
        m_fragdata.addBuffer(&m_data[sizeAdded], size[i]);
        EXPECT_TRUE(m_fragdata.parseFragment(true));
        m_fragdata.validateFragment();
        sizeAdded += size[i];
        EXPECT_GE(m_fragdata.prepareIDRSamples(static_cast<uint32_t>(initSeg->size())), expectedSamples[i]);
        size_t newSampleCount = m_fragdata.prepareAvailableSamples(true);
        EXPECT_GE(newSampleCount, expectedSamples[i]);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    porting::vector<iso14496_12::IDRFrameEntry> IDRFrames;
    EXPECT_EQ(totalSampleCount, m_fragdata.getIDRDetails(IDRFrames));
    porting::vector<iso14496_12::SampleEntry> samples;
    m_fragdata.getAvailableSamples(samples);
    EXPECT_EQ(totalSampleCount, samples.size());
    ASSERT_EQ(controlDataIFrameOnlySampleCount, totalSampleCount);

    // check data matches between full mdat and incremental iframe-only parsing
    for (size_t iframe = 0; iframe < idrDataSampleCount; ++iframe) {
        // control iframe index is one of the available samples
        ASSERT_LT(controlDataIDRFrames[iframe].m_idx, controlDataAllSampleCount);
        // mdat only parsing has same iframe idx
        ASSERT_EQ(controlDataIDRFrames[iframe].m_idx, IDRFrames[iframe].m_idx);
        const iso14496_12::SampleEntry& controlSample = controlDataAllSamples[controlDataIDRFrames[iframe].m_idx];
        const iso14496_12::SampleEntry& fragSample = samples[iframe];
        EXPECT_EQ(controlSample.sampleSC.getLength(), fragSample.sampleSC.getLength());
        EXPECT_EQ(controlSample.sencSample.m_sampleSize, fragSample.sencSample.m_sampleSize);
        EXPECT_EQ(controlSample.sencSample._entries.size(), fragSample.sencSample._entries.size());
        for (size_t e = 0; e < controlSample.sencSample._entries.size(); ++e) {
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfClearData, fragSample.sencSample._entries[e]._bytesOfClearData);
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfEncryptedData, fragSample.sencSample._entries[e]._bytesOfEncryptedData);
        }
        porting::vector<uint8_t> controlSampleBytes;
        ScatterCursor(controlSample.sampleSC).getBytesAsVector(controlSampleBytes);
        porting::vector<uint8_t> fragSampleBytes;
        ScatterCursor(fragSample.sampleSC).getBytesAsVector(fragSampleBytes);
        EXPECT_EQ(controlSampleBytes, fragSampleBytes);
    }
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncryptedinTrickModeMultipleIDRsOnlyRequiredDownloaded) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/Transformers_750-Init.mp4", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/Transformers_750_1.mp4", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    // Not using I-frames only flag, as that assumes the mdat only has the I-frame data
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    size_t idrDataSampleCount = m_controlData.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
    EXPECT_EQ(12u, idrDataSampleCount);
    porting::vector<iso14496_12::IDRFrameEntry> controlDataIDRFrames;
    EXPECT_EQ(idrDataSampleCount, m_controlData.getIDRDetails(controlDataIDRFrames));
    size_t controlDataAllSampleCount = m_controlData.prepareAvailableSamples(false);
    EXPECT_EQ(300u, controlDataAllSampleCount);
    porting::vector<iso14496_12::SampleEntry> controlDataAllSamples;
    m_controlData.getAvailableSamples(controlDataAllSamples);
    EXPECT_EQ(controlDataAllSampleCount, controlDataAllSamples.size());
    size_t controlDataIFrameOnlySampleCount = m_controlData.prepareAvailableSamples(true);
    EXPECT_EQ(12u, controlDataIFrameOnlySampleCount);

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t totalSampleCount = 0;
    const size_t startOfMdat  = 16531;
    size_t IDRmdatOffsets[12] = {8, 1899, 93140, 186963, 280785, 325430, 371426, 376598, 553265, 654874, 745467, 836675};
    size_t IDRSizes[12] = {    124,  502,  3084,   3084,   3084,   4822,   5172,   6016,  12101,  11201,  15639,  12469};

    // First load the metadata, this includes the mdat header
    m_fragdata.addBuffer(&m_data[0], startOfMdat + 8);
    // Using I-frames only flag, as we are only reading the IDR frames into the mdat buffer
    EXPECT_TRUE(m_fragdata.parseFragment(true));
    m_fragdata.validateFragment();
    m_fragdata.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
    size_t newSampleCount = m_fragdata.prepareAvailableSamples(true);
    EXPECT_EQ(0u, newSampleCount);

    for (size_t i=0; i < 12; ++i) {
        m_fragdata.addBuffer(&m_data[startOfMdat + IDRmdatOffsets[i]], IDRSizes[i]);
        EXPECT_TRUE(m_fragdata.parseFragment(true));
        m_fragdata.validateFragment();
        m_fragdata.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
        size_t newSampleCount = m_fragdata.prepareAvailableSamples(true);
        EXPECT_EQ(i+1, newSampleCount);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    porting::vector<iso14496_12::IDRFrameEntry> IDRFrames;
    EXPECT_EQ(totalSampleCount, m_fragdata.getIDRDetails(IDRFrames));
    porting::vector<iso14496_12::SampleEntry> samples;
    m_fragdata.getAvailableSamples(samples);
    EXPECT_EQ(totalSampleCount, samples.size());
    ASSERT_EQ(idrDataSampleCount, totalSampleCount);

    // check data matches between full mdat and incremental iframe-only parsing
    for (size_t iframe = 0; iframe < idrDataSampleCount; ++iframe) {
        // control iframe index is one of the available samples
        ASSERT_LT(controlDataIDRFrames[iframe].m_idx, controlDataAllSampleCount);
        // mdat only parsing has same iframe idx
        ASSERT_EQ(controlDataIDRFrames[iframe].m_idx, IDRFrames[iframe].m_idx);
        const iso14496_12::SampleEntry& controlSample = controlDataAllSamples[controlDataIDRFrames[iframe].m_idx];
        const iso14496_12::SampleEntry& fragSample = samples[iframe];
        EXPECT_EQ(controlSample.sampleSC.getLength(), fragSample.sampleSC.getLength());
        EXPECT_EQ(controlSample.sencSample.m_sampleSize, fragSample.sencSample.m_sampleSize);
        EXPECT_EQ(controlSample.sencSample._entries.size(), fragSample.sencSample._entries.size());
        for (size_t e = 0; e < controlSample.sencSample._entries.size(); ++e) {
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfClearData, fragSample.sencSample._entries[e]._bytesOfClearData);
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfEncryptedData, fragSample.sencSample._entries[e]._bytesOfEncryptedData);
        }
        porting::vector<uint8_t> controlSampleBytes;
        ScatterCursor(controlSample.sampleSC).getBytesAsVector(controlSampleBytes);
        porting::vector<uint8_t> fragSampleBytes;
        ScatterCursor(fragSample.sampleSC).getBytesAsVector(fragSampleBytes);
        EXPECT_EQ(controlSampleBytes, fragSampleBytes);
    }
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncryptedinTrickModeSingleIDRAllDownloaded) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    size_t idrDataSampleCount = m_controlData.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
    EXPECT_EQ(1u, idrDataSampleCount);
    porting::vector<iso14496_12::IDRFrameEntry> controlDataIDRFrames;
    EXPECT_EQ(idrDataSampleCount, m_controlData.getIDRDetails(controlDataIDRFrames));
    size_t controlDataAllSampleCount = m_controlData.prepareAvailableSamples(false);
    EXPECT_EQ(48u, controlDataAllSampleCount);
    porting::vector<iso14496_12::SampleEntry> controlDataAllSamples;
    m_controlData.getAvailableSamples(controlDataAllSamples);
    EXPECT_EQ(controlDataAllSampleCount, controlDataAllSamples.size());
    size_t controlDataIFrameOnlySampleCount = m_controlData.prepareAvailableSamples(true);
    EXPECT_EQ(1u, controlDataIFrameOnlySampleCount);

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t sizeAdded = 0;
    size_t finalSize = m_data.size() - 1800;
    size_t totalSampleCount = 0;
    size_t size[3] = {1783, 17, finalSize}; // Not enough for the frame, just enough for the first frame, the rest of the file that contains no additional IDRs
    size_t expectedSamples[3] = {               0,                        1,                                1};
    for (size_t i=0; i < 3; ++i) {
        m_fragdata.addBuffer(&m_data[sizeAdded], size[i]);
        EXPECT_TRUE(m_fragdata.parseFragment());
        m_fragdata.validateFragment();
        sizeAdded += size[i];
        EXPECT_EQ(1u, m_fragdata.prepareIDRSamples(static_cast<uint32_t>(initSeg->size())));
        size_t newSampleCount = m_fragdata.prepareAvailableSamples(true);
        EXPECT_EQ(expectedSamples[i], newSampleCount);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    porting::vector<iso14496_12::IDRFrameEntry> IDRFrames;
    EXPECT_EQ(totalSampleCount, m_fragdata.getIDRDetails(IDRFrames));
    porting::vector<iso14496_12::SampleEntry> samples;
    m_fragdata.getAvailableSamples(samples);
    EXPECT_EQ(totalSampleCount, samples.size());
    ASSERT_EQ(controlDataIFrameOnlySampleCount, totalSampleCount);

    // check data matches between full mdat and incremental iframe-only parsing
    for (size_t iframe = 0; iframe < idrDataSampleCount; ++iframe) {
        // control iframe index is one of the available samples
        ASSERT_LT(controlDataIDRFrames[iframe].m_idx, controlDataAllSampleCount);
        // mdat only parsing has same iframe idx
        ASSERT_EQ(controlDataIDRFrames[iframe].m_idx, IDRFrames[iframe].m_idx);
        const iso14496_12::SampleEntry& controlSample = controlDataAllSamples[controlDataIDRFrames[iframe].m_idx];
        const iso14496_12::SampleEntry& fragSample = samples[iframe];
        EXPECT_EQ(controlSample.sampleSC.getLength(), fragSample.sampleSC.getLength());
        EXPECT_EQ(controlSample.sencSample.m_sampleSize, fragSample.sencSample.m_sampleSize);
        EXPECT_EQ(controlSample.sencSample._entries.size(), fragSample.sencSample._entries.size());
        for (size_t e = 0; e < controlSample.sencSample._entries.size(); ++e) {
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfClearData, fragSample.sencSample._entries[e]._bytesOfClearData);
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfEncryptedData, fragSample.sencSample._entries[e]._bytesOfEncryptedData);
        }
    }
}

TEST_F(IsoBmffBoxParserTest, progressiveParseEncryptedinTrickModeMultipleIDRsAllDownloaded) {
    /** Control Instance*/
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/Transformers_750-Init.mp4", m_data)) << "Failed to load video0-init.mp4";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/Transformers_750_1.mp4", m_data)) << "Failed to load video0-1.mp4v";
    m_controlData.addBuffer(&m_data[0], m_data.size());
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    size_t idrDataSampleCount = m_controlData.prepareIDRSamples(static_cast<uint32_t>(initSeg->size()));
    EXPECT_EQ(12u, idrDataSampleCount);
    porting::vector<iso14496_12::IDRFrameEntry> controlDataIDRFrames;
    EXPECT_EQ(idrDataSampleCount, m_controlData.getIDRDetails(controlDataIDRFrames));
    size_t controlDataAllSampleCount = m_controlData.prepareAvailableSamples(false);
    EXPECT_EQ(300u, controlDataAllSampleCount);
    porting::vector<iso14496_12::SampleEntry> controlDataAllSamples;
    m_controlData.getAvailableSamples(controlDataAllSamples);
    EXPECT_EQ(controlDataAllSampleCount, controlDataAllSamples.size());
    size_t controlDataIFrameOnlySampleCount = m_controlData.prepareAvailableSamples(true);
    EXPECT_EQ(12u, controlDataIFrameOnlySampleCount);

    LOG_MESSAGE("STARTING PROGRESSIVE");
    // Now we want to test progressive parsing, and also ensure that we end up with the same structure at the end ( no duplicates etc)

    iso14496_12::IsoBmffFragment m_fragdata;
    m_fragdata.addBuffer(&(*initSeg)[0], initSeg->size());

    size_t sizeAdded = 0;
    size_t finalSize = m_data.size() - (16600 + 100);
    size_t totalSampleCount = 0;
    size_t size[3] = {16600, 100, finalSize}; // Not enough for the frame, just enough for the first frame, the rest of the file that contains 11 additional IDRs
    size_t expectedSamples[3] = {               0,                        1,                                12};
    for (size_t i=0; i < 3; ++i) {
        m_fragdata.addBuffer(&m_data[sizeAdded], size[i]);
        EXPECT_TRUE(m_fragdata.parseFragment());
        m_fragdata.validateFragment();
        sizeAdded += size[i];
        EXPECT_EQ(12u, m_fragdata.prepareIDRSamples(static_cast<uint32_t>(initSeg->size())));
        size_t newSampleCount = m_fragdata.prepareAvailableSamples(true);
        EXPECT_EQ(expectedSamples[i], newSampleCount);
        totalSampleCount = newSampleCount;
    }
    EXPECT_TRUE(validateBoxHierarchy(m_fragdata));
    porting::vector<iso14496_12::IDRFrameEntry> IDRFrames;
    EXPECT_EQ(totalSampleCount, m_fragdata.getIDRDetails(IDRFrames));
    porting::vector<iso14496_12::SampleEntry> samples;
    m_fragdata.getAvailableSamples(samples);
    EXPECT_EQ(totalSampleCount, samples.size());
    ASSERT_EQ(controlDataIFrameOnlySampleCount, totalSampleCount);

    // check data matches between full mdat and incremental iframe-only parsing
    for (size_t iframe = 0; iframe < idrDataSampleCount; ++iframe) {
        // control iframe index is one of the available samples
        ASSERT_LT(controlDataIDRFrames[iframe].m_idx, controlDataAllSampleCount);
        // mdat only parsing has same iframe idx
        ASSERT_EQ(controlDataIDRFrames[iframe].m_idx, IDRFrames[iframe].m_idx);
        const iso14496_12::SampleEntry& controlSample = controlDataAllSamples[controlDataIDRFrames[iframe].m_idx];
        const iso14496_12::SampleEntry& fragSample = samples[iframe];
        EXPECT_EQ(controlSample.sampleSC.getLength(), fragSample.sampleSC.getLength());
        EXPECT_EQ(controlSample.sencSample.m_sampleSize, fragSample.sencSample.m_sampleSize);
        EXPECT_EQ(controlSample.sencSample._entries.size(), fragSample.sencSample._entries.size());
        for (size_t e = 0; e < controlSample.sencSample._entries.size(); ++e) {
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfClearData, fragSample.sencSample._entries[e]._bytesOfClearData);
            EXPECT_EQ(controlSample.sencSample._entries[e]._bytesOfEncryptedData, fragSample.sencSample._entries[e]._bytesOfEncryptedData);
        }
        porting::vector<uint8_t> controlSampleBytes;
        ScatterCursor(controlSample.sampleSC).getBytesAsVector(controlSampleBytes);
        porting::vector<uint8_t> fragSampleBytes;
        ScatterCursor(fragSample.sampleSC).getBytesAsVector(fragSampleBytes);
        EXPECT_EQ(controlSampleBytes, fragSampleBytes);
    }
}

TEST_F(IsoBmffBoxParserTest, parseOnlyMoofAndGetIdrs) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/_init.uvv", m_data)) << "Failed to load init.uvv";
    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_controlData;
    m_controlData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/CENC/0.uvv", m_data)) << "Failed to o.uvv";
    m_controlData.addBuffer(&m_data[0], 1713);
    // Normal segment & init parsed together in their entirity
    EXPECT_TRUE(m_controlData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_controlData));
    m_controlData.validateFragment();
    porting::vector<iso14496_12::IDRFrameEntry> iFrameEntries;
    m_controlData.prepareIDRSamples();
    int controlDataSampleCount = m_controlData.getIDRDetails(iFrameEntries);
    EXPECT_EQ(1, controlDataSampleCount);
}



TEST_F(IsoBmffBoxParserTest, Test_getnextIframeNumber) {
    iso14496_12::IsoBmffFragment myFragment;


}


/************************************************************************
 *                          IsoBmffBoxParserTest                        *
 ************************************************************************/
/*
 * NAME ::
 *    IsoBmffBoxParserTest::IsoBmffBoxParserTest() base constructor
 *
 * DESCRIPTION ::
 *    Base initialization of an IsoBmffBoxParserTest reference class
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBmffBoxParserTest::IsoBmffBoxParserTest()
{
    m_goldenHierarchy = buildGoldenBoxHierarchy();
}


/*
 * NAME ::
 *    IsoBmffBoxParserTest::IsoBmffBoxParserTest() base destructor
 *
 * DESCRIPTION ::
 *    Base destruction of an IsoBmffBoxParserTest reference class
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBmffBoxParserTest::~IsoBmffBoxParserTest() {
    delete m_goldenHierarchy;
}

/*
 * NAME ::
 *         buildSimpleTestHierarchy()
 *
 * DESCRIPTION ::
 *    The ISO-BMFF parser unit-tests need to create canned ISO-BMFF
 *  headers in expected combinations.  The process of crafting such a
 *  thing entails crafting the hierarchy (see buildSimpleTestHierarchy()) and
 *  then instantiating that hierarchy (see buildTestFragment).
 *    This routine takes care of constructing the test hierarchy where
 *  there is a simple fragment layout - this is a "most likely" scenario
 *
 * ARGUMENTS ::
 *  None
 *
 * RETURN ::
 *  IsoBox * - pointer to a constructed fragment hierarchy.
 */
IsoFrag *IsoBmffBoxParserTest::buildSimpleTestHierarchy() {
    vIsoBox *topBox   = new vIsoBox;
    vIsoBox *moofBox  = new vIsoBox;
    vIsoBox *trafBox  = new vIsoBox;
    IsoFrag *testFrag = new IsoFrag(topBox);


    topBox->push_back(new IsoBox("styp", 28));
    topBox->push_back(new IsoBox("moof", moofBox));
    {
        moofBox->push_back(new IsoBox("mfhd", 16));
        moofBox->push_back(new IsoBox("traf", trafBox));
        {
            trafBox->push_back(new IsoBox("tfhd", 16));
            uint32_t trnFlags =
                (iso14496_12::Trun::DATA_OFFSET_PRESENT |
                 iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                 iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                 iso14496_12::Trun::SAMPLE_FLAGS_PRESENT |
                 iso14496_12::Trun::SAMPLE_CTO_PRESENT);
            trafBox->push_back(new TrunBox(0, trnFlags, 350));
            trafBox->push_back(new IsoBox("sdtp", 454));
            trafBox->push_back(new IsoBox("tfdt", 16));
        }
    }
    topBox->push_back(new IsoBox("mdat", 51368));

    // Final step - sweep the hierarchy and setup node-length's
    testFrag->setLengths();

    return testFrag;
}



/*
 * NAME ::
 *         buildComplexTestHierarchy()
 *
 * DESCRIPTION ::
 *    The ISO-BMFF parser unit-tests need to create canned ISO-BMFF
 *  headers in expected combinations.  The process of crafting such a
 *  thing entails crafting the hierarchy (see buildSimpleTestHierarchy()) and
 *  then instantiating that hierarchy (see buildTestFragment).
 *    This routine takes care of constructing the a more complex test
 *  hierarchy in which there are multiple same-type moxes
 *
 * ARGUMENTS ::
 *  None
 *
 * RETURN ::
 *  IsoBox * - pointer to a constructed fragment hierarchy.
 */
IsoFrag *IsoBmffBoxParserTest::buildComplexTestHierarchy() {
    vIsoBox *topBox   = new vIsoBox;
    vIsoBox *moofBox0 = new vIsoBox;
    vIsoBox *moofBox1 = new vIsoBox;
    vIsoBox *trafBox0 = new vIsoBox;
    vIsoBox *trafBox1 = new vIsoBox;
    IsoFrag  *testFrag = new IsoFrag(topBox);


    topBox->push_back(new IsoBox("styp", 28));
    topBox->push_back(new IsoBox("moof", moofBox0));
    {
        moofBox0->push_back(new IsoBox("mfhd", 16));
        moofBox0->push_back(new IsoBox("traf", trafBox0));
        {
            trafBox0->push_back(new IsoBox("tfhd", 16));
            uint32_t trnFlags =
                (iso14496_12::Trun::DATA_OFFSET_PRESENT |
                 iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                 iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                 iso14496_12::Trun::SAMPLE_FLAGS_PRESENT |
                 iso14496_12::Trun::SAMPLE_CTO_PRESENT);
            trafBox0->push_back(new TrunBox(0, trnFlags, 300));
            trafBox0->push_back(new IsoBox("sdtp", 454));
            trafBox0->push_back(new IsoBox("tfdt", 16));
        }
    }
    topBox->push_back(new IsoBox("mdat", 51368));
    topBox->push_back(new IsoBox("moof", moofBox1));
    {
        moofBox1->push_back(new IsoBox("mfhd", 16));
        moofBox1->push_back(new IsoBox("traf", trafBox1));
        {
            trafBox1->push_back(new IsoBox("tfhd", 16));
            uint32_t trnFlags =
                (iso14496_12::Trun::DATA_OFFSET_PRESENT |
                 iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                 iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                 iso14496_12::Trun::SAMPLE_FLAGS_PRESENT |
                 iso14496_12::Trun::SAMPLE_CTO_PRESENT);
            trafBox1->push_back(new TrunBox(0, trnFlags, 165));
            trafBox1->push_back(new IsoBox("sdtp", 454));
            trafBox1->push_back(new IsoBox("tfdt", 16));
        }
    }
    topBox->push_back(new IsoBox("mdat", 12842));

    // Final step - sweep the hierarchy and setup node-length's
    testFrag->setLengths();

    return testFrag;
}


/*
 * NAME ::
 *         buildTestFragment()
 *
 * DESCRIPTION ::
 *    The ISO-BMFF parser unit-tests need to create canned ISO-BMFF
 *  headers in expected combinations.  The process of crafting such a
 *  thing entails crafting the hierarchy (see buildSimpleTestHierarchy()) and
 *  then instantiating that hierarchy (see buildTestFragment).
 *    This routine takes care of building out a pre-generated hierarchy.
 *  This means that it pre-allocates the buffer space needed to fit the
 *  required buffer, then it calls the (recursive) routine's to write
 *  out the needed box data.
 *
 * ARGUMENTS ::
 *    IsoFrag *&testHierarchy - Pointer to a constructed hierarchy.
 *
 * RETURN ::
 *  bool - true of the hierarchy built out correctly, false otherwise.
 */
bool IsoBmffBoxParserTest::buildTestFragment(IsoFrag *boxHierarchy) {
    m_data.resize(boxHierarchy->getBoxLength());
    boxHierarchy->reset();

    if (!boxHierarchy->build(&m_data[0], m_data.size())) {
        boxHierarchy->clearBuilt();
        return false;
    }

    boxHierarchy->setBuilt();

    return true;
}


/*
 * NAME ::
 *         mangleAndTestBoxLength()
 *
 * DESCRIPTION ::
 *    Given a desired boxName and a constructed & built tree, find and
 *  mangle the box length for a node and a leaf.  The mangled length is
 *  passed in from the caller.
 *    In brief - this is a helper routine to locate a box in a test
 *  file (in memory), mangle that boxes length, test that box, and if
 *  the test is OK than undo the mangle and return to caller.
 *
 * ARGUMENTS ::
 *    IsoBox *&testHierarchy - Reference to a pointer to a constructed and
 *                   built test hierarchy
 *    const char *name - a "name" to be found in testHierarchy
 *    uint32_t  newLen - newLen to be written into the box in memory.
 *
 * RETURN ::
 *  None
 */
void IsoBmffBoxParserTest::mangleAndTestBoxLength(
                                      IsoFrag *&testHierarchy,
                                      const char *name,
                                      uint32_t newLen,
                                      iso14496_12::IsoBmffBoxState failState) {
    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(testHierarchy->isBuilt());

    IsoBox *box = NULL;
    EXPECT_TRUE(testHierarchy->findSubBox(name, box));

    uint32_t oldLen = (uint32_t)box->readBoxLength();
    box->writeBoxLength(newLen);

    m_fragData.parseFragment(); // failing is a much greyer area now that we are doing partial parsing
    EXPECT_TRUE(m_fragData.getBoxState() == failState);

    box->writeBoxLength(oldLen);
}


/*
 * NAME ::
 *         mangleAndTestBoxName()
 *
 * DESCRIPTION ::
 *    Given a desired boxName and a constructed & built tree, find and
 *  mangle the boxName for a node and a leaf.  The mangled name is
 *  passed in from the caller.
 *    In brief - this is a helper routine to locate a box in a test
 *  file (in memory), mangle that boxes name, test that box, and if
 *  the test is OK than undo the mangle and return to caller.
 *
 * ARGUMENTS ::
 *    IsoBox *&testHierarchy - Reference to a pointer to a constructed and
 *                   built test hierarchy
 *    const char *name - a "name" to be found in testHierarchy
 *    uint32_t newType - boxHdr->name[4] is union's to boxHdr->type.  This
 *                       uint32_t is a convenience for setting the new
 *                       name
 *
 * RETURN ::
 *  None
 */
void IsoBmffBoxParserTest::mangleAndTestBoxName(IsoFrag *&testHierarchy,
                                                const char *name,
                                                uint32_t newType) {
    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());
    iso14496_12::IsoBmffBoxState failState =
                                    iso14496_12::BOX_INVALID_BAD_SUBBOX_HEADER;

    EXPECT_TRUE(testHierarchy->isBuilt());

    IsoBox *box = NULL;
    EXPECT_TRUE(testHierarchy->findSubBox(name, box));

    uint32_t oldName = box->readBoxName();
    box->writeBoxName(newType);

    EXPECT_FALSE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.getBoxState() == failState);

    box->writeBoxName(oldName);
}


/*
 * NAME ::
 *         testSpecialBoxHdrTypes()
 *
 * DESCRIPTION ::
 *    The IsoBmff format includes provisions for at least three box
 * header-types.  The steps needed to check our parsing support for these
 * headers is consolidated into this method.  Convert a given box's header-type
 * to a new type, rebuild the fragment, parse the resulting fragment and
 * validate the results.  When done, restore the original header type.
 *
 * ARGUMENTS ::
 *    IsoBox *&testHierarchy - Reference to a pointer to a constructed and
 *                   built test hierarchy
 *    const char *name - a "name" to be found in testHierarchy
 *    eBoxHdrType newHdrType - The desired hdrType for this test.
 *
 * RETURN ::
 *  None
 */
void IsoBmffBoxParserTest::testSpecialBoxHdrTypes(
                                              IsoFrag *&testHierarchy,
                                              const char *name,
                                              IsoBox::eBoxHdrType newHdrType) {
    IsoBox *box = NULL;
    EXPECT_TRUE(testHierarchy->findSubBox(name, box));
    box->setHdrType(newHdrType);
    testHierarchy->setLengths();

    EXPECT_TRUE(buildTestFragment(testHierarchy));
    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    box->setHdrType(IsoBox::NORMAL_HDR);
}


/*
 * NAME ::
 *         IsoBmffBoxParserTest::testIncrementAndDecrement()
 *
 * DESCRIPTION ::
 *    This method provides a central routine for verifying the methods
 * responsible for accessing and moving around the data buffer(s)
 *
 * ARGUMENTS ::
 *    ScatterCursor &sc - ref to a cursor describing discontiguous memory
 *    uint8_t     *data - the data buffer being described by the bufferAccessor
 *    uint64_t     size - the size of the aforementioned data buffer
 *
 * RETURN ::
 *    bool - it tested out OK.
 */
bool IsoBmffBoxParserTest::testIncrementAndDecrement(
                                                iso14496_12::ScatterCursor &sc,
                                                uint8_t* data,
                                                uint64_t size) {

    unsigned szRd = sizeof(uint8_t);
    uint32_t idx = 0;
    uint64_t scByte;
    uint64_t daByte;

    for (szRd=sizeof(uint8_t); szRd<=sizeof(uint64_t); szRd*=2) {
        for (idx=0; (idx<size) && ((size-idx)>=szRd); idx+=szRd) {
            scByte = ((szRd==sizeof(uint8_t))?sc.get8(szRd):
                      (szRd==sizeof(uint16_t))?sc.get16(szRd):
                      (szRd==sizeof(uint32_t))?sc.get32(szRd):
                      sc.get64(szRd));

            daByte = 0;
            for (uint32_t bt=0; bt<szRd; ++bt) {
                daByte <<= 8;
                daByte |= data[idx+bt];
            }

            if (daByte != scByte) {
                return false;
            }
        }

        sc.move(-((int)szRd));

        for (idx-=szRd; idx>0; idx-=szRd) {
            scByte = ((szRd==sizeof(uint8_t))?sc.get8(-((int)szRd)):
                      (szRd==sizeof(uint16_t))?sc.get16(-((int)szRd)):
                      (szRd==sizeof(uint32_t))?sc.get32(-((int)szRd)):
                      sc.get64(-((int)szRd)));

            daByte = 0;
            for (uint32_t bt=0; bt<szRd; ++bt) {
                daByte <<= 8;
                daByte |= data[idx+bt];
            }

            if (daByte != scByte) {
                return false;
            }
        }
    }

    return true;
}


/*
 * NAME ::
 *         validateDefaultAuData
 *
 * DESCRIPTION ::
 *   Validate default AU sample data contained in TFHD and TREX boxes
 *
 * ARGUMENTS ::
 *    uint32_t expTracks      - integer number (1 or 2) equal to expected trackID
 *    IsoBmffFragment &frag   - reference to the frag in question
 *    AccessUnitSample &expAu - reference to expected TFHD AU
 *    AccessUnitSample &expAu - reference to expected TREX AU
 *
 * RETURN ::
 *    bool - true if the THFD and TREX boxes exist and contain decipherable
 *           false otherwise
 */
bool IsoBmffBoxParserTest::validateDefaultAuData(
                                   uint32_t expTracks,
                                   iso14496_12::IsoBmffFragment &frag,
                                   iso14496_12::AccessUnitSample &expTfhdDefAu,
                                   iso14496_12::AccessUnitSample &expTrexDefAu)
{
    bool retVal = false;

    iso14496_12::IsoBmffBoxGrp boxGrp;

    /* Validate the Track Fragment Header. This is a mandatory box whose
     * existence has already been checked during fragment validation. In
     * this routine we'll make sure that the extracted data is sane and
     * clean.
     */
    iso14496_12::IsoBmffBoxHier tfhdHier = porting::list_of<porting::string>("moof")("traf")("tfhd");
    iso14496_12::Node &parsedHierarchy = frag.getParsedHierarchy();
    if (parsedHierarchy.getBoxGrp(tfhdHier, boxGrp)) {
        iso14496_12::Tfhd &tfhdBox = *(iso14496_12::Tfhd *)(boxGrp[0].get());

        EXPECT_TRUE(tfhdBox.getTrackID() == expTracks);
        EXPECT_TRUE(tfhdBox.getDataOffset() == 0);
        EXPECT_TRUE(tfhdBox.getDescriptionIndex() == 0);

        iso14496_12::AccessUnitSample au;
        retVal = tfhdBox.getDefaultAuSample(au);
        EXPECT_TRUE(retVal) << "Failed to extract a valid TFHD Default AU";
        if (retVal == true) {
            EXPECT_TRUE(expTfhdDefAu == au) << "Default AU sample from TFHD "
                                               "differed from expected";
        }
    }

    /* Validate the Track Extension box. Just as with the Track Fragment
     * header, This is a mandatory box whose existence has already been
     * checked during fragment validation. In this routine we'll make sure
     * that the extracted data is sane and clean.
     */
    iso14496_12::IsoBmffBoxHier trexHier = porting::list_of<porting::string>("moov")("mvex")("trex");
    if ((retVal == true) && parsedHierarchy.getBoxGrp(trexHier, boxGrp)) {
        iso14496_12::Trex &trexBox = *(iso14496_12::Trex *)(boxGrp[0].get());

        EXPECT_TRUE(trexBox.getTrackID() == expTracks);
        EXPECT_TRUE(trexBox.getDescriptionIndex() == 1);

        iso14496_12::AccessUnitSample au;
        retVal = trexBox.getDefaultAuSample(au);
        EXPECT_TRUE(retVal) << "Failed to extract a valid TREX Default AU";
        if (retVal) {
            EXPECT_TRUE(expTrexDefAu == au) << "Default AU sample from TREX "
                                               "differed from expected";
        }
    }

    return retVal;
}


/*
 * NAME ::
 *         validateMoofMdatData
 *
 * DESCRIPTION ::
 *   Validate basic operation of the trun iterator. This entity is used to walk
 *   a sample list that might or might not appear in a fragment. In the case of
 *   our current test fragment it exists and all optional fields are
 *   present. When it is present, the trun au iterator is utilized by the
 *   fragment au iterator as the most specific au sample data available. It
 *   therefore forms the foundation (when available) for au sample data.
 *
 * ARGUMENTS ::
 *    IsoBmffFragment &frag   - reference to the frag in question
 *    AccessUnitSample &expAu - reference to AU - m_ctlFlags tells us what
 *                              fields to expect
 *
 * RETURN ::
 *    bool - true if the iterators and container data all checks out
 *           false otherwise
 */
bool IsoBmffBoxParserTest::validateMoofMdatData(
                                      iso14496_12::IsoBmffFragment &frag,
                                      iso14496_12::AccessUnitSample &expFields)
{
    bool retVal = true;

    uint32_t trunAuDuration = 0;
    uint32_t trunAuSize = 0;
    uint32_t runSumDuration = 0;
    uint32_t runSumSize = 0;

    iso14496_12::IsoBmffBoxHier trunHier =
                         porting::list_of<porting::string>("moof")("traf")("trun");
    iso14496_12::IsoBmffBoxGrp boxGrp;

    iso14496_12::Node &parsedHierarchy = frag.getParsedHierarchy();
    bool trunFound = parsedHierarchy.getBoxGrp(trunHier, boxGrp);
    EXPECT_TRUE(trunFound);
    if (trunFound) {
        iso14496_12::Trun &trunBox = *(iso14496_12::Trun *)(boxGrp[0].get());

        trunAuDuration = static_cast<uint32_t>(trunBox.getAuTotalDuration());
        trunAuSize     = static_cast<uint32_t>(trunBox.getAuTotalBytes());

        iso14496_12::Trun::AuIterator trunAuIter = trunBox.begin();
        iso14496_12::Trun::AuIterator trunAuIterEnd = trunBox.end();

        EXPECT_TRUE(trunAuIter.atStart()) << "trun AU iterator begin()."
                                             "\"atStart()\" malfunction";
        EXPECT_FALSE(trunAuIter.atEnd()) << "trun AU iterator begin()."
                                            "\"atEnd()\" malfunction";
        EXPECT_FALSE(trunAuIterEnd.atStart()) << "trun AU iterator end()."
                                                 "\"atStart()\" malfunction";
        EXPECT_TRUE(trunAuIterEnd.atEnd()) << "trun AU iterator end()."
                                              "\"atEnd()\" malfunction";

        for (; (trunAuIter != trunAuIterEnd) && (retVal == true); ++trunAuIter) {
            /* Verify that expected fields are set as expected. These set fields
             * are all qualified by an expected field variable.
             */
            if ((expFields.size     && !trunAuIter.size) ||
                (expFields.duration && !trunAuIter.duration) ||
                (expFields.cto      && !trunAuIter.cto)) {
                retVal = false;

            } else if (trunAuIter.atStart()) {
                if ( (trunBox.getHeaderFlags() & trunBox.FIRST_SAMPLE_FLAGS_PRESENT) &&
                        (!trunAuIter.flags) ) {
                    retVal = false;
                }

            } else if (expFields.flags    && !trunAuIter.flags) {
                    retVal = false;

            }

            if (retVal == false) {
                EXPECT_TRUE(false) << "not all expected trun AU entries are set!";
            } else {
                /* Sum up duration and size - these need to corroberate with the
                 * values that were accumulated during TRUN box creation
                 */
                runSumDuration += trunAuIter.duration();
                runSumSize     += trunAuIter.size();
            }
        }
        /* Validate iterator sums against TRUN creation sums */
        EXPECT_EQ(runSumDuration, trunAuDuration);
        EXPECT_EQ(runSumSize, trunAuSize);

        EXPECT_FALSE(trunAuIter.atStart()) << "trun AU iterator auto-increment "
                                              "to end \"atStart()\" malfunction";
        EXPECT_TRUE(trunAuIter.atEnd()) << "trun AU iterator auto-increment to "
                                           "end \"atEnd()\" malfunction";

        /* Check if the trun's AU iterator can sustain an overincrement without
         * blowing up.
         */
        ++trunAuIter;

        /* Re-check atStart() and atEnd() to make sure the iterator's still
         * working
         */
        EXPECT_FALSE(trunAuIter.atStart()) << "trun AU iterator auto-increment "
                                              "to end \"atStart()\" malfunction";
        EXPECT_TRUE(trunAuIter.atEnd()) << "trun AU iterator auto-increment to "
                                           "end \"atEnd()\" malfunction";

        /* Rewind the trun AU iterator to make sure we're re-winding the same
         * data
         */
        do {
            --trunAuIter;
            /* re-verify that expected fields are set as expected. These set
             * fields are all qualified by an expected field variable.
             */
            if ((expFields.size     && !trunAuIter.size) ||
                (expFields.duration && !trunAuIter.duration) ||
                (expFields.cto      && !trunAuIter.cto)) {
                retVal = false;

            } else if (trunAuIter.atStart()) {
                if ( (trunBox.getHeaderFlags() & trunBox.FIRST_SAMPLE_FLAGS_PRESENT) &&
                        (!trunAuIter.flags) ) {
                    retVal = false;
                }

            } else if (expFields.flags    && !trunAuIter.flags) {
                    retVal = false;

            }

            if (retVal == false) {
                EXPECT_TRUE(false) << "not all expected trun AU entries are set!";
            } else {
                /* Sum up duration and size - these need to corroberate with the
                 * values that were accumulated during TRUN box creation
                 */
                runSumDuration -= trunAuIter.duration();
                runSumSize     -= trunAuIter.size();
            }
        } while (!trunAuIter.atStart());

        /* Check if the trun's AU iterator can sustain an underincrement without
         * blowing up.
         */
        --trunAuIter;

        EXPECT_EQ(runSumDuration, 0U);
        EXPECT_EQ(runSumSize, 0U);
    }

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = frag.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = frag.end();

    if (fragAuIter != fragAuIterEnd) {
        iso14496_12::AccessUnitSample &auSample = fragAuIter;
        iso14496_12::IsoCodec *auCodec = auSample.getCodec();
        switch (auCodec->getFourCC()) {
        case 0xBAADFACE:
            EXPECT_TRUE(false) << "Default IsoCodec detected!";
            break;
        case iso14496_12::IsoAvcCCodec::FOURCC:
        case iso14496_12::IsoHvcCCodec::FOURCC:
        case (('M'<<24) | ('P'<<16) | ('4'<<8) | 'A'):
            break;
        default:
            EXPECT_TRUE(false) << "Unknown codec type detected (" <<
                auCodec->getFourCC() << ")";
            break;
        }
    }

    for (; (fragAuIter != fragAuIterEnd) && (retVal == true); ++fragAuIter) {
        /* Expected fields can differ between the TRUN AU and the FRAG AU
         * because of the addition of default entries.  Because of this we can't
         * use the same expected field variable.  Instead, for the FRAG we just
         * want to make sure that duration and size are set as these are the
         * most critical fields for what we need to do.
         */
        if (!fragAuIter.size || !fragAuIter.duration) {
            EXPECT_TRUE(false) << "not all required AU entries are set!";
            retVal = false;

        } else {
            iso14496_12::AccessUnitSample &auSample = fragAuIter;
            iso14496_12::IsoCodec *auCodec = auSample.getCodec();
            {
                uint64_t auSize       = auSample.size();
                uint32_t auDuration   = auSample.duration();
                iso14496_12::ScatterCursor auCursor(auSample.getAuCursor());

                runSumDuration += auDuration;
                runSumSize     += static_cast<uint32_t>(auSize);

                EXPECT_TRUE(auSize == auCursor.getRemainingBytes());
                uint32_t startCodeLen = auCodec->getStartCodeLen();
                if (startCodeLen > 0) {
                    while (auCursor.getRemainingBytes() > 0) {
                        uint32_t nalLen = auCursor.get32(startCodeLen);
                        nalLen >>= ((4-startCodeLen)*8);

                        if (auCursor.getRemainingBytes() < nalLen) {
                            EXPECT_TRUE(false) << "Encountered a bad NAL length,"
                                " Remaining bytes(" << auCursor.getRemainingBytes() <<
                                "), NAL length(" << nalLen << ")";
                            break;
                        }

                        uint32_t nalType = auCodec->getNalType(auCursor);
                        EXPECT_LE(nalType, static_cast<uint32_t>(iso14496_12::IsoCodec::VALID_NAL)) <<
                                     "Encountered an unknown NAL type byte(" << nalType << ")";
                        auCursor.move(nalLen);
                    }
                }
            }
        }
    }

    /* If trun duration isn't set than we're relying on the default au entries
     * in either the TREX or TFHD boxes.  Assuming these are setup, than our
     * duration from the TRUN entries will be 0, but the fragment duration will
     * be (>0)
     */
    if (0 != trunAuDuration) {
        EXPECT_TRUE((runSumDuration == trunAuDuration));
    } else {
        EXPECT_TRUE((runSumDuration > 0));
    }

    EXPECT_EQ(runSumSize, trunAuSize);

    return retVal;
}


/************************************************************************
 *                            Private Methods                           *
 ************************************************************************/

/*
 * NAME ::
 *         buildGoldenBoxHierarchy()
 *
 * DESCRIPTION ::
 *    Part of the unit testing for the ISO-BMFF parser is to assure that
 *  the parser output correctly represents the input file.  This means
 *  that the unit test should verify that with a known-good input, the
 *  parsed output is also known-good.  This routine is responsible for
 *  part of that verification process.  It's intent is to scrub the
 *  nodal and hierarchical relationship between each box and it's parents
 *  and children to make sure they are all in happy allignment.
 *
 * ARGUMENTS ::
 *  None
 *
 * RETURN ::
 *    IsoBox *frag - a pointer to a top-level IsoBox struct.  This entry
 *                   is a top-level node to the golden hierarchy and has
 *                   as it's children all possible (or a reasonable facimile
 *                   therein) node and leaf elements in correct order.
 */
//#define DREF_IS_NODE
#include "IsoBmffBoxParserTestInfraVerifier.h"
IsoFrag *IsoBmffBoxParserTest::buildGoldenBoxHierarchy() {

    vIsoBox *topBoxes = new vIsoBox;
    vIsoBox *trafBoxes = new vIsoBox;
    vIsoBox *moofBoxes = new vIsoBox;
    vIsoBox *mfraBoxes = new vIsoBox;
    vIsoBox *mp4aBoxes = new vIsoBox;
    vIsoBox *hvc1Boxes = new vIsoBox;
    vIsoBox *hev1Boxes = new vIsoBox;
    vIsoBox *stblBoxes = new vIsoBox;
#ifdef DREF_IS_NODE
    vIsoBox *drefBoxes = new vIsoBox;
#endif
    vIsoBox *dinfBoxes = new vIsoBox;
    vIsoBox *minfBoxes = new vIsoBox;
    vIsoBox *mdiaBoxes = new vIsoBox;
    vIsoBox *mvexBoxes = new vIsoBox;
    vIsoBox *trakBoxes = new vIsoBox;
    vIsoBox *moovBoxes = new vIsoBox;
    vIsoBox *stsdBoxes = new vIsoBox;
    vIsoBox *avc1Boxes = new vIsoBox;
    IsoFrag *frag = new IsoFrag(topBoxes);

    /* Build the hierarchy for each box-level that can [resonably] be expected
     *  to appear.  Order is important as it's *also* checked.
     *
     * NOTE that in the current (aka "first") iteration I'm *not* adding in the
     *      length entries for the goldenHierarchy stuff.  If we ever need to
     *      *build* one of these monsters it would still work ... but the
     *      length's would be weird.
     */
    topBoxes->push_back(new IsoBox("ftyp", 16));
    topBoxes->push_back(new IsoBox("styp", 16));
    topBoxes->push_back(new IsoBox("free", 16));
    topBoxes->push_back(new IsoBox("mfra", mfraBoxes));

    IsoBox *tmpBox;
    tmpBox = new IsoBox("sidx", 16);
    topBoxes->push_back(tmpBox);

    tmpBox = new IsoBox("moov", moovBoxes);
    tmpBox->addPredecessor("ftyp");
    topBoxes->push_back(tmpBox);

    tmpBox = new IsoBox("moof", moofBoxes);
    topBoxes->push_back(tmpBox);

    tmpBox = new IsoBox("mdat", 16);
    tmpBox->addPredecessor("moof", IsoBoxPred::MATCH);
    topBoxes->push_back(tmpBox);

    {   // top->moov boxes
        moovBoxes->push_back(new IsoBox("mvhd", 16));
        moovBoxes->push_back(new IsoBox("iods", 16));
        moovBoxes->push_back(new IsoBox("mvex", mvexBoxes));
        moovBoxes->push_back(new IsoBox("trak", trakBoxes));
        {   // top->moov->trak boxes
            trakBoxes->push_back(new IsoBox("tkhd", 16));
            trakBoxes->push_back(new IsoBox("mdia", mdiaBoxes));
            {   // top->moov->trak->mdia boxes
                mdiaBoxes->push_back(new IsoBox("mdhd", 16));
                mdiaBoxes->push_back(new IsoBox("hdlr", 16));
                mdiaBoxes->push_back(new IsoBox("minf", minfBoxes));
                {   // top->moov->trak->mdia->minf boxes
                    minfBoxes->push_back(new IsoBox("nmhd", 16));
                    minfBoxes->push_back(new IsoBox("smhd", 16));
                    minfBoxes->push_back(new IsoBox("vmhd", 16));
                    minfBoxes->push_back(new IsoBox("dinf", dinfBoxes));
                    minfBoxes->push_back(new IsoBox("stbl", stblBoxes));
                    {   // top->moov->trak->mdia->minf->dinf boxes
#ifdef DREF_IS_NODE
                        dinfBoxes->push_back(new IsoBox("dref", drefBoxes));
                        {   // top->moov->trak->mdia->minf->dinf->dref boxes
                            drefBoxes->push_back(new IsoBox("url ", 16));
                        }
#else
                        dinfBoxes->push_back(new IsoBox("dref", 16));
#endif
                    }
                    {   // top->moov->trak->mdia->minf->stbl boxes
                        stblBoxes->push_back(new IsoBox("stts", 16));
                        stblBoxes->push_back(new IsoBox("ctts", 16));
                        stblBoxes->push_back(new IsoBox("stsd", stsdBoxes));
                        {
                            // top->moov->trak->mdia->minf->stbl->stsd boxes
                            stsdBoxes->push_back(new IsoBox("mp4a",mp4aBoxes));
                            stsdBoxes->push_back(new IsoBox("avc1",avc1Boxes));
                            stsdBoxes->push_back(new IsoBox("hvc1",hvc1Boxes));
                            stsdBoxes->push_back(new IsoBox("hev1",hev1Boxes));
                            {
                                // top->moov->trak->mdia->minf->stbl->stsd->avc1 boxes
                                avc1Boxes->push_back(new IsoBox("avcC",16));
                                // top->moov->trak->mdia->minf->stbl->stsd->mp4a boxes
                                mp4aBoxes->push_back(new IsoBox("esds", 16));
                                // top->moov->trak->mdia->minf->stbl->stsd->hvc1 boxes
                                hvc1Boxes->push_back(new IsoBox("hvcC", 16));
                                // top->moov->trak->mdia->minf->stbl->stsd->hev1 boxes
                                hev1Boxes->push_back(new IsoBox("hvcC", 16));
                            }
                            stsdBoxes->push_back(new IsoBox("btrt",16));
                            stsdBoxes->push_back(new IsoBox("uri ",16));
                            stsdBoxes->push_back(new IsoBox("uriI",16));
                            stsdBoxes->push_back(new IsoBox("pasp",16));
                            stsdBoxes->push_back(new IsoBox("clap",16));
                            stsdBoxes->push_back(new IsoBox("colr",16));
                        }
                        stblBoxes->push_back(new IsoBox("stsc", 16));
                        stblBoxes->push_back(new IsoBox("stsz", 16));
                        stblBoxes->push_back(new IsoBox("stco", 16));
                    }
                }
            }
        }
        {   // top->moov->mvex boxes
            mvexBoxes->push_back(new IsoBox("trex", 16));
            mvexBoxes->push_back(new IsoBox("mehd", 16));
        }
    }
    {   // top->moof boxes
        moofBoxes->push_back(new IsoBox("mfhd", 16));
        moofBoxes->push_back(new IsoBox("traf", trafBoxes));
        moofBoxes->push_back(new IsoBox("sdt ", 16));
        {   // top->moof->sdt boxes
            trafBoxes->push_back(new IsoBox("tfhd", 16));
            uint32_t trnFlags =
                (iso14496_12::Trun::DATA_OFFSET_PRESENT |
                 iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                 iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                 iso14496_12::Trun::SAMPLE_FLAGS_PRESENT |
                 iso14496_12::Trun::SAMPLE_CTO_PRESENT);
            trafBoxes->push_back(new TrunBox(0, trnFlags, 300));
            trafBoxes->push_back(new IsoBox("sdtp", 16));
            trafBoxes->push_back(new IsoBox("tfdt", 16));
            trafBoxes->push_back(new IsoBox("senc", 16));
            trafBoxes->push_back(new IsoBox("tfeh", 16));
        }
    }
    {   // top->mfra box
        mfraBoxes->push_back(new IsoBox("mfra", 16));
    }

    return frag;
}


/*
 * NAME ::
 *         validateBox
 *
 * DESCRIPTION ::
 *   Given a IsoBmffBoxLevel from a parsed IsoBmff fragment, verify that the
 * boxes are correctly placed in a hierarchical relationship to one another.
 * This method is recursive, and will drive down to all sub-levels, in order to
 * assure that the full tree structure is correctly setup.
 *
 *  NOTE that this assumes the original fragment is correctly formed and
 *       parsable.  In the case of the tests in this file, the input fragments
 *       are either pre-formed (and valid) or they are specifically created to
 *       exercise certain capabilities in the parser.
 *
 * ARGUMENTS ::
 *    vIsoBox *ghBoxCandidates - golden hierarchy candidates for the current box
 *
 *                               level
 *    porting::string     name - name for the current box
 *    IsoBmffBoxLevel   *bxLvl - Pointer to the current boxes subLevel class
 *
 * RETURN ::
 *    bool - true if the box validates else false
 */
bool IsoBmffBoxParserTest::validateBox(
                                     vIsoBox *ghBoxCandidates,
                                     const porting::string &name,
                                     const iso14496_12::IsoBmffBoxLevel *bxLvl) {
    /* First check to see if either pointer is NULL - indicates a leaf */
    if ((NULL == ghBoxCandidates) || (NULL == bxLvl)) {

        /* If both entries agree, than this box is OK as a leaf else we've got
         *  a hierarchical error ... a leaf that's really supposed to be a
         *  node (or a node without any children)
         */
        if ((void *)ghBoxCandidates != (void *)bxLvl) {
            return false;
        }

    } else {

        /* We're at an intermediate node - continue to parse and to check
         *  the subBox hierarchy
         */

        iso14496_12::IsoBmffBoxLevel::const_iterator bxLvlIter;
        for (bxLvlIter=bxLvl->begin(); bxLvlIter<bxLvl->end(); ++bxLvlIter) {
            const porting::string   &boxName = bxLvlIter->first;

            IsoBox        *ghMatchedBox;
            // Find a GH box candidates that matches the parsed box
            // Don't fail here if we don't find a match, could just be an unrecognized
            // codec specific box.  Just treat it as a leaf and move on.  Box
            // specific validators can be written to catch errors
            if (!ghFindCandidateBox(ghBoxCandidates, boxName, ghMatchedBox)) {
                return true;
            }

            /* We've identified a candidate match from the list of available
             *  options.  Some boxes have predecessor requirements - run any of
             *  the required rules, fail out if any don't pass.
             */
            if (!ghCheckPredecessors(ghMatchedBox, bxLvl, bxLvlIter)) {
                return false;
            }

            /* We found a matching GH box - drive down through any sub-boxes and
             *  make sure they are correctly setup as well.  This is the
             *  recursive part, so if any sub-boxes fail we'll return that
             *  status to the caller.
             */
            const iso14496_12::IsoBmffBoxGrp &bxGrp = bxLvlIter->second;
            iso14496_12::IsoBmffBoxGrp::const_iterator bxGrpIter;
            iso14496_12::IsoBmffBox *vmBox;
            for (bxGrpIter=bxGrp.begin(); bxGrpIter<bxGrp.end(); ++bxGrpIter) {
                vmBox = const_cast<iso14496_12::IsoBmffBox*>((*bxGrpIter).get());
                if (validateBox(ghMatchedBox->getSubLevel(),
                                boxName,
                                vmBox->getSubLevel()) != true) {
                    // a box failed ... return status to caller.
                    return false;
                }
            }
        }
    }

    return true;
}


/*
 * NAME ::
 *         ghCheckPredecessors
 *
 * DESCRIPTION ::
 *  This method is *very* likely to need to change as our understanding of
 * IsoBmff box hierarchy and interrelations changes.  At this time there's only
 * a couple of requirements that we're aware of, and they all fall into the
 * category of "if box A is there, than box B had better have been there before
 * it".  This is a *very* shallow understanding ... but to predictively attempt
 * to build out some convoluted infrastructure to test we-don't-know-what
 * doesn't make much sense.  For that reason I've added a skeletal system which
 * utilizes a vector of class entries.
 *
 * ARGUMENTS ::
 *    IsoBox    *&ghMatchedBox - PointerReference to a matched IsoBox.
 *    IsoBmffBoxLevel   *bxLvl - Pointer to a IsoBmffBox Level assocaited with
 *                               the current  IsoBmffBox.
 *    IsoBmffBoxLevel::iterator bxLvLIter - Iterator associated with the current
 *                               IsoBmffBoxLevel.  The current value points to
 *                               the matched box.
 *
 * RETURN ::
 *    bool - true if the/any predecessor requirements are met, false otherwise
 */
bool IsoBmffBoxParserTest::ghCheckPredecessors(
                      IsoBox *&ghMatchedBox,
                      const iso14496_12::IsoBmffBoxLevel *bxLvl,
                      iso14496_12::IsoBmffBoxLevel::const_iterator bxLvlIter) {
    vIsoBoxPred &predLst = ghMatchedBox->getPredecessors();

    if (0 == predLst.size()) {
        return true;
    }

    vIsoBoxPred::iterator predLstIter;
    const iso14496_12::IsoBmffBoxGrp &matchBxGrp = bxLvlIter->second;
    iso14496_12::IsoBmffBoxLevel::const_iterator bxLvlIterTmp = bxLvlIter;

    /* A predecessor list exists.  Iterate through this list looking for a
     * successful match.  If no match exists, than the predecessor requirement
     * fails.
     */
    for (predLstIter=predLst.begin(); predLstIter<predLst.end(); ++predLstIter) {

        /* Iterate backwards along the list of IsoBmffBox's in this level.
         *  We're looking for a box that satisfies the predecessor requirements
         *  for this matched box.
         */
        bxLvlIter = --bxLvlIterTmp;
        for (; bxLvlIter>=bxLvl->begin(); --bxLvlIter) {

            /* First order check as we rewind the boxLvlIter, does the name
             *  match the predecessor's?
             */
            const porting::string &predBxName = bxLvlIter->first;
            if (predBxName == predLstIter->name) {

                // Second order check - do we have the right number of these?
                const iso14496_12::IsoBmffBoxGrp &predBxGrp = bxLvlIter->second;
                if (IsoBoxPred::ONE == predLstIter->predType) {
                    if (1 != predBxGrp.size()) {
                        return false;
                    }

                } else if (IsoBoxPred::MATCH == predLstIter->predType) {
                    if (matchBxGrp.size() != predBxGrp.size()) {
                        return false;
                    }

                } else {
                    // Do nothing - except make Klocwork happy
                }

                return true;
            }
        }
    }

    return false;
}


/*
 * NAME ::
 *         ghFindCandidateBox
 *
 * DESCRIPTION ::
 *  Troll through the golden-Hierarchy and find the reference box associated
 * with the given name.  This is a helper-method to validateBox().
 *
 * ARGUMENTS ::
 *    vIsoBox *ghBoxCandidates - golden hierarchy candidates for the current box
 *                               level
 *    porting::string     name - name for the current box
 *    IsoBox    *&ghMatchedBox - PointerReference to a parent pointer - where
 *                               we'll stash the address of the matched ref box
 *
 * RETURN ::
 *    bool - true if the reference box was found else false.  If false, the
 *           value in *&ghMatchedBox is unchanged/undefined.
 */
bool IsoBmffBoxParserTest::ghFindCandidateBox(vIsoBox *ghBoxCandidates,
                                              porting::string name,
                                              IsoBox *&ghMatchedBox) {
    IsoBox *isoBox;
    vIsoBox::iterator ghVectIter = ghBoxCandidates->begin();

    for (; ghVectIter<ghBoxCandidates->end(); ++ghVectIter) {
        isoBox = (*ghVectIter);
        if (name == isoBox->getBoxName()) {
            ghMatchedBox = isoBox;
            return true;
        }
    }

    return false;
}


TEST_F(IsoBmffBoxParserTest, buildIDRVector) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/seg_b600k_v_init.m4s", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/seg_b600k_v_n0.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    m_fragData.prepareIDRSamples();

    abr::porting::vector<iso14496_12::IDRFrameEntry> entries;
    m_fragData.getIDRDetails(entries);
    EXPECT_EQ(2u, entries.size());
    ASSERT_FALSE(entries.empty());

    EXPECT_EQ(ABR_STREAM_VIDEO, m_fragData.getFragmentType());
}


TEST_F(IsoBmffBoxParserTest, parseTrunValidationGood) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/IS.mp4", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/000017.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = m_fragData.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = m_fragData.end();
    int count = 0;
    uint64_t auSize = 0;
    for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++count) {
        auSize += fragAuIter.size();
    }

    // trun covers all of mdat
    uint64_t mdatDataStart = m_fragData.m_mdatOffset + 8;
    uint64_t mdatLength = m_fragData.getFragmentCursor().getLength() - mdatDataStart;
    EXPECT_EQ(auSize, mdatLength);

    EXPECT_EQ(ABR_STREAM_AUDIO, m_fragData.getFragmentType());
}

TEST_F(IsoBmffBoxParserTest, parseTrunValidationDataOffset) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/IS.mp4", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    // has 2 bytes extra data at start of mdat
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/000018.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = m_fragData.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = m_fragData.end();
    int count = 0;
    uint64_t auSize = 0;
    for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++count) {
        auSize += fragAuIter.size();
    }

    // has 2 bytes extra data at start of mdat
    uint64_t mdatDataStart = m_fragData.m_mdatOffset + 8;
    uint64_t mdatLength = m_fragData.getFragmentCursor().getLength() - mdatDataStart;
    EXPECT_EQ(2 + auSize, mdatLength);

    EXPECT_EQ(ABR_STREAM_AUDIO, m_fragData.getFragmentType());
}

TEST_F(IsoBmffBoxParserTest, parseTrunValidationTrailingData) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/IS.mp4", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    // has 6 bytes extra data at end of mdat
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/bbc_bunny_audio/000025.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = m_fragData.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = m_fragData.end();
    int count = 0;
    uint64_t auSize = 0;
    for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++count) {
        auSize += fragAuIter.size();
    }

    // has 6 bytes extra data at end of mdat
    uint64_t mdatDataStart = m_fragData.m_mdatOffset + 8;
    uint64_t mdatLength = m_fragData.getFragmentCursor().getLength() - mdatDataStart;
    EXPECT_EQ(auSize + 6, mdatLength);

    EXPECT_EQ(ABR_STREAM_AUDIO, m_fragData.getFragmentType());
}

TEST_F(IsoBmffBoxParserTest, parseTrunValidationDefaultSize) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/subtitles/init.mp4", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    // has default size in tfhd box, no size in trun, single entry in trun
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/subtitles/1.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = m_fragData.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = m_fragData.end();
    int count = 0;
    uint64_t auSize = 0;
    for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++count) {
        auSize += fragAuIter.size();
    }

    uint64_t mdatDataStart = m_fragData.m_mdatOffset + 8;
    uint64_t mdatLength = m_fragData.getFragmentCursor().getLength() - mdatDataStart;
    EXPECT_EQ(auSize, mdatLength);

    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_fragData.getFragmentType());
}

TEST_F(IsoBmffBoxParserTest, parseTrunValidationAllDefaultValues) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/manifest-audio_eng=192000.dash", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    // has default size, duration etc in tfhd box, no flags set in trun
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/manifest-audio_eng=192000-1.m4s", m_data)) << "Failed to load  file";
    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());

    iso14496_12::IsoBmffFragment::AuIterator fragAuIter = m_fragData.begin();
    iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = m_fragData.end();
    int count = 0;
    uint64_t auSize = 0;
    uint32_t auDuration = 0;
    for (; fragAuIter != fragAuIterEnd; ++fragAuIter, ++count) {
        auSize += fragAuIter.size();
        auDuration += fragAuIter.duration();
    }

    uint64_t mdatDataStart = m_fragData.m_mdatOffset + 8;
    uint64_t mdatLength = m_fragData.getFragmentCursor().getLength() - mdatDataStart;
    EXPECT_EQ(auSize, mdatLength);
    EXPECT_EQ(288768U, auDuration);
    EXPECT_EQ(188, count);

    EXPECT_EQ(ABR_STREAM_AUDIO, m_fragData.getFragmentType());

}

TEST_F(IsoBmffBoxParserTest, parseAndValidateNotBmffFile) {

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/Failed.xml", m_data)) << "Failed to load  file";
    porting::shared_ptr<porting::vector<uint8_t> > initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&(*initSeg)[0], initSeg->size());
    m_data.clear();

    EXPECT_FALSE(m_fragData.parseFragment());
}

//This segment is actually coming from https://dash.akamaized.net/dash264/TestCases/1a/sony/DASH_vodvideo_Track4.m4v,
//which has 121 moof and mdat segments, in addition to moov and ftyp segments. It has no styp segment, which was causing
//failure to validateBoxHierarchy function earlier.
TEST_F(IsoBmffBoxParserTest, parseAndValidateSingleFileVODVideoSegment) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/DASH_vodvideo_Track4.m4v", m_data)) << "Failed to load  file";
    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));
}

TEST_F(IsoBmffBoxParserTest, parseAndValidateSingleFileVODAudioSegment) {
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/DASH_vodaudio_Track5.m4a", m_data)) << "Failed to load  file";
    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(&m_data[0], m_data.size());
    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));
}

// In below loaded segment,sidx contain multiple subsegments(referenceCount)
// The Issue is that only the samples from first subsegment was being being extracted for delivery.
TEST_F(IsoBmffBoxParserTest, parseMultipleSubsegments) {
    // load, parse, then validate the number of samples
    {
        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/asset_multi_sub_segments_init.mp4", m_data)) << "Failed to load asset_multi_sub_fragments_init.mp4";

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        uint8_t *buff = &(*initSeg)[0];
        uint32_t len = initSeg->size();
        m_fragData.addBuffer(buff, len);

        m_data.clear();

        ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/asset_multi_sub_segments.mp4", m_data)) << "Failed to load asset_multi_sub_fragments.mp4";

        m_fragData.addBuffer(&m_data[0], m_data.size());

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        m_fragData.prepareAvailableSamples();

        abr::porting::vector<iso14496_12::SampleEntry> entries;
        m_fragData.getAvailableSamples(entries);
        EXPECT_EQ(100u, entries.size());
    }
}


uint16_t Dec3ParsingTester::getDataRateFrom(iso14496_12::Dec3& box){
        return box.m_dataRate;
}
uint8_t Dec3ParsingTester::getSampFreq(iso14496_12::Dec3& box){
        return box.m_samplingFrequencyCode;
}
uint8_t Dec3ParsingTester::getBitstreamId(iso14496_12::Dec3& box){
        return box.m_bitstreamId;
}
bool Dec3ParsingTester::isAssociated(iso14496_12::Dec3& box){
    return box.m_isAssociated;
}
uint8_t Dec3ParsingTester::getbitstreamMode(iso14496_12::Dec3& box){
    return box.m_bitstreamMode;
}
uint8_t Dec3ParsingTester::getAudioCodingMode(iso14496_12::Dec3& box){
    return box.m_audioCodingmode;
}
bool Dec3ParsingTester::lowFreqEffects(iso14496_12::Dec3& box){
    return box.m_lowFreqEffectsOn;
}
uint8_t Dec3ParsingTester::getNoOfDependantStreams(iso14496_12::Dec3& box){
        return box.m_noOfDependantStreams;
}

uint16_t Dec3ParsingTester::getChannelLocationFlags(iso14496_12::Dec3& box){
        return box.m_channelLocationFlags;
}

TEST_F(Dec3ParsingTester, dec3Test) {
    iso14496_12::IsoBmffFragment f;
    iso14496_12::IsoBmffBox box(f);
    // Ateme sample box
    porting::vector<uint8_t> dec3Buff = porting::list_of<uint8_t>(0x00)(0x00)(0x00)(0x0D)(0x64)(0x65)(0x63)(0x33)(0x06)(0x00)(0x20)(0x0F)(0x00);
    ScatterListEntry sle(&dec3Buff[0], dec3Buff.size());
    ScatterCursor sc;
    sc.addBuffer(sle);

    iso14496_12::Dec3 dec3Box(sc, sc.getLength(), sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr), &box);

    EXPECT_EQ(getDataRateFrom(dec3Box), 192);
    EXPECT_EQ(getSampFreq(dec3Box), 0);
    EXPECT_EQ(getBitstreamId(dec3Box), 16);
    EXPECT_FALSE(isAssociated(dec3Box));
    EXPECT_EQ(getbitstreamMode(dec3Box), 0);
    EXPECT_EQ(getAudioCodingMode(dec3Box), 7);
    EXPECT_TRUE(lowFreqEffects(dec3Box));
    EXPECT_EQ(getNoOfDependantStreams(dec3Box), 0);
    EXPECT_EQ(getChannelLocationFlags(dec3Box), 0);
}

uint8_t Dac3ParsingTester::getSampFreq(iso14496_12::Dac3& box){
    return box.m_samplingFrequencyCode;
}
uint8_t Dac3ParsingTester::getBitstreamId(iso14496_12::Dac3& box){
    return box.m_bitstreamId;
}
uint8_t Dac3ParsingTester::getbitstreamMode(iso14496_12::Dac3& box){
    return box.m_bitstreamMode;
}
uint8_t Dac3ParsingTester::getAudioCodingMode(iso14496_12::Dac3& box){
    return box.m_audioCodingmode;
}
bool Dac3ParsingTester::lowFreqEffects(iso14496_12::Dac3& box){
    return box.m_lowFreqEffectsOn;
}
uint8_t Dac3ParsingTester::getBitrateCode(iso14496_12::Dac3& box){
    return box.m_bitrateCode;
}

TEST_F(Dac3ParsingTester, dac3Test) {
    iso14496_12::IsoBmffFragment f;
    iso14496_12::IsoBmffBox box(f);
    // Ateme sample box
    porting::vector<uint8_t> dac3Buff = porting::list_of<uint8_t>(0x00)(0x00)(0x00)(0x0B)(0x64)(0x61)(0x63)(0x33)(0x0C)(0x10)(0xE0);
    ScatterListEntry sle(&dac3Buff[0], dac3Buff.size());
    ScatterCursor sc;
    sc.addBuffer(sle);

    iso14496_12::Dac3 dac3Box(sc, sc.getLength(), sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr), &box);

    EXPECT_EQ(getSampFreq(dac3Box), 0);
    EXPECT_EQ(getBitstreamId(dac3Box), 6);
    EXPECT_EQ(getbitstreamMode(dac3Box), 0);
    EXPECT_EQ(getAudioCodingMode(dac3Box), 2);
    EXPECT_FALSE(lowFreqEffects(dac3Box));
    EXPECT_EQ(getBitrateCode(dac3Box),7);
}

// This test will pasre the emsgBox in the given video segment.
TEST_F(IsoBmffBoxParserTest, testParseAndValidateEmsgBox) {

    // load, parse, then validate an video emg fragment
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/init.m4i", m_data)) << "Failed to load init.m4i";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    uint8_t *buff = &(*initSeg)[0];
    uint32_t len = initSeg->size();
    m_fragData.addBuffer(buff, len);

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/VideoSegmentWithEmsg.m4v", m_data)) << "Failed to load VideoSegmentWithEmsg.m4v";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    porting::string expectedMsgData = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n<tt xmlns=\"http://www.w3.org/ns/ttml\" xmlns:ttm=\"http://www.w3.org/ns/ttml#metadata\" xmlns:tts=\"http://www.w3.org/ns/ttml#styling\" xmlns:smpte=\"http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt\" xml:lang=\"en\">\r\n\t<head>\r\n\t\t<styling />\r\n\t\t<layout xmlns:tts=\"http://www.w3.org/2006/10/ttaf1#styling\">\r\n\t\t\t<region xml:id=\"speaker\">\r\n\t\t\t\t<style tts:extent=\"100% 95%\" />\r\n\t\t\t\t<style tts:backgroundColor=\"rgba(0, 0, 0, 0)\" />\r\n\t\t\t\t<style tts:color=\"white\" />\r\n\t\t\t\t<style tts:displayAlign=\"after\" />\r\n\t\t\t\t<style tts:padding=\"0% 10%\" />\r\n\t\t\t\t<style tts:fontSize=\"4%\" />\r\n\t\t\t\t<style tts:textAlign=\"center\" />\r\n\t\t\t</region>\r\n\t\t</layout>\r\n\t</head>\r\n\t<body>\r\n\t\t<div>\r\n\t\t\t<p region=\"speaker\" begin=\"00:00:00.000\" end=\"00:00:08.000\">\r\n\t\t\t\t<span tts:color=\"white\" tts:backgroundColor=\"black\">p.id=132833369,f.id=132833395,c.up=407,f.eid=E108-34449,p.a1.id=deu,p.dur=21600,p.eid=E108-34448,p.ev=0,p.pr=0,p.rst=N,p.st=1706310000,p.tz=+01:00</span>\r\n\t\t\t</p>\r\n\t\t</div>\r\n\t</body>\r\n</tt>\r\n";

    // Acquire Emsg box
    iso14496_12::IsoBmffBoxGrp emsgBoxes;
    iso14496_12::Node &parsedHierarchy = m_fragData.getParsedHierarchy();
    EXPECT_TRUE(parsedHierarchy.getBoxGrp("emsg", emsgBoxes));
    EXPECT_EQ(1U, emsgBoxes.size());
    iso14496_12::Emsg &emsgBox = *(iso14496_12::Emsg *)(emsgBoxes[0].get());

    // basic test
    EXPECT_TRUE(emsgBox.getName() == "emsg");
    EXPECT_EQ(0U, emsgBox.getVersion());
    EXPECT_TRUE(emsgBox.getCursor().isActive());

    // Test the parsed data
    EXPECT_STREQ("urn:com:sky:inbandmetadata:2017", emsgBox.getSchemeIdUri().c_str());
    EXPECT_STREQ("0", emsgBox.getValue().c_str());
    EXPECT_STREQ("3345991104", emsgBox.getMessageIdString().c_str());
    EXPECT_STREQ(expectedMsgData.c_str(), emsgBox.getEmsgData().c_str());

    EXPECT_EQ(3345991104U, emsgBox.getMessageId());
    EXPECT_EQ(90000U, emsgBox.getTimeScale());

    if(emsgBox.getVersion() == 0U)
    {
        EXPECT_EQ(0xFFFFFFFFFFFFFFFFULL, emsgBox.getPresentationTime());
        EXPECT_EQ(0U, emsgBox.getPresentationTimeDelta());
    }
    else
    {
        EXPECT_EQ(0U, emsgBox.getPresentationTime());
        EXPECT_EQ(0xFFFFFFFFULL, emsgBox.getPresentationTimeDelta());
    }
    EXPECT_EQ(65535U, emsgBox.getEventDuration());

}

// This test will validate the DateRangeInfo acquired from emsg(1X).
TEST_F(IsoBmffBoxParserTest, testAcquireDateRangeFromEmsg) {

    // load, parse, then validate an video emg fragment

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/init.m4i", m_data)) << "Failed to load init.m4i";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    uint8_t *buff = &(*initSeg)[0];
    uint32_t len = initSeg->size();
    m_fragData.addBuffer(buff, len);

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/VideoSegmentWithEmsg.m4v", m_data)) << "Failed to load asset_multi_sub_fragments.mp4";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    porting::string expectedMsgData = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n<tt xmlns=\"http://www.w3.org/ns/ttml\" xmlns:ttm=\"http://www.w3.org/ns/ttml#metadata\" xmlns:tts=\"http://www.w3.org/ns/ttml#styling\" xmlns:smpte=\"http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt\" xml:lang=\"en\">\r\n\t<head>\r\n\t\t<styling />\r\n\t\t<layout xmlns:tts=\"http://www.w3.org/2006/10/ttaf1#styling\">\r\n\t\t\t<region xml:id=\"speaker\">\r\n\t\t\t\t<style tts:extent=\"100% 95%\" />\r\n\t\t\t\t<style tts:backgroundColor=\"rgba(0, 0, 0, 0)\" />\r\n\t\t\t\t<style tts:color=\"white\" />\r\n\t\t\t\t<style tts:displayAlign=\"after\" />\r\n\t\t\t\t<style tts:padding=\"0% 10%\" />\r\n\t\t\t\t<style tts:fontSize=\"4%\" />\r\n\t\t\t\t<style tts:textAlign=\"center\" />\r\n\t\t\t</region>\r\n\t\t</layout>\r\n\t</head>\r\n\t<body>\r\n\t\t<div>\r\n\t\t\t<p region=\"speaker\" begin=\"00:00:00.000\" end=\"00:00:08.000\">\r\n\t\t\t\t<span tts:color=\"white\" tts:backgroundColor=\"black\">p.id=132833369,f.id=132833395,c.up=407,f.eid=E108-34449,p.a1.id=deu,p.dur=21600,p.eid=E108-34448,p.ev=0,p.pr=0,p.rst=N,p.st=1706310000,p.tz=+01:00</span>\r\n\t\t\t</p>\r\n\t\t</div>\r\n\t</body>\r\n</tt>\r\n";

    // Acquire & verify dateRangeinfo
    porting::shared_ptr<iso14496_12::DashTimedMetadata> m_data = m_fragData.getEmsgsAsDataRangeInfoList();

    ASSERT_TRUE(m_data.get() != NULL) << "DashTimedMetadata is NULL";
    ASSERT_TRUE(m_data->m_dateRangeData.size() > 0) << "No dateRangeData found";

    EXPECT_STREQ("3345991104", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._id));
    EXPECT_STREQ("msgData", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._dateRangeParams->_attrId));
    EXPECT_STREQ("urn:com:sky:inbandmetadata:2017", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._classId));
    EXPECT_STREQ(expectedMsgData.c_str(), reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._dateRangeParams->_attrValue));
    EXPECT_STREQ("0", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._classIdValue));
    EXPECT_STREQ("3345991104", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._id));

    EXPECT_EQ(1U, m_data->m_dateRangeData[0]._dateRangeParamsCount);
    EXPECT_EQ(0U, m_data->m_dateRangeData[0]._startOffset);
    EXPECT_EQ(0U, m_data->m_dateRangeData[0]._endOffset);
}

// This test will try to parse the emsgBox in the given segment which has no emsgEntries in it.
TEST_F(IsoBmffBoxParserTest, testParsingNoEmsgSegment) {

    // load, parse, then validate an video emg fragment

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/init.m4i", m_data)) << "Failed to load init.m4i";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    uint8_t *buff = &(*initSeg)[0];
    uint32_t len = initSeg->size();
    m_fragData.addBuffer(buff, len);

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/asset_multi_sub_segments.mp4", m_data)) << "Failed to load asset_multi_sub_fragments.mp4";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    // Acquire Emsg box
    iso14496_12::IsoBmffBoxGrp emsgBoxes;
    iso14496_12::Node &parsedHierarchy = m_fragData.getParsedHierarchy();
    EXPECT_FALSE(parsedHierarchy.getBoxGrp("emsg", emsgBoxes));
    EXPECT_EQ(0U, emsgBoxes.size());

    // Acquire & verify dateRangeinfo
    porting::shared_ptr<iso14496_12::DashTimedMetadata> m_data = m_fragData.getEmsgsAsDataRangeInfoList();
    EXPECT_EQ(NULL, m_data.get());

}

// This test will pasre the emsgBox entries in the given video segment.
TEST_F(IsoBmffBoxParserTest, testParseAndValidateMultipleEmsgBoxEntries) {

    // load, parse, then validate an video emg fragment

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/init.m4i", m_data)) << "Failed to load init.m4i";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    uint8_t *buff = &(*initSeg)[0];
    uint32_t len = initSeg->size();
    m_fragData.addBuffer(buff, len);

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/MultipleEmsgSegment.m4v", m_data)) << "Failed to load MultipleEmsgSegment.m4v";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    porting::string expectedMsgData = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n<tt xmlns=\"http://www.w3.org/ns/ttml\" xmlns:ttm=\"http://www.w3.org/ns/ttml#metadata\" xmlns:tts=\"http://www.w3.org/ns/ttml#styling\" xmlns:smpte=\"http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt\" xml:lang=\"en\">\r\n\t<head>\r\n\t\t<styling />\r\n\t\t<layout xmlns:tts=\"http://www.w3.org/2006/10/ttaf1#styling\">\r\n\t\t\t<region xml:id=\"speaker\">\r\n\t\t\t\t<style tts:extent=\"100% 95%\" />\r\n\t\t\t\t<style tts:backgroundColor=\"rgba(0, 0, 0, 0)\" />\r\n\t\t\t\t<style tts:color=\"white\" />\r\n\t\t\t\t<style tts:displayAlign=\"after\" />\r\n\t\t\t\t<style tts:padding=\"0% 10%\" />\r\n\t\t\t\t<style tts:fontSize=\"4%\" />\r\n\t\t\t\t<style tts:textAlign=\"center\" />\r\n\t\t\t</region>\r\n\t\t</layout>\r\n\t</head>\r\n\t<body>\r\n\t\t<div>\r\n\t\t\t<p region=\"speaker\" begin=\"00:00:00.000\" end=\"00:00:08.000\">\r\n\t\t\t\t<span tts:color=\"white\" tts:backgroundColor=\"black\">p.id=132833369,f.id=132833395,c.up=407,f.eid=E108-34449,p.a1.id=deu,p.dur=21600,p.eid=E108-34448,p.ev=0,p.pr=0,p.rst=N,p.st=1706310000,p.tz=+01:00</span>\r\n\t\t\t</p>\r\n\t\t</div>\r\n\t</body>\r\n</tt>\r\n";

    // Acquire Emsg boxes
    iso14496_12::IsoBmffBoxGrp emsgBoxes;
    iso14496_12::Node &parsedHierarchy = m_fragData.getParsedHierarchy();
    EXPECT_TRUE(parsedHierarchy.getBoxGrp("emsg", emsgBoxes));
    EXPECT_EQ(2U, emsgBoxes.size());

    // Parse and validate emsgBox 1
    {
        iso14496_12::Emsg &emsgBox = *(iso14496_12::Emsg *)(emsgBoxes[0].get());

        // basic test
        EXPECT_TRUE(emsgBox.getName() == "emsg");
        EXPECT_EQ(0U, emsgBox.getVersion());
        EXPECT_TRUE(emsgBox.getCursor().isActive());

        // Test the parsed data from emsgBox1
        EXPECT_STREQ("urn:com:sky:inbandmetadata:2017", emsgBox.getSchemeIdUri().c_str());
        EXPECT_STREQ("0", emsgBox.getValue().c_str());
        EXPECT_STREQ("3345991104", emsgBox.getMessageIdString().c_str());
        EXPECT_STREQ(expectedMsgData.c_str(), emsgBox.getEmsgData().c_str());

        EXPECT_EQ(3345991104U, emsgBox.getMessageId());
        EXPECT_EQ(90000U, emsgBox.getTimeScale());
        EXPECT_EQ(0xFFFFFFFFFFFFFFFFULL, emsgBox.getPresentationTime());
        EXPECT_EQ(0U, emsgBox.getPresentationTimeDelta());
        EXPECT_EQ(65535U, emsgBox.getEventDuration());
    }

    // Parse and validate emsgBox 2
    {
        iso14496_12::Emsg &emsgBox = *(iso14496_12::Emsg *)(emsgBoxes[1].get());

        // basic test
        EXPECT_TRUE(emsgBox.getName() == "emsg");
        EXPECT_EQ(1U, emsgBox.getVersion());
        EXPECT_TRUE(emsgBox.getCursor().isActive());

        // Test the parsed data from emsgBox2
        EXPECT_STREQ("urn:com:sky:testmetadata:2017", emsgBox.getSchemeIdUri().c_str());
        EXPECT_STREQ("0", emsgBox.getValue().c_str());
        EXPECT_STREQ("2", emsgBox.getMessageIdString().c_str());
        EXPECT_STREQ("DummyData", emsgBox.getEmsgData().c_str());
        EXPECT_EQ(2U, emsgBox.getMessageId());
        EXPECT_EQ(90000U, emsgBox.getTimeScale());
        EXPECT_EQ(0U, emsgBox.getPresentationTime());
        EXPECT_EQ(0xFFFFFFFFULL, emsgBox.getPresentationTimeDelta());
        EXPECT_EQ(65535U, emsgBox.getEventDuration());
    }
}

// This test will validate the DateRangeInfo acquired from multiple emsg entries(2X).
TEST_F(IsoBmffBoxParserTest, testAcquireDateRangeFromMultipleEmsgEntries) {

    // load, parse, then validate an video emg fragment
    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/init.m4i", m_data)) << "Failed to load init.m4i";

    porting::shared_ptr<porting::vector<uint8_t> >
                            initSeg(new (porting::vector<uint8_t>)(m_data));

    iso14496_12::IsoBmffFragment m_fragData;
    uint8_t *buff = &(*initSeg)[0];
    uint32_t len = initSeg->size();
    m_fragData.addBuffer(buff, len);

    m_data.clear();

    ASSERT_TRUE(abr::test::importFragment("TestData/dash-isobmff/emsg/MultipleEmsgSegment.m4v", m_data)) << "Failed to load MultipleEmsgSegment.m4v";

    m_fragData.addBuffer(&m_data[0], m_data.size());

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(m_fragData.validateFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    porting::string expectedMsgData = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\r\n<tt xmlns=\"http://www.w3.org/ns/ttml\" xmlns:ttm=\"http://www.w3.org/ns/ttml#metadata\" xmlns:tts=\"http://www.w3.org/ns/ttml#styling\" xmlns:smpte=\"http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt\" xml:lang=\"en\">\r\n\t<head>\r\n\t\t<styling />\r\n\t\t<layout xmlns:tts=\"http://www.w3.org/2006/10/ttaf1#styling\">\r\n\t\t\t<region xml:id=\"speaker\">\r\n\t\t\t\t<style tts:extent=\"100% 95%\" />\r\n\t\t\t\t<style tts:backgroundColor=\"rgba(0, 0, 0, 0)\" />\r\n\t\t\t\t<style tts:color=\"white\" />\r\n\t\t\t\t<style tts:displayAlign=\"after\" />\r\n\t\t\t\t<style tts:padding=\"0% 10%\" />\r\n\t\t\t\t<style tts:fontSize=\"4%\" />\r\n\t\t\t\t<style tts:textAlign=\"center\" />\r\n\t\t\t</region>\r\n\t\t</layout>\r\n\t</head>\r\n\t<body>\r\n\t\t<div>\r\n\t\t\t<p region=\"speaker\" begin=\"00:00:00.000\" end=\"00:00:08.000\">\r\n\t\t\t\t<span tts:color=\"white\" tts:backgroundColor=\"black\">p.id=132833369,f.id=132833395,c.up=407,f.eid=E108-34449,p.a1.id=deu,p.dur=21600,p.eid=E108-34448,p.ev=0,p.pr=0,p.rst=N,p.st=1706310000,p.tz=+01:00</span>\r\n\t\t\t</p>\r\n\t\t</div>\r\n\t</body>\r\n</tt>\r\n";

    // Acquire dateRangeinfo
    porting::shared_ptr<iso14496_12::DashTimedMetadata> m_data = m_fragData.getEmsgsAsDataRangeInfoList();

    ASSERT_TRUE(m_data.get() != NULL) << "DashTimedMetadata is NULL";
    ASSERT_EQ(2U, m_data->m_dateRangeData.size());
    ASSERT_EQ(2U, m_data->m_dateRangeParamsData.size());

    // Verify dateRangeinfo Entry 1
    {
        EXPECT_STREQ("3345991104", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._id));
        EXPECT_STREQ("msgData", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._dateRangeParams[0]._attrId));
        EXPECT_STREQ("urn:com:sky:inbandmetadata:2017", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._classId));
        EXPECT_STREQ(expectedMsgData.c_str(), reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._dateRangeParams[0]._attrValue));
        EXPECT_STREQ("0", reinterpret_cast<const char*>(m_data->m_dateRangeData[0]._classIdValue));

        EXPECT_EQ(7U, m_data->m_dateRangeData[0]._dateRangeParams->_attrIdLength);
        EXPECT_EQ(1U, m_data->m_dateRangeData[0]._dateRangeParamsCount);
        EXPECT_EQ(0U, m_data->m_dateRangeData[0]._startOffset);
        EXPECT_EQ(0U, m_data->m_dateRangeData[0]._endOffset);
    }

    // Verify dateRangeinfo Entry 2
    {
        EXPECT_STREQ("2", reinterpret_cast<const char*>(m_data->m_dateRangeData[1]._id));
        EXPECT_STREQ("msgData", reinterpret_cast<const char*>(m_data->m_dateRangeData[1]._dateRangeParams[0]._attrId));
        EXPECT_STREQ("urn:com:sky:testmetadata:2017", reinterpret_cast<const char*>(m_data->m_dateRangeData[1]._classId));
        EXPECT_STREQ("DummyData", reinterpret_cast<const char*>(m_data->m_dateRangeData[1]._dateRangeParams[0]._attrValue));
        EXPECT_STREQ("0", reinterpret_cast<const char*>(m_data->m_dateRangeData[1]._classIdValue));

        EXPECT_EQ(1U, m_data->m_dateRangeData[1]._dateRangeParamsCount);
        EXPECT_EQ(0U, m_data->m_dateRangeData[1]._startOffset);
        EXPECT_EQ(0U, m_data->m_dateRangeData[1]._endOffset);
    }
}

} //namespace abr

#endif // DASH_ISOBMFF_CLASSES

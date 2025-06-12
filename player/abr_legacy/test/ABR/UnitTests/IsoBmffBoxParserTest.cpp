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
 * @author Bruce Osler (brosler@cisco.com)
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


TEST_F(IsoBmffBoxParserTest, parseVideoFragment) {
    // load, parse, then validate an video moov/init fragment
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-init.mp4"));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    {
        porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(*initSeg);

        m_data.clear();

        EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }
}


TEST_F(IsoBmffBoxParserTest, parseBBBVideoFragment) {
    // load, parse, then validate an video moov/init fragment
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/bunny_8000kbit_dash.mp4"));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    porting::shared_ptr<porting::vector<uint8_t> >
                               initSeg(new (porting::vector<uint8_t>)(m_data));

    {
        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(*initSeg);

        m_data.clear();

        EXPECT_TRUE(importFragment("TestData/dash-isobmff/bunny_2s1.m4s"));

        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an video moof/mdat fragment
    {
        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(*initSeg);

        m_data.clear();

        EXPECT_TRUE(importFragment("TestData/dash-isobmff/bunny_2s252.m4s"));

        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.validateFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }
}


TEST_F(IsoBmffBoxParserTest, parseAudioFragment) {
    // load, parse, then validate an audio moov/init fragment
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/audio0-init.mp4"));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }

    // load, parse, then validate an audio moof/mdat fragment
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/audio0-1.mp4a"));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());
        EXPECT_TRUE(validateBoxHierarchy(m_fragData));
    }
}


TEST_F(IsoBmffBoxParserTest, parseTRUNBox) {
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

        iso14496_12::IsoBmffFragment m_fragData;
        m_fragData.addBuffer(m_data);

        EXPECT_TRUE(m_fragData.parseFragment());

        EXPECT_TRUE(validateBoxHierarchy(m_fragData));

        iso14496_12::IsoBmffBoxGrp moofBoxes;
        iso14496_12::IsoBmffBoxGrp::iterator moofIter;
        EXPECT_TRUE(m_fragData.getBoxGrp("moof", moofBoxes));
        for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

            iso14496_12::IsoBmffBoxGrp trafBoxes;
            iso14496_12::IsoBmffBoxGrp::iterator trafIter;
            EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
            for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

                iso14496_12::IsoBmffBoxGrp trunBoxes;
                EXPECT_TRUE((*trafIter)->getBoxGrp("trun", trunBoxes));
                EXPECT_TRUE(trunBoxes.size() == 1);
                iso14496_12::Trun *trunBox = (iso14496_12::Trun *)(trunBoxes[0]);

                /* Constants employed in these tests are extracted from the known
                 * values that are encoded in the loaded fragment
                 */

                // Verifying basic operation of base-class methods
                {
                    {
                        EXPECT_TRUE(trunBox->getName() == "trun");
                    }
                    {
                        EXPECT_TRUE(trunBox->getVersion() == 0);
                        trunBox->setVersion(123);
                        EXPECT_TRUE(trunBox->getVersion() == 123);
                        trunBox->setVersion(0);
                    }
                    EXPECT_TRUE(trunBox->getCursor().isSetup());
                    EXPECT_TRUE(trunBox->getHeaderFlags() == 0x0000000000000F01);
                }

                // Verifying operation of TRUN leaf methods
                {
                    {
                        // This data was extacted from a known-good parse
                        EXPECT_TRUE(trunBox->getSampleCount() == 300);
                        EXPECT_TRUE(trunBox->getBoxSize() == 4820);
                        EXPECT_TRUE(trunBox->getTotalDuration() == 10009);
                    }
                    {
                        iso14496_12::ScatterCursor sampleTable =
                                                     trunBox->getSampleTable();
                        EXPECT_TRUE(sampleTable.isSetup());
                        EXPECT_TRUE(sampleTable.get32() == 0x00051762);
                    }
                    EXPECT_TRUE(trunBox->getSampleFlags() == 0);

                    uint32_t sampleIdx = 173;   // Just a random sample index
                    EXPECT_TRUE(trunBox->sampleDuration(sampleIdx) == 333666);
                    EXPECT_TRUE(trunBox->sampleSize(sampleIdx) == 5240);
                    EXPECT_TRUE(trunBox->sampleFlags(sampleIdx) == 0x09690000);
                    EXPECT_TRUE(trunBox->sampleCto(sampleIdx) == 0);

                    ++sampleIdx;
                    EXPECT_TRUE(trunBox->sampleDuration(sampleIdx) == 333666);
                    EXPECT_TRUE(trunBox->sampleSize(sampleIdx) == 4804);
                    EXPECT_TRUE(trunBox->sampleFlags(sampleIdx) == 0x09690000);
                    EXPECT_TRUE(trunBox->sampleCto(sampleIdx) == 333667);
                }
            }
        }
    }
}



TEST_F(IsoBmffBoxParserTest, testScatterCursor) {
    {
        EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

        if (m_data.size() > 2890) {
            uint8_t* discontinuity = new uint8_t[6];
            memcpy((void*)discontinuity, &m_data[2864], 6);

            iso14496_12::IsoBmffFragment m_fragData;
            m_fragData.addBuffer(&m_data[0], 2864);
            m_fragData.addBuffer(&discontinuity[0], 6);
            m_fragData.addBuffer(&m_data[2870], m_data.size() - 2870);

            iso14496_12::ScatterCursor sc(m_fragData.getFragCursor());
            EXPECT_TRUE(testIncrementAndDecrement(sc, &m_data[0], m_data.size()));

            EXPECT_TRUE(m_fragData.parseFragment());

            EXPECT_TRUE(validateBoxHierarchy(m_fragData));

            iso14496_12::IsoBmffBoxGrp moofBoxes;
            iso14496_12::IsoBmffBoxGrp::iterator moofIter;
            EXPECT_TRUE(m_fragData.getBoxGrp("moof", moofBoxes));
            for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

                iso14496_12::IsoBmffBoxGrp trafBoxes;
                iso14496_12::IsoBmffBoxGrp::iterator trafIter;
                EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
                for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

                    iso14496_12::IsoBmffBoxGrp trunBoxes;
                    EXPECT_TRUE((*trafIter)->getBoxGrp("trun", trunBoxes));
                    EXPECT_TRUE(trunBoxes.size() == 1);
                    iso14496_12::Trun *trunBox = (iso14496_12::Trun *)(trunBoxes[0]);


                    // Verifying operation of TRUN leaf methods
                    {
                        {
                            // This data was extacted from a known-good parse
                            EXPECT_TRUE(trunBox->getSampleCount() == 300);
                            EXPECT_TRUE(trunBox->getBoxSize() == 4820);
                            EXPECT_TRUE(trunBox->getTotalDuration() == 10009);
                        }
                        {
                            iso14496_12::ScatterCursor sampleTable =
                                                     trunBox->getSampleTable();
                            EXPECT_TRUE(sampleTable.isSetup());
                            EXPECT_TRUE(sampleTable.get32() == 0x00051762);
                        }
                        EXPECT_TRUE(trunBox->getSampleFlags() == 0);

                        uint32_t sampleIdx = 173;
                        uint32_t testDuration = trunBox->sampleDuration(sampleIdx);
                        testDuration = testDuration+1;
                        EXPECT_TRUE(trunBox->sampleDuration(sampleIdx) == 333666);
                        //This access is on a discontinuity
                        EXPECT_TRUE(trunBox->sampleSize(sampleIdx) == 5240);
                        EXPECT_TRUE(trunBox->sampleFlags(sampleIdx) == 0x09690000);
                        EXPECT_TRUE(trunBox->sampleCto(sampleIdx) == 0);

                        ++sampleIdx;
                        EXPECT_TRUE(trunBox->sampleDuration(sampleIdx) == 333666);
                        EXPECT_TRUE(trunBox->sampleSize(sampleIdx) == 4804);
                        EXPECT_TRUE(trunBox->sampleFlags(sampleIdx) == 0x09690000);
                        EXPECT_TRUE(trunBox->sampleCto(sampleIdx) == 333667);
                    }
                }
            }
            delete discontinuity;
        }
    }
}


TEST_F(IsoBmffBoxParserTest, parserDebug) {
    EXPECT_TRUE(importFragment("TestData/dash-isobmff/video0-1.mp4v"));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(m_data);

    EXPECT_TRUE(m_fragData.parseFragment());

    abr::porting::vector<iso14496_12::IsoBmffBox*> moofBoxes;
    abr::porting::vector<iso14496_12::IsoBmffBox*>::iterator moofIter;
    EXPECT_TRUE(m_fragData.getBoxGrp("moof", moofBoxes));
    for (moofIter=moofBoxes.begin(); moofIter<moofBoxes.end(); ++moofIter) {

        abr::porting::vector<iso14496_12::IsoBmffBox*> trafBoxes;
        abr::porting::vector<iso14496_12::IsoBmffBox*>::iterator trafIter;
        EXPECT_TRUE((*moofIter)->getBoxGrp("traf", trafBoxes));
        for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {

            abr::porting::vector<iso14496_12::IsoBmffBox*> trunBoxes;
            EXPECT_TRUE((*trafIter)->getBoxGrp("trun", trunBoxes));
            EXPECT_TRUE(trunBoxes.size() == 1);
            iso14496_12::Trun *trunData = (iso14496_12::Trun *)(trunBoxes[0]);
            EXPECT_TRUE(trunData->getSampleTable().isSetup());
        }
    }

}


TEST_F(IsoBmffBoxParserTest, parseComplexFragment) {
    IsoFrag *testHierarchy = buildComplexTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy));

    iso14496_12::IsoBmffFragment m_fragData;
    m_fragData.addBuffer(m_data);

    EXPECT_TRUE(m_fragData.parseFragment());
    EXPECT_TRUE(validateBoxHierarchy(m_fragData));

    delete testHierarchy;

    IsoFrag *testHierarchy1 = buildSimpleTestHierarchy();

    EXPECT_TRUE(buildTestFragment(testHierarchy1));

    iso14496_12::IsoBmffFragment m_fragData1;
    m_fragData1.addBuffer(m_data);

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
        mangleAndTestBoxLength(testHierarchy, "moof", 30*1024);

        // intermediate node
        mangleAndTestBoxLength(testHierarchy, "traf", 30*1024);

        // leaf node
        mangleAndTestBoxLength(testHierarchy, "trun", 30*1024);
    }

    // length greater than actual file-size
    {
        // top node
        mangleAndTestBoxLength(testHierarchy, "moof", 30*1024*1024);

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
        m_fragData.addBuffer(m_data);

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
        m_fragData.addBuffer(m_data);

        EXPECT_FALSE(m_fragData.parseFragment());
        EXPECT_TRUE(m_fragData.getBoxState() == failState);
    }

    /* Test the readBoxHeader() failure paths by extending the Node elements by
     *  a smidge less than anothear header
     */
    {
        EXPECT_TRUE(buildTestFragment(testHierarchy));

        IsoBox *box = NULL;
        uint32_t shrtHdr = sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - 1;
        uint32_t shrtLen = 0;

        // top node
        EXPECT_TRUE(testHierarchy->findSubBox("moof", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "moof", shrtLen, failState);
        box->writeBoxLength(shrtLen - shrtHdr);

        // intermediate node
        EXPECT_TRUE(testHierarchy->findSubBox("traf", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "traf", shrtLen, failState);
        box->writeBoxLength(shrtLen - shrtHdr);

            // leaf node
        EXPECT_TRUE(testHierarchy->findSubBox("trun", box));
        shrtLen = (uint32_t)box->readBoxLength() + shrtHdr;
        mangleAndTestBoxLength(testHierarchy, "trun", shrtLen, failState);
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
        m_fragData1.addBuffer(m_data);

        EXPECT_TRUE(m_fragData1.parseFragment());

        EXPECT_TRUE(m_fragData1.getBoxGrp("moof", moofBoxes));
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
        m_fragData2.addBuffer(m_data);

        EXPECT_TRUE(m_fragData2.parseFragment());

        EXPECT_TRUE(m_fragData2.getBoxGrp("moof", moofBoxes));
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
        m_fragData3.addBuffer(m_data);

        EXPECT_TRUE(m_fragData3.parseFragment());

        EXPECT_TRUE(m_fragData3.getBoxGrp("foom", moofBoxes));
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
 *         importFragment()
 *
 * DESCRIPTION ::
 *    The ISO-BMFF parser unit-tests need to import a known-good fragment
 *  from memory (I guess one could also import known-bad fragments ... but
 *  the parser results would have to be known).This routine takes care of
 *  opening the file, pre-allocating the necessary space in m_data, then
 *  loading the file contents into that buffer.
 *
 * ARGUMENTS ::
 *  const char *fName - name and path of the file to be opened
 *
 * RETURN ::
 *  bool - true if the file loaded OK, false otherwise.
 */
bool IsoBmffBoxParserTest::importFragment(const char *fileName) {
    std::ifstream f(fileName, std::ios::binary);
    bool loadOk = false;


    EXPECT_TRUE(f.good());
    if (f.good()) {
        f.tellg();

        f.seekg (0, std::ios::end);
        size_t length = (size_t)f.tellg();
        f.seekg (0, std::ios::beg);

        m_data.resize(length);
        f.read(reinterpret_cast<char *>(&m_data[0]), m_data.size());

        loadOk = true;
    }

    return loadOk;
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
    m_fragData.addBuffer(m_data);

    EXPECT_TRUE(testHierarchy->isBuilt());

    IsoBox *box = NULL;
    EXPECT_TRUE(testHierarchy->findSubBox(name, box));

    uint32_t oldLen = (uint32_t)box->readBoxLength();
    box->writeBoxLength(newLen);

    EXPECT_FALSE(m_fragData.parseFragment());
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
    m_fragData.addBuffer(m_data);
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
    m_fragData.addBuffer(m_data);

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
    tmpBox->addPredecessor("styp");
    topBoxes->push_back(tmpBox);

    tmpBox = new IsoBox("moov", moovBoxes);
    tmpBox->addPredecessor("ftyp");
    topBoxes->push_back(tmpBox);

    tmpBox = new IsoBox("moof", moofBoxes);
    tmpBox->addPredecessor("styp");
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
                        stblBoxes->push_back(new IsoBox("stsd", 16));
                        stblBoxes->push_back(new IsoBox("stsc", 16));
                        stblBoxes->push_back(new IsoBox("stsz", 16));
                        stblBoxes->push_back(new IsoBox("stco", 16));
                        stblBoxes->push_back(new IsoBox("mp4a", mp4aBoxes));
                        {   // top->moov->trak->mdia->minf->stbl->mp4a boxes
                            mp4aBoxes->push_back(new IsoBox("esds", 16));
                        }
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
            if (!ghFindCandidateBox(ghBoxCandidates, boxName, ghMatchedBox)) {
                return false;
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
                vmBox = *bxGrpIter;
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



/*
 * NAME ::
 *         IsoBox::IsoBox() LEAF constructor(s)
 *
 * DESCRIPTION ::
 *    Base initialization of an IsoBox reference structure
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBox::IsoBox(const char *name, uint32_t boxLen, eBoxHdrType boxHdrType)
    : m_boxCursor(NULL)
    , m_boxLen(boxLen)
    , m_name(name)
    , m_subBoxes(NULL)
    , m_boxHdrType(boxHdrType)
    , m_predLst()
    , m_isBuilt(false) {};


/*
 * NAME ::
 *         IsoBox::IsoBox() NODE constructor(s)
 *
 * DESCRIPTION ::
 *    Base initialization of an IsoBox reference structure
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBox::IsoBox(const char *name, vIsoBox *subBox, eBoxHdrType boxHdrType)
    : m_boxCursor(NULL)
    , m_boxLen(sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr))
    , m_name(name)
    , m_subBoxes(subBox)
    , m_boxHdrType(boxHdrType)
    , m_predLst()
    , m_isBuilt(false) {};


/*
 * NAME ::
 *         IsoBox::IsoBox() base destructor
 *
 * DESCRIPTION ::
 *    Tears down any vector'd children
 *
 *    NOTE : this is a recursive sequence as the children may also
 *           have children (!isLeaf())
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    N/A
 */
IsoBox::~IsoBox() {
    if (!isLeaf()) {
        vIsoBox::iterator boxIter = firstSubLevelBox();

        for (; boxIter!=lastSubLevelBox(); ++boxIter) {
            delete (*boxIter);
        }
        delete m_subBoxes;
    }
}


/*
 * NAME ::
 *         IsoBox::setLengths()
 *
 * DESCRIPTION ::
 *    The IsoBMFF parser unit-test routines rely on the capability to
 *  self-generate fragment/file data in order to present certain scenario's
 *  to the parser.  This is done by leveraging the IsoBox class and methods.
 *  In this case, a local hierarchy of IsoBox's are setup, but only length's of
 *  the leaf nodes is known at this stage - the entity which is crafting the
 *  hierarchy doesn't need or want to deal with calculating out the node
 *  lengths.  This routine is a post-creation bookkeeping/cleanup routine that
 *  sweeps the box hierarchy and set's the length field for each node-level
 *  that's been configured.
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    uint32_t len - the overall length of the requested fragment.
 */
uint32_t IsoBox::setLengths() {
    uint32_t len;


    if (isLeaf()) {
        len = m_boxLen;

    } else {
        vIsoBox::iterator boxIter;
        IsoBox *isoBox;

        len = getHdrLength();
        for (boxIter=firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
            isoBox = *boxIter;
            len += isoBox->setLengths();
        }

        m_boxLen = len;
    }

    return len;
}



/*
 * NAME ::
 *         IsoBox::build()
 *
 * DESCRIPTION ::
 *    The IsoBMFF parser unit-test routines rely on the capability to
 *  self-generate fragment/file data in order to present certain scenario's
 *  to the parser.  This is done by leveraging the IsoBox class and methods.
 *  In order to pre-allocate the workspace for this self-generated fragment,
 *  we need to be able to calculate the overall length of the resulting box.
 *  This routine recursively drives down the requested hierarchical structure
 *  to build the box structure.
 *
 *  NOTE - there's no provision for body-data.  This will be needed at some
 *         point as the box accessor and validation classes are fleshed out.
 *         The current thinking is to either utilize the getBody() return
 *         into which the test method will simply write the requisite data,
 *         or to have some way which the implementation can pre-setup the 
 *         box-body contents and then copy them in durint the build() stage.
 *
 *  NOTE - this is *also* a recursive routine.
 *
 * ARGUMENTS ::
 *    WrScatterCursor - copy of the parent's scatter-cursor providing
 *                      to the underlying data buffer
 *
 * RETURN ::
 *    bool - true if the hierarchy built correctly, false otherwise
 */
bool IsoBox::build(iso14496_12::WrScatterCursor cursor) {
    /* Construct a new cursor for this box based on the current cursor */
    setBoxBody(cursor);

    // Write name and length into the header for this box    
    writeBoxHdr();
    cursor.move(getHdrLength());

    /* If this is a node, build out the sub boxes - the lengths for the leaf's
     *  were setup during hierarchy creation, the lengths for the node's was
     *  created during the setLengths() call post-hierarchy creation.
     */
    if (!isLeaf()) {
        vIsoBox::iterator boxIter;
        IsoBox   *isoBox;

        // Recursively build out the children.  totLen grows for each level
        for (boxIter=firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
            isoBox = *boxIter;
            if (false == isoBox->build(cursor)) {
                return false;
            }
            cursor.move(isoBox->m_boxLen);
        }
    }

    return true;
}


/*
 * NAME ::
 *         IsoBox::findSubBox()
 *
 * DESCRIPTION ::
 *    This is a simple helper-method used to locate an individual IsoBox
 *  that's been requested and built-out during the build() process.  The
 *  return is a pair - true/false and a pointer to the resulting IsoBox
 *  instance.
 *
 *  NOTE - as with all the other methods in this file ... it's recursive.
 *
 * ARGUMENTS ::
 *    const char  *name - name of the thing we want to find.
 *    IsoBox     *&resp - reference to a pointer into which we'll stash
 *                        the IsoBox instance pointer (if we find it)
 *
 * RETURN ::
 *    true if we find it ... false otherwise
 *    value in resp is undefined if primary return is false.
 */
bool IsoBox::findSubBox(const char *name, IsoBox *&resp) {
    if (name == getBoxName()) {
        resp = this;
        return true;
    }

    if (!isLeaf()) {
        vIsoBox::iterator boxIter;

        for (boxIter=firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
            if ((*boxIter)->findSubBox(name, resp)) {
                return true;
            }
        }
    }

    return false;
}


/*
 * NAME ::
 *         IsoBox::eraseSubBox()
 *
 * DESCRIPTION ::
 *    This is a simple helper-method used to locate and obliterate an individual
 *  entry in the frag hierarchy.  This is useful when we're testing out the
 * special-hdr types.
 *
 *  NOTE - as with all the other methods in this file ... it's recursive.
 *
 * ARGUMENTS ::
 *    const char  *name - name of the thing we want to erase
 *
 * RETURN ::
 *    true if we find it and erase it ... false otherwise
 */
bool IsoBox::eraseSubBox(const char *name) {
    bool retVal = false;

    if (!isLeaf()) {
        vIsoBox::iterator boxIter = firstSubLevelBox();

        while (boxIter < lastSubLevelBox()) {
            IsoBox *box = (*boxIter);
            if (name == box->getBoxName()) {
                m_subBoxes->erase(boxIter++);
                retVal = true;
                break;

            } else if ((*boxIter)->eraseSubBox(name)) {
                retVal = true;
                break;

            } else {
                // Do nothing - except make Klocwork happy
            }

            ++boxIter;
        }
    }

    return retVal;
}


/*
 * NAME ::
 *         IsoFrag::build()
 *
 * DESCRIPTION ::
 *    The IsoBMFF parser unit-test routines rely on the capability to
 *  self-generate fragment/file data in order to present certain scenario's
 *  to the parser.  This is done by leveraging the IsoBox class and methods.
 *  In order to pre-allocate the workspace for this self-generated fragment,
 *  we need to be able to calculate the overall length of the resulting box.
 *  This routine recursively drives down the requested hierarchical structure
 *  to build the box structure.
 *
 * ARGUMENTS ::
 *    *buffer            - char pointer to a pre-allocated data buffer
 *     length            - length of the preallocated space
 *
 * RETURN ::
 *    bool - true if the hierarchy built correctly, false otherwise
 */
bool IsoFrag::build(uint8_t *buffer, uint64_t length) {
    m_scatterList.push_back(iso14496_12::ScatterListEntry(buffer, length));

    iso14496_12::WrScatterCursor wrScatterCursor(m_scatterList);

    return IsoBox::build(wrScatterCursor);
}


/*
 * NAME ::
 *         TrunBox::TrunBox() base constructor(s)
 *
 * DESCRIPTION ::
 *    Base initialization of a TrunBox leaf box.  This is built upon an IsoBox
 *   and contains the methods necessary to construct a valid Trun box.
 *
 * ARGUMENTS ::
 *    uint8_t        version - for the box version field
 *    uint32_t         flags - flags ... see TrunFlags enum in the header file.
 *    uint32_t     sampleCnt - count of samples to be generated
 *    eBoxHdrtype boxHdrType - the type of IsoBoxHeader to use for this leaf
 *
 * RETURN ::
 *    N/A
 */
TrunBox::TrunBox(uint8_t version,
                 uint32_t flags,
                 uint32_t sampleCnt,
                 eBoxHdrType boxHdrType) :
    IsoBox("trun", (uint32_t)0, boxHdrType),
    m_version(version),
    m_flags(flags & (iso14496_12::Trun::DATA_OFFSET_PRESENT        |
                     iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT |
                     iso14496_12::Trun::SAMPLE_DURATION_PRESENT    |
                     iso14496_12::Trun::SAMPLE_SIZE_PRESENT        |
                     iso14496_12::Trun::SAMPLE_FLAGS_PRESENT       |
                     iso14496_12::Trun::SAMPLE_CTO_PRESENT)),
    m_sampleCnt(sampleCnt),
    m_sampleSz(0) {};


/*
 * NAME ::
 *         TrunBox::setLengths()
 *
 * DESCRIPTION ::
 *    This is a virtual instance of setLength's and is only relevant to the Trun
 *  leaf.  It decomposes the flags and header-type to calculate the required
 * data space needed to hold this TRUN box.
 *
 * ARGUMENTS ::
 *    None
 *
 * RETURN ::
 *    uint32_t len - the overall length of this Trun leaf
 */
uint32_t TrunBox::setLengths() {
    uint32_t len=0;

    /* Calculate total length - this is the sum of the following:
     *    o box header
     *    o fixed Trun entries (ver&flags word + sample-cnt field)
     *    o optional Trun entries (flags DATA_OFFSET and FIRST_SAMPLE)
     *    o length of actual samples
     */
    
    len += getHdrLength();
    len += sizeof(uint32_t); // version && flags field
    len += sizeof(uint32_t); // sample-count field

    uint32_t flag;
    // Optional Trun entries
    flag = iso14496_12::Trun::DATA_OFFSET_PRESENT;
    if (flag & m_flags) { len += sizeof(uint32_t); }

    flag = iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT;
    if (flag & m_flags) { len += sizeof(uint32_t); }

    // Sample-entry length ... all fields are optional
    m_sampleSz = 0;
    flag = iso14496_12::Trun::SAMPLE_DURATION_PRESENT;
    if (flag & m_flags) { m_sampleSz += sizeof(uint32_t); }

    flag = iso14496_12::Trun::SAMPLE_SIZE_PRESENT;
    if (flag & m_flags) { m_sampleSz += sizeof(uint32_t); }

    flag = iso14496_12::Trun::SAMPLE_FLAGS_PRESENT;
    if (flag & m_flags) { m_sampleSz += sizeof(uint32_t); }

    flag = iso14496_12::Trun::SAMPLE_CTO_PRESENT;
    if (flag & m_flags) { m_sampleSz += sizeof(uint32_t); }

    // Overall length of samples
    len += (m_sampleSz * m_sampleCnt);

    setBoxLength(len);

    return len;
}


/*
 * NAME ::
 *         TrunBox::build()
 *
 * DESCRIPTION ::
 *    This build method will construct a valid Trun leaf-box using the data
 * provided earlier during class construction and via setLengths().  Since it's
 * a leaf box it's not recursive.
 *
 * ARGUMENTS ::
 *    WrScatterCursor - copy of the parent's scatter-cursor providing
 *                      to the underlying data buffer
 *
 * RETURN ::
 *    bool - true (construction always succeeds)
 */
bool TrunBox::build(iso14496_12::WrScatterCursor cursor) {
    /* Construct a new cursor for this box based on the current cursor */
    setBoxBody(cursor);

    // Write name and length into the header for this box    
    writeBoxHdr();
    cursor.move(getHdrLength());

    cursor.put32((((uint32_t)m_version) << 24) | m_flags);

    cursor.put32(m_sampleCnt);

    uint32_t flag;
    flag = iso14496_12::Trun::SAMPLE_DURATION_PRESENT ;
    if (flag & m_flags) { cursor.put32(0x00001454); }   // placekeeper value

    flag = iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT;
    if (flag & m_flags) { cursor.put32(0xFFFFFFFF); }   // placekeeper value

    for (uint32_t i=0; i<m_sampleCnt; ++i) {
        flag = iso14496_12::Trun::SAMPLE_DURATION_PRESENT;
        if (flag & m_flags) { cursor.put32(0x00051762); } // placekeeper value

        flag = iso14496_12::Trun::SAMPLE_SIZE_PRESENT;
        if (flag & m_flags) { cursor.put32(0x00000AAD); } // placekeeper value

        flag = iso14496_12::Trun::SAMPLE_FLAGS_PRESENT;
        if (flag & m_flags) { cursor.put32(0x0a600000); } // placekeeper value

        flag = iso14496_12::Trun::SAMPLE_CTO_PRESENT;
        if (flag & m_flags) { cursor.put32(0x00051763); } // placekeeper value
    }

    return true;
}


} //namespace abr

#endif // DASH_ISOBMFF_CLASSES

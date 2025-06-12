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
 *  A simple anciliary file that contains methods that will verify that the test
 *  infrastructure for the golden hierarchy is correctly operational.  This
 *  isn't necessary in the normal operation ... so it's being cleaved off and
 *  made an optional step to aid in the general legibility of the main file
 *  (IsoBmffBoxParserTest.cpp)
 *
 * @file IsoBmffBoxParserTestVecf.h
 * @date February 7, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

bool
IsoBmffBoxParserTest::verifyGoldenBox(vIsoBox *isoBoxes,
                                      porting::vector<porting::string> &ch,
                                      porting::vector<bool> &ex)
{
    bool hasChild;


    for (size_t i=0; i<ch.size(); ++i) {
        hasChild = !(*isoBoxes)[i]->isLeaf();

        if ((ch[i] != (*isoBoxes)[i]->getBoxName()) || (hasChild != ex[i])) {
            return false;
        }
    }
    return true;
}


typedef porting::vector<porting::string> vstr;
typedef porting::vector<bool> vbool;
bool
IsoBmffBoxParserTest::verifyGoldenBoxHierarchy()
{
    vIsoBox *topBoxes = m_goldenHierarchy->getSubLevel();


    // top boxes
    vstr  ch = porting::list_of<porting::string>("ftyp")("styp")("free")("mfra")("sidx")("moov")("moof")("mdat");
    vbool ex = porting::list_of<bool>(false)(false)(false)(true)(false)(true)(true)(false);
    if (verifyGoldenBox(topBoxes, ch, ex) != true) {
        return false;
    }

    vIsoBox *mfraBox = (*topBoxes)[3]->getSubLevel();
    vIsoBox *moovBox = (*topBoxes)[5]->getSubLevel();
    vIsoBox *moofBox = (*topBoxes)[6]->getSubLevel();

    {   // moov boxes
        vstr  ch1 = porting::list_of<porting::string>("mvhd")("iods")("mvex")("trak");
        vbool ex1 = porting::list_of<bool>(false)(false)(true)(true);
        if (verifyGoldenBox(moovBox, ch1, ex1) != true) {
            return false;
        }

        vIsoBox *mvexBox = (*moovBox)[2]->getSubLevel();
        vIsoBox *trakBox = (*moovBox)[3]->getSubLevel();

        {   // trak boxes
            vstr  ch2 = porting::list_of<porting::string>("tkhd")("mdia");
            vbool ex2 = porting::list_of<bool>(false)(true);
            if (verifyGoldenBox(trakBox, ch2, ex2) != true) {
                return false;
            }
            vIsoBox *mdiaBox = (*trakBox)[1]->getSubLevel();

            {   // mdia boxes
                vstr  ch3 = porting::list_of<porting::string>("mdhd")("hdlr")("minf");
                vbool ex3 = porting::list_of<bool>(false)(false)(true);
                if (verifyGoldenBox(mdiaBox, ch3, ex3) != true) {
                    return false;
                }
                vIsoBox *minfBox = (*mdiaBox)[2]->getSubLevel();
                {   // minf boxes
                    vstr  ch4 = porting::list_of<porting::string>("nmhd")("smhd")("vmhd")("dinf")("stbl");
                    vbool ex4 = porting::list_of<bool>(false)(false)(false)(true)(true);
                    if (verifyGoldenBox(minfBox, ch4, ex4) != true) {
                        return false;
                    }
                    vIsoBox *dinfBox = (*minfBox)[3]->getSubLevel();
                    vIsoBox *stblBox = (*minfBox)[4]->getSubLevel();

                    {   // dinf boxes
                        vstr  ch5 = porting::list_of<porting::string>("dref");
#ifdef DREF_IS_NODE
                        vbool ex5 = porting::list_of<bool>(true);
                        if (verifyGoldenBox(dinfBox, ch5, ex5) != true) {
                            return false;
                        }
                        vIsoBox *drefBox = (*dinfBox)[0]->getSubLevel();

                        {   // dref boxes - leaf
                            vstr  ch6 = porting::list_of<porting::string>("url");
                            vbool ex6 = porting::list_of<bool>(false);
                            if (verifyGoldenBox(drefBox, ch6, ex6) != true) {
                                return false;
                            }
                        }
#else
                        vbool ex5 = porting::list_of<bool>(false);
                        if (verifyGoldenBox(dinfBox, ch5, ex5) != true) {
                            return false;
                        }
#endif
                    }
                    {   // stbl boxes
                        vstr  ch5 = porting::list_of<porting::string>("stts")("ctts")("stsd")("stsc")("stsz")("stco");
                        vbool ex5 = porting::list_of<bool>(false)(false)(true)(false)(false)(false);
                        if (verifyGoldenBox(stblBox, ch5, ex5) != true) {
                            return false;
                        }
                        vIsoBox *stsdBox = (*stblBox)[2]->getSubLevel();
                        {   // stsd boxes - leaf
                            vstr  ch6 = porting::list_of<porting::string>("mp4a")("avc1")("hvc1")("hev1");
                            vbool ex6 = porting::list_of<bool>(true)(true)(true)(true);
                            if (verifyGoldenBox(stsdBox, ch6, ex6) != true) {
                                return false;
                            }
                            vIsoBox *mp4aBox = (*stsdBox)[0]->getSubLevel();
                            {
                                vstr  ch7 = porting::list_of<porting::string>("esds");
                                vbool ex7 = porting::list_of<bool>(false);
                                if (verifyGoldenBox(mp4aBox, ch7, ex7) != true) {
                                    return false;
                                }
                            }
                            vIsoBox *avc1Box = (*stsdBox)[1]->getSubLevel();
                            {
                                vstr  ch7 = porting::list_of<porting::string>("avcC");
                                vbool ex7 = porting::list_of<bool>(false);
                                if (verifyGoldenBox(avc1Box, ch7, ex7) != true) {
                                    return false;
                                }
                            }
                            vIsoBox *hvc1Box = (*stsdBox)[2]->getSubLevel();
                            {
                                vstr  ch7 = porting::list_of<porting::string>("hvcC");
                                vbool ex7 = porting::list_of<bool>(false);
                                if (verifyGoldenBox(hvc1Box, ch7, ex7) != true) {
                                    return false;
                                }
                            }
                            vIsoBox *hev1Box = (*stsdBox)[3]->getSubLevel();
                            {
                                vstr  ch7 = porting::list_of<porting::string>("hvcC");
                                vbool ex7 = porting::list_of<bool>(false);
                                if (verifyGoldenBox(hev1Box, ch7, ex7) != true) {
                                    return false;
                                }
                            }
                        }
                    }
                }
            }
        }
        {   // mvex boxes - leaf
            vstr  ch2 = porting::list_of<porting::string>("trex")("mehd");
            vbool ex2 = porting::list_of<bool>(false)(false);
            if (verifyGoldenBox(mvexBox, ch2, ex2) != true) {
                return false;
            }
        }
    }
    {   // moof boxes
        vstr  ch1 = porting::list_of<porting::string>("mfhd")("traf")("sdt ");
        vbool ex1 = porting::list_of<bool>(false)(true)(false);
        if (verifyGoldenBox(moofBox, ch1, ex1) != true) {
            return false;
        }
        vIsoBox *trafBox = (*moofBox)[1]->getSubLevel();

        {   // traf boxes - leaf
            vstr  ch2 = porting::list_of<porting::string>("tfhd")("trun")("sdtp")("tfdt")("senc")("tfeh");
            vbool ex2 = porting::list_of<bool>(false)(false)(false)(false)(false)(false);
            if (verifyGoldenBox(trafBox, ch2, ex2) != true) {
                return false;
            }
        }
    }
    {   // mfra boxes - leaf
        vstr  ch1 = porting::list_of<porting::string>("mfra");
        vbool ex1 = porting::list_of<bool>(false);
        if (verifyGoldenBox(mfraBox, ch1, ex1) != true) {
            return false;
        }
    }

    return true;
}



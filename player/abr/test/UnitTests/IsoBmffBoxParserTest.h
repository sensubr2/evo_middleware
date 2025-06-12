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
 * @file IsoBmffBoxParserTest.h
 * @date February 7, 2013
 *
 * $Id: $
 *
*******************************************************************************
 */

#ifndef ISOBMFF_BOX_PARSER_TEST_H
#define ISOBMFF_BOX_PARSER_TEST_H

#include "gtest/gtest.h"
#include "UnitTestCommon.h"

#include "IsoBmffBoxHelper.h"
#include "IsoBmffBoxDefs.h"

namespace abr {

/**
 * Controlling class used to manage and run the unit tests for the IsoBmffBox
 * parser.  Aside from providing the base infrastructure for gTest, the included
 * methods allow for the creation and management of custom one-off box
 * hierarchies which can be leveraged to construct purpose-built fragments
 * (useful for exercising code paths)
 * @see IsoBmffBox.h
 * @see IsoBmffBox.cpp
 * @see IsoBmffFragment.h
 * @see IsoBmffFragment.cpp
 * @see IsoBmffBufferAccessor.h
 * @see IsoBmffBufferAccessor.cpp
 */
class IsoBmffBoxParserTest : public ::testing::Test {
public:
    /**
     * Empty constructor -
     */
    IsoBmffBoxParserTest();

    /**
     * Class destructor - cleans up the goldenBoxHierarchy
     */
    ~IsoBmffBoxParserTest();

    /**
     * Simple method used to construct a hierarchical structure of IsoBox
     * elements.  The IsoBox structure created by this routine mirror's a simple
     * single-moof DASH ISO-BMFF media segment.  There's a slightly more
     * interesting version of this method in buildComplexTestHierarchy() which
     * creates a dual-MOOF version ...
     *
     * @see IsoBox
     * @see IsoFrag
     * @see buildComplexTestHierarchy()
     * @see buildTestFragment()
     *
     * @return pointer to a/the top IsoBox instance.  The hierarchy expands
     *         under this top entry.
     */
    IsoFrag *buildSimpleTestHierarchy();

    /**
     * Simple method used to construct a <more complex> hierarchical structure
     * of IsoBox elements.  The IsoBox structure created by this routine
     * mirror's a dual-moof DASH ISO-BMFF media segment.  For this reason
     * ... it's more *complex* than the simple version.  Basically this is a
     * slightly more interesting representation of a DASH ISO-BMFF media segment.
     *
     * @see IsoBox
     * @see IsoFrag
     * @see buildSimpleTestHierarchy()
     * @see buildTestFragment()
     *
     * @return pointer to a/the top IsoBox instance.  The hierarchy expands
     *         under this top entry
     */
    IsoFrag *buildComplexTestHierarchy();

    /**
     * Method used to take a IsoBox hierarchy (see buildSimpleTestHierarchy()
     * or buildComplexTestHierarchy()) and constructs a fragment in local
     * memory.
     * NOTE that the box length's need to be correct before running this method
     * 
     * @see IsoBox
     * @see buildSimpleTestHierarchy()
     * @see buildComplexTestHierarchy()
     *
     * @param &boxHierarchy - pointer to a constructed boxHierarchy
     * @return true if the test fragment was constructed correctly, false
     *         otherwise
     */
    bool buildTestFragment(IsoFrag *boxHierarchy);

    /**
     * One basic need for unit testing the box parser is to verify that the
     * parser correctly creates a hierarchical structure of IsoBmffBox instances
     * given a known-good input file.  To complete this task we need a
     * known-good hierarchy - which is created in buildGoldenBoxHierarchy().
     * This routine, created during development, was basically kept around as it
     * verifies that this IsoBmffBoxParserTest hierarchy mechanism is
     * functioning correctly.
     * 
     * @see IsoBox
     * @see buildGoldenBoxHierarchy()
     * @see validateBoxHierarchy()
     * @see m_goldenHierarchy
     *
     * @return true if the constructed m_goldenHierarchy is correctly structured.
     */
    bool verifyGoldenBoxHierarchy();

    /**
     * One basic need for unit testing the box parser is to verify that the
     * parser correctly creates a hierarchical structure of IsoBmffBox instances
     * given a known-good input file.  To complete this task we need a
     * known-good hierarchy and a mechanism to compare the parsed hierarchy
     * against this golden hierarchy.  This method accomplishes this later step
     * of comparison between the known-good hierarchy and the parsed/generated
     * hierarchy.
     * 
     * @see IsoBox
     * @see buildGoldenBoxHierarchy()
     * @see m_goldenHierarchy
     *
     * @param &frag - reference to a parsed IsoBmffFragment.
     * @return true if the parsed IsoBmffFragment has a valid hierarchy.
     */
    bool validateBoxHierarchy(iso14496_12::IsoBmffFragment &frag) {
        return validateBox(m_goldenHierarchy->getSubLevel(), "", frag.getParsedHierarchy().getSubLevel());
    }

    /**
     * Method for consolidating steps necessary to perform negative testing on
     * the parser given mangled box length fields.  This method assumes that the
     * fragment has been built (@see buildTestFragment()).  The method locates
     * the IsoBox instance associated with "name", rewrites the length field in
     * memory, parses (EXPECT_FAIL), verifies the failure, then restores the
     * original length value in memory.
     * 
     * @see IsoBox
     *
     * @param *&testHierarchy - pointer to a constructed and built test
     *        hierarchy 
     * @param *name - pointer to a name associated with a box in the test
     *        hierarchy.
     * @param newLen - the length to be written into "name" box in memory.
     * @param failState - the expected failure state of the parse.
     */
    void mangleAndTestBoxLength(IsoFrag *&testHierarchy,
                                const char *name,
                                uint32_t newLen,
                                iso14496_12::IsoBmffBoxState failState =
                                          iso14496_12::BOX_INVALID_BAD_LENGTH);

    /**
     * Method for consolidating steps necessary to perform negative testing on
     * the parser given mangled box name fields.  This method assumes that the
     * fragment has been built (@see buildTestFragment()).  The method locates
     * the IsoBox instance associated with "name", rewrites the name field in
     * memory, parses (EXPECT_FAIL), verifies the failure, then restores the
     * original name value in memory.
     * 
     * @see IsoBox
     *
     * @param *&testHierarchy - pointer to a constructed and built test
     *        hierarchy 
     * @param *name - pointer to a name associated with a box in the test
     *        hierarchy.
     * @param newLen - the length to be written into "name" box in memory.
     */
    void mangleAndTestBoxName(IsoFrag *&testHierarchy,
                              const char *name,
                              uint32_t newType);

    /**
     * Method for consolidating steps necessary to perform testing on the
     * parser's special-header support.  IsoBmff box headers come in normal,
     * extended, and infinite.  This method assumes that the test hierarchy is
     * constructed, but not that the fragment has been built.  The method will
     * locate the IsoBox instance associated with "name", change the
     * header-type, reset lengths and build the fragment, then parse the built
     * fragment (EXPECT_TRUE).
     * 
     * @see IsoBox
     *
     * @param *&testHierarchy - pointer to a constructed and built test
     *        hierarchy 
     * @param *name - pointer to a name associated with a box in the test
     *        hierarchy.
     * @param boxHdrType - the header type to be used for this test
     */
    void testSpecialBoxHdrTypes(IsoFrag *&testHierarchy,
                                const char *name,
                                IsoBox::eBoxHdrType boxHdrType);


    /**
     * This method provides a central routine for verifying the methods
     * responsible for accessing and moving around the data buffer(s)
     * 
     * @param &sc - Ref to a cursor describing discontiguous memory
     * @param *data - pointer to the data buffer being described by the
     *        bufferAccessor 
     * @param size - the size of the aforementioned data buffer
     * @return bool true if it tested out OK.
     */
    bool testIncrementAndDecrement(iso14496_12::ScatterCursor &sc,
                                   uint8_t* data, uint64_t size);

    /**
     * Validate default AU sample data contained in TFHD and TREX boxes
     *
     * @param expTracks count of expected tracks in this fragment
     * @param &frag reference to a parsed/complete IsoBmff media fragment
     * @param &tfhdDefAu reference to the expected tfhd default access unit
     * @param &trexDefAu reference to the expected trex default access unit
     * @return true if the THFD and TREX boxes exist and contain decipherable
     *         false otherwise
     */
    bool validateDefaultAuData(uint32_t expTracks,
                               iso14496_12::IsoBmffFragment &frag,
                               iso14496_12::AccessUnitSample &expTfhdDefAu,
                               iso14496_12::AccessUnitSample &expTrexDefAu);

    /**
     * Validate basic operation of the trun iterator. This entity is used to
     * walk a sample list that might or might not appear in a fragment. In the
     * case of our current test fragment it exists and all optional fields are
     * present. When it is present, the trun au iterator is utilized by the
     * fragment au iterator as the most specific au sample data available. It
     * therefore forms the foundation (when available) for au sample data.
     *
     * @param &frag reference to a parsed/complete IsoBmff media fragment
     * @param &expFields reference to an dummy AU sample entry with fields set
     *        as they are expected to be set in the current frag's trun samples
     * @return true if the iterators and container data all checks out
     *         false otherwise
     */
    bool validateMoofMdatData(iso14496_12::IsoBmffFragment &frag,
                              iso14496_12::AccessUnitSample &expTrunFields);

protected:
    // needs to be this way - protected access for gtest fixtures to use.
    porting::vector<uint8_t> m_data;

private:
    /**
     * One basic need for unit testing the box parser is to verify that the
     * parser correctly creates a hierarchical structure of IsoBmffBox instances
     * given a known-good input file.  To complete this task we need a
     * known-good hierarchy - which is created by this method.
     * 
     * @see IsoBox
     * @see buildGoldenBoxHierarchy()
     * @see verifyGoldenBoxHierarchy()
     * @see m_goldenHierarchy
     *
     * @return pointer to a/the top IsoBox instance.  The golden hierarchy
     *         expands under this top entry
     */
    IsoFrag *buildGoldenBoxHierarchy();

    /**
     * This method is a simple helper-function that is used in validating the
     * golden IsoBox vector against a canned list of names.  If the IsoBox has
     * the name and type (node/leaf) of the canned entry than it's OK.
     * 
     * @see buildGoldenBoxHierarchy()
     * @see verifyGoldenBoxHierarchy()
     * @see m_goldenHierarchy
     *
     * @param *thisBox - pointer to an vector of IsoBox's
     * @param &ch - a reference to a vector of names
     * @param &ex - a reference to a vector of bools (leaf/node).
     * @return true if the IsoBox is correctly positioned and configured.
     */
    bool verifyGoldenBox(vIsoBox *thisBox,
                         porting::vector<porting::string> &ch,
                         porting::vector<bool> &ex);

    /**
     * This method is a recursive helper function that recursively drives down
     * an IsoBmffBox hierarchy and verifies it's structure.
     * 
     * @see IsoBmffBox
     * @see IsoBmffFragment
     *
     * @param *subBoxCandidates - pointer to an vector of IsoBox candidates.  The
     *        IsoBmffBox entries must be in this candidate list in the order in
     *        which they appear in the candidate list.
     * @param name - the name of the current IsoBmffBox.
     * @param *boxes - the IsoBmffBoxLevel associated with this name
     * @return true if the IsoBmffBox is correctly positioned and configured.
     */
    bool validateBox(vIsoBox *subBoxCandidates,
                     const porting::string &name,
                     const iso14496_12::IsoBmffBoxLevel *boxes);

    /**
     * Simple helper function to find a "name" IsoBox in the subBoxCandidate list
     * (@see validateBox).
     * 
     * @see validateBox()
     * @see IsoBmffBox
     * @see IsoBmffFragment
     *
     * @param *ghBoxCandidates - pointer to an vector of IsoBox candidates.  The
     *        IsoBmffBox entries must be in this candidate list in the order in
     *        which they appear in the candidate list.
     * @param name - the name of the current IsoBmffBox.
     * @param *&ghMatchedBox - where the matching IsoBox will be returned to
     *        the caller
     * @return true if the ghBoxCandidate is found
     * @return ghMatchedBox is set to the ghBoxCandidate[name] entry if true
     *         return. 
     */
    bool ghFindCandidateBox(vIsoBox *ghBoxCandidates,
                            porting::string name,
                            IsoBox *&ghMatchedBox);

    /**
     * Simple helper function to find a "name" IsoBox in the subBoxCandidate list
     * (@see validateBox).
     * 
     * @see IsoBox
     * @see IsoBoxPred
     * @see addPredecessor()
     * @see getPredecessor()
     *
     * @param *&ghMatchedBox - PointerReference to a matched IsoBox
     * @param *bxLvl - Pointer to a IsoBmffBox Level assocaited with the current
     *         IsoBmffBox. 
     * @param bxLvlIter - Iterator associated with the current IsoBmffBoxLevel.
     *        The current value points to the matched box.
     * @return true if the/any predecessor requirements are met, false otherwise
     */
    bool ghCheckPredecessors(IsoBox *&ghMatchedBox,
                             const iso14496_12::IsoBmffBoxLevel *bxLvl,
                             iso14496_12::IsoBmffBoxLevel::const_iterator bxLvlIter);

    IsoFrag *m_goldenHierarchy;
};

class Dec3ParsingTester : public ::testing::Test {
public:
    uint16_t getDataRateFrom(iso14496_12::Dec3& box);
    uint8_t getSampFreq(iso14496_12::Dec3& box);
    uint8_t getBitstreamId(iso14496_12::Dec3& box);
    bool isAssociated(iso14496_12::Dec3& box);
    uint8_t getbitstreamMode(iso14496_12::Dec3& box);
    uint8_t getAudioCodingMode(iso14496_12::Dec3& box);
    bool lowFreqEffects(iso14496_12::Dec3& box);
    uint8_t getNoOfDependantStreams(iso14496_12::Dec3& box);
    uint16_t getChannelLocationFlags(iso14496_12::Dec3& box);

};

class Dac3ParsingTester : public ::testing::Test {
public:
    uint8_t getSampFreq(iso14496_12::Dac3& box);
    uint8_t getBitstreamId(iso14496_12::Dac3& box);
    uint8_t getbitstreamMode(iso14496_12::Dac3& box);
    uint8_t getAudioCodingMode(iso14496_12::Dac3& box);
    bool lowFreqEffects(iso14496_12::Dac3& box);
    uint8_t getBitrateCode(iso14496_12::Dac3& box);
};

} //namespace abr

#endif // ISOBMFF_BOX_PARSER_TEST_H

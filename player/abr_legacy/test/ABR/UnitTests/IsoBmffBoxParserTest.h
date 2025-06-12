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
 * @author Bruce Osler (brosler@cisco.com)
 *
 * $Id: $
 *
*******************************************************************************
 */

#ifndef ISOBMFF_BOX_PARSER_TEST_H
#define ISOBMFF_BOX_PARSER_TEST_H

#include "PortableObjects.h"
#include "Endianness.h"
#include "IsoBmffFragment.h"
#include "IsoBmffBox.h"
#include "ScatterCursor.h"
#include <fstream>

#include "gtest/gtest.h"


// setup in the make to turn DASH_ISOBMFF capability on or off during build.
#ifdef DASH_ISOBMFF_CLASSES

// Helper to keep MISRA complaints quiet.
#define MISRA_FRIENDLY_BOXNAME(a, b, c, d) (a*(0x1000000) | b*0x10000 | c*0x100 | d)


namespace abr {



class IsoBox;
struct IsoBoxPred;
typedef porting::vector<IsoBox *> vIsoBox;
typedef porting::vector<IsoBoxPred> vIsoBoxPred;


/**
 * Helper class used for describing inter-box dependencies.  In the IsoBmff
 * definitions and usage there are certain prerequisites that need to be
 * maintained.  This class helps manage the cases where these requirements
 * exist.
 */
struct IsoBoxPred {
    enum eBoxPredType {
        ONE,
        MATCH,
    };

    porting::string   name;
    eBoxPredType      predType;
};


/**
 * Helper class used for describing box hierarchies inside the envelope of the
 * ISO-BMFF box parser unit tests.  Note that this is in effect a parallel
 * concept (different but similar) to what is done in the actual parser,
 * although the focus on the UnitTest version is in the *construction* of boxes,
 * while the parser is more interested in decomposing them.  Uses for this class
 * include creating the golden hierarchy, creating one-off test fragments,
 * mangling the fields in crafted fragments, testing special parser functions.
 *
 * @see IsoBmffBox.h
 * @see IsoBmffBox.cpp
 * @see IsoBmffFragment.h
 * @see IsoBmffFragment.cpp
 * @see IsoBmffBufferAccessor.h
 * @see IsoBmffBufferAccessor.cpp
 */
class IsoBox : private porting::noncopyable {
public:
    enum eBoxHdrType {
        NO_HDR,
        NORMAL_HDR,
        EXTENDED_LEN_HDR,
        INFINITE_LEN_HDR,
    };

    /**
     * Base Leaf constructor.  A "leaf" IsoBox is one with a NULL subBox
     * pointer.  Leaf's are either no-care boxes which have just a length, or
     * they can be purposefully defined (a.la. TrunBox).
     *
     * @see eBoxHdrType
     *
     * @param *name - pointer to a string to be used as the box name.
     * @param boxLen - the length of this box - includes header
     * @param boxHdrType - defaults to NORMAL but can be overridden
     */
    IsoBox(const char *name,
           uint32_t boxLen,
           eBoxHdrType boxHdrType = NORMAL_HDR);

    /**
     * Base Node constructor.  A "node" IsoBox is one with a valid subBox
     * pointer.  Node's are always defined with no length, as the length of a
     * Node is comprised of the sum of all the sub-boxes.  For this reason, the
     * user needs to run setLengths() before building a test hierarchy into
     * memory.
     *
     * @see eBoxHdrType
     *
     * @param *name - pointer to a string to be used as the box name.
     * @param *subBox - pointer to a subBox vector (vector of IsoBox)
     * @param boxHdrType - defaults to NORMAL but can be overridden
     */
    IsoBox(const char *name,
           vIsoBox *subBox,
           eBoxHdrType boxHdrType = NORMAL_HDR);

    /**
     * Class Destructor - executes delete on all subBox's contained inside the
     * m_subBox vector (vector of IsoBox).
     */
    virtual ~IsoBox();

    // Setters for class-local variables
    /**
     * Set's the local box m_name variable.  This variable is used to populate a
     * box header when the hierarchy is built.
     *
     * @param *name - pointer to a string to be used as this boxes name
     */
    void setBoxName(const char *name) { m_name = name; }

    /**
     * Set's the local box m_length variable.  This variable is used to populate a
     * box header when the hierarchy is built.  It also determines how many
     * bytes will be allocated for the box body.
     *
     * @param newLen - length to be stored in this boxes m_boxLen
     */
    void setBoxLength(uint32_t newLen) { m_boxLen = newLen; }

    /**
     * Set's the pointer into memory for this box.  This is useful if one want
     * to cause boxes to overlay one another.
     *
     * @param cursor - A WrScatterCursor belonging to the parent box
     */
    void setBoxBody(iso14496_12::WrScatterCursor &cursor) {
        m_boxCursor.reset(new iso14496_12::WrScatterCursor(cursor, m_boxLen));
    }

    /**
     * Clear's the internal 'built' status of this box clearing everything to a
     * "not-built" state.
     */
    void clearBuilt() { m_isBuilt = false; }

    /**
     * Set the internal status to "built" - this means that there's a valid data
     * backing to the desired hierarchy
     */
    void setBuilt() { m_isBuilt = true; }

    /**
     * Set's this box's hdrType.  Each box can have any of three header-types:
     * NORMAL, EXTENDED, INFINITE.  Once the hdrType is set, the length for the
     * hierarchy needs to be recalculated, and the hierarchy rebuilt (even if it
     * was already built out).
     *
     * @param boxHdrType - New eBoxHdrType for this box.
     */
    void setHdrType(eBoxHdrType boxHdrType) { m_boxHdrType = boxHdrType; }


    // Getters for class-local variables
    /**
     * Returns the current m_name string.  This is a local variable to this
     * class and is not loaded from any built representation of this box.
     *
     * @return - a reference to the m_name string.
     */
    const porting::string &getBoxName() const { return m_name; }

    /**
     * Returns the current m_boxLen value.  This is a local variable to this
     * class and is not loaded from any built representation of this box.  In
     * particular, in the case of Node's, this value is undefined until
     * setLength() has been run on the hierarchy (Node's don't know how long
     * they are until all the subBox's have been examined).
     *
     * @return - current length of this box.
     */
    const uint32_t getBoxLength() const { return m_boxLen; }

    /**
     * Returns the current m_boxCursor pointer.  This is a local variable to this
     * class and is not loaded from any built representation of this box.
     * @return - address of this box's root (header inclusive)
     */
    iso14496_12::WrScatterCursor &getBoxBdy() { return *m_boxCursor; }

    /**
     * Returns a pointer to the current subLevel vector.  This is a local
     * variable to this class and is not loaded from any built representation of
     * this box.
     *
     * @return - address of this box's subBox vector
     */
    vIsoBox *getSubLevel() const { return m_subBoxes; }

    /**
     * Returns the current boxHdrType for this box.  This is a local variable to
     * this class and is not loaded from any built representation of this box.
     *
     * @return - current hdrType configured for this box.
     */
    const eBoxHdrType getHdrType() const { return m_boxHdrType; }


    // Accessors for fields in the box header in memory
    /**
     * Returns the header length for the current configured boxHdrType.  This is
     * drawing on the local variable m_boxHdrType and is therefore not
     * necessarily accurate to what is in memory if this box has been built.
     *
     * @return - the length in bytes of the currently configured header.
     */
    const uint32_t  getHdrLength() const {
        uint32_t hdrLen = 0;

        if (NO_HDR == m_boxHdrType) {

        } else if (EXTENDED_LEN_HDR == m_boxHdrType) {
            hdrLen = sizeof(iso14496_12::IsoBmffBox::IsoBoxExtHdr);

        } else {
            hdrLen = sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr);
        }

        return hdrLen;
    }

    /**
     * Returns the length field as it is stored in the built representation of
     * this box.
     *
     * @return - the content of the box header length field.
     */
    uint64_t readBoxLength() {
        uint64_t length = 0;

        if (NO_HDR == m_boxHdrType) {

        } else if (EXTENDED_LEN_HDR == m_boxHdrType) {
            length = (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxExtHdr, length)).get64();

        } else {
            length = (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxHdr, length)).get32();

        }

        return length;
    }


    /**
     * Returns the name field as it is stored in the built representation of
     * this box.
     *
     * @return - the content of the box header name field as a four byte
     *         word (uint32_t)
     */
    uint32_t readBoxName() {
        uint32_t name = 0;

        if (NO_HDR == m_boxHdrType) {

        } else {
            if (EXTENDED_LEN_HDR == m_boxHdrType) {
                name = (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxExtHdr, name)).get32();

            } else {
                name = (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxHdr, name)).get32();

            }
        }

        return name;
    }


    /**
     * Writes this box's header length field into the built representation of
     * this box.
     */
    void writeBoxLength(uint32_t len) {
        if (NO_HDR != m_boxHdrType) {
            if (EXTENDED_LEN_HDR == m_boxHdrType) {
                (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxExtHdr, keyVal)).put32((uint32_t)1);
                (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxExtHdr, length)).put64((uint64_t)len);

            } else {
                if (INFINITE_LEN_HDR == m_boxHdrType) {
                    len = 0;
                }

                (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxHdr, length)).put32((uint32_t)len);
            }
        }
    }


    /**
     * Writes this box's header name field into the built representation of
     * this box.
     */
    void writeBoxName(uint32_t name) {
        if (NO_HDR == m_boxHdrType) {

        } else {
            if (EXTENDED_LEN_HDR == m_boxHdrType) {
                (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxExtHdr, name)).put32(name);

            } else {
                (*m_boxCursor + MyOffsetOf(iso14496_12::IsoBmffBox::IsoBoxHdr, name)).put32(name);

            }
        }
    }


    /**
     * Writes a full IsoBmff header for this box using this box's local m_name
     * and m_boxLen variables.
     */
    void writeBoxHdr() {
        uint32_t name =
            MISRA_FRIENDLY_BOXNAME(m_name[0], m_name[1], m_name[2], m_name[3]);
        writeBoxName(name);
        writeBoxLength(m_boxLen);
    }


    /**
     * Returns "true' if this box is a leaf.
     */
    bool isLeaf() {
        return ((NULL == m_subBoxes)?true:false);
    }


    /**
     * Returns "true' if this box has been built
     */
    bool isBuilt() {
        return m_isBuilt;
    }


    /**
     * Recursive routine used to return the length of this box based on all
     * subBox's.  In the case of leaf's, the constructed length is always
     * returned.  In the case of Node's, the setLengths() method for the
     * subBoxes is called and their length's summed up.
     *
     * @return the length of this box.
     */
    virtual uint32_t setLengths();

    /**
     * Recursive routine used to recursively build out a test hierarchy into a
     * memory buffer.
     *
     * @param cursro - scatter cursor describing the target data buffer
     * @return bool - true if the fragment built correctly, false otherwise.
     */
    virtual bool build(iso14496_12::WrScatterCursor cursor);

    /**
     * A recursive routine used to locate an IsoBox of a particular name.
     *
     * @param *name  - (const char *) pointer to a name string
     * @param *&resp - reference to an IsoBox pointer - where we store the
     *        result.
     * @return bool - true if the box of "name" could be located
     */
    bool findSubBox(const char *name, IsoBox *&resp);

    /**
     * A recursive routine used to locate and remove an IsoBox of a particular
     * name.  This is useful for contriving certain test hierarchies.
     *
     * @param *name - (const char *) pointer to a name string
     * @return bool - true if the box of "name" could be erased.
     */
    bool eraseSubBox(const char *name);

    vIsoBox::iterator firstSubLevelBox() { return m_subBoxes->begin(); }
    vIsoBox::iterator lastSubLevelBox()  { return m_subBoxes->end(); }

    /**
     * Adds a box name to a vector-of-struct.  This is intentionally setup so
     * it's using an underlying struct as opposed to a pair-of-things or some
     * other simpler construct.  The expectation is that this predecessor stuff
     * will get more complicated as we learn more about IsoBmff box
     * interrelations, and having a struct will help us in containing data and
     * building up methods responsible for qualifying the arcane.
     *
     * @param *name - (const char *) pointer to a name string
     * @param predType - type of requirement to apply to the matched box
     */
    void addPredecessor(const char *name,
                        IsoBoxPred::eBoxPredType predType = IsoBoxPred::ONE) {
        uint32_t predLstSz = m_predLst.size();
        m_predLst.resize(predLstSz+1);    // Boost the size of the Vector by 1
        m_predLst[predLstSz].name = name; // and then add the data directly ...
        m_predLst[predLstSz].predType = predType;  // this doesn't cause a copy
    }

    /**
     * Returns the vector-list of predecessors.  See addPredecessor for details
     * on the overall structure.
     *
     * @see addPredecessor()
     * @return &vIsoBoxPred - reference to vector of IsoBoxPred
     */
    vIsoBoxPred &getPredecessors() { return m_predLst; }

private:
    porting::auto_ptr<iso14496_12::WrScatterCursor> m_boxCursor;
    uint32_t          m_boxLen;
    porting::string   m_name;
    vIsoBox          *m_subBoxes;
    eBoxHdrType       m_boxHdrType;
    vIsoBoxPred       m_predLst;
    bool              m_isBuilt;
};


class IsoFrag : public IsoBox {
public:
    ~IsoFrag() {}


    /**
     * Base Node constructor.  A "node" IsoBox is one with a valid subBox
     * pointer.  Node's are always defined with no length, as the length of a
     * Node is comprised of the sum of all the sub-boxes.  For this reason, the
     * user needs to run setLengths() before building a test hierarchy into
     * memory.
     *
     * @see eBoxHdrType
     *
     * @param *subBox - pointer to a subBox vector (vector of IsoBox)
     */
    IsoFrag(vIsoBox *subBox)
        : IsoBox("frag", subBox, IsoBox::NO_HDR) {};


    /**
     * Polymorphic version of build intended to be called at a top-level of a
     * hierarchical structure.  This version will setup the main
     * IsoBmffBufferAccessor and the associated WrScatterCursor
     * infrastructure needed to traverse a data-backstore for the given
     * hierarchical box structure.
     *
     * @param *buffer - pointer to the data buffer contianing the fragment
     * @param length  - length of the fragment inside the data buffer.
     *
     * @return bool   - true if the fragment built correctly, false otherwise.
     */
    virtual bool build(uint8_t *buffer, uint64_t length);

    void reset() { m_scatterList.clear(); }

private:
    iso14496_12::ScatterList  m_scatterList;
};


/**
 * Leaf definition for a derived Trun box.  Primarily concerned with the
 * construction of a valid box, so this is where the local definitions for the
 * flags, build, and setLengths() are stashed.
 */
class TrunBox : public IsoBox {
public:
    /**
     * Primary constructor.  Includes version and flags fields which are
     * specific to Trun boxes, as well as a sampleCnt and boxHdrType.  These
     * elements are stored locally and used to derive the length of this Trun
     * box.
     *
     * @param version - 8-bit version
     * @param flags - see trunFlags enum
     * @param sampleCnt - determines how many samples to build into this Trun
     *        instance.
     * @param boxHdrType - one of NORMAL, EXTENDED, INFINITE
     */
    TrunBox(uint8_t version,
            uint32_t flags,
            uint32_t sampleCnt,
            eBoxHdrType boxHdrType = NORMAL_HDR);

    /**
     * Simple Destructor
     */
    ~TrunBox() {}

    /**
     * Trun specific version of this routine.  Calculates the overall length of
     * this Trun given the configured flags and sampleCnt values.
     *
     * @return the length of this Trun box.
     */
    uint32_t setLengths();

    /**
     * Trun specific version of this routine.  Constructs a version of this Trun
     * box in the space alloted.
     *
     * @param *data - pointer to a memory buffer into which to build this box
     * @return true if this box built correctly, false otherwise.
     */
    bool build(iso14496_12::WrScatterCursor cursor);

    /**
     * Trun specific - writes the sampleCnt value into the memory buffer for
     * this box
     *
     * @param newCnt - a sample count to write into memory.
     * @return true if this box built correctly, false otherwise.
     */
    void writeSampleCount(uint32_t newCnt) {
        iso14496_12::WrScatterCursor wrData = (getBoxBdy() + getHdrLength());
        wrData.put32(newCnt, 0);
    }

    /**
     * Trun specific - reads the sampleCnt value from the memory buffer for
     * this box
     *
     * @return the sampleCnt value as it is stored in this boxes buffer.
     */
    uint32_t  readSampleCount() {
        return (getBoxBdy() + getHdrLength()).get32();
    }

    /**
     * Trun specific - set's the local variable m_sampleCnt.  This doesn't set
     * the count in the memory buffer.
     *
     * @param newCnt - new value for m_sampleCnt.
     */
    void setSampleCount(uint32_t newCnt) {
        m_sampleCnt = newCnt;
    }

    /**
     * Trun specific - Loads the local variable m_sampleCnt.  This doesn't load
     * from the memory buffer.
     *
     * @return the sampleCnt value as it is stored in this boxes buffer.
     */
    uint32_t getSampleCount() {
        return m_sampleCnt;
    }

private:
    uint8_t   m_version;
    uint32_t  m_flags;
    uint32_t  m_sampleCnt;
    uint32_t  m_sampleSz;
};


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
     * Simple method used to simplify sucking an external file into the local
     * m_data buffer.
     *
     * @param *fileName - path+fileName string of a file to be loaded
     * @return true if the fragment was loaded successfully, false otherwise.
     */
    bool importFragment(const char *fileName);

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
        return validateBox(m_goldenHierarchy->getSubLevel(), "", frag.getSubLevel());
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

} //namespace abr

#endif // DASH_ISOBMFF_CLASSES

#endif // ISOBMFF_BOX_PARSER_TEST_H

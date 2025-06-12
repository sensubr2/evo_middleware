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
 * Header associated with the ISO-BMFF Box class.  This class contains the
 * methods and data which are associated with each "box" contained in a DASH
 * ISO-BMFF file (otherwise known as a fragment)
 *
 * There are two primary files that contain the methods and routines which
 * support and comprise the IsoBmffBox class.  The first is IsoBmffBox, the
 * second is IsoBmffBoxDefs.  The former (this file) contains base
 * infrastructure and factory classes.  The later (this file) contains methods
 * that are specific to individual box types.
 *
 * @file IsoBmffBox.h
 * @date February 8, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_BOX_H
#define ISOBMFF_BOX_H

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "VectorMap.h"
#include "ScatterCursor.h"


#define ISOBMFF_MIN_BOX  (sizeof(uint32_t))

namespace iso14496_12 {

using namespace abr;


class IsoBmffBox;
class IsoBmffFragment;
class IsoBmffBoxFactory;
class IsoCodec;

typedef porting::vector<porting::shared_ptr<IsoBmffBox> > IsoBmffBoxGrp;
typedef VectorMap<porting::shared_ptr<IsoBmffBox> > IsoBmffBoxLevel;
typedef porting::list<porting::string> IsoBmffBoxHier;

typedef IsoBmffBox* (*BoxCreator)(ScatterCursor &cursor,
                                  int64_t boxSz,
                                  int32_t hdrSz,
                                  IsoBmffBox *parent);

/**
 * Base class for ISO-BMFF box validation.  Per-leaf or per-node entries can be
 * built upon this base and added to the validation sequence which is run
 * post-parse. 
 */
class IsoBmffValidator : public abr::Allocatable {
public:
    /*
     * Empty contructor and destructor
     */
    IsoBmffValidator() : m_testName("Base NO/OP test") {}
    IsoBmffValidator(const char *tstName) : m_testName(tstName) {}
    virtual ~IsoBmffValidator() {}
    /**
     * Empty validation method.
     */
    virtual bool doAction() = 0;

    /**
     * Helper method to consolidate failure log message
     */
    void reportError(const porting::string &thisError) {
        LOG_ERROR("IsoBmff box validation \"" + m_testName +
                  "\" errored because \"" + thisError + "\"");
    }

    /**
     * Helper method to consolidate log message generation
     */
    void reportMessage(const porting::string &thisMessage) {
        LOG_MESSAGE("IsoBmff box validation \"" + m_testName +
                    "\" encountered the following \"" + thisMessage + "\"");
    }

private:
    porting::string m_testName;
};


/**
 * Describes the possibile validity states of a particular parsed
 * ISO-BMFF box.
 */
enum IsoBmffBoxState {
    BOX_VALID,                    //!< BOX_VALID
    BOX_INVALID_BUFFER_EXCEEDED,  //!< BOX_INVALID_BUFFER_EXCEEDED
    BOX_INVALID_BAD_SUBBOX_HEADER,//!< BOX_INVALID_BAD_SUBBOX_HEADER
    BOX_INVALID_BAD_LENGTH,       //!< BOX_INVALID_BAD_LENGTH
    BOX_INVALID_BAD_CONTENTS,     //!< BOX_INVALID_BAD_CONTENTS
    BOX_INVALID_UNKNOWN,          //!< BOX_INVALID_UNKNOWN
    BOX_INCOMPLETE,               //!< We do not have enough data to complete the current metadata box
    BOX_MEDIA_INCOMPLETE          //!< We do not have enough data to complete the mdat parsing (different from above as partial mdat is still useful)
};

/**
 * Base class for ISO-BMFF box internal (parsed) representation.  Contains
 * information common to both Node and Leaf classes.
 */
class IsoBmffBox : public abr::Allocatable {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory
     * @param type Box type, must be string of 4 chars or 3 chars + space
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param pointer to BufferAccessor associated with the underlying buffer.
     */
    IsoBmffBox(ScatterCursor &cursor,
               const porting::string &type,
               int64_t boxSz,
               const int32_t hdrSz,
               IsoBmffBox * const parent);

    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param Pointer to the overall fragment.  This is a one-off issue and all
     *        subsequent box construction will draw from this init.
     */
    IsoBmffBox(IsoBmffFragment &frag);

    /**
     * Virtual descructor.  Program uses polymorphic data structs so child
     *        classes must implement.
     */
    virtual ~IsoBmffBox();

    /**
     * List of possible node types.  A node is a box that contains other boxes,
     *         and inherits from IsoBmffContainerBase.  This list needs to be
     *         kept up to date as ISO-BMFF spec is updated.
     *
     * Current as of version Four - 2013-03-13
     */
    static const porting::vector<porting::string> nodes;

    /**
     * Check if a particular box type is a node
     * @param type
     * @return true if the box is a node
     */
    static bool isNode(const porting::string &type);
    /**
     * Check if the length and name of the box are valid. This function is added to check
     * a broken bmff box before trying to parse. 
     * It does not check the validity of the content of the box.
     * @param buffer Bmff segment box
     * @param bufferLength The length of the buffer
     * @param boxName The expected name of the box
     * @return true if the length and the box name are valid.
     */
    static bool isValidBox(const uint8_t *buffer, uint64_t bufferLength, const char* boxName);
    
    /**
     * Compact header structure.   8 bytes long
     */
    struct IsoBoxHdr {
        uint32_t  length;    // Network ordered
        uint32_t  name;      // Non-null terminated ASCII
    };

    /**
     * Extended header structure.  Contains extended size
     */
    struct IsoBoxExtHdr {
        uint32_t  keyVal;    // Network ordered
        uint32_t  name;      // Non-null terminated ASCII
        uint64_t  length;    // Network ordered
    };

    // Access Methods - Getters
    /**
     * @return size of box including header
     */
    int64_t getBoxSize() const { return m_boxCursor.getLength(); }

    /**
     * @return size of box header
     */
    int32_t getHdrSize() const { return m_hdrSz; }

    /**
     * @return 4 character box name
     */
    const porting::string &getName() const { return m_name; }

    /**
     * @return Box version
     */
    uint8_t getVersion() const { return m_version; }

    /**
     * @return a pointer to the beginning of the box
     * @param[in] optional offset into the box
     */
    const ScatterCursor getCursor(uint64_t offset=0) const { return (m_boxCursor + offset); }

    /**
     *
     * @return header flags
     */
    uint32_t getHeaderFlags() const { return m_headerFlags; }

    /**
     *
     * @return number of data bytes within this box
     */
    int64_t getDataLength() const { return (m_boxCursor.getLength() - m_hdrSz); }

    /**
     *
     * @return box validity
     */
    IsoBmffBoxState getBoxState() const { return m_isValid; }


    /**
     * Reset internal state of box (usually set by constructor)
     * @param ref of the scatterCursor associated with this box's parent
     */
    void resetBox(ScatterCursor &scatterCursor) {
        m_isValid = BOX_VALID;
        m_boxCursor = scatterCursor;
        m_headerFlags = 0;
        m_version = 0;
        m_boxIdx = 0;
    }


    // Access Methods - Setters
    /**
     * Reset box version (usually set by constructor)
     * @param version
     */
    void setVersion(uint8_t version) { m_version = version; }

    /**
     * Reset header flags (usually set by constructor)
     * @param flags
     */
    void setHeaderFlags(uint32_t flags) { m_headerFlags = flags; }

    /**
     * Reset box validity
     * @param State
     */
    void setBoxState(IsoBmffBoxState newState);


    // Methods for digesting IsoBmff headers
    /**
     * Some ISO-BMFF boxes have an extended header which is contained in a
     *        single 32-bit word.  This method takes a packed 32-bit word
     *        containing this extended-header and extracts the data into two
     *        local fields
     * @param flags Usually describes which optional fields are present in
     *        this box
     * @param version Version of the box
     * @return True if successful
     */
    bool decodeBoxExtFields(uint32_t word, uint32_t &flags, uint8_t &version);

    // Static helper function to convert uint name id to a string
    static void getBoxNameAsString(porting::string& name, uint32_t rawName);
    // Static helper function to validated if a box name is valid
    static bool validateBoxName(porting::string& name);

    /**
     * Read the standard box header-types.  This includes extended and infinite
     *        length headers
     * @param ScatterCursor for access to underlying memory (copy)
     * @param 4-char name string for this box - NOTE that it's a string-type
     *        presized to 4 characters.
     * @param hdrSz Size of this box header (compact or extended)
     * @param subBxSz Size of the box
     * @param curBoxSz the size of the parent box we are parsing, allows us to check for bogus big sizes
     * @return IsoBmffBoxState ... basically True if the header is valid
     */
    IsoBmffBoxState readBoxHeader(ScatterCursor cursor,
                                  porting::string &subBxType,
                                  int32_t &subBxHdrSz,
                                  int64_t &subBxSz,
                                  int64_t curBxSz);

    /**
     * Central/Recursive parse engine.  This method iterates through the memory
     * described by this->m_boxCursor, systematically identifying, categorizing,
     * and parsing each sub-box.  For each box that's a Node, parseBoxes() will
     * be called again.  It's not truly recursive in that parseBoxes doesn't
     * call itself - rather parseBoxes calls createBox, which in turn calls
     * parseBoxes.
     * @return false
     */
    bool parseBoxes();


    // Virtual Methods
    /**
     * Query internal boxes for a specific type of box.
     * @param name 4 character name of box
     * @param result empty list of boxes to be filled in by method
     * @return true if the queried box is found.
     */
    virtual bool getBoxGrp(const porting::string &name, IsoBmffBoxGrp &result) {
        return false;
    }

    /**
     * @return the entire tree of boxes contained within this one
     */
    virtual const IsoBmffBoxLevel *getSubLevel() { return NULL;}

    /**
     * Add a new box/Node to this box's subLevel.
     * @param name of this box, a 4 character string
     * @param newBox pointer to the box to be added
     */
    virtual void insert(porting::string name, porting::shared_ptr<IsoBmffBox>& newBox) {}

    /**
     * Remove the most recently added box of type 'newBox'.
     * @param newBox A box of the type that should be removed.
     */
    virtual bool discardLastBox(porting::shared_ptr<IsoBmffBox>& newBox) {return false;}

    /**
     * Move the box's scatterCursor to the desired offset.
     * @param offset The desired offset to move to
     * @return Whether we were able to move to that location
     */
    bool reinstateScOffset(uint64_t offset) { return m_boxCursor.move(offset);}

    /**
     * Return the fragment pointer from this box
     * @return the pointer to the parent fragment for this box.
     */
    IsoBmffFragment *getFragment() { return m_fragment; }

    /**
     * Set the fragment pointer for this box.
     * @param *frag - pointer to a fragment
     */
    void setFragment(IsoBmffFragment *frag) { m_fragment = frag; }

    /**
     * Set the boxIdx for this box.  The boxIdx is the sequential index of this
     * box in the overall order of boxes present in the fragment.
     */
    void setBoxIdx(void);

    virtual int32_t getNestedBoxOffset(){
        return getHdrSize();
    }

    // Get the parent of the current box
    // @return the parent
    IsoBmffBox *const getParent() {return m_parent;}

    /**
     * Not very nice method of generation for Iso's, if the current box is not a codec box, then a generic default codec is returned.
     */
    virtual porting::shared_ptr<IsoCodec> constructIsoCodec();

protected:
    IsoBmffBoxState m_isValid;

private:
    /// Four character name field associated with this IsoBmff box
    const porting::string m_name;

    /// The length in bytes of the *header* (excludes body) of this IsoBmff box
    const int32_t m_hdrSz;

    /// A cursor element describing the (potentially) discontoinuous memory
    /// containing this box.
    ScatterCursor m_boxCursor;

    /// The standard IsoBmff box flags extracted from the header of this IsoBmff
    /// box.
    uint32_t     m_headerFlags;

    /// The standard IsoBmff version field extracted from the header of this
    /// IsoBmff box
    uint8_t      m_version;

    /// The sequential index of this IsoBmff box inside the context of the
    /// entire downloaded fragment.  This field is used for identifying
    /// associations (multiple moof and mdat for example)
    uint32_t     m_boxIdx;

    /// A pointer to this box's parent box.  See IsoBmffFragment for the
    /// definition and location of the top-most box.
    IsoBmffBox  * const m_parent;

    /// A pointer to this box's IsoBmffFragment structure.
    IsoBmffFragment *m_fragment;
};


/**
 * Factory singleton class. Used to create box subclasses based on name.
 */
class IsoBmffBoxFactory{
public:
    /**
     * Constructor. Box types with respective createBox method must be
     * regsitered with the factory in this constructor
     */
    IsoBmffBoxFactory();

    /**
     * Get a pointer to the singleton instance of this factory
     * @return the singleton instance of this factory
     */
    static IsoBmffBoxFactory &getInstance(){
        static IsoBmffBoxFactory factory;
        return factory;
    }

    /**
     * Registers a box constructor with this factory
     * @param boxId The name of the box as it will appear in the ISO-BMFF file
     * @param creator A function pointer to a constructor method for the named
     * box
     */
    void registerBox(const porting::string &boxId, BoxCreator creator);

    /**
     * Create a new ISO-BMFF box object
     * @param ScatterCursor for access to underlying memory (reference)
     * @param name The name of the box (must conform to ISO-BMFF spec
     * @param boxSz Size of the box as reported by the box header
     * @param hdrSz Size of the box header itself (compact or extended) in bytes
     * @param parent Pointer this box's parent
     * @return An IsoBmffBox object corresponding to the given name
     */
     porting::shared_ptr<IsoBmffBox> createBox(ScatterCursor &cursor, const porting::string name,
                          int64_t boxSz, const int32_t hdrSz,
                          IsoBmffBox * const parent);

private:
    porting::map<porting::string, BoxCreator> m_constructorMap;
};


/**
 * A Node is a generic parsed ISO-BMFF box that contains other boxes.  Inherits
 *        general box information from IsoBmffBox class
 */
class Node : public IsoBmffBox {
public:

    /**
     * Simple destructor
     */
    ~Node();

    /**
     * Constructor used from the IsoBmffFragment class to create the topBox.  In
     * the hierarchical environment representation of an entire IsoBmff
     * fragment, the topBox is the bottom-most (or top-most depending on one's
     * perspective) node of the tree.
     */
    Node(IsoBmffFragment &frag)
        : IsoBmffBox(frag) {}


    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param type Box type, must be string of 4 chars or 3 chars + space
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param parent Pointer to parent box.  Null if this is top level box
     * @param doParseBoxes bool used for boxes which are both nodes and leafs
     */
    Node(ScatterCursor &cursor, const porting::string name, int64_t boxSz,
         const int32_t hdrSz, IsoBmffBox * const parent, bool doParseBoxes=true)
        : IsoBmffBox(cursor, name, boxSz, hdrSz, parent) {
        if (doParseBoxes) {
            parseBoxes();
        }
    }

    /**
     * Query internal boxes for a specific type of box.
     * @param const-ref name 4 character name of box
     * @param result empty list of boxes to be filled in by method
     * @return true if the queried box is found.
     */
    bool getBoxGrp(const porting::string &name, IsoBmffBoxGrp &result) {
        return m_boxes.getElement(name, result);
    }

    /**
     * Grab the IsoBmffBoxGrp of a box buried within a hierarchical box structure
     * If there are multiple paths to get to a common box name, this method shall return
     * false.
     * @param const-ref list containing the order of boxes to query ending with the desired box
     * @param result empty list of boxes to be filled in by method
     * @return true if the queried box is found.
     */
    bool getBoxGrp(const porting::list<porting::string> &hierarchy, IsoBmffBoxGrp &result);

    /**
     * @return the entire tree of boxes contained within this one
     */
    const IsoBmffBoxLevel* getSubLevel() { return &m_boxes;}

    /**
     * Adds a new box (derived from base class IsoBmffBox) which is to be added
     *        to this Node's subBoxLevel
     * @param name 4 character name of the box (to be added to subBoxLevel)
     * @param newBox pointer to derived class object to be added to subBoxLevel
     * @return the entire tree of boxes contained within this one
     */
    void insert(porting::string name, porting::shared_ptr<IsoBmffBox>& newBox);

    // @see IsoBmffBox::DiscardLastBox
    bool discardLastBox(porting::shared_ptr<IsoBmffBox>& newBox);
    // Remove all the boxes stored as child boxes of this box.
    void clearBoxes();

private:
    IsoBmffBoxLevel m_boxes;
};



/**
 * A Leaf is a generic parsed ISO-BMFF box that does not contain other boxes,
 *        and instead contains data.  This class should be subclassed to provide
 *        specific accessors for metadata 
 */
class Leaf : public IsoBmffBox {
public:

    /**
     * Empty destructor - nothing special to do.
     */
    ~Leaf() {};

    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory
     * @param type Box type, must be string of 4 chars or 3 chars + space
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Leaf(ScatterCursor &cursor, const porting::string name, int64_t boxSz,
         const int32_t hdrSz, IsoBmffBox * const parent)
        : IsoBmffBox(cursor, name, boxSz, hdrSz, parent) {}


private:
};


} //namespace iso14496_12

#endif /* ISOBMFF_BOX_H_ */

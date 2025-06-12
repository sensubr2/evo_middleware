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
 * Method's associated with the ISO-BMFF Box class.  This class contains the
 * methods and data which are associated with each "box" contained in a DASH
 * ISO-BMFF file(otherwise known as a fragment) 
 *
 * There are two primary files that contain the methods and routines which
 * support and comprise the IsoBmffBox class.  The first is IsoBmffBox, the
 * second is IsoBmffBoxDefs.  The former (this file) contains base
 * infrastructure and factory classes.  The later contains methods that are
 * specific to individual box types.
 *
 * @file IsoBmffBox.cpp
 * @date February 8, 2013
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "IsoBmffFragment.h"
#include <ctype.h>

namespace legacy_iso14496_12 {

using namespace legacy_abr;

/* NOTE - "dref" is also a node-type, but the dref box has a funky inner
 *        structure.  In the *normal* node, inner-boxes are identified by an
 *        IsoBoxHdr {uint32_t size; uint8_t name[4];}
 *        For "dref" the inner box is has the following header: FunkyDrefHdr
 *        {uint64_t count; IsoBoxHdr urlBox;};
 *
 *        At this time we don't need to handle "dref" or any sub-boxes of this
 *        node-with-data types so we'll just leave dref classified as a "leaf".
 *        When/If we need DREF or any of it's childred we'll need to create a
 *        constructor for DREF which will properly digest it's contents.
 */
const porting::vector<porting::string> IsoBmffBox::nodes =
    porting::list_of<porting::string>("pdin")("moov")("trak")("tref")("trgr")("edts")("mdia")("minf")("dinf")("stbl")("mvex")("moof")("traf")("mfra")("skip")("udta")("strk")("meta")("ipro")("sinf")("fiin")("paen")("meco");


bool IsoBmffBox::isNode(const porting::string &type) {
    for (size_t i=0; i< nodes.size(); ++i) {
        if (nodes[i] == type) {
            return true;
        }
    }

    return false;
}


IsoBmffBox::IsoBmffBox(ScatterCursor &cursor,
                       const porting::string &type,
                       int64_t boxSz,
                       const int32_t hdrSz,
                       IsoBmffBox * const parent)
    : m_isValid(BOX_VALID)
    , m_name(type)
    , m_hdrSz(hdrSz)
    , m_boxCursor(cursor, boxSz)
    , m_headerFlags(0)
    , m_version(0)
    , m_boxIdx(0)
    , m_parent(parent)
    , m_fragment(parent->getFragment())
{
    setBoxIdx();
}


IsoBmffBox::IsoBmffBox(IsoBmffFragment &frag, ScatterList &scatterList)
    : m_isValid(BOX_VALID)
    , m_name("")
    , m_hdrSz(0)
    , m_boxCursor(scatterList)
    , m_headerFlags(0)
    , m_version(0)
    , m_boxIdx(0)
    , m_parent(this)
    , m_fragment(&frag)
{}


IsoBmffBox::~IsoBmffBox()
{
    // Silence LINT complaints about pointers in destructors.
    m_fragment = 0;
}


void IsoBmffBox::setBoxIdx() {
    m_boxIdx = m_fragment->getBoxIdx();
}


void IsoBmffBox::setBoxState(IsoBmffBoxState state) {
    m_isValid = state;
}


bool IsoBmffBox::decodeBoxExtFields(uint32_t word,
                                    uint32_t &flags,
                                    uint8_t &version) {
    version = (word >> 24);
    flags = (word & 0x00FFFFFF);

    return true;
}


IsoBmffBoxState IsoBmffBox::readBoxHeader(ScatterCursor cursor,
                                          porting::string &subBxType,
                                          int32_t &subBxHdrSz,
                                          int64_t &subBxSz) {
    IsoBmffBoxState boxState = BOX_VALID;
    int64_t boxSz = cursor.getRemainingBytes();


    // Check to make sure we have room to read the base box header.
    subBxHdrSz = sizeof(IsoBmffBox::IsoBoxHdr);
    if (boxSz < subBxHdrSz) {
        boxState = BOX_INVALID_BAD_LENGTH;
    }

    if (BOX_VALID == boxState) {
        // Read the "subBxSz" and "name" words from the fragment buffer.
        subBxSz = static_cast<int64_t>(cursor.get32());

        for (int i=0; i<4; i++) {
            subBxType[i] = cursor.get8();
        }

        // Check for the meta-types - the key is the subBxSz field
        if (subBxSz == 0) {
            /* in the case of subBxSz==0, the return length is going to be the
             *  remainder of the current buffer ... inclusive of the current box
             *  header.  This means that subBxSz is going to equal the overall
             *  buffer length (aka ... m_length) minus the current cursor plus
             *  the length of this box header.
             */
            subBxSz = static_cast<uint64_t>(cursor.getRemainingBytes() + subBxHdrSz);

        } else if (subBxSz == 1) {
            subBxHdrSz = sizeof(IsoBmffBox::IsoBoxExtHdr);

            if (boxSz < subBxHdrSz) {
                boxState = BOX_INVALID_BAD_LENGTH;

            } else {
                subBxSz = cursor.get64();

            }

        } else {
            /* Do Nothing - but keep Klocwork happy */
        }
    }

    if (BOX_VALID == boxState) {
        /* The following is a rough first-order verification of the proposed
         *  box-name and subBxSz.  These tests compare and check the name and
         *  subBxSz fields that were extracted from the box header words.  The
         *  box-state is set according to the results.
         */
        int alph0 = isalpha(subBxType[0]);
        int alph1 = isalpha(subBxType[1]);
        int alph2 = isalpha(subBxType[2]);
        int alph3 = isalpha(subBxType[3]);
        bool nameOk = (alph0 && alph1 && alph2 && (alph3 || subBxType[3] == ' '));

        if ((false == nameOk) || (subBxSz < subBxHdrSz)) {
            boxState = BOX_INVALID_BAD_SUBBOX_HEADER;

        } else if (subBxSz > boxSz) {
            boxState = BOX_INVALID_BAD_LENGTH;

        } else {
            /* Do nothing - but keep Klocwork happy */
        }
    }

    return boxState;
}


bool IsoBmffBox::parseBoxes() {
    IsoBmffBoxState boxState = BOX_VALID;
    porting::string subBxType = "1234";  // fixed field length of 4
    int32_t subBxHdrSz;
    int64_t subBxSz;

    /* Initialize a new cursor which starts in this box's data region.  Each
     * Node will execute parseBoxes, and each parseBoxes will re-define it's
     * cursor so it matches the parameters/space associated with the box that's
     * to have it's contents parsed.
     */
    ScatterCursor cursor(getCursor() + getHdrSize());

    /* Parse all boxes in this container */
    while (!cursor.atEnd() && (BOX_VALID == boxState)) {
        boxState = readBoxHeader(cursor, subBxType, subBxHdrSz, subBxSz);

        /* If boxState is BOX_VALID then boxSz has been adjusted to account for
         *  the/any new subBoxes (and any sub-subBoxes etc)
         */
        if (boxState == BOX_VALID) {
            /* NOTE: This is a recursive call. If the box factory creates a
             *       node, 'parseBoxes' is called for the inner boxes.
             */
            IsoBmffBox* toInsert =
                IsoBmffBoxFactory::getInstance().createBox(cursor, subBxType,
                                                           subBxSz, subBxHdrSz, this);

            boxState = toInsert->getBoxState();
            insert(toInsert->getName(), toInsert);
            cursor.move(subBxSz);
        }
    }

    setBoxState(boxState);
    if (BOX_VALID != boxState) {
        return false;
    }

    return true;
}


Node::~Node() {

    IsoBmffBoxLevel::const_iterator i;
    for (i = m_boxes.begin(); i!= m_boxes.end(); ++i){
        IsoBmffBoxGrp boxes = i->second;
        IsoBmffBoxGrp::iterator j;
        for (j=boxes.begin(); j<boxes.end(); ++j) {
            delete *j;
        }
    }
}


void Node::insert(porting::string name, IsoBmffBox *newBox) {
    m_boxes.insert(name, newBox);
}


void IsoBmffBoxFactory::registerBox(const porting::string &boxId,
                                    BoxCreator creator) {
    m_constructorMap.insert(porting::make_pair(boxId,creator));
}


IsoBmffBoxFactory::IsoBmffBoxFactory(){
    registerBox(porting::string("mvhd"), &Mvhd::createBox);
    registerBox(porting::string("trun"), &Trun::createBox);
    registerBox(porting::string("mdat"), &Mdat::createBox);
    registerBox(porting::string("sidx"), &Sidx::createBox);
}


IsoBmffBox* IsoBmffBoxFactory::createBox(ScatterCursor &cursor,
                                         porting::string name,
                                         int64_t boxSz,
                                         int32_t hdrSz,
                                         IsoBmffBox *parent){
    IsoBmffBox* newBox =NULL;
    porting::map<porting::string, BoxCreator>::iterator p =
            m_constructorMap.find(name);
    if (p != m_constructorMap.end()) {
        newBox = p->second(cursor, boxSz, hdrSz, parent);

    } else if(IsoBmffBox::isNode(name)) {
        newBox = new Node(cursor, name, boxSz, hdrSz, parent);

    } else {
        newBox = new Leaf(cursor, name, boxSz, hdrSz, parent);
    }

    return newBox;
}

} // namespace iso14496_12

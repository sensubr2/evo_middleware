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
 *
 * $Id: $
 *
********************************************************************************
 */

#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "IsoBmffFragment.h"
#include <ctype.h>

namespace iso14496_12 {

using namespace abr;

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
    porting::list_of<porting::string>("moov")("trak")("tref")("trgr")("edts")("mdia")("minf")("dinf")("stbl")("mvex")("moof")("traf")("mfra")("skip")("udta")("strk")("meta")("ipro")("sinf")("fiin")("paen")("meco")("stsd")("encv")("enca")("schi")("emsg");


bool IsoBmffBox::isNode(const porting::string &type) {
    for (size_t i=0; i< nodes.size(); ++i) {
        if (nodes[i] == type) {
            return true;
        }
    }

    return false;
}

bool IsoBmffBox::isValidBox(const uint8_t *buffer, uint64_t bufferLength, const char* boxName) {
    bool result = false;
    if(buffer && bufferLength > 0) {
        if(bufferLength >= 8) {
            const uint8_t* lengthPtr = buffer;
            uint32_t length = lengthPtr[0] << 24;
            length |= lengthPtr[1] << 16;
            length |= lengthPtr[2] << 8;
            length |= lengthPtr[3];
            if(length == bufferLength) {
                if(lengthPtr[4] == boxName[0] &&
                    lengthPtr[5] == boxName[1] &&
                    lengthPtr[6] == boxName[2] &&
                    lengthPtr[7] == boxName[3]) {
                    result = true;
                } else {
                    LOG_ERROR("bmff box name is not correct.");
                }
            } else {
                LOG_ERROR("buffer header has wrong length");
            }
        } else {
            LOG_ERROR("buffer is smaller than 8 bytes.");
        }
    } else {
        LOG_ERROR("buffer is null or empty");
    }
    return result;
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


IsoBmffBox::IsoBmffBox(IsoBmffFragment &frag)
    : m_isValid(BOX_VALID)
    , m_name("")
    , m_hdrSz(0)
    , m_boxCursor()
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

porting::shared_ptr<IsoCodec> IsoBmffBox::constructIsoCodec() {
    porting::shared_ptr<IsoCodec> codec(new IsoCodec);
    return codec;
}


void IsoBmffBox::setBoxState(IsoBmffBoxState newState) {
    m_isValid = newState;
}


bool IsoBmffBox::decodeBoxExtFields(uint32_t word,
                                    uint32_t &flags,
                                    uint8_t &version) {
    version = static_cast<uint8_t>(word >> 24);
    flags = (word & 0x00FFFFFF);

    return true;
}

void IsoBmffBox::getBoxNameAsString(porting::string& name, uint32_t rawName) {
    name.resize(4);
    name[0] = static_cast<char>((rawName & 0xFF000000) >> 24);
    name[1] = static_cast<char>((rawName & 0xFF0000) >> 16);
    name[2] = static_cast<char>((rawName & 0xFF00) >> 8);
    name[3] = static_cast<char>((rawName & 0xFF));
}

bool IsoBmffBox::validateBoxName(porting::string& name) {
    bool readable = false;
    if (name.size() == 4) {
        readable =  (static_cast<uint8_t>(name[0]) >= 0x20) && (static_cast<uint8_t>(name[0]) < 0x80);
        readable &= (static_cast<uint8_t>(name[1]) >= 0x20) && (static_cast<uint8_t>(name[1]) < 0x80);
        readable &= (static_cast<uint8_t>(name[2]) >= 0x20) && (static_cast<uint8_t>(name[2]) < 0x80);
        readable &= (static_cast<uint8_t>(name[3]) >= 0x20) && (static_cast<uint8_t>(name[3]) < 0x80);
    }
    return readable;
}

IsoBmffBoxState IsoBmffBox::readBoxHeader(ScatterCursor cursor,
                                          porting::string &subBxType,
                                          int32_t &subBxHdrSz,
                                          int64_t &subBxSz,
                                          int64_t curBxSz) {
    IsoBmffBoxState boxState = BOX_VALID;
    int64_t boxSz = cursor.getRemainingBytes();

    // Check to make sure we have room to read the base box header.
    subBxHdrSz = sizeof(IsoBmffBox::IsoBoxHdr);
    if (boxSz < subBxHdrSz) {
        boxState = BOX_INCOMPLETE;
    }

    if (BOX_VALID == boxState) {
        // Read the "subBxSz" and "name" words from the fragment buffer.
        subBxSz = static_cast<int64_t>(cursor.get32());

        getBoxNameAsString(subBxType, cursor.get32());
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
                boxState = BOX_INCOMPLETE;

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

        // ascii readable check for box names
        bool readable = validateBoxName(subBxType);

        if (!readable || (subBxSz < subBxHdrSz)) {
            boxState = BOX_INVALID_BAD_SUBBOX_HEADER;
        // The box claims to be larger than its parent (if a parent box exists)
        } else if ((this->getParent() != this) && (subBxSz > curBxSz)) {
            boxState = BOX_INVALID_BAD_LENGTH;
        }else if (subBxSz > boxSz) {
            boxState = BOX_INCOMPLETE;
        } else if (subBxType ==  "uuid") {
            //Read the next 16 bytes, determine from the extended box type what type of box we should create.
            unsigned char extendedType[16];
            for (int i=0; i<16; i++) {
                extendedType[i] = cursor.get8();
            }
            if (!memcmp(extendedType, "\xd0\x8a\x4f\x18\x10\xf3\x4a\x82\xb6\xc8\x32\xd8\xab\xa1\x83\xd3", sizeof(extendedType))) {
                subBxType = "pssh";
            } else if (!memcmp(extendedType, "\xa2\x39\x4f\x52\x5a\x9b\x4f\x14\xa2\x44\x6c\x42\x7c\x64\x8d\xf4", sizeof(extendedType))) {
                subBxType = "senc";
            } else if (!memcmp(extendedType, "\x89\x74\xdb\xce\x7b\xe7\x4c\x51\x84\xf9\x71\x48\xf9\x88\x25\x54", sizeof(extendedType))) {
                subBxType = "tenc";
            } else {
                LOG_ERROR("Unknown uuid extension type: " + porting::formatUUID(extendedType, 16));
                boxState = BOX_INVALID_UNKNOWN;
            }
        } else {
            // Do nothing - but keep klockwork happy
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
    ScatterCursor cursor(getCursor() + getNestedBoxOffset());

    /* Parse all boxes in this container */
    while ((cursor.getRemainingBytes() != 0) && (BOX_VALID == boxState)) {
        getFragment()->getTracker()._lastOffset = cursor.getOffsetOf(cursor);

        boxState = readBoxHeader(cursor, subBxType, subBxHdrSz, subBxSz, getBoxSize());
        /* If boxState is BOX_VALID then boxSz has been adjusted to account for
         *  the/any new subBoxes (and any sub-subBoxes etc)
         */
        if (boxState == BOX_VALID ||
            (boxState == BOX_INCOMPLETE && subBxType == "mdat")) {
            /* NOTE: This is a recursive call. If the box factory creates a
             *       node, 'parseBoxes' is called for the inner boxes.
             */
            porting::shared_ptr<IsoBmffBox> toInsert =
                IsoBmffBoxFactory::getInstance().createBox(cursor, subBxType,
                                                           subBxSz, subBxHdrSz, this);
            getFragment()->getTracker().lastTried = toInsert;

            boxState = toInsert->getBoxState();
            if (boxState == BOX_INCOMPLETE && subBxType == "mdat") {
                boxState = BOX_MEDIA_INCOMPLETE;
            }

            if(boxState != BOX_INVALID_BAD_SUBBOX_HEADER) {
                insert(toInsert->getName(), toInsert);
                cursor.move(subBxSz);
            }
        } else if (subBxType == "moof") {
            getFragment()->getTracker()._moofEndPoint = subBxSz + cursor.getIndex();
        }
    }

    setBoxState(boxState);

    if (BOX_VALID != boxState && BOX_MEDIA_INCOMPLETE != boxState ) {
        return false;
    }
    return true;
}


Node::~Node() {
    clearBoxes();
}


void Node::insert(porting::string name, porting::shared_ptr<IsoBmffBox>& newBox) {
    m_boxes.insert(name, newBox);
}

bool Node::discardLastBox(porting::shared_ptr<IsoBmffBox>& box) {
    porting::shared_ptr<IsoBmffBox> removedBox;
    bool wasFound = m_boxes.removeLastOf(box->getName(), removedBox);
    return wasFound;
}

void Node::clearBoxes() {

    m_boxes.clear();
}

void IsoBmffBoxFactory::registerBox(const porting::string &boxId,
                                    BoxCreator creator) {
    m_constructorMap.insert(porting::make_pair(boxId,creator));
}


IsoBmffBoxFactory::IsoBmffBoxFactory(){
    registerBox(porting::string("avc1"), &Avc1::createBox);
    registerBox(porting::string("avc2"), &Avc2::createBox);
    registerBox(porting::string("avc3"), &Avc3::createBox);
    registerBox(porting::string("avc4"), &Avc4::createBox);
    registerBox(porting::string("avcC"), &AvcC::createBox);
    registerBox(porting::string("esds"), &Esds::createBox);
    registerBox(porting::string("ftyp"), &Ftyp::createBox);
    registerBox(porting::string("hdlr"), &Hdlr::createBox);
    registerBox(porting::string("hev1"), &Hev1::createBox);
    registerBox(porting::string("hvc1"), &Hvc1::createBox);
    registerBox(porting::string("hvcC"), &HvcC::createBox);
    registerBox(porting::string("mdat"), &Mdat::createBox);
    registerBox(porting::string("mdhd"), &Mdhd::createBox);
    registerBox(porting::string("meta"), &Meta::createBox);
    registerBox(porting::string("mp4a"), &Mp4a::createBox);
    registerBox(porting::string("mvhd"), &Mvhd::createBox);
    registerBox(porting::string("sidx"), &Sidx::createBox);
    registerBox(porting::string("stsd"), &Stsd::createBox);
    registerBox(porting::string("tfdt"), &Tfdt::createBox);
    registerBox(porting::string("tfhd"), &Tfhd::createBox);
    registerBox(porting::string("trex"), &Trex::createBox);
    registerBox(porting::string("trun"), &Trun::createBox);
    registerBox(porting::string("sdtp"), &Sdtp::createBox);
    registerBox(porting::string("pssh"), &iso23001_7::Pssh::createBox);
    registerBox(porting::string("tenc"), &iso23001_7::Tenc::createBox);
    registerBox(porting::string("senc"), &iso23001_7::Senc::createBox);
    registerBox(porting::string("encv"), &Encv::createBox);
    registerBox(porting::string("enca"), &Enca::createBox);
    registerBox(porting::string("frma"), &Frma::createBox);
    registerBox(porting::string("schm"), &Schm::createBox);
    registerBox(porting::string("saiz"), &Saiz::createBox);
    registerBox(porting::string("saio"), &Saio::createBox);
    registerBox(porting::string("sbgp"), &Sbgp::createBox);
    registerBox(porting::string("sgpd"), &Sgpd::createBox);
    registerBox(porting::string("ec-3"), &Eac3::createBox);
    registerBox(porting::string("dec3"), &Dec3::createBox);
    registerBox(porting::string("ac-3"), &Ac3::createBox);
    registerBox(porting::string("dac3"), &Dac3::createBox);
    registerBox(porting::string("emsg"), &Emsg::createBox);
}


porting::shared_ptr<IsoBmffBox> IsoBmffBoxFactory::createBox(ScatterCursor &cursor,
                                         porting::string name,
                                         int64_t boxSz,
                                         int32_t hdrSz,
                                         IsoBmffBox *parent){
    porting::shared_ptr<IsoBmffBox> newBox;
    porting::map<porting::string, BoxCreator>::iterator p =
            m_constructorMap.find(name);
    if (p != m_constructorMap.end()) {
        newBox.reset(p->second(cursor, boxSz, hdrSz, parent));

    } else if(IsoBmffBox::isNode(name)) {
        newBox.reset(new Node(cursor, name, boxSz, hdrSz, parent));

    } else {
        newBox.reset(new Leaf(cursor, name, boxSz, hdrSz, parent));
    }

    return newBox;
}

bool Node::getBoxGrp(const porting::list<porting::string> &hierarchy, IsoBmffBoxGrp &result){
    porting::vector<porting::shared_ptr<IsoBmffBox> > tempBoxGrp;
    IsoBmffBox* tempBox = this;
    for (porting::list<porting::string>::const_iterator i = hierarchy.begin(); i != hierarchy.end(); ++i) {
        if(tempBox->getBoxGrp(*i,tempBoxGrp)){
            // If the next entry in the input hierarchy isn't the last one and
            // there are multiple instances of the current box we have hit a
            // branch point in the tree. Fail out here.  The caller should
            // not use this shortcut and implement it's own traversal logic
            // to avoid having to define a complicated contract for this method.
            //
            // Size of tempBoxGrp can be greater than 1 (e.g. multiple "moof" boxes).
            tempBox = tempBoxGrp[0].get();
        }
        // Return false if we can't find a box in the input hierarchy
        else{
            return false;
        }
    }
    result = tempBoxGrp;
    return true;
}

} // namespace iso14496_12 // LCOV_EXCL_LINE

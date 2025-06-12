/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "IsoBmffBoxHelper.h"

namespace abr {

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

            for (; boxIter != lastSubLevelBox(); ++boxIter) {
                delete (*boxIter);
            }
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
            for (boxIter = firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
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
            for (boxIter = firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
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

            for (boxIter = firstSubLevelBox(); boxIter<lastSubLevelBox(); ++boxIter) {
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
        iso14496_12::WrScatterCursor wrScatterCursor;
        wrScatterCursor.addBuffer(buffer, length);
        wrScatterCursor.activate();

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
        m_flags(flags & (iso14496_12::Trun::DATA_OFFSET_PRESENT |
                         iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT |
                         iso14496_12::Trun::SAMPLE_DURATION_PRESENT |
                         iso14496_12::Trun::SAMPLE_SIZE_PRESENT |
                         iso14496_12::Trun::SAMPLE_FLAGS_PRESENT |
                         iso14496_12::Trun::SAMPLE_CTO_PRESENT)),
        m_sampleCnt(sampleCnt),
        m_sampleSz(0),
        m_firstSampleFlags(0xFFFFFFFF),
        m_sampleTotalDuration(10000),
        m_sampleTotalSize(10000)
    {}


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
        uint32_t len = 0;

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

        cursor.put32((m_version << 24) | m_flags);

        cursor.put32(m_sampleCnt);

        uint32_t flag;
        flag = iso14496_12::Trun::DATA_OFFSET_PRESENT;
        if (flag & m_flags) { cursor.put32(0x00001454); }   // placekeeper value

        flag = iso14496_12::Trun::FIRST_SAMPLE_FLAGS_PRESENT;
        if (flag & m_flags) { cursor.put32(m_firstSampleFlags); }

        uint32_t size = m_sampleTotalSize / m_sampleCnt;
        if (size < 1) { size = 1; }
        uint32_t duration = m_sampleTotalDuration / m_sampleCnt;
        if (duration < 1) { duration = 1; }
        uint32_t accumulatedSize = 0;
        uint32_t accumulatedDuration = 0;

        for (uint32_t i = 0; i<m_sampleCnt; ++i) {
            flag = iso14496_12::Trun::SAMPLE_DURATION_PRESENT;
            if (flag & m_flags) { cursor.put32(duration); }
            accumulatedDuration += duration;

            flag = iso14496_12::Trun::SAMPLE_SIZE_PRESENT;
            if (flag & m_flags) { cursor.put32(size); }
            accumulatedSize += size;

            if (i + 1 == m_sampleCnt - 1) {
                // last sample next
                duration = m_sampleTotalDuration - accumulatedDuration;
                if (duration < 1) { duration = 1; }
                size = m_sampleTotalSize - accumulatedSize;
                if (size < 1) { size = 1; }
            }

            flag = iso14496_12::Trun::SAMPLE_FLAGS_PRESENT;
            if (flag & m_flags) { cursor.put32(0x00600000); } // placekeeper value

            flag = iso14496_12::Trun::SAMPLE_CTO_PRESENT;
            if (flag & m_flags) { cursor.put32(0x00051763); } // placekeeper value
        }

        return true;
    }

    /*
    * NAME ::
    *         TfdtBox::TfdtBox() base constructor(s)
    *
    * DESCRIPTION ::
    *    Base initialization of a TfdtBox leaf box.  This is built upon an IsoBox
    *   and contains the methods necessary to construct a valid Tfdt box.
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
    TfdtBox::TfdtBox(uint64_t mediaDecodeTime,
                     bool use64bits,
                     eBoxHdrType boxHdrType) :
        IsoBox("tfdt", (uint32_t)0, boxHdrType),
        m_version(use64bits ? 1 : 0),
        m_flags(0),
        m_mediaDecodeTime(mediaDecodeTime)
    {}


    /*
    * NAME ::
    *         TfdtBox::setLengths()
    *
    * DESCRIPTION ::
    *    This is a virtual instance of setLength's and is only relevant to the Tfdt
    *  leaf.  It decomposes the flags and header-type to calculate the required
    * data space needed to hold this Tfdt box.
    *
    * ARGUMENTS ::
    *    None
    *
    * RETURN ::
    *    uint32_t len - the overall length of this Tfdt leaf
    */
    uint32_t TfdtBox::setLengths() {
        uint32_t len = 0;

        /* Calculate total length - this is the sum of the following:
        *    o box header
        *    o mediaDecodeTime (32 or 64 bits)
        */

        len += getHdrLength();
        len += sizeof(uint32_t); // version && flags field
        len += (m_version == 0) ? sizeof(uint32_t) : sizeof(uint64_t); // mediaDecodeTime field

        setBoxLength(len);

        return len;
    }


    /*
    * NAME TfdtBox
    *         TrunBox::build()
    *
    * DESCRIPTION ::
    *    This build method will construct a valid Tfdt leaf-box using the data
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
    bool TfdtBox::build(iso14496_12::WrScatterCursor cursor) {
        /* Construct a new cursor for this box based on the current cursor */
        setBoxBody(cursor);

        // Write name and length into the header for this box
        writeBoxHdr();
        cursor.move(getHdrLength());

        cursor.put32((m_version << 24) | m_flags);

        if (m_version == 0) {
            cursor.put32(static_cast<uint32_t>(m_mediaDecodeTime));
        } else {
            cursor.put64(m_mediaDecodeTime);
        }

        return true;
    }

    /*
    * NAME ::
    *         MvhdBox::MvhdBox() base constructor(s)
    *
    * DESCRIPTION ::
    *    Base initialization of a MvhdBox leaf box.  This is built upon an IsoBox
    *   and contains the methods necessary to construct a valid Tfdt box.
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
    MvhdBox::MvhdBox(uint8_t version,
                     uint32_t flags,
                     uint32_t timescale,
                     eBoxHdrType boxHdrType) :
        IsoBox("mvhd", (uint32_t)0, boxHdrType),
        m_version(version),
        m_flags(flags),
        m_timescale(timescale)
    {}


    /*
    * NAME ::
    *         MvhdBox::setLengths()
    *
    * DESCRIPTION ::
    *    This is a virtual instance of setLength's and is only relevant to the Mvhd
    *  leaf.  It decomposes the flags and header-type to calculate the required
    * data space needed to hold this Mvhd box.
    *
    * ARGUMENTS ::
    *    None
    *
    * RETURN ::
    *    uint32_t len - the overall length of this Mvhd leaf
    */
    uint32_t MvhdBox::setLengths() {
        uint32_t len = 0;

        /* Calculate total length - this is the sum of the following:
        *    o box header
        if (version==1) {
        unsigned int(64) creation_time;
        unsigned int(64) modification_time;
        unsigned int(32) timescale;
        unsigned int(64) duration;
        } else { // version==0
        unsigned int(32) creation_time;
        unsigned int(32) modification_time;
        unsigned int(32) timescale;
        unsigned int(32) duration;
        }
        template int(32) rate = 0x00010000; // typically 1.0
        template int(16) volume = 0x0100; // typically, full volume
        const bit(16) reserved = 0;
        const unsigned int(32)[2] reserved = 0;
        template int(32)[9] matrix =
        { 0x00010000,0,0,0,0x00010000,0,0,0,0x40000000 };
        // Unity matrix
        bit(32)[6] pre_defined = 0;
        unsigned int(32) next_track_ID;
        */

        len += getHdrLength();
        len += sizeof(uint32_t); // version && flags field
        if (m_version == 0) {
            len += sizeof(uint32_t); // creation_time field
            len += sizeof(uint32_t); // modification_time field
            len += sizeof(uint32_t); // timescale field
            len += sizeof(uint32_t); // duration field
        } else {
            len += sizeof(uint64_t); // creation_time field
            len += sizeof(uint64_t); // modification_time field
            len += sizeof(uint32_t); // timescale field
            len += sizeof(uint64_t); // duration field
        }
        len += sizeof(uint32_t); // rate field
        len += sizeof(uint16_t); // volume field
        len += sizeof(uint16_t); // reserved field
        len += 2 * sizeof(uint32_t); // reserved field
        len += 9 * sizeof(uint32_t); // matrix field
        len += 6 * sizeof(uint32_t); // pre_defined field
        len += sizeof(uint32_t); // trackID field

        setBoxLength(len);

        return len;
    }


    /*
    * NAME MvhdBox
    *         MvhdBox::build()
    *
    * DESCRIPTION ::
    *    This build method will construct a valid Mvhd leaf-box using the data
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
    bool MvhdBox::build(iso14496_12::WrScatterCursor cursor) {
        /* Construct a new cursor for this box based on the current cursor */
        setBoxBody(cursor);

        // Write name and length into the header for this box
        writeBoxHdr();
        cursor.move(getHdrLength());

        cursor.put32((m_version << 24) | m_flags);

        if (m_version == 0) {
            cursor.put32(0); // creation_time field
            cursor.put32(0); // modification_time field
            cursor.put32(m_timescale); // timescale field
            cursor.put32(-1); // duration field
        } else {
            cursor.put64(0); // creation_time field
            cursor.put64(0); // modification_time field
            cursor.put32(m_timescale); // timescale field
            cursor.put64(-1ll); // duration field
        }
        cursor.put32(0x00010000); // rate field
        cursor.put16(0x100); // volume field
        cursor.put16(0); // reserved field
        cursor.put32(0); cursor.put32(0); // reserved field
                                          // matrix field
        cursor.put32(0x00010000); cursor.put32(0); cursor.put32(0);
        cursor.put32(0); cursor.put32(0x00010000); cursor.put32(0);
        cursor.put32(0); cursor.put32(0); cursor.put32(0x40000000);
        // pre_defined field
        cursor.put32(0); cursor.put32(0); cursor.put32(0); cursor.put32(0); cursor.put32(0); cursor.put32(0);
        cursor.put32(0); // trackID field

        return true;
    }

    /*
    * NAME ::
    *         MdhdBox::MdhdBox() base constructor(s)
    *
    * DESCRIPTION ::
    *    Base initialization of a MdhdBox leaf box.  This is built upon an IsoBox
    *   and contains the methods necessary to construct a valid Mdhd box.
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
    MdhdBox::MdhdBox(uint8_t version,
                     uint32_t flags,
                     uint32_t timescale,
                     eBoxHdrType boxHdrType) :
        IsoBox("mdhd", (uint32_t)0, boxHdrType),
        m_version(version),
        m_flags(flags),
        m_timescale(timescale)
    {}


    /*
    * NAME ::
    *         MdhdBox::setLengths()
    *
    * DESCRIPTION ::
    *    This is a virtual instance of setLength's and is only relevant to the Mvhd
    *  leaf.  It decomposes the flags and header-type to calculate the required
    * data space needed to hold this Mvhd box.
    *
    * ARGUMENTS ::
    *    None
    *
    * RETURN ::
    *    uint32_t len - the overall length of this Mvhd leaf
    */
    uint32_t MdhdBox::setLengths() {
        uint32_t len = 0;

        /* Calculate total length - this is the sum of the following:
        *    o box header
        if (version==1) {
        unsigned int(64) creation_time;
        unsigned int(64) modification_time;
        unsigned int(32) timescale;
        unsigned int(64) duration;
        } else { // version==0
        unsigned int(32) creation_time;
        unsigned int(32) modification_time;
        unsigned int(32) timescale;
        unsigned int(32) duration;
        }
        bit(1) pad = 0;
        unsigned int(5)[3] language; // ISO-639-2/T language code
        unsigned int(16) pre_defined = 0;
        */

        len += getHdrLength();
        len += sizeof(uint32_t); // version && flags field
        if (m_version == 0) {
            len += sizeof(uint32_t); // creation_time field
            len += sizeof(uint32_t); // modification_time field
            len += sizeof(uint32_t); // timescale field
            len += sizeof(uint32_t); // duration field
        } else {
            len += sizeof(uint64_t); // creation_time field
            len += sizeof(uint64_t); // modification_time field
            len += sizeof(uint32_t); // timescale field
            len += sizeof(uint64_t); // duration field
        }
        len += sizeof(uint32_t); // rest

        setBoxLength(len);

        return len;
    }


    /*
    * NAME MdhdBox
    *         MdhdBox::build()
    *
    * DESCRIPTION ::
    *    This build method will construct a valid Mvhd leaf-box using the data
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
    bool MdhdBox::build(iso14496_12::WrScatterCursor cursor) {
        /* Construct a new cursor for this box based on the current cursor */
        setBoxBody(cursor);

        // Write name and length into the header for this box
        writeBoxHdr();
        cursor.move(getHdrLength());

        cursor.put32((m_version << 24) | m_flags);

        if (m_version == 0) {
            cursor.put32(0); // creation_time field
            cursor.put32(0); // modification_time field
            cursor.put32(m_timescale); // timescale field
            cursor.put32(-1); // duration field
        } else {
            cursor.put64(0); // creation_time field
            cursor.put64(0); // modification_time field
            cursor.put32(m_timescale); // timescale field
            cursor.put64(-1ll); // duration field
        }
        cursor.put32(0); // language and padding

        return true;
    }

    /*
    * NAME ::
    *         HdlrBox::HdlrBox() base constructor(s)
    *
    * DESCRIPTION ::
    *    Base initialization of a HdlrBox leaf box.  This is built upon an IsoBox
    *   and contains the methods necessary to construct a valid Hdlr box.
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
    HdlrBox::HdlrBox(ABR_STREAM_TYPE streamType,
                     eBoxHdrType boxHdrType) :
        IsoBox("hdlr", (uint32_t)0, boxHdrType),
        m_version(0),
        m_flags(0),
        m_handlerType(0)
    {
        switch (streamType)
        {
        case ABR_STREAM_VIDEO:
            m_handlerType = iso14496_12::Hdlr::HDLR_TYPE_VIDEO;
            break;
        case ABR_STREAM_AUDIO:
            m_handlerType = iso14496_12::Hdlr::HDLR_TYPE_AUDIO;
            break;
        case ABR_STREAM_SUBTITLE:
            m_handlerType = iso14496_12::Hdlr::HDLR_TYPE_SUBT;
            break;
        case ABR_STREAM_TYPE_MAX:
        default:
            LOG_ASSERT_ALWAYS("Unknown stream type: " + porting::lexical_cast<porting::string>(streamType));
            break;
        }
    }


    /*
    * NAME ::
    *         HdlrBox::setLengths()
    *
    * DESCRIPTION ::
    *    This is a virtual instance of setLength's and is only relevant to the Mvhd
    *  leaf.  It decomposes the flags and header-type to calculate the required
    * data space needed to hold this Mvhd box.
    *
    * ARGUMENTS ::
    *    None
    *
    * RETURN ::
    *    uint32_t len - the overall length of this Mvhd leaf
    */
    uint32_t HdlrBox::setLengths() {
        uint32_t len = 0;

        /* Calculate total length - this is the sum of the following:
        *    o box header
        unsigned int(32) pre_defined = 0;
        unsigned int(32) handler_type;
        const unsigned int(32)[3] reserved = 0;
        string name;
        */

        len += getHdrLength();
        len += sizeof(uint32_t); // version && flags field
        len += sizeof(uint32_t); // pre_defined field
        len += sizeof(uint32_t); // handler_type field
        len += 3 * sizeof(uint32_t); // reserved field
        len += sizeof(uint8_t); // name (null-terminated) field

        setBoxLength(len);

        return len;
    }


    /*
    * NAME HdlrBox
    *         HdlrBox::build()
    *
    * DESCRIPTION ::
    *    This build method will construct a valid Hdlr leaf-box using the data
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
    bool HdlrBox::build(iso14496_12::WrScatterCursor cursor) {
        /* Construct a new cursor for this box based on the current cursor */
        setBoxBody(cursor);

        // Write name and length into the header for this box
        writeBoxHdr();
        cursor.move(getHdrLength());

        cursor.put32((m_version << 24) | m_flags);

        cursor.put32(0); // pre_defined field
        cursor.put32(m_handlerType); // handler_type field
        cursor.put32(0); // reserved field
        cursor.put32(0); // reserved field
        cursor.put32(0); // reserved field
        cursor.put8(0); // name ""

        return true;
    }
} // namespace abr

/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ISOBMFFBOXHELPER_H
#define ISOBMFFBOXHELPER_H

#include "PortableObjects.h"
#include "Endianness.h"
#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "IsoBmffFragment.h"
#include "ScatterCursor.h"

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
            return ((NULL == m_subBoxes) ? true : false);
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
        vIsoBox::iterator lastSubLevelBox() { return m_subBoxes->end(); }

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
            m_predLst.resize(predLstSz + 1);    // Boost the size of the Vector by 1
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

        void setFirstSampleFlags(uint32_t flags) {
            m_firstSampleFlags = flags;
        }

        void setSampleDetails(uint32_t duration, uint32_t size) {
            m_sampleTotalDuration = duration;
            m_sampleTotalSize = size;
        }

    private:
        uint8_t   m_version;
        uint32_t  m_flags;
        uint32_t  m_sampleCnt;
        uint32_t  m_sampleSz;
        uint32_t  m_firstSampleFlags;
        uint32_t  m_sampleTotalDuration;
        uint32_t  m_sampleTotalSize;
    };


    /**
    * Leaf definition for a derived Tfdt box.  Primarily concerned with the
    * construction of a valid box, so this is where the local definitions for the
    * flags, build, and setLengths() are stashed.
    */
    class TfdtBox : public IsoBox {
    public:
        /**
        * Primary constructor.  Includes version and flags fields which are
        * specific to Tfdt boxes, as well as a sampleCnt and boxHdrType.  These
        * elements are stored locally and used to derive the length of this Tfdt
        * box.
        *
        * @param mediaDecodeTime - mediaDecodeTime to store in box
        * @param use64bits - store 32 or 64 bit version of time
        * @param boxHdrType - one of NORMAL, EXTENDED, INFINITE
        */
        TfdtBox(uint64_t mediaDecodeTime,
                bool use64bits = true,
                eBoxHdrType boxHdrType = NORMAL_HDR);

        /**
        * Simple Destructor
        */
        ~TfdtBox() {}

        /**
        * Tfdt specific version of this routine.  Calculates the overall length of
        * this Tfdt given the configured flags and sampleCnt values.
        *
        * @return the length of this Tfdt box.
        */
        uint32_t setLengths();

        /**
        * Tfdt specific version of this routine.  Constructs a version of this Tfdt
        * box in the space alloted.
        *
        * @param *data - pointer to a memory buffer into which to build this box
        * @return true if this box built correctly, false otherwise.
        */
        bool build(iso14496_12::WrScatterCursor cursor);

    private:
        uint8_t   m_version;
        uint32_t  m_flags;
        uint64_t  m_mediaDecodeTime;
    };


    /**
    * Leaf definition for a derived Mvhd box.  Primarily concerned with the
    * construction of a valid box, so this is where the local definitions for the
    * flags, build, and setLengths() are stashed.
    */
    class MvhdBox : public IsoBox {
    public:
        /**
        * Primary constructor.  Includes version and flags fields which are
        * specific to Mvhd boxes, as well as a sampleCnt and boxHdrType.  These
        * elements are stored locally and used to derive the length of this Mvhd
        * box.
        *
        * @param timescale - Timescale to store in box
        * @param boxHdrType - one of NORMAL, EXTENDED, INFINITE
        */
        MvhdBox(uint8_t version,
                uint32_t flags,
                uint32_t timescale,
                eBoxHdrType boxHdrType = NORMAL_HDR);

        /**
        * Simple Destructor
        */
        ~MvhdBox() {}

        /**
        * Mvhd specific version of this routine.  Calculates the overall length of
        * this Mvhd given the configured flags and sampleCnt values.
        *
        * @return the length of this Mvhd box.
        */
        uint32_t setLengths();

        /**
        * Mvhd specific version of this routine.  Constructs a version of this Mvhd
        * box in the space alloted.
        *
        * @param *data - pointer to a memory buffer into which to build this box
        * @return true if this box built correctly, false otherwise.
        */
        bool build(iso14496_12::WrScatterCursor cursor);

    private:
        uint8_t   m_version;
        uint32_t  m_flags;
        uint32_t  m_timescale;
    };

    /**
    * Leaf definition for a derived Mdhd box.  Primarily concerned with the
    * construction of a valid box, so this is where the local definitions for the
    * flags, build, and setLengths() are stashed.
    */
    class MdhdBox : public IsoBox {
    public:
        /**
        * Primary constructor.  Includes version and flags fields which are
        * specific to Mdhd boxes, as well as a sampleCnt and boxHdrType.  These
        * elements are stored locally and used to derive the length of this Mdhd
        * box.
        *
        * @param timescale - Timescale to store in box
        * @param boxHdrType - one of NORMAL, EXTENDED, INFINITE
        */
        MdhdBox(uint8_t version,
                uint32_t flags,
                uint32_t timescale,
                eBoxHdrType boxHdrType = NORMAL_HDR);

        /**
        * Simple Destructor
        */
        ~MdhdBox() {}

        /**
        * Mdhd specific version of this routine.  Calculates the overall length of
        * this Mvhd given the configured flags and sampleCnt values.
        *
        * @return the length of this Mdhd box.
        */
        uint32_t setLengths();

        /**
        * Mdhd specific version of this routine.  Constructs a version of this Mdhd
        * box in the space alloted.
        *
        * @param *data - pointer to a memory buffer into which to build this box
        * @return true if this box built correctly, false otherwise.
        */
        bool build(iso14496_12::WrScatterCursor cursor);

    private:
        uint8_t   m_version;
        uint32_t  m_flags;
        uint32_t  m_timescale;
    };

    /**
    * Leaf definition for a derived Hdlr box.  Primarily concerned with the
    * construction of a valid box, so this is where the local definitions for the
    * flags, build, and setLengths() are stashed.
    */
    class HdlrBox : public IsoBox {
    public:
        /**
        * Primary constructor.  Includes version and flags fields which are
        * specific to Hdlr boxes, as well as a sampleCnt and boxHdrType.  These
        * elements are stored locally and used to derive the length of this Hdlr
        * box.
        *
        * @param timescale - Timescale to store in box
        * @param boxHdrType - one of NORMAL, EXTENDED, INFINITE
        */
        HdlrBox(ABR_STREAM_TYPE streamType,
                eBoxHdrType boxHdrType = NORMAL_HDR);

        /**
        * Simple Destructor
        */
        ~HdlrBox() {}

        /**
        * Hdlr specific version of this routine.  Calculates the overall length of
        * this Hdlr given the configured flags and sampleCnt values.
        *
        * @return the length of this Hdlr box.
        */
        uint32_t setLengths();

        /**
        * Hdlr specific version of this routine.  Constructs a version of this Hdlr
        * box in the space alloted.
        *
        * @param *data - pointer to a memory buffer into which to build this box
        * @return true if this box built correctly, false otherwise.
        */
        bool build(iso14496_12::WrScatterCursor cursor);

    private:
        uint8_t   m_version;
        uint32_t  m_flags;
        uint32_t  m_handlerType;
    };

} // namespace abr

#endif // ISOBMFFBOXHELPER_H

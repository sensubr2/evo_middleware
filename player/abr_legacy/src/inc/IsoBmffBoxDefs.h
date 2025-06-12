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
 * second is IsoBmffBoxDefs.  The former contains base infrastructure and
 * factory classes.  The later (this file) contains methods that are 
 * specific to individual box types.
 *
 * @file IsoBmffBoxDefs.h
 * @date February 8, 2013
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_BOX_DEFS_H
#define ISOBMFF_BOX_DEFS_H

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "VectorMap.h"
#include "ScatterCursor.h"
#include "IsoBmffBox.h"


#define MyOffsetOf(strct, field) ((uintptr_t)((void *)&(((strct *)NULL)->field))) // offsetof() from stddef.h can potentially be used instead of this macro, CQ1836106

namespace legacy_iso14496_12 {

using namespace legacy_abr;


/**
 * Box Existence verifier.  This assures that required boxes are present in the
 * current fragment.
 */
class CompositionValidator : public IsoBmffValidator {
public:
    CompositionValidator(Node &thisFragment)
        : IsoBmffValidator("Basic Box Components box")
        , m_thisFrag(&thisFragment) {};

    ~CompositionValidator() { m_thisFrag = 0; };

    bool doAction();

private:
    Node *m_thisFrag;
};


/**
 * Box Duration verifier.  This assures that fragment has a valid duration
 */
class DurationValidator : public IsoBmffValidator {
public:
    DurationValidator(Node &thisFragment)
        : IsoBmffValidator("Fragment Duration")
        , m_thisFrag(&thisFragment) {};

    ~DurationValidator() { m_thisFrag = 0; };

    bool doAction();

private:
    Node *m_thisFrag;
};


/**
 * Box length verifier.  This assures that fragment content length's all gibe
 */
class LengthValidator : public IsoBmffValidator {
public:
    LengthValidator(Node &thisFragment)
        : IsoBmffValidator("Fragment Length")
        , m_thisFrag(&thisFragment) {};

    ~LengthValidator() { m_thisFrag = 0; };

    bool doAction();

private:
    Node *m_thisFrag;
};


/**
 * Class to provide accessors for the data contained within the MVHD box.
 *  MVHD box is defined in the ISO-BMFF spec in two versions - rev0 and rev1.
 *
 *  They are defined in 14496_12 section 8.2.2.2 as follows:
 *
 *  struct REF_ONLY_MovieHeaderBox_rev0 {
 *      uint32_t creation_time;
 *      uint32_t modification_time;
 *      uint32_t timescale;
 *      uint32_t duration;
 *      uint32_t rate;          // DEF: 0x00010000
 *      uint16_t volume;        // DEF: 0x0100
 *      uint16_t rsvd_1;        // DEF: 0
 *      uint32_t rsvd_2[2];     // DEF: 0
 *      uint32_t matrix[9];     // DEF: 0x00010000, 0, 0, 0, 0x00010000, 0, 0, 0, 0x40000000
 *      uint32_t pre_defined[6];// DEF: 0
 *      uint32_t next_track_ID;
 *  };
 *      
 *  struct REF_ONLY_MovieHeaderBox_rev1 {
 *      uint64_t creation_time;
 *      uint64_t modification_time;
 *      uint32_t timescale;
 *      uint64_t duration;
 *      uint32_t rate;          // DEF: 0x00010000
 *      uint16_t volume;        // DEF: 0x0100
 *      uint16_t rsvd_1;        // DEF: 0
 *      uint32_t rsvd_2[2];     // DEF: 0
 *      uint32_t matrix[9];     // DEF: 0x00010000, 0, 0, 0, 0100010000, 0, 0, 0, 0x40000000
 *      uint32_t pre_defined[6];// DEF: 0
 *      uint32_t next_track_ID;
 *  };
 *
 *
 */
class Mvhd : public Leaf {
public:
    /**
     * Construcor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Mvhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Mvhd() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Mvhd(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the creation time
     */
    uint64_t getCreationTime() { return m_creationTime; }

    /**
     * @return the modification time
     */
    uint64_t getmodificationTime() { return m_modificationTime; }

    /**
     * @return the timescale
     */
    uint32_t getTimeScale() { return m_timeScale; }

    /**
     * @return the duration
     */
    uint64_t getDuration() { return m_duration; }

    /**
     * @return the rate
     */
    uint32_t getRate() { return m_rate; }

    /**
     * @return the volume
     */
    uint16_t getVolume() { return m_volume; }

    /**
     * @return a scatter cursor to the matrix
     */
    ScatterCursor getMatrix() { return (getCursor() + m_matrixOffset); }

    /**
     * @return a next track ID
     */
    uint32_t getNextTrackID() { return m_nextTrackID; }

private:
    uint64_t  m_creationTime;
    uint64_t  m_modificationTime;
    uint32_t  m_timeScale;
    uint64_t  m_duration;
    uint32_t  m_rate;
    uint16_t  m_volume;
    uint16_t  m_matrixOffset;
    uint32_t  m_nextTrackID;
};


/**
 * MVHD leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class MvhdValidator : public IsoBmffValidator {
public:
    MvhdValidator(Mvhd &thisBox)
        : IsoBmffValidator("MVHD box")
        , thisMvhd(&thisBox) {};

    ~MvhdValidator() { thisMvhd = 0; };

    bool doAction();

private:
    Mvhd *thisMvhd;
};


/**
 * Class to provide accessors for the data contained within the TRUN box.
 *  TRUN box is defined in the ISO-BMFF spec as:
 *
 * aligned(8) class TrackRunBox
 *   extends FullBox("trun", version, tr_flags) {
 *   unsigned int(32) sample_count;
 *   // the following are optional fields
 *   signed int(32) data_offset;
 *   unsigned int(32) first_sample_flags;
 *   // all fields in the following array are optional {
 *         unsigned int(32)  sample_duration;
 *         unsigned int(32)  sample_size;
 *         unsigned int(32)  sample_flags
 *         if (version == 0)
 *            { unsigned int(32) sample_composition_time_offset; }
 *         else
 *            { signed int(32) sample_composition_time_offset; }
 *      }[ sample_count ]
 *  }
 */
class Trun : public Leaf {
public:
    /**
     * Construcor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Trun(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Trun() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Trun(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the number of samples listed in the TRUN table
     */
    size_t getSampleCount() const { return m_sampleCount; }

    /**
     * @return the optional dataOffset
     */
    uint32_t getDataOffset() const { return m_dataOffset; }

    /**
     * @return a cursor into the sample table
     */
    ScatterCursor getSampleTable() const { return getCursor() + m_sampleTable; }

    /**
     * @return the total ticks references in this fragment's TRUN table
     */
    uint64_t getTotalDuration() { return ((m_totalDuration * 1000)/m_timeScale); }

    /**
     * Set the timescale class variable - used in translating the embedded
     * timeval to a publishable value (which will be Msec based)
     * @return void
     */
    void setTimeScale(uint32_t timeScale) { m_timeScale = timeScale; }

    /**
     * @return the (optional) first entry flags field
     */
    uint32_t getSampleFlags() const { return m_sampleFlags; }

    //table accessors
    /**
     * Find the sample duration of a frame at a specific index
     * @param index
     * @return sample duration
     */
    uint32_t sampleDuration(uint32_t index);

    /**
     * Find the size of a frame at a specific index
     * @param index
     * @return size of frame
     */
    uint32_t sampleSize(uint32_t index);

    /**
     * Find the flags (defined by ISO-BMFF) of a frame at a specific index
     * @param index
     * @return flags
     */
    uint32_t sampleFlags(uint32_t index);

    /**
     * Find the Composition Time Offset of a sample at a specific index
     * @param index
     * @return CTO
     */
    uint32_t sampleCto(uint32_t index);

    enum trunFlags {
        SAMPLE_DURATION_PRESENT    = 0x100,
        SAMPLE_SIZE_PRESENT        = 0x200,
        SAMPLE_FLAGS_PRESENT       = 0x400,
        SAMPLE_CTO_PRESENT         = 0x800,

        DATA_OFFSET_PRESENT        = 0x01,
        FIRST_SAMPLE_FLAGS_PRESENT = 0x04,
    };

private:
    uint32_t  m_sampleCount;
    uint32_t  m_dataOffset;
    uint32_t  m_sampleFlags;
    uint64_t  m_totalDuration;

    // All offset's in this block will fall within the first few words of the
    // box start.
    uint8_t   m_sampleTable;
    uint8_t   m_sampleDurationOffset;
    uint8_t   m_sampleSizeOffset;
    uint8_t   m_sampleFlagsOffset;
    uint8_t   m_sampleCtoOffset;

    uint32_t  m_tableWidth;
    uint32_t  m_timeScale;
};


/**
 * TRUN leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class TrunValidator : public IsoBmffValidator {
public:
    TrunValidator(Trun &thisBox)
        : IsoBmffValidator("TRUN box")
        , thisTrun(&thisBox) {};

    ~TrunValidator() { thisTrun = 0; };

    bool doAction();

private:
    Trun *thisTrun;
};


/**
 * Class to provide accessors for the data contained within the MDAT box.
 *  MDAT box is defined in the ISO-BMFF spec as:
 *
 * Right now this is empty, but eventually we should be able to add accessors to
 * decode the raw video/audio that's contained in this box.
 */
class Mdat : public Leaf {
public:
    /**
     * Construcor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Mdat(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Mdat() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Mdat(cursor, boxSz, hdrSz, parent);
    }

private:
};


/**
 * MDAT leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class MdatValidator : public IsoBmffValidator {
public:
    MdatValidator(Mdat &thisBox)
        : IsoBmffValidator("MDAT box")
        , thisMdat(&thisBox) {};

    ~MdatValidator() { thisMdat = 0; };

    bool doAction();

private:
    Mdat *thisMdat;
};


/**
 * Class to provide accessors for the data contained within the SIDX box.
 *  SIDX box is defined in the ISO-BMFF spec 14496_12 section 8.2.2.2 as:
 *
 *  struct SegmentIndexBox_rev0 {
 *      uint32_t reference_ID;
 *      uint32_t timescale;
 *      uint32_t earliest_presentation_time;
 *      uint32_t first_offset;
 *      uint16_t reserved0;
 *      uint16_t reference_count;
 *      SegmentIndexBoxEntry entries[0];
 *  };
 *      
 *  struct SegmentIndexBox_revN {
 *      uint32_t reference_ID;
 *      uint32_t timescale;
 *      uint64_t earliest_presentation_time;
 *      uint64_t first_offset;
 *      uint16_t reserved0;
 *      uint16_t reference_count;
 *      SegmentIndexBoxEntry entries[0];
 *  };
 *      
 *  union SegmentIndexBoxEntry {
 *      uint32_t u32[3];
 *      struct {
 *          union {
 *              uint32_t size;
 *              struct {
 *                  // for clarification ... not endian-safe
 *                  uint32_t size:31;// bits 0-30
 *                  uint32_t type:1; // bit 31
 *              } bf;
 *          } reference;
 *          uint32_t subsegment_duration;
 *          union {
 *              uint32_t delta_time;
 *              struct {
 *                  // for clarification ... not endian-safe
 *                  uint32_t delta_time:31;// bits 0-30
 *                  uint32_t contained:1;   // bit 31
 *              } bf;
 *          } RAP;
 *      } body;
 *  };
 */
class Sidx : public Leaf {
public:
    /* SegmentIndexBox :: roughly translated (for offset purposes) */
    struct SegmentIndexBoxEntry {
        uint32_t REF_size;
        uint32_t subsegment_duration;
        uint32_t RAP_delta_time;
    };

    enum {
        SIDX_REF_SHFT    = 31,
        SIDX_REF_MASK    = (1<<SIDX_REF_SHFT),
        RAP_PRESENT_SHFT = 31,
        RAP_PRESENT_MASK = (1<<RAP_PRESENT_SHFT),
    };

    /**
     * Construcor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Sidx(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Sidx() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Sidx(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the total ticks references in this fragment's TRUN table
     */
    uint64_t getTotalDuration() { return m_totalDuration; }

    /**
     * @return the total number of samples contained in this sidx box
     */
    size_t getSampleCount() { return m_referenceCount; }

    /**
     * @return the track_ID for the referenced stream
     */
    uint32_t getReferenceID() { return m_reference_ID; }

    //table accessors
    /**
     * Find the sample duration of a frame at a specific index
     * @param index to be examined
     * @param[out] sample duration of the indexed sample
     * @param[out] type the reference type of this sidx sample
     * @return 
     * @return true if successful
     */
    bool sampleDuration(uint32_t index, uint32_t &duration, uint32_t &type);

    /**
     * Find the size of a frame at a specific index
     * @param[in] index of the sample to be examined
     * @param[out] size of the indexed sample
     * @param[out] type the reference type of this sidx sample
     * @return true if successful
     */
    bool sampleSize(uint32_t index, uint32_t &size, uint32_t &type);

    /**
     * Find the RAP entry of this sample.
     * @param[in] index of the sample to be examined
     * @param[out] delta RAP time for this sample
     * @param[out] type the reference type of this sidx sample
     * @param[out] true/false if this sample has a RAP
     * @return true if successful
     */
    bool sampleRAP(uint32_t index, uint32_t &delta, uint32_t &type, uint32_t &RAP);

private:
    uint32_t  m_reference_ID;
    uint32_t  m_timescale;
    uint64_t  m_earliestPresentationTime;
    uint64_t  m_firstOffset;
    uint32_t  m_referenceCount;
    uint64_t  m_totalDuration;
    uint32_t  m_baseSampleEntryOffset;
};


/**
 * SIDX leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SidxValidator : public IsoBmffValidator {
public:
    SidxValidator(Sidx &thisBox)
        : IsoBmffValidator("SIDX box")
        , thisSidx(&thisBox) {};

    ~SidxValidator() { thisSidx = 0; };

    bool doAction();

private:
    Sidx *thisSidx;
};


} //namespace iso14496_12

#endif /* ISOBMFF_BOX_DEFS_H_ */

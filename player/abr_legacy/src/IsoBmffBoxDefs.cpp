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
 * second is IsoBmffBoxDefs.  The former contains base infrastructure and
 * factory classes.  The later (this file) contains methods that are 
 * specific to individual box types.
 *
 * @file IsoBmffBoxDefs.cpp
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

namespace legacy_iso14496_12 {

using namespace legacy_abr;

bool CompositionValidator::doAction() {
    bool retVal = true;

    const porting::vector<porting::string> reqBox =
        porting::list_of<porting::string>("styp")("moof")("ftyp")("moov")("mdat");
     legacy_iso14496_12::IsoBmffBoxGrp tmpBox;


    for (size_t i=0; i<reqBox.size(); ++i) {
        if (!(m_thisFrag->getBoxGrp(reqBox[i], tmpBox))) {
            porting::string errMsg = "RequiredBox \"";
            errMsg += reqBox[i];
            errMsg += "\" is absent";
            reportError(errMsg);
            retVal = false;
            break;
        }
    }

    return retVal;
}


bool DurationValidator::doAction() {
    uint64_t duration = m_thisFrag->getFragment()->getFragmentDuration();
    if (duration == 0) {
        reportError("No valid duration data found");
        return false;
    }

    return true;
}


bool LengthValidator::doAction() {
    bool lengthOK = true;

    legacy_iso14496_12::IsoBmffBoxGrp mdatBoxes;
    legacy_iso14496_12::IsoBmffBoxGrp moofBoxes;
    if (!m_thisFrag->getBoxGrp("moof", moofBoxes)) {
        reportError("Failed to find valid moof box");
        lengthOK = false;
    }

    if (!m_thisFrag->getBoxGrp("mdat", mdatBoxes)) {
        reportError("Failed to find valid mdat box");
        lengthOK = false;
    }

    if (lengthOK) {
        legacy_iso14496_12::IsoBmffBoxGrp sidxBoxes;
        if (m_thisFrag->getBoxGrp("sidx", sidxBoxes)) {
            for (size_t i=0; i<sidxBoxes.size(); ++i) {
                legacy_iso14496_12::Sidx *sidxBox =
                    static_cast<legacy_iso14496_12::Sidx *>(sidxBoxes[i]);
                uint64_t sidxSize = 0;
                uint64_t sidxRefSize = 0;
                uint32_t type;
                uint32_t size;
                uint32_t sampleCount = sidxBox->getSampleCount();
                for (uint32_t ii=0; ii<sampleCount; ++ii) {
                    if (sidxBox->sampleSize(ii, size, type)) {
                        if (type == 0) {
                            sidxSize += size;    // References a media segment
                            
                        } else {
                            sidxRefSize += size; // References other sidx boxes
                        }
                    }
                }

                if ((sidxSize == 0) && (sidxRefSize == 0)) {
                    continue;
                }

                if (moofBoxes.size() <= i) {
                    reportError("sidx-required moof box isn't present");
                    lengthOK = false;
                } else if (mdatBoxes.size() <= i) {
                    reportError("sidx-required mdat box isn't present");
                    lengthOK = false;
                } else {
                    /* Do nothing - but keep Klocwork happy */
                }

                if (lengthOK) {
                    uint64_t tmpLen = (moofBoxes[i]->getBoxSize() +
                                   mdatBoxes[i]->getBoxSize());
                    if (tmpLen != sidxSize) {
                        reportError("reported sidx box length didn't match"
                                    " media segment content");
                        lengthOK = false;
                    }
                }

                if (!lengthOK) {
                    break;
                }
            }
        }
    }

    if (lengthOK) {
        for (size_t i=0; i<moofBoxes.size(); ++i) {
            legacy_iso14496_12::IsoBmffBoxGrp trafBoxes;
            legacy_iso14496_12::IsoBmffBoxGrp::iterator trafIter;

            if (!moofBoxes[i]->getBoxGrp("traf", trafBoxes)) {
                continue;
            }

            uint32_t trunSize = 0;
            for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {
                legacy_iso14496_12::IsoBmffBoxGrp trunBoxes;
                if (!(*trafIter)->getBoxGrp("trun", trunBoxes)) {
                    continue;
                }

                for (size_t ii=0; ii<trunBoxes.size(); ++ii) {
                    legacy_iso14496_12::Trun *trunBox =
                        (legacy_iso14496_12::Trun *)(trunBoxes[ii]);

                    uint32_t sampleCount = trunBox->getSampleCount();
                    for (uint32_t iii=0; iii<sampleCount; ++iii) {
                        trunSize += trunBox->sampleSize(iii);
                    }
                }
            }

            if (trunSize != mdatBoxes[i]->getDataLength()) {
                reportError("trun size didn't match associated mdat box length");
                lengthOK = false;
                break;
            }
        }
    }

    return lengthOK;
}


Mvhd::Mvhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("mvhd"), boxSz, hdrSz, parent)
    , m_creationTime(0)
    , m_modificationTime(0)
    , m_timeScale(10000000)
    , m_duration(0)
    , m_rate(0x00010000)
    , m_volume(0x0100)
    , m_matrixOffset(0)
    , m_nextTrackID(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor() + getHdrSize());

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.  The rest of the length checks can be deferred to
     *  the end as we're not actually touching the data-buffer at this time.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if (version == 0) {
            m_creationTime = boxCursor.get32();
            m_modificationTime = boxCursor.get32();
            m_timeScale = boxCursor.get32();
            m_duration = boxCursor.get32();

        } else if (version == 1) {
            m_creationTime = boxCursor.get64();
            m_modificationTime = boxCursor.get64();
            m_timeScale = boxCursor.get32();
            m_duration = boxCursor.get64();

        } else {
            /* Do nothing - but keep Klocwork happy */
        }

        m_rate = boxCursor.get32();
        m_volume = boxCursor.get16();  // u16 volume is followed by u16 reserved
        boxCursor.move(sizeof(uint16_t));
        m_matrixOffset = static_cast<uint16_t>(boxCursor.getIndex());
        boxCursor.move(sizeof(uint32_t) * 9);
        m_nextTrackID = boxCursor.get32();

        getFragment()->addValidationAction(new MvhdValidator(*this));
    }
};


bool MvhdValidator::doAction() {
    return true;
}

 
Trun::Trun(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("trun"), boxSz, hdrSz, parent)
    , m_sampleCount(0)
    , m_dataOffset(0)
    , m_sampleFlags(0)
    , m_totalDuration(0)
    , m_sampleTable(0)
    , m_sampleDurationOffset(0)
    , m_sampleSizeOffset(0)
    , m_sampleFlagsOffset(0)
    , m_sampleCtoOffset(0)
    , m_tableWidth(0)
    , m_timeScale(10000000)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor() + getHdrSize());

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.  The rest of the length checks can be deferred to
     *  the end as we're not actually touching the data-buffer at this time.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        // From here on down we're just pulling addresses together.
        m_sampleCount = boxCursor.get32();

        // data-offset-present
        if (flags & DATA_OFFSET_PRESENT) {
            m_dataOffset = boxCursor.get32();
        }

        // first-sample-flags-present
        if (flags & FIRST_SAMPLE_FLAGS_PRESENT) {
            m_sampleFlags = boxCursor.get32();
        }

        m_sampleTable = static_cast<uint8_t>(boxCursor.getIndex());

        // sample-duration-present
        if (flags & SAMPLE_DURATION_PRESENT) {
            m_sampleDurationOffset = static_cast<uint8_t>(boxCursor.getIndex());
            m_tableWidth += sizeof(uint32_t);
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-size-present
        if (flags & SAMPLE_SIZE_PRESENT) {
            m_sampleSizeOffset     = static_cast<uint8_t>(boxCursor.getIndex());
            m_tableWidth += sizeof(uint32_t);
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-flags-present
        if (flags & SAMPLE_FLAGS_PRESENT) {
            m_sampleFlagsOffset    = static_cast<uint8_t>(boxCursor.getIndex());
            m_tableWidth += sizeof(uint32_t);
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-composition-flags-present
        if (flags & SAMPLE_CTO_PRESENT) {
            m_sampleCtoOffset      = static_cast<uint8_t>(boxCursor.getIndex());
            m_tableWidth += sizeof(uint32_t);
            boxCursor.move(sizeof(uint32_t));
        }

        /* Overall box length is the sum of the overhead words (sampleCount,
         *  flags/version) plus the table-entries.  The "-1" accounts for the
         *  fact that the first table entry has already been examined.
         */
        int64_t    boxLen;
        boxLen  =
            (boxCursor.getIndex() - (getCursor().getIndex() + getHdrSize()));

        if (getSampleCount() > 0) {
            boxLen += (m_tableWidth * (getSampleCount() - 1));
        }

        if (boxLen < boxSz) {     // Box content is shorter than claimed length
            setBoxState(BOX_INVALID_BAD_LENGTH);

        } else if (boxLen > boxSz) {// Box content is longer than claimed length
            setBoxState(BOX_INVALID_BAD_LENGTH);

        } else {                  // Box content is equal to claimed length
            setBoxState(BOX_VALID);

            getFragment()->addValidationAction(new TrunValidator(*this));

            if (flags & SAMPLE_DURATION_PRESENT) {
                ScatterCursor sampleDur(getCursor() + m_sampleDurationOffset);

                /* Iterate through the table, accumulating the durations into
                 * one SUM
                 */
                for (size_t idx=0; idx<getSampleCount(); ++idx) {
                    m_totalDuration += sampleDur.get32(m_tableWidth);
                }
            }
        }
    }
}


uint32_t Trun::sampleDuration(uint32_t index) {
    if (!getCursor().isSetup() ||
        (index > getSampleCount()) ||
        !(getHeaderFlags() & SAMPLE_DURATION_PRESENT)) {
        return 0;

    } else {
        uint32_t entryOffset = (index * m_tableWidth);

        return (getCursor() + m_sampleDurationOffset + entryOffset).get32(0);
    }
}


uint32_t Trun::sampleSize(uint32_t index) {
    if (!getCursor().isSetup() ||
        (index > getSampleCount()) ||
        !(getHeaderFlags() & SAMPLE_SIZE_PRESENT)) {
        return 0;

    } else {
        uint32_t entryOffset = (index * m_tableWidth);

        return (getCursor() + m_sampleSizeOffset + entryOffset).get32(0);
    }
}


uint32_t Trun::sampleFlags(uint32_t index) {
    if (!getCursor().isSetup() ||
        (index > getSampleCount()) ||
        !(getHeaderFlags() & SAMPLE_FLAGS_PRESENT)) {
        return 0;

    } else {
        uint32_t entryOffset = (index * m_tableWidth);

        return (getCursor() + m_sampleFlagsOffset + entryOffset).get32(0);
    }
}


uint32_t Trun::sampleCto(uint32_t index) {
    if (!getCursor().isSetup() ||
        (index > getSampleCount()) ||
        !(getHeaderFlags() & SAMPLE_CTO_PRESENT)) {
        return 0;

    } else {
        uint32_t entryOffset = (index * m_tableWidth);

        return (getCursor() + m_sampleCtoOffset + entryOffset).get32(0);
    }
}


bool TrunValidator::doAction() {
    legacy_iso14496_12::IsoBmffBoxGrp moovBoxes;
    if (thisTrun->getFragment()->getBoxGrp("moov", moovBoxes)) {
        if (moovBoxes.size() > 1) {
            reportError("there is more than one moov box ...continuing");
        }
        legacy_iso14496_12::IsoBmffBoxGrp mvhdBoxes;
        if (!moovBoxes[0]->getBoxGrp("mvhd", mvhdBoxes)) {
            reportMessage("no mvhd box in this media segment");
            return false;
        }
        if (mvhdBoxes.size() > 1) {
            reportMessage("there is more than one mvhd box ... continuing");
        }
        legacy_iso14496_12::Mvhd *mvhdBox = (legacy_iso14496_12::Mvhd *)mvhdBoxes[0];
        thisTrun->setTimeScale(mvhdBox->getTimeScale());
    }

    return true;
}


Mdat::Mdat(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("mdat"), boxSz, hdrSz, parent) {

    setBoxState(BOX_VALID);

    getFragment()->addValidationAction(new MdatValidator(*this));
}

bool MdatValidator::doAction() {
    return true;
}


Sidx::Sidx(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("sidx"), boxSz, hdrSz, parent)
    , m_reference_ID(0)
    , m_timescale(10000000)
    , m_earliestPresentationTime(0)
    , m_firstOffset(0)
    , m_referenceCount(0)
    , m_totalDuration(0)
    , m_baseSampleEntryOffset(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor() + getHdrSize());

    decodeBoxExtFields(boxCursor.get32(), flags, version);

    m_reference_ID = boxCursor.get32();
    m_timescale = boxCursor.get32();
    
    if (version == 0) {
        m_earliestPresentationTime = boxCursor.get32();
        m_firstOffset = boxCursor.get32();

    } else {
        m_earliestPresentationTime = boxCursor.get64();
        m_firstOffset = boxCursor.get64();
    }

    m_referenceCount = boxCursor.get32();
    m_baseSampleEntryOffset = static_cast<uint16_t>(boxCursor.getIndex());
    if (!(m_referenceCount >> 16)) {
        boxCursor.move(MyOffsetOf(SegmentIndexBoxEntry, subsegment_duration));
        
        for (uint32_t idx=0; idx<m_referenceCount; ++idx) {
            m_totalDuration += boxCursor.get32(sizeof(SegmentIndexBoxEntry));
            // boxCursor.move(sizeof(SegmentIndexBoxEntry));
        }
        m_totalDuration *= 1000;
        m_totalDuration /= m_timescale;
    }
    
    setBoxState(BOX_VALID);

    getFragment()->addValidationAction(new SidxValidator(*this));
}


bool Sidx::sampleDuration(uint32_t index, uint32_t &duration, uint32_t &type) {
    if (index > getSampleCount()) {
        return false;
    }

    uint32_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor() + m_baseSampleEntryOffset + seEntryOffset);
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    type &= SIDX_REF_MASK;
    type >>= SIDX_REF_SHFT;

    duration = (se + MyOffsetOf(SegmentIndexBoxEntry, subsegment_duration)).get32(0);

    return true;
}


bool Sidx::sampleSize(uint32_t index, uint32_t &size, uint32_t &type) {
    if (index > getSampleCount()) {
        return false;
    }

    uint32_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor() + m_baseSampleEntryOffset + seEntryOffset);
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    size = type & ~SIDX_REF_MASK;
    type = ((type & SIDX_REF_MASK) >> SIDX_REF_SHFT);

    return true;
}


bool Sidx::sampleRAP(uint32_t index, uint32_t &delta,
                     uint32_t &type, uint32_t &RAP) {
    if (index > this->getSampleCount()) {
        return false;
    }

    uint32_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor() + m_baseSampleEntryOffset + seEntryOffset);
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    type = ((type & SIDX_REF_MASK) >> SIDX_REF_SHFT);

    RAP = (se + MyOffsetOf(SegmentIndexBoxEntry, RAP_delta_time)).get32(0);

    delta = RAP & ~RAP_PRESENT_MASK;
    RAP = ((RAP & RAP_PRESENT_MASK) >> RAP_PRESENT_SHFT);

    return true;
}


bool SidxValidator::doAction() {
    return true;
}


} //namespace iso14496_12

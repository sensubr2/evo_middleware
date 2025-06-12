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
#include "PCR.h"
#include "InitializationVector.h"
#include "IsoBmffEncryptionDefs.h"


#define MyOffsetOf(strct, field) ((uintptr_t)((void *)&(((strct *)NULL)->field))) // offsetof() from stddef.h can potentially be used instead of this macro, CQ1836106
#define MISRA_FRIENDLY_STRING_CONSTANT(a, b, c, d) (((a)*0x1000000) | ((b)*0x10000) | ((c)*0x100) | (d))
namespace abr {
    class Dec3ParsingTester;
    class Dac3ParsingTester;
}
namespace iso14496_12 {

using namespace abr;


#define ISOBMFF_DEFAULT_TIMESCALE 10000000


/*****************************************************************************
 *****************************************************************************
 ******************** A C C E S S   U N I T   S A M P L E ********************
 *****************************************************************************
 *****************************************************************************/
class IsoCodec;
class AccessUnitSample {
public:
    /** Little sub-class to help in in managing the merging of AU sample
     * entries. The IsoBmff spec declares a priority scheme where most-specific
     * information from lowest-level boxes can be optionally skipped and defined
     * by a unifying default. We'll manage this priority cascade by merging
     * whatever data exists at each level (lowest/specific first,
     * highest/generic last) and then presenting the logical sum of that data to
     * whoever needs it. This class simply helps us manage that task by
     * controlling if a field is set or not and gating subsequent updates once
     * setup.
     */
    enum {
        NAL_START_PREFIX = 0x00000001
    };

    template <typename T>
    class AccessUnitEntry {
    public:
        /** Simple constructor - sets entry to initial/unset condition. */
        AccessUnitEntry(AccessUnitSample &parent) : AUS(parent), m_val(0), m_isSet(false) {}
        /** Simple destructor */
        ~AccessUnitEntry() {};

        /** Return current value - regardless of m_isSet condition */
        uint32_t operator()() { return m_val; }

        /** Conditionally set to a uint32 */
        AccessUnitEntry &operator=(T newVal) {
            if (!m_isSet) {
                m_val = newVal;
                m_isSet = true;
            }
            return *this;
        }

        /** Conditionally set to a conditionally set entry */
        AccessUnitEntry &operator=(AccessUnitEntry rhs) { if (rhs) { *this = rhs.m_val; } return *this; }

        /** Check if we are equal to an unsigned 32-bit */
        bool     operator==(T val) { return (m_isSet && (m_val == val)); }

        /** Check if we are equal to another entry */
        bool     operator==(const AccessUnitEntry &rhs) { return ((m_isSet == rhs.m_isSet) && (m_val == rhs.m_val)); }

        /** Check if we aren't equal to another entry. */
        bool     operator!=(const AccessUnitEntry &rhs) { return !(*this == rhs); }

        /** Check if we are set. */
        operator bool() { return m_isSet; }

        /** Reset our state to unset */
        void     clear() { m_isSet = false; m_val = 0; }

        /** Return our value as a number in units of milliseconds */
        double toMilliseconds() { return ((static_cast<double>(m_val)*1000)/AUS.m_timeScale); }

        /** Return our value as a number in units of microseconds */
        double toMicroseconds() { return ((static_cast<double>(m_val)*1000000)/AUS.m_timeScale); }

        /** Return our value as a number in units of PCR */
        iso13818_1::PCR toPCR() { return iso13818_1::PCR().fromMicroseconds(static_cast<int64_t>(toMicroseconds())); }

    private:
        /** Reference to our parent class instance */
        AccessUnitSample &AUS;

        /** our value */
        T m_val;

        /** are we set? */
        bool     m_isSet;
    };


    /** Simple constructor - everything set to 0/NULL */
    AccessUnitSample();

    /** AuIterator constructor - setup timescale and startCodeLen
    * @param[in] timeScale to be used to convert times to clock-values.
    * @param[in] codec shared pointer to a protocol specific IsoCodec class
    * @param[in] dataCursor reference to a cursor describing any encoded content.
    */
    AccessUnitSample(uint32_t timeScale, porting::shared_ptr<IsoCodec> codec,
        const ScatterCursor &dataCursor = ScatterCursor());

    /** Simple destructor */
    ~AccessUnitSample() {}

    enum AU_CONTROL_FLAGS {
        /** Virgin state - no encoded data */
        NOTHING_SET          = 0,

        /** MASK corresponding to flags that are reset for each AU iteration
         * step
         */
        TRANSIENT_FLAGS      = 0x00FFFFFF,

        /** When accessing by NAL, this flag indicates that the provate
         * nalCursor is ready for use and doesn't need to be re-done
         */
        NAL_CURSOR_READY     = 0x00000001,

        /** The parameter-NAL's need to be (re)injected */
        INJECT_PARAMETER_SET = 0x00000002,

        /** MASK corresponding to flags that are *not* reset for each AU
         * iteration step
         */
        PERSISTENT_FLAGS     = 0xFF000000,

        /** This NAL needs to have it's NAL's converted from length-delimited
         * (default) to start-delimited (needed for ES output)
         */
        START_CODE_DELIMIT   = 0x01000000,

        /** For audio AU's, append an ADTS header to the front of the data */
        PREPEND_ADTS_HEADER   = 0x02000000
    };

    /** Set internal control-flags */
    void setCtl(uint32_t ctlFlag) { m_ctlFlags |= ctlFlag; }

    /** Check internal control-flag or data-state */
    bool chkCtl(uint32_t ctlFlag) { return ((m_ctlFlags & ctlFlag) != 0); }

    /** Clear internal control-flag or data-state */
    void clrCtl(uint32_t ctlFlag) { m_ctlFlags &= ~ctlFlag; }

    bool isIFrame();

    /** Intermediate reset of working data set. */
    void reset();

    /**
     * @return formatted cursor describing the data associated with the body of
     * the next NAL - this routine *skips* any prfix bytes.  This operation is
     * iterative - so each successive call will return each successive NAL in
     * the AU.
     */
    bool getNextNal(ScatterCursor &destCursor);

    /** @return formatted cursor describing this AU's data */
    ScatterCursor getAuCursor();

    /** Merge data from one AccessUnitSample into another. */
    AccessUnitSample operator+(const AccessUnitSample &rhs) {
        AccessUnitSample au(*this);
        au.size     = rhs.size;
        au.duration = rhs.duration;
        au.flags    = rhs.flags;
        au.cto      = rhs.cto;

        return au;
    }

    /** Self modify with the contents of another AccessUnitSample */
    AccessUnitSample &operator+=(const AccessUnitSample &rhs) {
        *this = *this + rhs;
        return *this;
    }

    /** Check for equality of this AUS with another */
    bool operator==(const AccessUnitSample &rhs) {
        bool retVal = true;
        if ((size != rhs.size)   || (duration != rhs.duration) ||
            (flags != rhs.flags) || (cto != rhs.cto)) {
            retVal = false;
        }
        return retVal;
    }

    /** Check for inequality of this AUS with another. */
    bool operator!=(const AccessUnitSample &rhs) { return !(*this == rhs); }

    /** Return the codec instance registered to this AU */
    IsoCodec *getCodec() { return m_codec.get(); }

    /**
     * Sets the internal CENC structure
     * @param cenc is the new cenc structure to start the processing of the sample with
     */
    void setCenc(iso23001_7::CENC* cenc) { m_cenc = cenc; }

    /** Inject the parameter NAL's into the current AU
     *
     * @param[in] cursor describing the source data (remains untouched)
     * @return cursor describing the modified data
     */
    ScatterCursor injectParamNals(const ScatterCursor &cursor);

    /** Convert the current AU prefixes from length to to START
     *
     * @param[in] cursor describing the source data (remains untouched)
     * @return cursor describing the modified data
     */
    ScatterCursor startCodeConvert(const ScatterCursor &cursor);

    /** @return the cenc structure for this sample */
    iso23001_7::CENC* getCenc() { return m_cenc; }

    /** Size/length of this access unit in bytes */
    AccessUnitEntry<uint32_t>  size;

    /** Duration of this access unit in timeScale units */
    AccessUnitEntry<uint32_t>  duration;

    /** Defined flags for this access unit (see iso14496_12 spec) */
    AccessUnitEntry<uint32_t>  flags;

    /** Composition time offset of this access unit in timsScale units (signed) */
    AccessUnitEntry<int32_t>  cto;

protected:
    /** Cursor referencing the data space at and following the current access
     * unit. Used by the Iterator to bump/walk the sequence of AU's in an MDAT
     * box
     */
    ScatterCursor  m_dataCursor;

private:
    /** Find a particular NAL type in the given AU (only works on length-prefix
     * NAL's). This routine will return the entire AU when startCodeLen is
     * 0. ALso, if tgtNalType is set to VALID_NAL than the next NAL in sequence
     * is identified
     *
     * @return bool - indicating the nalType was found.
     * @param[in]  cursor describing the source data
     * @param[in]  type of NAL to look for - see IsoCodec::NAL_TYPE
     * @param[out] index into the source cursor for the start of the target NAL
     * @param[out] index into the source cursor for the end of the target NAL
     */
    bool nalFind(const ScatterCursor &cursor, uint32_t tgtNalType,
                 uint32_t &startIndex, uint32_t &endIndex);

    /** Append an ADTS header to the front of an audio sample
     *
     * @param[in] cursor describing the source data (remains untouched)
     * @return cursor describing the modified data
     */
    ScatterCursor addADTSHeader(const ScatterCursor &cursor);

    /** Perform any processing necessary to prepare m_auCursor for use */
    ScatterCursor generateAuCursor(uint32_t ctlFlags);

    /** timeScale for the duration values of this access unit */
    uint32_t       m_timeScale;

    /** Codec control data extracted from relevant ISO boxes */
    porting::shared_ptr<IsoCodec> m_codec;

    /** Control and status flags for this AU */
    uint32_t       m_ctlFlags;

    /** Private cursor describing *just* the current AU.- used for nal iteration */
    ScatterCursor  m_nalCursor;

    /** Cenc structure for this sample */
    iso23001_7::CENC* m_cenc;

};



/*****************************************************************************
 *****************************************************************************
 ************************ B O X   V A L I D A T O R S ************************
 *****************************************************************************
 *****************************************************************************/
/** Box Existence verifier.  This assures that required boxes are present in the
 * current fragment.
 */
class CompositionValidator : public IsoBmffValidator {
public:
    CompositionValidator(Node &thisFragment)
        : IsoBmffValidator("Basic Box Components box")
        , m_thisFrag(thisFragment) {};

    ~CompositionValidator() {};

    bool doAction();

private:
    Node &m_thisFrag;
};


/** Box Duration verifier.  This assures that fragment has a valid duration */
class DurationValidator : public IsoBmffValidator {
public:
    DurationValidator(Node &thisFragment)
        : IsoBmffValidator("Fragment Duration")
        , m_thisFrag(thisFragment) {};

    ~DurationValidator() {};

    bool doAction();

private:
    Node &m_thisFrag;
};


/** Box length verifier.  This assures that fragment content length's all gibe */
class LengthValidator : public IsoBmffValidator {
public:
    LengthValidator(Node &thisFragment, bool fragComplete)
        : IsoBmffValidator("Fragment Length")
        , m_thisFrag(thisFragment)
        , m_fragComplete(fragComplete) {};

    ~LengthValidator() {};

    bool doAction();

private:
    Node &m_thisFrag;
    bool m_fragComplete;
};



/*****************************************************************************
 *****************************************************************************
 ******* B O X   I N F R A S T R U C T U R E   D E F I N I T I O N S *********
 *****************************************************************************
 *****************************************************************************/
/** VisualSampleEntry - a generic structure defined for AVCC (H.264) and HVCC
 * (H.265) and HEV1 (also H.265) which is the top-level container for box types
 * 'avc1', 'avc2', 'avc3', 'avc4', 'hvc1', and 'hev1'
 *
 * The definiton for this class is contained in ISO/IEC 14496-12 section
 * 8.5.2.2:
 * class VisualSampleEntry(codingname) extends SampleEntry (codingname) {
 *     unsigned int(16) pre_defined = 0;
 *     const unsigned int(16) reserved = 0;
 *     unsigned int(32)[3] pre_defined = 0;
 *     unsigned int(16) width;
 *     unsigned int(16) height;
 *     template unsigned int(32) horizresolution = 0x00480000; // 72 dpi
 *     template unsigned int(32) vertresolution = 0x00480000; // 72 dpi
 *     const unsigned int(32) reserved = 0;
 *     template unsigned int(16) frame_count = 1;
 *     string[32] compressorname;
 *     template unsigned int(16) depth = 0x0018;
 *     int(16) pre_defined = -1;
 *     CleanApertureBox clap; // optional
 *     PixelAspectRatioBox pasp; // optional
 * };
 *
 * This class is inherited into both the 'avc1' and 'hvc1' as they use the same
 * definitions for content.
 */
class VisualSampleEntry {
public:
    /** Simple constructor */
    VisualSampleEntry();

    /** Complicated constructor - parses cursor to populate data */
    VisualSampleEntry(const ScatterCursor &cursor);

    /** Simple destructor */
    ~VisualSampleEntry() {};

    /** Copy constructor */
    VisualSampleEntry(const VisualSampleEntry &rhs);

    /** See definitions in 14496-12 for more details */
    uint16_t getDataReferenceIdx() const { return m_dataReferenceIndex; }
    uint16_t getWidth() const { return m_width; }
    uint16_t getheight() const { return m_height; }
    uint32_t getHorizResolution() const { return m_horizResolution; }
    uint32_t getVertResolution() const { return m_vertResolution; }
    uint16_t getFrameCount() const { return m_frameCount; }
    ScatterCursor getName() const { return m_compressorName; }
    uint16_t getDepth() const { return m_depth; }
    static uint32_t size() { return 78; }

private:
    /** See definitions in 14496-12 for more details */
    uint16_t       m_dataReferenceIndex;
    uint16_t       m_width;
    uint16_t       m_height;
    uint32_t       m_horizResolution;
    uint32_t       m_vertResolution;
    uint16_t       m_frameCount;
    ScatterCursor  m_compressorName;
    uint16_t       m_depth;
};


/** With the advent of H.265 the conveyance of the parameter NAL's SPS and PPS
 * through the appropriate Iso boxes changed.  In H.264 the parameter NAL's were
 * arrayed in two array's, one for SPS and one for PPS where each one was
 * contiguous in memory. In H.265 both the SPS and PPS (and now VPS and SEI) are
 * all contained in a single array where each parameter NAL could be broken into
 * multiple chunks. In addition, H.265 made two other alterations, the first
 * being the addition of a "arrayCompleteness" bit and the second being the
 * extraction of the "nal-type" code from the NAL body.
 *
 * This struct exists to provide a consolidation point which will allow upper-SW
 * layers to share code. Both the H264 and H265 IsoBox parsers ('avcC' and
 * 'hvcC') will extract their parameterNal's and will populate a ParamNal for
 * each encountered SPS, PPS, and VPS, or SEI.  The parsing box will then
 * maintain a vector of these structs, which can be passed upward by reference
 * to a consolidation function - see the different version of
 * constructIsoCodec() in the derived IsoCodec classes IsoAvcCCodec and
 * IsoHvcCCodec.
 */
struct ParamNal {
public:
    ParamNal() : arrayCompleteness(0), nalType(0), cursor() {}
    ~ParamNal() {};

    /** H.265 defines this field. The definition is somewhat confusing:
     *    "array_completeness when equal to 1 indicates that all NAL units of"
     *    "the given type are in the following array and none are in the stream;"
     *    "when equal to 0 indicates that additional NAL units of the indicated"
     *    "type may be in the stream; the default and permitted values are"
     *    "constrained by the sample entry name;"
     * Currently we're not 100% certain what to do with this information - but
     * I'm extracting it and payloading it along with the NAL body
     *
     * NOTE: According to the author Ye-Kui Wang, the following is true:
     *          "The parameter NAL's included as part of the 'hvcC' box are"
     *          "always to be injected regardless of the condition of the"
     *           "array_completeness bit"
     *       The responsible code will therefore inject all pramaterNal's it
     *       finds in an 'hvcC' box into the outbound NAL stream
     */
    uint8_t arrayCompleteness;

    /** H.265 and H.264 both have differing ways of presenting their nalType
     * information in their NAL headers. They *also* have differing ways of
     * stashing that information in their control boxes 'hvcC' and 'avcC'.  To
     * consolidate that action into a common data structure the box parser will
     * will extract the nalType and place it in this location.  The protocol
     * specific codec constructor will be responsible for pulling it out and
     * creating a suitable NAL header.
     */
    uint8_t nalType;

    /** Length of the start code added in the beginning of this structure */
    uint32_t startCodeLength;

    /** The NAL body */
    ScatterCursor cursor;
private:
};


/** Iso box types 'avcC' and 'hvcC' contain optional parameter NAL's of types
 * SPS, PPS, VPS, and SEI (the later two for H.265 only). These parameters are
 * stored differently between the two boxes, but the box parser will manage the
 * bridge between the different Iso storage techniques and the common ParamNal
 * format.  Each box will maintain a vector of ParamNal's.
 *
 * In order for the upper SW layers to use this information, the ParamNal's need
 * to be converted to length-delimited NAL's (they aren't stored this way).
 * This class exists to allow the dynamic crafting of the ParamNal into a
 * length-delimited NAL which can be injected into the outbound NAL stream for
 * either protocol.
 *
 * NOTE - one ultimate rationale for this class is to allow the constructor to

 *        use it's own version of startCodeLen. This might be necessary
 *        depending on the reliability of the packagers in populating the
 *        lengthMinusOne field in the AvcC and HvcC boxes.  Some packagers (ahem
 *        ... the CME) blew this in their initial H.265 implementation.  For now
 *        I've instrumented a slick workaround, but if other packagers have
 *        screwed this up than we may need to create a startCodeLen checker
 *        which would have to do a post-fixup of these parameter set nal's.
 */
struct ParamSetNal : public ParamNal {
public:
    ParamSetNal() : ParamNal() { memset(&hdr[0], 0, sizeof(hdr)); }

    /** Neither transport mechanism includes start prefix information around the
     * NAL body. In order to correctly inject these into the outbound stream
     * each NAL needs it's own start-prefix header. In addition, due to the fact
     * that the NAL header for H.265 has changed format from H.264 the NAL
     * header is also a dynamic creation.  This small array will also include
     * the NAL header which will be constructed differently between the two
     * protocols.
     */
    uint8_t hdr[6];

private:
};

typedef porting::vector<porting::shared_ptr<ParamSetNal> > ParamSetNalList;

/** The upper-SW layers that are generating outbound AU's for the host will need
 * to know what kind of NAL is being payloaded. This greatly revolves around the
 * fact that the NAL types and the nalHeader definitions differ between H.264
 * and H.265.  Also caught up in the need is the fact that the fourCC values
 * differ.  This class, and it's derived versions are intended to offer a
 * generalized mechanism to describe, construct, and check the NAL's
 */
class IsoCodec {
public:
    /** Allow these box types to access the set'ers */
    friend class AvcStreamDef;
    friend class Hvc1;
    friend class Hev1;
    friend class Stsd;
    friend class Mp4a;
    friend class Eac3;
    friend class Ac3;

    /** Simple constructor and destructor */
    IsoCodec();
    virtual ~IsoCodec() {}

    /** Base/Common NAL definitions.  External SW entities will only know about
     * these basic nal types which includes a simple way of checking if a NAL
     * has a valid protocol-defined NAL-type.  The specific protocol-defined
     * NAL-types are otherwise hidden from the user.
     *
     * NOTE that if you need a new external nal-type than add a generalized
     *      version to this enum that is *less-than* VALID_NAL then update the
     *      derived versions of getNalType() to handle the new type.
     */
    enum NAL_TYPE {
        NAL_DELIMITER = 0,  // Feed MISRA :(
        NAL_IDR,
        NAL_SPS,
        NAL_PPS,
        AUDIO_SAMPLE,
        VALID_NAL = 0x100,
        UNKNOWN   = 0x200,
    };

    /** Check the NAL-type contained in the NAL described by the cursor and
     * return the associated generalized NAL_TYPE value.
     *
     * @param[in] cursor Up to 2 bytes will be read from the cursor, but position is not changed
     * @return the NAL_TYPE corresponding to the protocol specific NAL
     * (DELIMITER, SPS, PPS, and IDR).  The value VALID_NAL is returned for all
     * other valid nal types, and UNKNOWN for byte values that don't match a
     * valid NAL type for this codec.
     */
    virtual NAL_TYPE getNalType(ScatterCursor &cursor) { return UNKNOWN; }
    /** Check the NAL-type contained in the NAL described by the cursor and
     * return the raw value depending on the actual codec in use.
     * @note H.264 includes nal_ref_idc so that writeNalHdr can reconstruct the full nal header
     * @param[in] cursor Up to 2 bytes will be read from the cursor, but position is not changed
     * @returns nal_unit_type
     */
    virtual uint8_t getNalTypeRaw(ScatterCursor& cursor) { return 0x0; }
    /** Depending on the codec, the result of getNalTypeRaw may include other parts of the nal header
     * This function converts to just the nal type. (currently H.264 needs this to filter the nal_ref_idc)
     * @param[in] nalType Value from getNalTypeRaw
     * @returns nal_unit_type value, may be same as input.
     */
    virtual uint8_t filterNalUnitType(uint8_t nalType) { return nalType; }

    /** Construct a valid protocol NAL-header using the given nalType byte then
     * write it to the memory pointed to by nalHdr.  It is the caller's
     * responsibility to make sure there is enough space at && beyond *nalHdr to
     * accomodate the required bytes (currently one for H.264 and two for
     * H.265).
     *
     * @param[in] the nalType to be used in constructing the NAL-hdr
     * @param[in] the buffer into which the NAL-hdr is to be written
     * @return the length in bytes written out
     */
    virtual uint32_t writeNalHdr(uint8_t nalType, uint8_t *nalHdr) { return 0; }

    /** @return the size of the required NAL-hdr */
    virtual uint32_t nalHdrSize() { return 0; }

    /** Craft an ADTS header for the given cursor */
    virtual ScatterListEntry createAdtsHdr(const ScatterCursor &audCursor) { return ScatterListEntry(); }

    /** @return theconfigured startCodeLen. Default is 0 */
    uint32_t getStartCodeLen() const { return m_startCodeLen; }

    /** @return a reference to the ParamSetNalList - default is an empty list */
    ParamSetNalList *getParamSetNals() {return m_paramSetNals.get(); }

    /** @return the configured fourCC value */
    uint32_t getFourCC() { return m_fourCC; }

    bool ShouldAddADTSHeader() { return m_addADTSHeader;}

protected:
    /** Method used by codec-specific boxes 'avc1', 'avc2', 'avc3', 'avc4',
     * 'hvc1', and 'hev1' to setup the codec-specific startCodeLen.
     */
    void setStartCodeLen(uint32_t startCodeLen) { m_startCodeLen = startCodeLen; }

    /** Method used by codec-specific boxes 'avc1', 'avc2', 'avc3', 'avc4',
     * 'hvc1', and 'hev1' to take a snapshot of the top-level visualSampleEntry
     * that records base parameters like image width, length, color-depth,
     * framerate, etc
     */
    void setVisualSampleEntry(VisualSampleEntry &visualSampleEntry) {
        m_visualSampleEntry = visualSampleEntry;
    }

    /** Method used by codec-specific boxes 'avc1', 'avc2', 'avc3', 'avc4',
     * 'hvc1', and 'hev1' to add a parameter set NAL to this instance of
     * IsoCodec.  This method takes a reference to a ParamNal and uses that to
     * construct an instance of ParamSetNal.  The pointer to that constructed
     * ParamSetNal is added to a vector of shared_ptr's to ParamSetNal's which
     * are maintained by this IsoClass instance
     *
     * @param[in] reference to an ParamSetNal instance
     */
    void addParamSetNal(ParamNal &paramNal) {
        m_paramSetNals->push_back(porting::shared_ptr<ParamSetNal>(buildParamSetNal(paramNal)));
    }

    /** Method used by codec-specific boxes 'avc1', 'avc2', 'avc3', 'avc4',
     * 'hvc1', and 'hev1' to setup this codec's fourCC value.
     */
    void setFourCC(uint32_t fourCC) { m_fourCC = fourCC; }

    // Flag to indicate whether we need to add an ADTS header when segmenting
    Primitive<bool, true> m_addADTSHeader;
private:
    /** Private method used to build a ParamSetNal out of a ParamNal  */
    ParamSetNal *buildParamSetNal(ParamNal &paramNal);

    /** This codec's fourCC value */
    uint32_t       m_fourCC;

    /** This codec's startCodeLen */
    uint32_t       m_startCodeLen;

    /** This codec's top-level specifications, width, length, etc */
    VisualSampleEntry m_visualSampleEntry;

    /** This codec's operating parameter set NAL's */
    porting::shared_ptr<ParamSetNalList> m_paramSetNals;
};

class IsoEac3Codec : public IsoCodec {
    friend class audioBase;
public:
    enum { FOURCC = MISRA_FRIENDLY_STRING_CONSTANT('E', 'C', '-', '3') };

    IsoEac3Codec(){
        setFourCC(FOURCC);
        m_addADTSHeader = false;
    }
};

class IsoAc3Codec : public IsoCodec {
    friend class audioBase;
public:
    enum { FOURCC = MISRA_FRIENDLY_STRING_CONSTANT('A', 'C', '-', '3') };

    IsoAc3Codec(){
        setFourCC(FOURCC);
        m_addADTSHeader = false;
    }
};

/** MP4A specific instance of the IsoCodec class */
class IsoMp4aCodec : public IsoCodec {
    friend class audioBase;
public:

    enum { FOURCC = MISRA_FRIENDLY_STRING_CONSTANT('M', 'P', '4', 'A') };

    enum { ADTS_HDR_SIZE = 7, };

    /** Simple constructor and destructor */
    IsoMp4aCodec() : m_pool() { setFourCC(FOURCC); }
    ~IsoMp4aCodec() {}

    virtual NAL_TYPE getNalType(ScatterCursor &cursor) { return AUDIO_SAMPLE; }

    virtual ScatterListEntry createAdtsHdr(const ScatterCursor &audCursor);

protected:
    void generateStaticAdtsHdr(uint32_t objectTypeID, uint32_t sampleRate, uint32_t channelCfg);

private:
    /** Convert a raw sampleRate into an ADTS frequency index */
    uint8_t convertFreqRateToIdx(uint32_t sampleRate);

    /** The creation and management of ADTS headers requires that we allocate
     * memory for each added ADTS header.  These headers need to be maintained
     * up until the point at which the HOST has taken it's copy of that
     * data. To make this work, we'll allocate shared_ptr's to vector's of char
     * into which we'll create our ADTS header's. These shared_ptr's will be
     * added to this "pool", which will be torn down and free'd after the HOST
     * has taken it's copy.
     */
    porting::vector<porting::shared_ptr<porting::vector<uint8_t> > > m_pool;

    /** Create a static template for the ADTS headers.  A dynamic copy will be
     * made for each instance into which we will stuff the AU sample length.
     */
    uint8_t m_adtsHdr[ADTS_HDR_SIZE];
};


class IsoAvcCCodec : public IsoCodec {
public:
    enum AVC_NAL_TYPES {
        NAL_TYPE_SLICE           = 1,
        NAL_TYPE_SLICE_DPA       = 2,
        NAL_TYPE_SLICE_DPB       = 3,
        NAL_TYPE_SLICE_DPC       = 4,
        NAL_TYPE_SLICE_IDR       = 5,
        NAL_TYPE_SEI             = 6,
        NAL_TYPE_SPS             = 7,
        NAL_TYPE_PPS             = 8,
        NAL_TYPE_AU_DELIMITER    = 9,
        NAL_TYPE_END_SEQUENCE    = 10,
        NAL_TYPE_END_STREAM      = 11,
        NAL_TYPE_FILLER_DATA     = 12,
        NAL_TYPE_SPS_EXT         = 13,
        NAL_TYPE_NALU_prefix     = 14,
        NAL_TYPE_SPS_subset      = 15,
        NAL_TYPE_AUXILIARY_SLICE = 19,
        NAL_TYPE_SLICE_EXTENSION = 20,
    };

    enum { FOURCC = MISRA_FRIENDLY_STRING_CONSTANT('A', 'V', 'C', '1') };

    /** Simple constructor and destructor */
    IsoAvcCCodec() {}
    ~IsoAvcCCodec() {}

    enum {
        NAL_F_BIT      = 0x80,
        NAL_F_SHIFT    = 7,

        NAL_NRI_BITS   = 0x60,
        NAL_NRI_SHIFT  = 5,

        NAL_TYPE_BITS  = 0x1F,
        NAL_TYPE_SHIFT = 0,
    };

    virtual NAL_TYPE getNalType(ScatterCursor &cursor);
    virtual uint8_t getNalTypeRaw(ScatterCursor& cursor);
    virtual uint8_t filterNalUnitType(uint8_t nalType) { return ABR_GET_NAL_TYPE(nalType); }

    virtual uint32_t writeNalHdr(uint8_t nalType, uint8_t *nalHdr) {
        *nalHdr = nalType;
        return nalHdrSize();
    }

    /** @return the size of the required NAL-hdr */
    virtual uint32_t nalHdrSize() { return 1; }

private:
};


/** H.265/hvcC specific instance of the IsoCodec class */
class IsoHvcCCodec : public IsoCodec {
public:
    enum HEVC_NAL_TYPES {
        TRAIL_N,        //  0
        TRAIL_R,        //  1
        TSA_N,          //  2
        TSA_R,          //  3
        STSA_N,         //  4
        STSA_R,         //  5
        RADL_N,         //  6
        RADL_R,         //  7
        RASL_N,         //  8
        RASL_R,         //  9
        RSV_VCL_N10,    //  10
        RSV_VCL_R11,    //  11
        RSV_VCL_N12,    //  12
        RSV_VCL_R13,    //  13
        RSV_VCL_N14,    //  14
        RSV_VCL_R15,    //  15
        BLA_W_LP,       //  16
        BLA_W_RADL,     //  17
        BLA_N_LP,       //  18
        IDR_W_RADL,     //  19
        IDR_N_LP,       //  20
        CRA_NUT,        //  21
        RSV_IRAP_VCL22, //  22
        RSV_IRAP_VCL23, //  23
        RSV_VCL24,      //  24
        RSV_VCL25,      //  25
        RSV_VCL26,      //  26
        RSV_VCL27,      //  27
        RSV_VCL28,      //  28
        RSV_VCL29,      //  29
        RSV_VCL30,      //  30
        RSV_VCL31,      //  31
        VPS_NUT,        //  32
        SPS_NUT,        //  33
        PPS_NUT,        //  34
        AUD_NUT,        //  35
        EOS_NUT,        //  36
        EOB_NUT,        //  37
        FD_NUT,         //  38
        PREFIX_SEI_NUT, //  39
        SUFFIX_SEI_NUT, //  40
        RSV_NVCL41,     //  41
        RSV_NVCL42,     //  42
        RSV_NVCL43,     //  43
        RSV_NVCL44,     //  44
        RSV_NVCL45,     //  45
        RSV_NVCL46,     //  46
        RSV_NVCL47,     //  47
        MAX_HEVC_NAL_TYPE
    };

    enum { FOURCC = MISRA_FRIENDLY_STRING_CONSTANT('H', 'V', 'C', '1') };

    /** Simple constructor and destructor */
    IsoHvcCCodec() {}
    ~IsoHvcCCodec() {}

    enum {
        NAL_FORBID_0_BIT    = 0x8000,
        NAL_FORBID_0_SHIFT  = 15,

        NAL_TYPE_BITS       = 0x7E00,
        NAL_TYPE_SHIFT      = 9,

        NAL_NUH_LAYER_BITS  = 0x01F8,
        NAL_NUH_LAYER_SHIFT = 3,

        NAL_NUH_TEMPRL_ID_P1_BITS = 0x0007,
        NAL_NUH_TEMPRL_ID_P1_SHIFT = 0,
    };

    virtual NAL_TYPE getNalType(ScatterCursor &cursor);
    virtual uint8_t getNalTypeRaw(ScatterCursor& cursor);

    virtual uint32_t nalHdrSize() { return 2; }

private:
};


/*****************************************************************************
 *****************************************************************************
 ********************** B O X   D E F I N I T I O N S ************************
 *****************************************************************************
 *****************************************************************************/
/**
 * 'avc1', 'avc2', 'avc3', and 'avc4' boxes are the top-order box containing
 * definitions and sub-boxes which describe the H.264 compressor used to create
 * the content. One of these box-types is required for DASH. The data that is
 * specifically contained inside 'avc1' is structured as a VisualSampleEntry
 * which is outlined earlier in this header file. The definitions for what is
 * contained in this box are held in ISO/IEC 14496-15 section 5.3.4.1.2:
 *
 * class AVCSampleEntry() extends VisualSampleEntry ('avc1') {
 *     AVCConfigurationBox config;
 *     MPEG4BitRateBox ();              // optional
 *     MPEG4ExtensionDescriptorsBox (); // optional
 * }
 *
 * and:
 *
 * class AVCConfigurationBox extends Box('avcC') {
 *     AVCDecoderConfigurationRecord() AVCConfig;
 * };
 */

class AvcStreamDef : public Node, public VisualSampleEntry {
public:
    AvcStreamDef(const porting::string name, ScatterCursor &cursor, int64_t boxSz,
                 const int32_t hdrSz, IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~AvcStreamDef() {};

    virtual int32_t getNestedBoxOffset(){
        return getHdrSize() + VisualSampleEntry::size();
    }

    virtual porting::shared_ptr<IsoCodec> constructIsoCodec();

private:
};

/**
 * AVC# leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class AvcStreamDefValidator : public IsoBmffValidator {
public:
    AvcStreamDefValidator(AvcStreamDef &thisBox)
        : IsoBmffValidator("Avc# box")
        , thisAvcStreamDef(thisBox) {};

    ~AvcStreamDefValidator() {};

    bool doAction();

private:
    AvcStreamDef &thisAvcStreamDef;
};

class Avc1 : public AvcStreamDef {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
     Avc1(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
          IsoBmffBox * const parent)
          : AvcStreamDef("avc1", cursor, boxSz, hdrSz, parent) {}

    /**
     * Simple destructor
     */
    virtual ~Avc1() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Avc1(cursor, boxSz, hdrSz, parent);
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('a', 'v', 'c',  '1') };
};

class Avc2 : public AvcStreamDef {
public:
     Avc2(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
          IsoBmffBox * const parent)
         : AvcStreamDef("avc2", cursor, boxSz, hdrSz, parent) {}

    /**
     * Simple destructor
     */
    virtual ~Avc2() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Avc2(cursor, boxSz, hdrSz, parent);
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('a', 'v', 'c',  '2') };
};

class Avc3 : public AvcStreamDef {
public:
    Avc3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
        : AvcStreamDef("avc3", cursor, boxSz, hdrSz, parent) {}

    /**
     * Simple destructor
     */
    virtual ~Avc3() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Avc3(cursor, boxSz, hdrSz, parent);
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('a', 'v', 'c',  '3') };
};

class Avc4 : public AvcStreamDef {
public:
    Avc4(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
        : AvcStreamDef("avc4", cursor, boxSz, hdrSz, parent) {}

    /**
     * Simple destructor
     */
    virtual ~Avc4() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Avc4(cursor, boxSz, hdrSz, parent);
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('a', 'v', 'c',  '4') };
};

/**
 * For enca and encv boxes to inherrit from,
 *so we can track what type the box was originally
 */
class EncBox {
public:

    EncBox() {}

    ~EncBox(){
    }

    void setRealBoxType(porting::shared_ptr<IsoBmffBox>& box) {
        m_originalBoxType = box;
    }

    porting::shared_ptr<IsoBmffBox> getUnderlyingBoxType() {
        return m_originalBoxType;
    }
protected:
    // The original pre-encryption box type.
    porting::shared_ptr<IsoBmffBox> m_originalBoxType;
};

// Placeholder of the encv (encrypted video) box type.
class Encv : public EncBox, public AvcStreamDef {
public:
    Encv(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Encv() {
    };


    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Encv(cursor, boxSz, hdrSz, parent);
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('e', 'n', 'c',  'v') };

    // Getter for the original box's codec
    virtual porting::shared_ptr<IsoCodec> constructIsoCodec() {
        return getUnderlyingBoxType()->constructIsoCodec();
    }
};

/**
 * Constructor to be used by IsoBmffBox factory.  Box structure is defined in
 *  ISO_14496-15 avcff sections 5.2.4.1.1 and 5.3.4.1.2
 *    aligned(8) class AVCDecoderConfigurationRecord {
 *        unsigned int(8) configurationVersion = 1;
 *        unsigned int(8) AVCProfileIndication;
 *        unsigned int(8) profile_compatibility;
 *        unsigned int(8) AVCLevelIndication;
 *        bit(6) reserved = '111111'b;
 *        unsigned int(2) lengthSizeMinusOne;
 *        bit(3) reserved = '111'b;
 *        unsigned int(5) numOfSequenceParameterSets;
 *        for (int i=0; i< numOfSequenceParameterSets; i++) {
 *            unsigned int(16) sequenceParameterSetLength ;
 *            bit(8*sequenceParameterSetLength) sequenceParameterSetNALUnit;
 *        }
 *        unsigned int(8) numOfPictureParameterSets;
 *        for (int i=0; i< numOfPictureParameterSets; i++) {
 *            unsigned int(16) pictureParameterSetLength;
 *            bit(8*pictureParameterSetLength) pictureParameterSetNALUnit;
 *        }
 *    }
 *
 *    class AVCConfigurationBox extends Box('avcC') {
 *        AVCDecoderConfigurationRecord() AVCConfig;
 *    }
 *
 * @param ScatterCursor for access to underlying memory (reference)
 * @param boxSz Box size discovered in box header
 * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
 * @param cursor Pointer to start of box within larger data buffer
 * @param fb Pointer to IsoBmffFragment that this box is part of
 * @param parent Pointer to parent box.  Null if this is top level box
 */
class AvcC : public Leaf {
public:
    AvcC(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~AvcC() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new AvcC(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return encoded length of the AU length/start codes
     */
    uint32_t getAuStartCodeLen() { return (m_lengthSizeMinusOne + 1); }

    /**
     * Return a reference to a vector containing the parameter nal data.
     * @return referene to vector of this AvcC's ParamNals
     */
    porting::vector<ParamNal> &getParamNals() { return m_paramNals; }

private:
    uint8_t m_configurationVersion;
    uint8_t m_avcProfileIndication;
    uint8_t m_profileCompatability;
    uint8_t m_avcLevelIndication;
    uint8_t m_lengthSizeMinusOne;
    porting::vector<ParamNal> m_paramNals;
};

/**
 * AVCC leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class AvcCValidator : public IsoBmffValidator {
public:
    AvcCValidator(AvcC &thisBox)
        : IsoBmffValidator("AvcC box")
        , thisAvcC(thisBox) {};

    ~AvcCValidator() {};

    bool doAction() {return true;}

private:
    AvcC &thisAvcC;
};


/**
 *   class ES_Descriptor extends BaseDescriptor : bit(8) tag=ES_DescrTag {
 *       bit(16) ES_ID;
 *       bit(1) streamDependenceFlag;
 *       bit(1) URL_Flag;
 *       bit(1) OCRstreamFlag;
 *       bit(5) streamPriority;
 *       if (streamDependenceFlag) {
 *           bit(16) dependsOn_ES_ID;
 *       }
 *       if (URL_Flag) {
 *           bit(8) URLlength;
 *           bit(8) URLstring[URLlength];
 *       }
 *       if (OCRstreamFlag) {
 *           bit(16) OCR_ES_Id;
 *       }
 *       DecoderConfigDescriptor decConfigDescr;
 *       if (ODProfileLevelIndication == 0x01) {//no SL extension.
 *           SLConfigDescriptor slConfigDescr;
 *       } else { // SL extension is possible.
 *           SLConfigDescriptor slConfigDescr;
 *       }
 *       IPI_DescrPointer ipiPtr[0 .. 1];
 *       IP_IdentificationDataSet ipIDS[0 .. 255];
 *       IPMP_DescriptorPointer ipmpDescrPtr[0 .. 255];
 *       LanguageDescriptor langDescr[0 .. 255];
 *       QoS_Descriptor qosDescr[0 .. 1];
 *       RegistrationDescriptor regDescr[0 .. 1];
 *       ExtensionDescriptor extDescr[0 .. 255];
 *   }
 */
/**
 * We need to be compatible with the following spec https://www.itscj.ipsj.or.jp/sc29/open/29view/29n2601t.pdf
 * but the implementation of Esds descriptors parsing is different in some places from the spec
 * (starting from section 8.3). Descriptors enum doesn't match Table 8-12 of spec.
 * DecoderSpecificInfo in spec (8.3.5) is totally different from the implemented one.
 * EsDescriptor should check the reserved bit and have 7 descriptors that follow.
 * DecoderInfo parsing should be done in DecoderConfigDescriptor instead according to spec.
 */
class Esds : public Leaf {
public:
    Esds(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Esds() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz, IsoBmffBox * const parent) {
        return new Esds(cursor, boxSz, hdrSz, parent);
    }

    /** Conflicting Specs: Check class Esds decription for details! **/
    enum {
        ES_DescrTag = 3,
        DecoderConfigDescrTag = 4,
        DecSpecificInfoTag = 5,
        SLConfigDescrTag = 6,
    };

    /** Parse the ES_Descriptor struct associated with this 'esds' box.  This
     * box is the top-level struct for the mp4a version of the esds box.  There
     * is currently nothing in this box that we need to keep persistent, so
     * we'll just parse it out to sanity check the data and provide alignment
     * into the subsequent structures.
     */
    struct EsDescriptor {
        EsDescriptor() {}
        ~EsDescriptor() {}

        enum {
            typeVal = Esds::ES_DescrTag,
            MINLength = (1+2+1)
        };

        bool parse(ScatterCursor &boxCursor);
    };


    /** Parse the DecoderSpecificInfo struct associated with this 'esds' box.
     * This box is the second struct for the mp4a version of the esds box.
     * We're extracting the bitrate and buffer depth information from this
     * struct.  We are also pulling out the objectTypeID and the streamType.
     */
    struct DecoderInfo {
        DecoderInfo() : objectTypeIndication(0), streamType(0), upStream(0)
            , bufferSize(0), maxBitrate(0), avgBitrate(0)
            , sampleRate(0), channelCount(0) {}
        ~DecoderInfo() {}

        enum {
            typeVal = Esds::DecoderConfigDescrTag,
            MINLength = (1+1+1+3+4+4)
        };

        /** ObjectTypeIndication values (vintage iso14496-1:2004)
         *  0x00 :: Forbidden
         *  0x01 :: System 14496-1 v1
         *  0x02 :: System 14496-1 v2
         *  0x03 :: Interaction Stream
         *  0x04 :: Systems 14496-1 Extended BIFS Configuration
         *  0x05 :: Systems 14496-1 AFX
         *  0x06 :: Font Data Stream
         *  0x07 :: Synthesized Texture Stream
         *  0x08 :: Streaming Text Stream
         *  0x09 - 0x1F reserved for ISO use
         *  0x20 :: Visual 14496-2
         *  0x21 :: Visual 14496-10 (MPEG-4 AVC SPS)
         *  0x22 :: Visual 14496-10 (MPEG-4 AVC PPS)
         *  0x23 - 0x3F reserved for ISO use
         *  0x40 :: Audio 14496-3 (MPEG-4 audio)
         *  0x41 - 0x5F reserved for ISO use
         *  0x60 :: Visual 13818-2 Simple Profile (MPEG-2 simple video)
         *  0x61 :: Visual 13818-2 Main Profile (MPEG-2 main video)
         *  0x62 :: Visual 13818-2 SNR Profile (MPEG-2 SNR video)
         *  0x63 :: Visual 13818-2 Spacial Profile (MPEG-2 spacial video)
         *  0x64 :: Visual 13818-2 High Profile (MPEG-2 high profile)
         *  0x65 :: Visual 13818-2 422 Profile (MPEG-2 4:2:2 video)
         *  0x66 :: Visual 13818-7 Main Profile (MPEG-4 ADTS main)
         *  0x67 :: Visual 13818-7 LowComplexity Profile (MPEG-4 low complexity)
         *  0x68 :: Visual 13818-7 Scaleable Sampling Rate Profile (MPEG-4 ADTS)
         *  0x69 :: Audio 13818-3 MPEG-2 ADTS
         *  0x6A :: Visual 11172-2 MPEG-1 video
         *  0x6B :: Audio 11172-3 MPEG-1 ADTS
         *  0x6C :: Visual 10918-1 JPEG video
         *  0x6D reserved for registration authority
         *  0x6E - 0x9F reserved for ISO use
         *  0xA0 - 0xBF reserved for registration authority
         *  0xC0 - 0xE0 user private
         *   0xC0 - 0xCF user private audio
         *   0xD0 - 0xDF user private video
         *   0xE0 :: 16-bit PCM LE audio
         *  0xE1 reserved for registration authority
         *   0xE1 :: vorbis audio
         *  0xE2 - 0xFE user private
         *   0xE2 :: dolby v3 (AC3) audio
         *   0xE3 :: alaw audio
         *   0xE4 :: mulaw audio
         *   0xE5 :: G723 ADPCM audio
         *   0xE6 :: 16-bit PCM Big Endian audio
         *   0xE7 - 0xEF user private
         *   0xF0 :: Y/CbCr 4:2:0 (YV12) video
         *   0xF1 :: H264 video
         *   0xF2 :: H263 video
         *   0xF3 :: H261 video
         *  0xFF :: no object type specified
         *
         * Non-indented version came from iso14496-1:2004
         * Indented versions came from http://xhelmboyx.tripod.com/formats/mp4-layout.txt
         */

        /* StreamType values
         *  0x00 :: forbidden
         *  0x01 :: ObjectDescriptorStream
         *  0x02 :: ClockRefenceStream
         *  0x03 :: SceneDescriptionStream
         *  0x04 :: VisualStream
         *  0x05 :: AudioStream
         *  0x06 :: MPEG7Stream
         *  0x07 :: IPMPStream
         *  0x08 :: ObjectContentInfoStream
         *  0x09 :: MPEGJStream
         *  0x0A :: Interaction Stream
         *  0x0B :: IPMPToolStream
         *  0x0C - 0x1F reserved for ISO use
         *  0x20 - 0x3F user private
         */

        bool parse(ScatterCursor &boxCursor);

        /**
         * Parses ISO 14496-3 subpart 1
         * Extracts sampleRate and channelCount for audio decoder
         */
        bool parseAudioSpecificConfig(ScatterCursor &audioCursor);

        porting::string typeStr;
        uint8_t    objectTypeIndication;
        uint8_t    streamType;
        uint8_t    upStream;
        uint32_t   bufferSize;
        uint32_t   maxBitrate;
        uint32_t   avgBitrate;
        uint32_t   sampleRate;
        uint32_t   channelCount;
    };

    /** Parse the DecoderConfigDescriptor struct associated with this 'esds'
     * box.  This box is the third struct for the mp4a version of the esds box.
     * There is currently nothing in this box that we need to keep persistent,
     * so we'll just parse it out to sanity check the data and provide alignment
     * into the subsequent structures.
     */
    struct DecoderConfig {
        DecoderConfig() {}
        ~DecoderConfig() {}

        enum {
            typeVal = Esds::DecSpecificInfoTag,
            MINLength = (1+2)
        };

        bool parse(ScatterCursor &boxCursor);
    };

    /** Parse the SLConfigDescriptor struct associated with this 'esds' box.
     * This box is the final struct for the mp4a version of the esds box.  There
     * is currently nothing in this box that we need to keep persistent, so
     * we'll just parse it out to sanity check the data and provide alignment
     * into the subsequent structures.
     */
    struct SLConfiguration {
        SLConfiguration() {}
        ~SLConfiguration() {}

        enum {
            typeVal = Esds::SLConfigDescrTag,
            MINLength = (1+1),
            PredefinedCustom = 0,
            PredefinedNullSLPacketHeader = 1,
            PredefinedMP4File = 2,
        };

        bool parse(ScatterCursor &boxCursor);
    };

    uint32_t getMaxBitrate() { return m_decoderInfo.maxBitrate; }
    uint32_t getObjectTypeId() { return m_decoderInfo.objectTypeIndication; }
    uint32_t getSampleRate() { return m_decoderInfo.sampleRate; }
    uint32_t getChannelCount() { return m_decoderInfo.channelCount; }
protected:
    /**
     * Reads a descriptor tag and positions the cursor at the length field
     * Some descriptor tags have extended (undocumented?) 3 byte values after the tag value
     * They will be detected and jumped over.
     * @param boxCursor Cursor to read from
     * @returns tag value
     */
    static uint8_t readTag(ScatterCursor &boxCursor) {
        uint8_t tag = boxCursor.get8();
        uint8_t nextByte = boxCursor.get8(0);
        if (nextByte == 0x80 || nextByte == 0x81 || nextByte == 0xFE) {
            boxCursor.move(3);
        }
        return tag;
    }

private:
    EsDescriptor     m_esDescriptor;
    DecoderInfo      m_decoderInfo;
    DecoderConfig    m_decoderConfig;
    SLConfiguration  m_slConfiguration;
};

/**
 * Esds leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class EsdsValidator : public IsoBmffValidator {
public:
    EsdsValidator(Esds &thisBox)
        : IsoBmffValidator("Esds box")
        , thisEsds(thisBox) {};

    ~EsdsValidator() {};

    bool doAction() {return true;}

private:
    Esds &thisEsds;
};


/**
 * Class to provide accessors for the data contained within the FTYP box.
 *  FTYP is defined in 14496_12 section 4.3.2 as follows:
 *
 *  struct REF_ONLY_FTYP {
 *      uint32_t major_brand;
 *      uint32_t minor_brand;
 *      uint32_t compatible_brands[]  // to end of box
 *  };
 */
class Ftyp : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Ftyp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Ftyp() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Ftyp(cursor, boxSz, hdrSz, parent);
    }

    uint32_t getMajorBrand() const { return m_majorBrand; }
    uint32_t getMinorBrand() const { return m_minorBrand; }
    const porting::vector<uint32_t> &getCompatibleBrands() const { return m_compatibleBrands; }

private:
    uint32_t m_majorBrand;
    uint32_t m_minorBrand;
    porting::vector<uint32_t> m_compatibleBrands;

};


/**
 * Class to provide accessors for the data contained within the HDLR box.
 *  HDLR is defined in 14496_12 section 8.4.3.1 as follows:
 *
 *  struct REF_ONLY_HDLR {
 *      uint32_t pre_defined;     // always 0
 *      uint32_t handler_type;
 *      uint32_t reserved[3];     // always 0
 *      string   name;
 *  };
 *
 * handler_type is defined as one of the following:
 *        'vide' :: Video Track
 *        'soun' :: Audio Track
 *        'hint' :: Hint Track
 *        'meta' :: Timed Metadata Track
 *        'text' :: Timed Text Track
 *        'subt' :: Subtitle Track
 */
class Hdlr : public Leaf {
public:
    enum {
        HDLR_TYPE_VIDEO = MISRA_FRIENDLY_STRING_CONSTANT('v','i','d','e'),
        HDLR_TYPE_AUDIO = MISRA_FRIENDLY_STRING_CONSTANT('s','o','u','n'),
        HDLR_TYPE_HINT  = MISRA_FRIENDLY_STRING_CONSTANT('h','i','n','t'),
        HDLR_TYPE_META  = MISRA_FRIENDLY_STRING_CONSTANT('m','e','t','a'),
        HDLR_TYPE_TEXT  = MISRA_FRIENDLY_STRING_CONSTANT('t','e','x','t'),
        HDLR_TYPE_SUBT  = MISRA_FRIENDLY_STRING_CONSTANT('s','u','b','t'),
    };

    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Hdlr(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Hdlr() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Hdlr(cursor, boxSz, hdrSz, parent);
    }

    ABR_STREAM_TYPE getStreamType() const;

private:
    bool chkType(uint32_t type);

    uint32_t         m_type;
    porting::string  m_dbgName;

};

/**
 * HDLR leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class HdlrValidator : public IsoBmffValidator {
public:
    HdlrValidator(Hdlr &thisBox)
        : IsoBmffValidator("Hdlr box")
        , thisHdlr(thisBox) {};

    ~HdlrValidator() {};

    bool doAction() {return true;}

private:
    Hdlr &thisHdlr;
};


/**
 * 'hev1' box is a top-order box containing definitions and sub-boxes which
 * describe the H.264 compressor used to create the content. The data that is
 * specifically contained inside 'avc1' is structured as a VisualSampleEntry
 * which is outlined earlier in this header file. The definitions for what is
 * contained in this box are held in ISO/IEC 14496-15 section 8.4.1.1.2
 *
 * class HEVCSampleEntry() extends VisualSampleEntry ('hvc1' or 'hev1'){
 *     HEVCConfigurationBox config;
 *     MPEG4BitRateBox ();              // optional
 *     MPEG4ExtensionDescriptorsBox ();	// optional
 *     extra_boxes   boxes;             // optional
 * };
 *
 * and:
 *
 * class HEVCConfigurationBox extends Box('hvcC') {
 *     HEVCDecoderConfigurationRecord() HEVCConfig;
 * };
 */
class Hev1 : public Node, public VisualSampleEntry {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Hev1(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Hev1() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Hev1(cursor, boxSz, hdrSz, parent);
    }

    int32_t getNestedBoxOffset(){
        return getHdrSize() + VisualSampleEntry::size();
    }

    porting::shared_ptr<IsoCodec> constructIsoCodec();

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('h', 'e', 'v', '1') };

private:
};

/**
 * HEV1 leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class Hev1Validator : public IsoBmffValidator {
public:
    Hev1Validator(Hev1 &thisBox)
        : IsoBmffValidator("Hev1 box")
        , thisHev1(thisBox) {};

    ~Hev1Validator() {};

    bool doAction();

private:
    Hev1 &thisHev1;
};


/**
 * 'hvc1' box is a top-order box containing definitions and sub-boxes which
 * describe the H.264 compressor used to create the content. The data that is
 * specifically contained inside 'avc1' is structured as a VisualSampleEntry
 * which is outlined earlier in this header file. The definitions for what is
 * contained in this box are held in ISO/IEC 14496-15 section 8.4.1.1.2
 *
 * class HEVCSampleEntry() extends VisualSampleEntry ('hvc1' or 'hev1'){
 *     HEVCConfigurationBox config;
 *     MPEG4BitRateBox ();              // optional
 *     MPEG4ExtensionDescriptorsBox ();	// optional
 *     extra_boxes   boxes;             // optional
 * };
 *
 * and:
 *
 * class HEVCConfigurationBox extends Box('hvcC') {
 *     HEVCDecoderConfigurationRecord() HEVCConfig;
 * };
 */
class Hvc1 : public Node, public VisualSampleEntry {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Hvc1(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Hvc1() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Hvc1(cursor, boxSz, hdrSz, parent);
    }

    int32_t getNestedBoxOffset(){
        return getHdrSize() + VisualSampleEntry::size();
    }

    porting::shared_ptr<IsoCodec> constructIsoCodec();

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('h', 'v', 'c', '1') };

private:
};

/**
 * HVC1 leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class Hvc1Validator : public IsoBmffValidator {
public:
    Hvc1Validator(Hvc1 &thisBox)
        : IsoBmffValidator("Hvc1 box")
        , thisHvc1(thisBox) {};

    ~Hvc1Validator() {};

    bool doAction();

private:
    Hvc1 &thisHvc1;
};


/**
 * Constructor to be used by IsoBmffBox factory.  Box structure is defined in
 *  ISO_14496-15 avcff sections 8.3.3.1.2
 *
 * aligned(8) class HEVCDecoderConfigurationRecord {
 *     unsigned int(8) configurationVersion = 1;
 *     unsigned int(2) general_profile_space;
 *     unsigned int(1) general_tier_flag;
 *     unsigned int(5) general_profile_idc;
 *     unsigned int(32) general_profile_compatibility_flags;
 *     unsigned int(48) general_constraint_indicator_flags;
 *     unsigned int(8) general_level_idc;
 *     bit(4) reserved = '1111'b;
 *     unsigned int(12) min_spatial_segmentation_idc;
 *     bit(6) reserved = '111111'b;
 *     unsigned int(2) parallelismType;
 *     bit(6) reserved = '111111'b;
 *     unsigned int(2) chromaFormat;
 *     bit(5) reserved = '11111'b;
 *     unsigned int(3) bitDepthLumaMinus8;
 *     bit(5) reserved = '11111'b;
 *     unsigned int(3) bitDepthChromaMinus8;
 *     bit(16) avgFrameRate;
 *     bit(2) constantFrameRate;
 *     bit(3) numTemporalLayers;
 *     bit(1) temporalIdNested;
 *     unsigned int(2) lengthSizeMinusOne;
 *     unsigned int(8) numOfArrays;
 *     for (j=0; j < numOfArrays; j++) {
 *         bit(1) array_completeness;
 *         unsigned int(1) reserved = 0;
 *         unsigned int(6) NAL_unit_type;
 *         unsigned int(16) numNalus;
 *         for (i=0; i< numNalus; i++) {
 *             unsigned int(16) nalUnitLength;
 *             bit(8*nalUnitLength) nalUnit;
 *          }
 *     }
 * }
 *
 * @param ScatterCursor for access to underlying memory (reference)
 * @param boxSz Box size discovered in box header
 * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
 * @param cursor Pointer to start of box within larger data buffer
 * @param fb Pointer to IsoBmffFragment that this box is part of
 * @param parent Pointer to parent box.  Null if this is top level box
 */
class HvcC : public Leaf {
public:
    HvcC(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~HvcC() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new HvcC(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return encoded length of the AU length/start codes
     */
    uint32_t getAuStartCodeLen() { return (m_lengthMinusOne + 1); }

    bool resetLengthMinus1(uint32_t newLenM1);

    /**
     * Return a reference to a vector containing the parameter nal data.
     * @return referene to vector of this AvcC's ParamNals
     */
    porting::vector<ParamNal> &getParamNals() { return m_paramNals; }

private:
    uint8_t   m_configurationVersion;
    uint8_t   m_generalProfileSpace;
    uint8_t   m_generalTierFlag;
    uint8_t   m_generalProfileIdx;
    uint32_t  m_generalProfileCompatibilityFlags;
    uint64_t  m_generalConstraintIndicatorFlags;
    uint8_t   m_generalLevelIdx;
    uint16_t  m_minSpatialSegmentationIdx;
    uint8_t   m_parallelismType;
    uint8_t   m_chromaFormat;
    uint8_t   m_bitDepthLumaMinus8;
    uint8_t   m_bitDepthChromaMinus8;
    uint16_t  m_avgFrameRate;
    uint8_t   m_constantFrameRate;
    uint8_t   m_numTemporalLayers;
    uint8_t   m_temporalIdNested;
    uint8_t   m_lengthMinusOne;
    porting::vector<ParamNal> m_paramNals;
};

/**
 * HVCC leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class HvcCValidator : public IsoBmffValidator {
public:
    HvcCValidator(HvcC &thisBox)
        : IsoBmffValidator("HvcC box")
        , thisHvcC(thisBox) {};

    ~HvcCValidator() {};

    bool doAction() {return true;}

private:
    HvcC &thisHvcC;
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
     * Constructor to be used by IsoBmffBox factory.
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
        , thisMdat(thisBox) {};

    ~MdatValidator() {};

    bool doAction();

private:
    Mdat &thisMdat;
};


/**
 * Class to provide accessors for the data contained within the MDHD box.
 *  MDHD box is defined in the ISO-BMFF spec in two versions - rev0 and rev1.
 *
 *  They are defined in 14496_12 section 8.4.2.1 as follows:
 *
 *  struct REF_ONLY_MediaHeaderBox_rev0 {
 *      uint32_t creation_time;
 *      uint32_t modification_time;
 *      uint32_t timescale;
 *      uint32_t duration;
 *      uint16_t languageField  // pad(0):1, val[0]:3. val[1]:3. val[2]:3
 *      uint16_t preDefined     // 0
 *  };
 *
 *  struct REF_ONLY_MediaHeaderBox_rev1 {
 *      uint64_t creation_time;
 *      uint64_t modification_time;
 *      uint32_t timescale;
 *      uint64_t duration;
 *      uint16_t languageField  // pad(0):1, val[0]:3. val[1]:3. val[2]:3
 *      uint16_t preDefined     // 0
 *
 *  };
 *
 *
 */
class Mdhd : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Mdhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Mdhd() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Mdhd(cursor, boxSz, hdrSz, parent);
    }

    /**
     * In the definition of the Media Header "language" field (second-last
     * uint16) the three-character string is encoded as three consecutive
     * five-bit fields (msb of the short is a pad/0 bit).  These fields are all
     * ascii characters minus 0x60.  To reform the string the three fields need
     * to be extracted, have 0x60 added back in, and appended to one another.
     */
    enum MDHD_CONSTS {
        LANGUAGE_CHAR_BASE      = '`'   // equivalent to 0x60 in ASCII
    };

    /**
     * @return the creation time
     */
    uint64_t getCreationTime() const { return m_creationTime; }

    /**
     * @return the modification time
     */
    uint64_t getmodificationTime() const { return m_modificationTime; }

    /**
     * @return the timescale
     */
    uint32_t getTimeScale() const { return m_timeScale; }

    /**
     * @return the duration
     */
    uint64_t getDuration() const { return m_duration; }

    /**
     * @return a next track ID
     */
    const porting::string getLanguage() { return m_language; }

private:
    uint64_t  m_creationTime;
    uint64_t  m_modificationTime;
    uint32_t  m_timeScale;
    uint64_t  m_duration;
    porting::string  m_language;
};

/**
 * MDHD leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class MdhdValidator : public IsoBmffValidator {
public:
    MdhdValidator(Mdhd &thisBox)
        : IsoBmffValidator("MDHD box")
        , thisMdhd(thisBox) {};

    ~MdhdValidator() {};

    bool doAction();

private:
    Mdhd &thisMdhd;
};


/**
 * Class to provide accessors for the data contained within the meta box.
 *  Meta box support is spec'd in the ISO-BMFF spec section 8.11.1
 *
 *  aligned(8) class MetaBox (handler_type)
 *      extends FullBox('meta', version = 0, 0) {
 *          HandlerBox(handler_type) theHandler;
 *          PrimaryItemBox
 *          DataInformationBox
 *          ItemLocationBox
 *          ItemProtectionBox
 *          ItemInfoBox
 *          IPMPControlBox
 *          ItemReferenceBox
 *          ItemDataBox
 *          Box   other_boxes[];
 *      }
 */
class Meta : public Node {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Meta(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Meta() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Meta(cursor, boxSz, hdrSz, parent);
    }

private:
};


/**
 * Class to provide accessors for the data contained within the MP4A box.
 *  MP4A box is defined ... I wish I knew
 */

class audioBase : public Node{
public:
    audioBase(const porting::string name, ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
      IsoBmffBox * const parent);

    virtual ~audioBase(){}

    virtual int32_t getNestedBoxOffset() {
        return (getHdrSize() + (6+2+8+2+2+4+2+2));
    }

    virtual porting::shared_ptr<IsoCodec> constructIsoCodec();

    virtual uint16_t getDataReferenceIdx() const { return m_dataReferenceIndex; }

    virtual uint16_t getChannelCount() const { return m_channelCount; }

    virtual uint16_t getSampleSize() const { return m_sampleSize; }

    virtual uint32_t getSampleRate() const { return m_sampleRate; }

    //virtual ScatterListEntry createAdtsHeader(ScatterCursor &audCursor);

protected:
    uint16_t   m_dataReferenceIndex;
    uint16_t   m_channelCount;
    uint16_t   m_sampleSize;
    uint32_t   m_sampleRate;
};

// Mp4 audio class. Check audio base for supported functionality
class Mp4a : public audioBase {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Mp4a(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Mp4a() {}

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('m', 'p', '4', 'a') };


    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Mp4a(cursor, boxSz, hdrSz, parent);
    }
};

// E-AC3 audio box class, implementation found in audiobase
class Eac3 : public audioBase {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Eac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Eac3() {}

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('e', 'c', '-', '3') };


    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Eac3(cursor, boxSz, hdrSz, parent);
    }

    porting::shared_ptr<IsoCodec> constructIsoCodec() {
        porting::shared_ptr<IsoEac3Codec> codec(new IsoEac3Codec);
        return codec;
    }
};

// AC3 audio box class, implementation found in audiobase
class Ac3 : public audioBase {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Ac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Ac3() {}

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('a', 'c', '-', '3') };

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Ac3(cursor, boxSz, hdrSz, parent);
    }

    porting::shared_ptr<IsoCodec> constructIsoCodec() {
        porting::shared_ptr<IsoAc3Codec> codec( new IsoAc3Codec);
        return codec;
    }
};

class Dac3 : public Leaf {
    friend class ::abr::Dac3ParsingTester;
public:
    Dac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Dac3() {}

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('d', 'a', 'c', '3') };

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Dac3(cursor, boxSz, hdrSz, parent);
    }

private:
    // fscod, 2 bits;
    Primitive<uint8_t,0> m_samplingFrequencyCode;
    // bsid, 5 bits
    Primitive<uint8_t,0> m_bitstreamId;
    // bsmod, 3 bits
    Primitive<uint8_t,0> m_bitstreamMode;
    // acmod, 3 bits
    Primitive<uint8_t,0> m_audioCodingmode;
    // ifeon, 1 bit
    bool m_lowFreqEffectsOn;
    // bit_rate_code, 5 bits
    Primitive<uint8_t,0> m_bitrateCode;
};

class Dec3 : public Leaf {
    friend class ::abr::Dec3ParsingTester;
public:
    Dec3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Dec3() {}

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('d', 'e', 'c', '3') };


    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Dec3(cursor, boxSz, hdrSz, parent);
    }

private:
    // Rate of the stream in kbps
    uint16_t m_dataRate;
    // fscod, 2 bits;
    Primitive<uint8_t,0> m_samplingFrequencyCode;
    // bsid, 5 bits
    Primitive<uint8_t,0> m_bitstreamId;
    // reserved 1 bit
    // asvc, 1 bit
    Primitive<bool, false> m_isAssociated;
    // bsmod, 3 bits
    Primitive<uint8_t,0> m_bitstreamMode;
    // acmod, 3 bits
    Primitive<uint8_t,0> m_audioCodingmode;
    // ifeon, 1 bit
    bool m_lowFreqEffectsOn;
    // Number of dependant substreams, 4 bits
    Primitive<uint8_t,0> m_noOfDependantStreams;
    // chan_loc, 9 bits
    Primitive<uint16_t,0> m_channelLocationFlags;
};

/**
 * Audio leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class audioValidator : public IsoBmffValidator {
public:
    audioValidator(audioBase &thisBox)
        : IsoBmffValidator("MP4A box")
        , thisMp4a(thisBox) {};

    ~audioValidator() {};

    bool doAction();

private:
    audioBase &thisMp4a;
};

// Encrypted audio stream
class Enca : public EncBox, public audioBase {
public:
    Enca(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    virtual ~Enca() {
    }

    enum { u32Name = MISRA_FRIENDLY_STRING_CONSTANT('e', 'n', 'c', 'a') };

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Enca(cursor, boxSz, hdrSz, parent);
    }

    // Getter for the original box's codec
    virtual porting::shared_ptr<IsoCodec> constructIsoCodec() {
        return getUnderlyingBoxType()->constructIsoCodec();
    }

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
     * Constructor to be used by IsoBmffBox factory.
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
        , thisMvhd(thisBox) {};

    ~MvhdValidator() {};

    bool doAction();

private:
    Mvhd &thisMvhd;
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

    /**
     * Constructor to be used by IsoBmffBox factory.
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

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Sidx(cursor, boxSz, hdrSz, parent);
    }

    enum SIDX_CTL_FLAGS {
        SIDX_REF_SHFT         = 31,
        SIDX_REF_MASK         = (1<<SIDX_REF_SHFT),
        RAP_PRESENT_SHFT      = 31,
        RAP_PRESENT_MASK      = (1<<RAP_PRESENT_SHFT),
    };

    /**
     * @return the total ticks references in this fragment's TRUN table
     */
    uint64_t getTotalDuration() { return m_totalDuration; }

    /**
     * @return timescale value
     */
    uint32_t getTimescale() { return m_timescale; }

    /**
     * @return the total number of samples contained in this sidx box
     */
    uint32_t getSampleCount() { return m_referenceCount; }

    /**
     * @return the track_ID for the referenced stream
     */
    uint32_t getReferenceID() { return m_reference_ID; }

    /**
     * @return the offset from the anchor point until the first sample
     * In single-file VOD the anchor point is the first byte after this sidx box
     */
    uint64_t getFirstOffset() { return m_firstOffset;  }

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
        , thisSidx(thisBox) {};

    ~SidxValidator() {};

    bool doAction();

private:
    Sidx &thisSidx;
};


class Stsd : public Node {
public:

    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Stsd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Stsd() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor,
                                 int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Stsd(cursor, boxSz, hdrSz, parent);
    }

    int32_t getNestedBoxOffset(){
        // +6 is for reserved bytes in this box
        return static_cast<int32_t>(getHdrSize() + sizeof(m_dataReferenceIndex) + 6);
    }

    porting::shared_ptr<IsoCodec> getIsoCodec();

private:
    uint8_t m_reserved; // 6 bytes reserved
    uint16_t m_dataReferenceIndex;
};

/**
 * STSD leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class StsdValidator : public IsoBmffValidator {
public:
    StsdValidator(Stsd &thisBox)
        : IsoBmffValidator("stsd box")
        , thisStsd(thisBox) {};

    ~StsdValidator() {};

    bool doAction() {return true;}

private:
    Stsd &thisStsd;
};


/**
 * Class to provide accessors for the data contained within the TFDT box.
 *  TFDT box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.8.12.2 as follows:
 *
 * aligned(8) class TrackFragmentBaseMediaDecodeTimeBox
 *     extends FullBox(?tfdt?, version, 0) {
 *     if (version==1) {
 *         unsigned int(64) baseMediaDecodeTime;
 *     } else { // version==0
 *         unsigned int(32) baseMediaDecodeTime;
 *     }
 * }
 *
 *
 */
class Tfdt : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Tfdt(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Tfdt() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Tfdt(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the base decode time for this segment
     */
    uint64_t getMediaDecodeTime() { return m_baseMediaDecodeTime; }

private:
    uint64_t  m_baseMediaDecodeTime;
};

/**
 * TFDT leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class TfdtValidator : public IsoBmffValidator {
public:
    TfdtValidator(Tfdt &thisBox)
        : IsoBmffValidator("TFDT box")
        , thisTfdt(thisBox) {};

    ~TfdtValidator() {};

    bool doAction();

private:
    Tfdt &thisTfdt;
};


/**
 * Class to provide accessors for the data contained within the TFHD box.
 *  TFHD box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.8.7.1 as follows:
 *
 *  struct REF_ONLY_TrackFragmentHeaderBox {
 *      uint32_t track_id;
 *      uint64_t data_offset;
 *      uint32_t desription_index;
 *      uint32_t default_sample_duration;
 *      uint32_t default_sample_size;
 *      uint32_t default_sample_flags;
 *  };
 *
 *
 */
class Tfhd : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Tfhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Tfhd() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Tfhd(cursor, boxSz, hdrSz, parent);
    }

    /**
     * The Track Fragment Header contains a series of optional fields including:
     *   1) the base data offset
     *   2) the sample description index
     *   3) the default sample duration
     *   4) the default sample size
     *   5) the default sample flags
     *
     *    The following flags are defined in section 8.8.7.1 of iso14496.12
     *    the tf_flags

     *    0x000001 base-data-offset-present: indicates the presence of the
     *             base-data-offset field. This provides an explicit anchor for
     *                 the data offsets in each track run (see below). If not
     *                 provided, the base-data-offset for the first track in the
     *                 movie fragment is the position of the first byte of the
     *                 enclosing Movie Fragment Box, and for second and
     *                 subsequent track fragments, the default is the end of the
     *                 data defined by the preceding fragment. Fragments
     *                 'inheriting' their offset in this way must all use the
     *                 same data-reference (i.e., the data for these tracks must
     *                 be in the same file).
     *    0x000002 sample-description-index-present: indicates the presence of
     *             this field, which over-rides, in this fragment, the default
     *             set up in the Track Extends Box.
     *    0x000008 default-sample-duration-present
     *    0x000010 default-sample-size-present
     *    0x000020 default-sample-flags-present
     *    0x010000 duration-is-empty: this indicates that the duration provided
     *             in either default-sample-duration, or by the default-duration
     *             in the Track Extends Box, is empty, i.e. that there are no
     *             samples for this time interval. It is an error to make a
     *             presentation that has both edit lists in the Movie Box, and
     *             empty-duration fragments.
     */
    enum TFHD_CTL_FLAGS {
        DATA_OFFSET_PRESENT              = 0x000001,
        SAMPLE_DESCRIPTION_INDEX_PRESENT = 0x000002,
        DEFAULT_SAMPLE_DURATION_PRESENT  = 0x000008,
        DEFAULT_SAMPLE_SIZE_PRESENT      = 0x000010,
        DEFAULT_SAMPLE_FLAGS_PRESENT     = 0x000020,
        DURATION_IS_EMPTY                = 0x010000
    };

    /**
     * @return the bool status of the DURATION_IS_EMPTY
     */
    bool isDurationEmpty() { return ((getHeaderFlags() & DURATION_IS_EMPTY) == DURATION_IS_EMPTY); }

    /**
     * @return the track id
     */
    uint32_t getTrackID() const { return m_trackID; }

    /**
     * @return the data offset
     */
    uint64_t getDataOffset() const { return m_dataOffset; }

    /**
     * @return the description index
     */
    uint32_t getDescriptionIndex() const { return m_descriptionIndex; }

    /**
     * @return the description index
     */
    bool getDefaultAuSample(AccessUnitSample &au) const;

private:
    uint32_t  m_trackID;
    uint64_t  m_dataOffset;
    uint32_t  m_descriptionIndex;
    uint32_t  m_defaultSampleDuration;
    uint32_t  m_defaultSampleSize;
    uint32_t  m_defaultSampleFlags;
};

/**
 * TFHD leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class TfhdValidator : public IsoBmffValidator {
public:
    TfhdValidator(Tfhd &thisBox)
        : IsoBmffValidator("TFHD box")
        , thisTfhd(thisBox) {};

    ~TfhdValidator() {};

    bool doAction();

private:
    Tfhd &thisTfhd;
};


/**
 * Class to provide accessors for the data contained within the TREX box.
 *  TREX box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.8.3.2 as follows:
 *
 *  struct REF_ONLY_TRackEXtendsBox {
 *      uint32_t track_id;
 *      uint32_t desription_index;
 *      uint32_t default_sample_duration;
 *      uint32_t default_sample_size;
 *      uint32_t default_sample_flags;
 *  };
 *
 *
 */
class Trex : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Trex(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Trex() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Trex(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the track id
     */
    uint32_t getTrackID() const { return m_trackID; }

    /**
     * @return the description index
     */
    uint32_t getDescriptionIndex() const { return m_descriptionIndex; }

    /**
     * @return the description index
     */
    bool getDefaultAuSample(AccessUnitSample &au) const;

private:
    uint32_t  m_trackID;
    uint32_t  m_descriptionIndex;
    uint32_t  m_defaultSampleDuration;
    uint32_t  m_defaultSampleSize;
    uint32_t  m_defaultSampleFlags;
};

/**
 * TREX leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class TrexValidator : public IsoBmffValidator {
public:
    TrexValidator(Trex &thisBox)
        : IsoBmffValidator("TREX box")
        , thisTrex(thisBox) {};

    ~TrexValidator() {};

    bool doAction();

private:
    Trex &thisTrex;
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
     * Constructor to be used by IsoBmffBox factory.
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
     * There may be 0 or more Track Run boxes inside a traf box.  These boxes
     *   may contain a number of optional fields including:
     *   1) data offset present
     *   2) first-sample flags present
     *  per-sample list including the following optional fields
     *   3*n) the sample duration
     *   4*n) the sample size
     *   5*n) the sample flags
     *   5*n) the sample composition-time-offset
     *
     * The definitions for these fields are found in section 8.8.8.1 of
     * iso14496:12
     *
     *   The following flags are defined:
     *    0x000001 data-offset-present.
     *    0x000004 first-sample-flags-present; this over-rides the default
     *             flags for the first sample only. This makes it possible to
     *             record a group of frames where the first is a key and the
     *             rest are difference frames, without supplying explicit flags
     *             for every sample. If this flag and field are used,
     *             sample-flags shall not be present.
     *    0x000100 sample-duration-present: indicates that each sample has its
     *             own duration, otherwise the default is used.
     *    0x000200 sample-size-present: each sample has its own size, otherwise
     *             the default is used.
     *    0x000400 sample-flags-present; each sample has its own flags,
     *             otherwise the default is used.
     *    0x000800 sample-composition-time-offsets-present; each sample has a
     *             composition time offset (e.g. as used for I/P/B video in
     *             MPEG).
     */
    enum TRUN_CTL_FLAGS {
        DATA_OFFSET_PRESENT        = 0x000001,
        FIRST_SAMPLE_FLAGS_PRESENT = 0x000004,
        SAMPLE_DURATION_PRESENT    = 0x000100,
        SAMPLE_SIZE_PRESENT        = 0x000200,
        SAMPLE_FLAGS_PRESENT       = 0x000400,
        SAMPLE_CTO_PRESENT         = 0x000800,
    };

    /**
     * @return the optional dataOffset
     */
    uint32_t getDataOffset() const { return m_dataOffset; }

    /**
     * @return first-sample flags entry
     */
    uint32_t getFirstSampleFlags() { return m_auTotals.flags(); }

    /**
     * @return a cursor into the sample table
     */
    ScatterCursor getAuSampleTable() {
        return ScatterCursor(getCursor(m_auSampleTableOffset)).lstrip();
    }

    /**
     * @return the number of samples listed in the TRUN table
     */
    uint32_t getAuSampleCount() const { return m_auSampleCount; }

    /**
     * @return the width of an Au sample entry in Bytes
     */
    uint32_t getAuSampleWidth() const { return m_auSampleWidth; }

    /**
     * @return the total ticks references in this fragment's TRUN table in
     * units of the timescale prided in the mvhd or mdhd boxes
     */
    uint64_t getAuTotalDuration() { return m_auTotals.duration(); }

    /**
     * @return the total ticks referenced in this fragment's TRUN table
     */
    uint64_t getAuTotalBytes() { return m_auTotals.size(); }

    /**
     * @return the default size for Au (in case they are not
     * flagged uniquely in the TRUN table).
     */
    uint32_t getDefaultSize() { return m_defaultSize; }

    /**
     * @return the default duration for Au (in case they are not
     * flagged uniquely in the TRUN table).
     */
    uint32_t getDefaultDuration() { return m_defaultDuration; }

    //table accessors
    class AuIterator : public AccessUnitSample {
    public:
        AuIterator(Trun *trunBox, bool end=false);

        void reset(Trun *trunBox, bool end=false);

        AuIterator &operator++() {
            m_trunSampCursor.move(m_auSampWidth);
            if (m_auSampPos != m_auSampCount) {
                m_auSampPos++;
            }
            refreshAu();
            return *this;
        }

        AuIterator operator++(int jnk) {
            AuIterator me = *this;

            m_trunSampCursor.move(m_auSampWidth);
            if (m_auSampPos != m_auSampCount) {
                m_auSampPos++;
            }
            refreshAu();

            return me;
        }

        AuIterator &operator--() {
            m_trunSampCursor.move(-m_auSampWidth);
            if (m_auSampPos != 0) {
                m_auSampPos--;
            }
            refreshAu();
            return *this;
        }

        AuIterator operator--(int jnk) {
            AuIterator me = *this;
            m_trunSampCursor.move(-m_auSampWidth);
            if (m_auSampPos != 0) {
                m_auSampPos--;
            }
            refreshAu();
            return me;
        }

        bool operator==(const AuIterator& rhs) {
            return (m_auSampPos == rhs.m_auSampPos);
        }

        bool operator!=(const AuIterator& rhs) {
            return !(*this == rhs);
        }

        bool atStart() { return (m_auSampPos == 0); }
        bool atEnd()   { return (m_auSampPos == m_auSampCount); }

    private:
        int32_t     m_auSampWidth;
        uint32_t    m_auSampCount;
        uint32_t    m_trunHdrFlags;
        uint32_t    m_trunFirstSampleFlags;
        ScatterCursor  m_trunSampCursor;
        // Default size and duration are required becuase they are
        // optional in the trun flags, but we still need to have a
        // size and duration for each au in the trun box.
        uint32_t    m_defaultSize;
        uint32_t    m_defaultDuration;
        // Sample position used for tracking where the iterator is
        // in the box because if nothing is flagged for the trun box
        // we will be using all default values and so the sample cursor
        // will not advance.
        uint32_t    m_auSampPos;

        /**
         */
        bool refreshAu();
    };

    AuIterator begin() { return AuIterator(this); }
    AuIterator end()   { return AuIterator(this, true); }

private:
    AccessUnitSample m_auTotals;
    uint32_t   m_dataOffset;
    uint32_t   m_auSampleCount;
    uint32_t   m_auSampleTableOffset;
    uint32_t   m_auSampleWidth;
    // Default size and duration are required becuase they are
    // optional in the trun flags, but we still need to have a
    // size and duration for each au in the trun box.
    uint32_t    m_defaultSize;
    uint32_t    m_defaultDuration;
};

/**
 * TRUN leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class TrunValidator : public IsoBmffValidator {
public:
    TrunValidator(Trun &thisBox)
        : IsoBmffValidator("TRUN box")
        , thisTrun(thisBox) {};

    ~TrunValidator() {};

    bool doAction();

private:
    Trun &thisTrun;
};

/**
 * Class to provide accessors for the data contained within the SDTP box.
 *  SDTP box is defined in the ISO-BMFF spec as:
 *
 * aligned(8) class Box
 *   extends FullBox("sdtp", version, sdtp_flags) {
 *   // array {
 *...unsigned int(2) sample_is_leading;
 *   unsigned int(2) sample_depends_on;
 *...unsigned int(2) sample_is_depended_on;
 *...unsigned int(2) sample_has_redundancy;
 *   }[ sample_count ]
 *  }
 */

class Sdtp : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Sdtp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Sdtp() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Sdtp(cursor, boxSz, hdrSz, parent);
    }

    static const uint8_t SAMPLE_LEADING_FLAG_MASK = 0xC0;
    enum SAMPLE_LEADING_FLAG {
        SAMPLE_LEADING_NATURE_UNKNOWN = 0,
        SAMPLE_LEADING_WITH_DEPENDENCY = 0x40,
        SAMPLE_NOT_LEADING = 0x80,
        SAMPLE_LEADING_WITH_NO_DEPENDENCY = 0xC0
    };

    static const uint8_t SAMPLE_DEPENDS_ON_FLAG_MASK = 0x30;
    enum SAMPLE_DEPENDS_ON_FLAG {
        SAMPLE_DEPENDS_ON_UNKNOWN = 0,
        SAMPLE_DEPENDS_ON_OTHERS = 0x10,
        SAMPLE_NOT_DEPENDS_ON_OTHERS = 0x20,
        SAMPLE_DEPENDS_ON_RESERVED = 0x30
    };

    static const uint8_t SAMPLE_IS_DEPENDED_ON_FLAG_MASK = 0xC;
    enum SAMPLE_IS_DEPENDED_ON_FLAG {
        SAMPLE_IS_DEPENDED_BY_UNKNOWN = 0,
        SAMPLE_IS_DEPENDED_BY_OTHERS = 0x4,
        SAMPLE_NOT_DEPENDED_BY_OTHERS = 0x8,
        SAMPLE_IS_DEPENDEND_BY_RESERVED = 0xC
    };

    static const uint8_t SAMPLE_REDUNDANCY_FLAG_MASK = 0x3;
    enum SAMPLE_REDUNDANCY_FLAG {
        SAMPLE_REDUNDANCY_UNKNOWN = 0,
        SAMPLE_IS_REDUNDANT = 0x1,
        SAMPLE_NOT_REDUNDANT = 0x2,
        SAMPLE_REDUNDANCY_RESERVED = 0x3
    };

    /** checks the leading nature of this sample */
    static bool chkLeading (uint8_t field, int32_t value) {
        return ( (field & SAMPLE_LEADING_FLAG_MASK) == value );
    }

    /** checks the sample dependency on other samples */
    static bool chkDependsOn (uint8_t field, int32_t value) {
        return ( (field & SAMPLE_DEPENDS_ON_FLAG_MASK) == value );
    }

    /** checks the sample dependency by other samples */
    static bool chkIsDependedBy (uint8_t field, int32_t value) {
        return ( (field & SAMPLE_IS_DEPENDED_ON_FLAG_MASK) == value );
    }

    /** checks the redundancy of this sample */
    static bool chkRedundancy (uint8_t field, int32_t value) {
        return ( (field & SAMPLE_REDUNDANCY_FLAG_MASK) == value );
    }

    /**
     * @return a cursor into the sample table
     */
    ScatterCursor getSdtpSampleTable() {
        return ScatterCursor(getCursor(m_sdtpSampleTableOffset)).lstrip();
    }

    /**
     * @return the number of samples listed in the SDTP table
     */
    uint32_t getSdtpSampleCount() const { return m_sdtpSampleCount; }

    uint32_t getIDRSampleCount() const {return m_IDRSampleCount; }

    //table accessors
    class AuIterator : public AccessUnitSample {
    public:
        AuIterator(Sdtp *trunBox, bool end=false);

        void reset(Sdtp *trunBox, bool end=false);

        AuIterator &operator++() {
            m_sdtpSampCursor.move(1);
            refreshAu();
            return *this;
        }

        AuIterator operator++(int jnk) {
            AuIterator me = *this;

            m_sdtpSampCursor.move(1);
            refreshAu();

            return me;
        }

        AuIterator &operator--() {
            m_sdtpSampCursor.move(-1);
            refreshAu();
            return *this;
        }

        AuIterator operator--(int jnk) {
            AuIterator me = *this;
            m_sdtpSampCursor.move(-1);
            refreshAu();
            return me;
        }

        bool operator==(const AuIterator& rhs) {
            return (m_sdtpSampCursor == rhs.m_sdtpSampCursor);
        }

        bool operator!=(const AuIterator& rhs) {
            return !(*this == rhs);
        }

        bool atStart() { return (m_sdtpSampCursor.getProcessedBytes() == 0); }
        bool atEnd()   { return (m_sdtpSampCursor.getRemainingBytes() == 0); }


    private:
        uint32_t                    m_sdtpSampCount;
        ScatterCursor               m_sdtpSampCursor;

        /**
         */
        bool refreshAu();
    };

    AuIterator begin() { return AuIterator(this); }
    AuIterator end()   { return AuIterator(this, true); }


private:
    uint32_t   m_sdtpSampleCount;
    uint32_t   m_IDRSampleCount;
    uint32_t   m_sdtpSampleTableOffset;
};

/**
 * SDTP leaf verifier.  At this time it's empty, but we'll flush this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SdtpValidator : public IsoBmffValidator {
public:
    SdtpValidator(Sdtp &thisBox)
        : IsoBmffValidator("SDTP box")
        , thisSdtp(thisBox) {};

    ~SdtpValidator() {};

    bool doAction();

private:
    Sdtp &thisSdtp;
};


/**
 * Class to provide accessors for the data contained within the FRMA box.
 *  FRMA box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.12.2.2 as follows:
 *
 *  struct OriginalFormatBoxExtendsBox {
 *      uint32_t data_format;
 *  };
 *
 *
 */
class Frma : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Frma(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Frma() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Frma(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the data format
     */
    uint32_t getDataFormat() const { return m_dataFormat; }

private:
    uint32_t  m_dataFormat;
};

/**
 * FRMA leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class FrmaValidator : public IsoBmffValidator {
public:
    FrmaValidator(Frma &thisBox)
        : IsoBmffValidator("Frma box")
        , thisFrma(thisBox) {};

    ~FrmaValidator() {};

    bool doAction();

private:
    Frma &thisFrma;
};

/**
 * Helper for 'saiz' and 'saio' boxes
 * aux_info_type and aux_info_type_parameter
 * Allows easy comparison against documented aux_info_type values
 */
class AuxInfo
{
public:
    AuxInfo()
    {}

    /**
     * Parses info from box cursor:
     *   unsigned int(32) aux_info_type;
     *   unsigned int(32) aux_info_type_parameter;
     */
    void setAuxInfo(ScatterCursor &cursor) {
        m_type = cursor.get32();
        m_typeParameter = cursor.get32();
        m_hasAuxInfo = true;
    }

    /**
     * Initialises from known values
     */
    void setAuxInfo(uint32_t type, uint32_t parameter) {
        m_type = type;
        m_typeParameter = parameter;
        m_hasAuxInfo = true;
    }

    /**
     * Once setAuxInfo() has been called, this object is valid
     */
    bool valid() const {
        return m_hasAuxInfo;
    }

    /**
     * @param o Other AuxInfo instance to compare to
     * @returns true if this instance is equivalent to o
     */
    bool operator==(const AuxInfo& o) const {
        // if neither AuxInfo is valid then they are equivalent
        // otherwise they must both be valid and have the same type and parameter values to be equal
        return valid() ? (o.m_hasAuxInfo && (m_type == o.m_type) && (m_typeParameter == o.m_typeParameter)) : (!o.valid());
    }
    bool operator!=(const AuxInfo& o) const {
        return !(*this == o);
    }

    /**
     * List of values to use with hasType()
     */
    enum KnownAuxTypes {
        cenc = MISRA_FRIENDLY_STRING_CONSTANT('c', 'e', 'n', 'c')
    };

    /**
     * @param type Type to check for
     * @returns true if this instance matches the given type
     */
    bool hasType(uint32_t type) const {
        return valid() && (m_type == type);
    }
private:
    Primitive<bool, false> m_hasAuxInfo;
    Primitive<uint32_t, 0> m_type;
    Primitive<uint32_t, 0> m_typeParameter;
};

/**
 * Class to provide accessors for the data contained within the SAIZ box.
 *  SAIZ box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.7.8.1 as follows:
 *
 *  aligned(8) class SampleAuxiliaryInformationSizesBox
 *     extends FullBox('saiz', version = 0, flags)
 *  {
 *     if (flags & 1) {
 *        unsigned int(32) aux_info_type;
 *        unsigned int(32) aux_info_type_parameter;
 *     }
 *     unsigned int(8) default_sample_info_size;
 *     unsigned int(32) sample_count;
 *     if (default_sample_info_size == 0) {
 *        unsigned int(8) sample_info_size[ sample_count ];
 *     }
 *  }
 *
 */
class Saiz : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Saiz(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Saiz() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Saiz(cursor, boxSz, hdrSz, parent);
    }

    const AuxInfo& getAuxInfo() const { return m_auxInfo; }

    /**
     * @return the sample count
     */
    uint32_t getSampleCount() const { return static_cast<uint32_t>(m_sampleInfoSize.size()); }

    const porting::vector<uint8_t>& getSampleInfoSize() const { return m_sampleInfoSize; }

    uint8_t getSampleInfoSize(size_t offset) const { return m_sampleInfoSize[offset]; }

private:
    AuxInfo m_auxInfo;

    porting::vector<uint8_t>  m_sampleInfoSize;
};

/**
 * SAIZ leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SaizValidator : public IsoBmffValidator {
public:
    SaizValidator(Saiz &thisBox)
        : IsoBmffValidator("Saiz box")
        , thisSaiz(thisBox) {};

    ~SaizValidator() {};

    bool doAction();

private:
    Saiz &thisSaiz;
};

/**
 * Class to provide accessors for the data contained within the SAIO box.
 *  SAIO box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.7.9.2 as follows:
 *
 *  aligned(8) class SampleAuxiliaryInformationOffsetsBox
 *  extends FullBox('saio', version, flags)
 *  {
 *     if (flags & 1) {
 *        unsigned int(32) aux_info_type;
 *        unsigned int(32) aux_info_type_parameter;
 *   }
 *     unsigned int(32) entry_count;
 *     if ( version == 0 ) {
 *        unsigned int(32) offset[ entry_count ];
 *   }
 *     else {
 *        unsigned int(64) offset[ entry_count ];
 *   }
 *  }
 *
 */
class Saio : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Saio(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Saio() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Saio(cursor, boxSz, hdrSz, parent);
    }

    const AuxInfo& getAuxInfo() const { return m_auxInfo; }

    /**
     * @return the entry count
     */
    uint32_t getEntryCount() const { return static_cast<uint32_t>(m_offset.size()); }

    /**
     * @return the offset vector
     */
    const porting::vector<uint64_t>& getOffset() const { return m_offset; }

    uint64_t getOffset(size_t offset) const { return m_offset[offset]; }

private:
    AuxInfo m_auxInfo;

    porting::vector<uint64_t> m_offset;
};

/**
 * SAIO leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SaioValidator : public IsoBmffValidator {
public:
    SaioValidator(Saio &thisBox)
        : IsoBmffValidator("Saio box")
        , thisSaio(thisBox) {};

    ~SaioValidator() {};

    bool doAction();

private:
    Saio &thisSaio;
};

/**
 * Class to provide accessors for the data contained within the Scheme Type Box.
 *  Scheme Type box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.12.5.2 as follows:
 *
 *  aligned(8) class SchemeTypeBox extends FullBox('schm', 0, flags) {
 *     unsigned int(32) scheme_type; // 4CC identifying the scheme
 *     unsigned int(32) scheme_version; // scheme version
 *     if (flags & 0x000001) {
 *        unsigned int(8) scheme_uri[]; // browser uri
 *     }
 *  }
 *
 */
class Schm : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Schm(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Schm() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Schm(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the scheme type
     */
    uint32_t getSchemeType() const { return m_schemeType; }

    /**
     * @return the scheme version
     */
    uint32_t getSchemeVersion() const { return m_schemeVersion; }

    enum KnownSchemeTypes {
        piff = MISRA_FRIENDLY_STRING_CONSTANT('p', 'i', 'f', 'f'), // PIFF
        cenc = MISRA_FRIENDLY_STRING_CONSTANT('c', 'e', 'n', 'c'), // AES-CTR scheme in CENC spec
        cbc1 = MISRA_FRIENDLY_STRING_CONSTANT('c', 'b', 'c', '1'), // AES-CBC scheme in CENC spec (not supported by ABR Client)
        cens = MISRA_FRIENDLY_STRING_CONSTANT('c', 'e', 'n', 's'), // AES-CTR subsample pattern scheme in CENC spec (not supported by ABR Client)
        cbcs = MISRA_FRIENDLY_STRING_CONSTANT('c', 'b', 'c', 's'), // AES-CBC subsample pattern scheme in CENC spec (not supported by ABR Client)
    };

private:
    uint32_t m_schemeType;
    uint32_t m_schemeVersion;
};

/**
 * Schm leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SchmValidator : public IsoBmffValidator {
public:
    SchmValidator(Schm &thisBox)
        : IsoBmffValidator("Schm box")
        , thisSchm(thisBox) {};

    ~SchmValidator() {};

    bool doAction();

private:
    Schm &thisSchm;
};

/**
 * Class to provide accessors for the data contained within the Sample to Group Box.
 *  Sample to Group box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.9.2.2 as follows:
 *
 *  aligned(8) class SampleToGroupBox
 *     extends FullBox('sbgp', version, 0){
 *     unsigned int(32) grouping_type;
 *     if (version==1) { unsigned int(32) grouping_type_parameter; }
 *     unsigned int(32) entry_count;
 *     for (i = 1 ; i <= entry_count ; i++){
 *        unsigned int(32) sample_count;
 *        unsigned int(32) group_description_index;
 *     }
 *  }
 *
 */
class Sbgp : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Sbgp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Sbgp() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Sbgp(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the grouping type
     */
    uint32_t getGroupingType() const { return m_groupingType; }

    struct SampleToGroup {
        Primitive<uint32_t> sampleCount;
        Primitive<uint32_t> groupDescriptionIndex;
    };

    uint32_t getEntryCount() const { return static_cast<uint32_t>(m_entries.size()); }

    const SampleToGroup& getEntry(size_t i) { return m_entries[i]; }

private:
    Primitive<uint32_t> m_groupingType;
    Primitive<uint32_t> m_groupingTypeParameter;
    porting::vector<SampleToGroup> m_entries;
};

/**
 * Sgpd leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SbgpValidator : public IsoBmffValidator {
public:
    SbgpValidator(Sbgp &thisBox)
        : IsoBmffValidator("Sbgp box")
        , thisSbgp(thisBox) {};

    ~SbgpValidator() {};

    bool doAction();

private:
    Sbgp &thisSbgp;
};

/**
 * Class to provide accessors for the data contained within the Sample Group Descriptor Box.
 *  Sample Group Descriptor box is defined in the ISO-BMFF spec
 *
 *  They are defined in 14496_12 section 8.9.3.2 as follows:
 *
 *  aligned(8) class SampleGroupDescriptionBox (unsigned int(32) handler_type)
 *     extends FullBox('sgpd', version, 0){
 *     unsigned int(32) grouping_type;
 *     if (version==1) { unsigned int(32) default_length; }
 *     unsigned int(32) entry_count;
 *     int i;
 *     for (i = 1 ; i <= entry_count ; i++){
 *        if (version==1) {
 *           if (default_length==0) {
 *              unsigned int(32) description_length;
 *           }
 *        }
 *        switch (handler_type){
 *           case 'vide': // for video tracks
 *              VisualSampleGroupEntry (grouping_type);
 *              break;
 *           case 'soun': // for audio tracks
 *              AudioSampleGroupEntry(grouping_type);
 *              break;
 *           case 'hint': // for hint tracks
 *              HintSampleGroupEntry(grouping_type);
 *              break;
 *        }
 *     }
 *  }
 *
 */
class Sgpd : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param cursor Pointer to start of box within larger data buffer
     * @param fb Pointer to IsoBmffFragment that this box is part of
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Sgpd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Sgpd() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Sgpd(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the grouping type
     */
    uint32_t getGroupingType() const { return m_groupingType; }

    uint32_t getEntryCount() const { return static_cast<uint32_t>(m_entries.size()); }

    ScatterCursor getEntry(size_t i);

private:
    Primitive<uint32_t> m_groupingType;
    Primitive<uint32_t> m_defaultLength;
    porting::vector<ScatterCursor> m_entries;
};

/**
 * Sgpd leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class SgpdValidator : public IsoBmffValidator {
public:
    SgpdValidator(Sgpd &thisBox)
        : IsoBmffValidator("Sgpd box")
        , thisSgpd(thisBox) {};

    ~SgpdValidator() {};

    bool doAction();

private:
    Sgpd &thisSgpd;
};

/**
 * Class to provide accessors for the data contained within the Event Message Box.
 *  Event Message box is defined in the DASH spec
 *
 *  They are defined in 23009-1_2019 section 5.10.3.3 as follows:
 *
 * aligned(8) class DASHEventMessageBox extends FullBox('emsg', version, flags=0){
 *  if (version==0) {
 *   string scheme_id_uri;
 *   string value;
 *   unsigned int(32) timescale;
 *   unsigned int(32) presentation_time_delta;
 *   unsigned int(32) event_duration;
 *   unsigned int(32) id;
 *  } else if (version==1) {
 *   unsigned int(32) timescale;
 *   unsigned int(64) presentation_time;
 *   unsigned int(32) event_duration;
 *   unsigned int(32) id;
 *   string scheme_id_uri;
 *   string value;
 *  }
 *  unsigned int(8) message_data[];
 * }
 *
 */
class Emsg : public Leaf {
public:
    /**
     * Constructor to be used by IsoBmffBox factory.
     * @param ScatterCursor for access to underlying memory (reference)
     * @param boxSz Box size discovered in box header
     * @param hdrSz Size of box header legal values are 8 or 16 (extended header)
     * @param parent Pointer to parent box.  Null if this is top level box
     */
    Emsg(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent);

    /**
     * Simple destructor
     */
    ~Emsg() {};

    static IsoBmffBox* createBox(ScatterCursor &cursor, int64_t boxSz,
                                 const int32_t hdrSz,
                                 IsoBmffBox * const parent) {
        return new Emsg(cursor, boxSz, hdrSz, parent);
    }

    /**
     * @return the messageID
     */
    uint32_t getMessageId() const { return m_id; }

    /**
     * @return the messageID As string
     */
    porting::string getMessageIdString() const
    {
        return porting::lexical_cast<porting::string>(m_id);
    }

    /**
     * @return the eventDuration
     */
    uint32_t getEventDuration() const { return m_eventDuration; }

    /**
     * @return the PresentationTimeDelta
     */
    uint32_t getPresentationTimeDelta() const { return m_presentationTimeDelta; }

    /**
     * @return the PresentationTime
     */
    uint64_t getPresentationTime() const { return m_presentationTime; }

    /**
     * @return the TimeScale
     */
    uint32_t getTimeScale() const { return m_timescale; }

    /**
     * @return the SchemeIdUri
     */
    porting::string getSchemeIdUri() const { return m_schemeIdUri; }

    /**
     * @return the Value
     */
    porting::string getValue() const { return m_value; }

    /**
     * @return the EmsgeData
     */
    porting::string getEmsgData() const { return m_messageData; }
private:
    porting::string m_schemeIdUri;
    porting::string m_value;
    porting::string m_messageData;
    uint32_t m_timescale;
    uint64_t m_presentationTime;
    uint32_t m_presentationTimeDelta;
    uint32_t m_eventDuration;
    uint32_t m_id;
};

/**
 * Emsg leaf verifier.  At this time it's empty, but we'll flesh this out once
 * we have a better idea of what's supposed to be in this box.
 */
class EmsgValidator : public IsoBmffValidator {
public:
    EmsgValidator(Emsg &thisBox)
        : IsoBmffValidator("Emsg box")
        , thisEmsg(thisBox) {};

    ~EmsgValidator() {};

    bool doAction();

private:
    Emsg &thisEmsg;
};

struct SampleEntry {
    uint8_t ivSize;
    porting::vector<uint8_t> keyId;
    porting::vector<ScatterCursor> psshBoxes;
    iso23001_7::SencSample sencSample;
    ScatterCursor sampleSC;

    /* For Cenc structure */
    uint8_t m_encryptedByteBlocks;
    uint8_t m_skipByteBlocks;
    uint32_t m_schemeType;
    Primitive<uint8_t, 1> m_flags; // Currently the only supported mode

    /**
     * Converts a sample entry to iso23001_7::CENC structure.
     * @return the output CENC structure
     */
    porting::shared_ptr<iso23001_7::CENC> sampleToCenc();

    /**
     * Converts a sample entry to iso23001_7::CENC structure.
     * @return the output CENC structure
     */
    operator iso23001_7::CENC() const;
};

} // namespace iso14496_12

#endif /* ISOBMFF_BOX_DEFS_H_ */

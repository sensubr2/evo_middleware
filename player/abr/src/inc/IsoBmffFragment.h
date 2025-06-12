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
 * Header associated with the ISO-BMFF Fragment class.  This class contains the
 * top-level methods and data which is associated with the entirety of an DASH
 * ISO-BMFF file (otherwise known as a fragment)
 *
 * @file IsoBmffFragment.h
 * @date February 10, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef ISOBMFF_FRAGMENT_H
#define ISOBMFF_FRAGMENT_H


#include "AbrCommon.h"
#include "PortableObjects.h"
#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "VectorMap.h"
#include "ScatterCursor.h"
#include "DownloadableSegment.h"


#define DASH_ISOBMFF_CLASSES
//#define NO_ISOBMFF_AUDIO_INPUT

enum {
    MilliSecond = 1000,
    MicroSecond = 1000000
};

namespace iso14496_12 {

using namespace abr;

struct IDRFrameEntry
{
    uint64_t m_mdatOffset;
    uint32_t m_sizeOfIDRSample;
    uint32_t m_idx;
    DurationMs m_duration;
    DurationMs m_offsetFromStartOfSegment; 
};

struct EmsgEntry
{
    porting::string m_schemeIdUri;
    porting::string m_value;
    porting::string m_messageData;
    uint32_t m_timescale;
    uint64_t m_presentationTime;
    uint32_t m_presentationTimeDelta;
    uint32_t m_eventDuration;
    porting::string m_id;
};

/**
 * DashTimedMetadata acts as a container to hold memory for all the data pointers filled into
 * ABR_DATE_RANGE_INFO and ABR_DATE_RANGE_INSTANCE_PARAMS_INFO fields in the Receiver Thread
 * and then pushed to client via ABR_START_OF_CHUNK callback later by the Deliverer Thread.
 * We return a shared_ptr which is then associated with DownloadableSegment and passed onto
 * Deliverer Thread.
 */
struct DashTimedMetadata : public MetadataBase {
    porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO> m_dateRangeParamsData;
    porting::vector<ABR_DATE_RANGE_INFO> m_dateRangeData;
    porting::vector<iso14496_12::EmsgEntry> m_emsgEntries;
};

// Forward declarations for class AuSequenceData
class IsoBmffFragment;

/** IsoBmff support includes a fragment-level AccessUnit iterator that is used
 * to walk the encoded data in each downloaded segment.  This iterator has to
 * draw from different areas of a segment depending on how the control
 * information has been put together.  This box is a helper-struct whose intent
 * is to formalize the relationship between a trunbox and a contiguous region in
 * an mdat.  The fragment level AccessUnit iterator maintains a vector of these
 * structs which it will navigate as it iterates upward/downward throgh the AU's
 * in a segment.
 */

/**
 * Helper struct to track our progress through parsing the fragment
 * We can then use this information if we have to pick up from midway through
 */
struct ProgressTracker {
        // Last box we tried to create. Just because it exists, doesnt mean it is complete.
        porting::shared_ptr<IsoBmffBox> lastTried;
        // The offset to the start of the last tried box.
        uint64_t _lastOffset;
        // If we dont get a complete moof box, note the size so we know how much extra to fetch
        uint64_t _moofEndPoint;
};

struct AuDataBlock {
public:
    AuDataBlock();

    ~AuDataBlock();

    /** The default AccessUnitSample information that was included in the tfhd
     * box that is associated with this trun/mdat-block.
     */
    AccessUnitSample tfhdDefAu;

    /** A pointer to the trunBox associated with this contiguous mdat block */
    Trun            *trunBox;

    /** A pointer to the sdtpBox associated with this contiguous mdat block */
    Sdtp            *sdtpBox;

    /** A cursor into the contiguous mdat block */
    ScatterCursor    mdatAuCursor;

private:
};


/**
 * The Iso fragment contains data that is scattered all around the box hierarchy
 * that is necessary or useful in the digestion and forwarding of the AU data.
 * Rather than creating a variety of methods that would each dive down into the
 * box hierarchy to find or assemble the requested data, we'll run a post-init
 * routine that will perform this task once and consolidate the resulting data
 * into a single place.
 */
class FragCacheData {
public:
    /** Simple constructor and destructor
     * @param[in] segmentNumber for this instance
     */
    FragCacheData(uint32_t _segmentNumber);
    ~FragCacheData() {}

    uint64_t getKnownMdatSize() {
        uint64_t c = 0;
        for (porting::vector<AuDataBlock>::iterator iter = blks.begin();
            iter != blks.end(); ++iter) {
                c += iter->mdatAuCursor.getLength();
        }
        return c;
    }

    /** the segment number of this instance */
    uint32_t segmentNumber;

    /** timeScale used for this iterator.  The timescale tells us how to convert
     * an AU duration into clock-time.  Note that this is a reference value for
     * the AccessUnitSample class.
     */
    uint32_t                      timeScale;

    /** Base decode time of this segment. This value is extracted from the
     * 'tfdt' box (TrackFragment Decode Time) and is used as the basis for the
     * synthesized PCR and PTS values that are fed to the host.
     * If there are multiple "moof" boxes per segment, there might be multiple
     * base decoder times. Currently we just use the first one ignoring the others.
     */
    uint64_t                      baseDecodeTime;

    /** Total duration of this segment */
    uint64_t                      totalDuration;

    /** The type of this stream - video, audio, other?  */
    ABR_STREAM_TYPE               type;

    /** The language-code as extracted from the box hierarchy. The codes that
     * are extracted are all ISO-639-2/T codes
     */
    porting::string               languageCode;

    /** A shared_ptr to the constructed IsoCodec instance for this fragment.
     * See IsoBmffBoxDefs.h for the various derived classes assocaited with this
     * entry
     */
    porting::shared_ptr<IsoCodec> codec;

    /** The highest-level default AccessUnitSample available in any fragment.
     * If the provider hasn't included any more specific data than this is the
     * ultimate and last fallback
     */
    AccessUnitSample              trexDefAu;

    /** The block data needed to drive the fragment-level AccessUnit iterator.
     * See IsoBmffFragment::AuDataBlock for descriptions of what is in here.
     */
    porting::vector<AuDataBlock>  blks;
private:
};


/** Class that manages a memory buffer containing an ISO-BMFF downloadable
 * fragment
 */
class IsoBmffFragment : private porting::noncopyable {
    friend class IsobmffFragmentTest;
public:
    friend class IsoFragPostInitialize;
  

    typedef porting::vector<IsoBmffValidator *> vIsoBmffValidator;

    /** Constructor to initialize this fragment instance with a particular
     * buffer
     * @param[in] [optional] segmentNumber argument
     */
    IsoBmffFragment(uint32_t segmentNumber=0);

    /** Destructor of IsoBmffFragment class instances */
    virtual ~IsoBmffFragment();


    /** Extract and consolidate data from the parsed boxes for convenience and
     * coordination.
     *
     * @param iframeOnly Flag controlling if the mdat should be treated as a full mdat or only contains I-Frames, which implies parts of the trun must be skipped
     * @return true when post-part initialization is successful.
     */
    bool postParseInitialize(bool iframeOnly);

    /** Get the available/usable AU bytes. For normal operation, this should return the 
     *  sum of all the au byte size listed in Trun sample table.
     *  Knows if the mdat only contains I-frames and automatically skips those trun entries.
     *
     * @return total size of all AU samples listed in Trun Box.
     */
    uint32_t getUsableAuBytes(Trun *trunBox, Sdtp *sdtpBox);

    /** Query internal boxes for the timescale used in converting AccessUnit
     *         periods into real-time.  The current hierarchy used in this
     *         calculation takes from the Media Header Box if available, else
     *         from the Movie Header.
     * @return a 32-bit field 
     */
    uint32_t getTimescale() { return m_cache.timeScale; }

    /** Method to kick off the the parsing of this fragment
     * @param[in] iframeOnly Bool to indicate whether the fragment mdat contains all the samples or only the independently renderable frames.
     * @return True if all boxes are valid
     */
    bool parseFragment(bool iframeOnly = false);

    /**
     * Resets parsing state
     */
    void resetParsing();

    /** Method to retrieve the scatterCursor describing the entirety of this
     * fragments downloaded data space
     * @return this fragments ScatterCursor
     */
    ScatterCursor &getFragmentCursor() { return m_fragCursor; }

    /** Return the current box isValid state (BOX_VALID or not)
     * @return the current box state
     */
    IsoBmffBoxState getBoxState() { return m_topBox.getBoxState(); }

    /** Return the parsed data for this fragment */
    Node &getParsedHierarchy() { return m_topBox; }

    template<typename T>
    T* getFirstBoxWithName(const porting::string& name) {
        iso14496_12::IsoBmffBoxGrp boxGrp;
        if(m_topBox.getBoxGrp(name, boxGrp)) {
            return static_cast<T*>(boxGrp[0].get());
        }
        return NULL;
    }

    /** Method to retrieve the current box index.  This is used during subBox
     * parsing to positively record the order in which boxes appeared in the
     * original file.
     *
     * @param incBox - true will cause the internal index to increment
     * @return the current box index.
     */
    uint32_t getBoxIdx(bool incBox = true) {
        uint32_t boxIdx = m_boxCount;
        if (incBox) { ++m_boxCount; }
        return boxIdx;
    }

    /** Method to add a discontinuous buffer to this fragment's cursor
     *
     * @param[in] buffer pointer to a uint8_t buffer
     * @param[in] length length of buffer
     */
    void addBuffer(const uint8_t *buffer, uint64_t length) {
        m_fragCursor.addBuffer(buffer, length);
    }
    /** Method to add all buffers to this fragment's cursor
     *
     * @param[in] cursor ScatterCursor to copy from
     */
    void addBuffers(const ScatterCursor& cursor) {
        ScatterCursor sc(cursor);
        m_fragCursor.addBuffers(sc, sc.getRemainingBytes());
        // Unlike addBuffer, addBuffers doesn't automatically activate!
        m_fragCursor.activate();
    }

    /** @return duration of this fragment - in timeScale units
     *
     * @param[in] scale factor for the result - eg [1, 1000, 1000000]
     * @return the total duration of this segment - scaled
     */
    double getFragmentDuration(uint32_t scaleFact);
        
    /** @return type of this fragment as an ABR_STREAM_TYPE enum */
    ABR_STREAM_TYPE getFragmentType() { return m_cache.type; }

    /** Method to return the fragment language code (ISO-639-2/T)
     *
     * @return ISO-639-2/T code of this fragment
     */
    uint32_t getFragmentFourCC() { return m_cache.codec->getFourCC(); }

    /** Method to return the fragment language code (ISO-639-2/T)
     *
     * @return ISO-639-2/T code of this fragment
     */
    porting::string getFragmentLangCode() { return m_cache.languageCode; }

    /** Method to return the base decode time for this fragment
     *
     * @param[in] scale factor for the result - eg [1, 1000, 1000000]
     * @return the base decode time for this fragment as it was pulled from the
     * tfdt header
     */
    double getBaseDecodeTime(uint32_t scaleFact);

    /** Method to add a validation class instance to the list of post-parsing
     * validation activities.  These actions will be completed in order of their
     * addition to the m_validator vector.
     *
     * @param[in] pointer to a validation instance.
     */
    void addValidationAction(IsoBmffValidator *newValidationAction) {
        m_validator.push_back(newValidationAction);
    }

    void resetValidationActions() {
        vIsoBmffValidator::iterator bxValIter;
        for (bxValIter=m_validator.begin(); bxValIter<m_validator.end(); ++bxValIter) {
            delete *bxValIter;
            *bxValIter = NULL;
        }
        m_validator.clear();
    }
    /** Method to execute all registered validation classes.  This routine will
     * iterate through the list of validation instanes, executing each
     * doAction() in order of their addition to the m_validator vector.  NOTE
     * that this routine utilizes an iterator, so there a validator adding a
     * validation instance to the queue would be a problem
     *
     * @return true if all validation instances returned true.
     */
    bool validateFragment();

    /** Placeholder for future logic.  Currently our support does not include
     * support for encrypted content ... but that's in the future.  The hope is
     * that this support for DASH Iso content can utilize the existing
     * infrastructure. At this time I'm just adding a hook that'll have to be
     * back-filled once we know what encrpted DASH looks like.
     *
     * @Return bool indicating the encrpyption status of the mdat contents
     */
    bool isContentEncrypted() const { return false; }

    /* Simple class used at the fragment level to move forward/backward through
     * the AU samples contained in this fragment.
     */
    class AuIterator : public AccessUnitSample {
        friend class AccessUnitSample;
    public:
        /** Constructor (handles begin and end construction)
         *
         * @param[in] end causes and end() construction
         */
        AuIterator(IsoBmffFragment &frag, bool end=false, bool iFrameFilter=false);
        /** Simple destructor */
        ~AuIterator() {}

        /** Move forward one AU */
        AuIterator &operator++()        { advanceAu(); return *this;}
        AuIterator operator++(int jnk) { AuIterator me = *this; advanceAu(); return me;}
        
        /** Move backward one AU */
        AuIterator &operator--()        { rewindAu(); return *this; }
        AuIterator operator--(int jnk) { AuIterator me = *this; rewindAu(); return me; }

        /** Move backward more AU */
        AuIterator &operator-=(size_t cnt) {
            for (size_t i = 0; i < cnt; ++i) {
                rewindAu();
            }
            return *this;
        }

        /** Test for AuIterator equality/inequality */
        bool operator==(const AuIterator& rhs) {
            return ((&m_fragCache == &rhs.m_fragCache) &&
                    (m_auBlkIter == rhs.m_auBlkIter) &&
                    (m_trunAuIter == rhs.m_trunAuIter) &&
                    (m_sdtpAuIter == rhs.m_sdtpAuIter));
        }
        bool operator!=(const AuIterator& rhs) { return !(*this == rhs); }

    private:
        /** Advance to the next AU */
        void advanceAu();
        /** Rewind to the previous AU */
        void rewindAu();

        /** Reference to this frag's cached data */
        FragCacheData   &m_fragCache;
        /** Iterator for the m_fragCache.blks vector */
        porting::vector<AuDataBlock>::iterator m_auBlkIter;
        /** Iterator for the/any trun samples in the current AuDataBlock */
        Trun::AuIterator m_trunAuIter;
        /** Iterator for the/any sdtp samples in the current AuDataBlock */
        Sdtp::AuIterator m_sdtpAuIter;
        /** Flag to enable/disable iFrameFiltering */
        Primitive<bool, false> m_iFrameFilter;
    };

    /** Construct a begin or end AuIterator */
    AuIterator begin() { return AuIterator(*this, false, m_parsedAsIframeOnly); }
    AuIterator end() { return AuIterator(*this, true, m_parsedAsIframeOnly); }

    /**
     * Parse the trun & what's available of the mdat to build up a list vector of sample entries that are available
     * @param[in] iframeOnly Bool to indicate whether you want all the samples or only the independently renderable frames. Defaults to false.
     * @return the number that is now available
     */
    size_t prepareAvailableSamples(bool iframeOnly = false);

     /**
     * Parse the sdtp to build up a vector of indices that hold IDR frames in the array
     * @return the number that is now available
     */
    size_t prepareIDRSamples(uint32_t initSegSize = 0);

    /**
     * Populates a container with the available samples, and returns a counter to indicate what ones are new.
     * @param[out] entries The container to fill
     * @return the offset of the first new sample entry
     */
    size_t getAvailableSamples(porting::vector<iso14496_12::SampleEntry>& entries);

    /**
     * Populates a container with the available IDR samples, and returns a counter to indicate what ones are new.
     * @param[out] entries The container to fill
     * @return the offset of the first new sample entry
     */
    size_t getIDRDetails(porting::vector<iso14496_12::IDRFrameEntry>& entries);

    /**
     * Populates a container with the available Emsg in samples, and returns as Timed metadata.
     * @return the Timed Metadata
     */
    porting::shared_ptr<DashTimedMetadata> getEmsgsAsDataRangeInfoList();

    /**
     * Get the index of the next iframe we wish to deliver.
     * @param[in/out] iframeOffset. [in] the offset of the last iframe sent [out] the offset of the new iframe to be sent
     * @param[in] how much further through the segment to go to get the desired iframe
     * @param[in] forward Bool to indicate whether we are searching forward (true) or backward (false).
     * @param[out] durationUntilFrameMs the duration in ms until the found iframe's index
     * @param[out] sampleOffset  position of this index picture from start of chunk.
     * @param[in] compensate if this variable is set to true and if progressMadeMs variable drives this function to derive
     *            at same index picture that it has returned last time, it will go to next index picture based on
     *            direction of trick play. If this variable is set to false, this function's behavior is not impacted.
     * @return the new iframe's index
     */
    int getNextIframeNo(uint64_t &iFrameOffset, DurationMs progressMadeMs, bool forward, DurationMs& durationUntilFrameMs, uint32_t &sampleOffset, bool compensateForWrongTimeStamp = false);

    // total number of known IDR frames. Min is 1, as every segment is assumed to start with one
    unsigned int getTotalIdrCount();

    // If known get the size of the moof in this fragment
    uint64_t getMoofSize();

    // @return the progress tracker for this fragment
    ProgressTracker& getTracker() { return m_progressTracker;}

    // We want to be able to set this as soon as possible in case the parsing fails
    // @param[in] the stream type
    void setStreamType(const ABR_STREAM_TYPE streamType) { m_cache.type = streamType; }

    // Reference to the tenc box that covers this access unit (if there is one).
    iso23001_7::Tenc* m_tenc;
    Schm* m_schm;

    // Offset to the Mdat Box & size of 1st IDR sample(used for partial download during trickMode)
    Primitive<uint64_t, 0> m_mdatOffset;

protected:
    /** A "Node" box - the container for the entirety of the parsed data.
     * This is protected (rather than private) so the test infrastructure can
     * gain access to this entry - otherwise it's a private variable
     */
    Node              m_topBox;

    /**
     * Flag to track if parseFragment() was told it was only getting the I-frame data
     * for the mdat or the whole segment data, affects later calls to prepareAvailableSamples()
     */
    Primitive<bool, false> m_parsedAsIframeOnly;
private:
    
    /**
     * if we are operating with I-frames only, we need to be able to skip non-IDR samples
     * @param[in] iframeIdx Index of target I-frame in m_IDRDetails
     * @param saizBox Saiz box containing sample details
     * @param[out] samplePos Byte offset to this sample's data in the Saio box
     * @returns sample count
     */
    unsigned int getSampleCountForIframe(unsigned int iframeIdx, Saiz &saizBox, uint64_t &samplePos);


    ProgressTracker m_progressTracker;

    // The number of samples that have already been sent for decryption
    // Needed for partial decryption
    Primitive<unsigned int, 0> m_samplesDecrypted;
    Primitive<unsigned int, 0> m_newSamplesOffset;

    // Container holding the samples that are available in their entirity
    // Currently this will be all samples in a segment, but later this will be the samples that were made available from the last data portion
    porting::vector<SampleEntry> m_availableSamples;

    // Container holding the IDR details
    porting::vector<IDRFrameEntry> m_IDRDetails;
    
    /** Count of boxes in this fragment */
    uint32_t          m_boxCount;

    /** Scatter Cursor describing the complete buffer space for this fragment */
    ScatterCursor     m_fragCursor;

    /** Control information for any AuIterators that might be created. This data
     * is pulled together just after successful parsing and is stashed here as a
     * handy lightweight access location
     */
    FragCacheData     m_cache;

    /** List of validation routines to run after parsing. */
    vIsoBmffValidator m_validator;


};

/** This validator exists soleley to run the IsoFragment post validation
 * initialization.  This initialization will dig through the box hierarchy and
 * assemble relevant operating data into one location (m_cache).
 */
class IsoFragPostInitialize : public IsoBmffValidator {
public:
    IsoFragPostInitialize(IsoBmffFragment &frag, bool iframeOnly)
        : IsoBmffValidator("IsoBmff Fragment")
        , thisFrag(frag)
        , m_iframeOnly(iframeOnly)
    {};

    ~IsoFragPostInitialize() {}

    bool doAction();

private:
    /** Reference to the relevant fragment */
    IsoBmffFragment &thisFrag;
    const bool m_iframeOnly;
};

} //namespace iso14496_12

#endif /* ISOBMFF_FRAGMENT_H_ */

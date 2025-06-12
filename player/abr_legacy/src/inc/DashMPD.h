/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef DASHMPD_H
#define DASHMPD_H

#include "AbrCommon.h"
#include "SegmentRange.h"
#include "DashCommon.h"
#include "Primitive.h"
#include "PortableObjects.h"
#include "SeekRequest.h"
#include "SeekResponse.h"

namespace legacy_abr {

// Forward declarations of porting::xml classes
namespace porting {
    class XMLDocument;
}

// Forward declaration of legacy_abr::detail::BasePosition
namespace detail {
    struct BasePosition;
}

namespace dash {

// Forward declarations
class DashPeriod;
class DashSegmentInfo;
struct DashAdaptationSetID;
struct RepresentationID;
struct SegmentRequestInfo;

/**
 * A class to wrap the entire MPD
 */
class DashMPD : public DashCommon {

public:

    /**
     * Constructor
     * @param documentLocation The location of the MPD
     * @param livePointGuardMs The guard to apply to live assets
     */
    DashMPD(const porting::string &documentLocation, unsigned long livePointGuardMs);

    bool parse(const porting::vector<char> &doc);

    /**
     * Add a DASH header to the passed in xml document
     * @param doc The xml doc to add DASH header info to
     * @return The MPD node of the DASH doc
     */
    static porting::XMLNode generateGenericDashHeader(porting::auto_ptr<porting::XMLDocument> &doc);

    /**
     * Access the validity flag
     * @return A flag indicating that this MPD is valid
     */
    bool isValid() const;

    /**
     * Return the value of MPD@minimumUpdatePeriod in milliseconds
     * @return the value of m_minimumUpdatePeriod in milliseconds
     */
     unsigned long getMinimumUpdatePeriodMs() const;

    /**
     * Return the MPD@mediaPresentationDuration attribute
     * @return the MPD@mediaPresentationDuration attribute
     */
    porting::uint64_t getMediaPresentationDuration() const;

    /**
     * Return the asset type of this asset
     * @return the asset type of this asset
     */
    DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * Get the duration of the entire MPD (in constants::m_durationTimescale units)
     * @return the duration of the entire MPD (in constants::m_durationTimescale units)
     */
    porting::uint64_t getDuration() const;

    /**
     * Return the count of segments across all periods for the specified adaptation set
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the number of segments referenced in the MPD
     */
    unsigned int getSegmentCount(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Return the average duration of each chunk in ms
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @return the average duration of each chunk in ms
     */
    int getChunkLengthMs(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Return the parsed chunk range indicated in the MPD file.
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @param startChunk The start chunk number
     * @param endChunk The end chunk number
     * @return a validity flag
     */
    bool getSegmentRange(const DashAdaptationSetID &adaptationSetID, unsigned long &startChunk, unsigned long &endChunk) const;

    /**
     * Gets a list of all the subchannels available
     * @param adaptationSetID The identifying criteria for the AdaptationSet we are interested in
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Generate a URI for an asset given some details
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] representationID The identifying criteria for the Representation we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrieved
     */
    porting::string generateURI(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Generate a URI for an Initialization asset given some details
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] representationID The identifying criteria for the Representation we want
     * @param[in,out] segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    porting::string generateInitURI(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const;

     /**
     * Get the segmentIndex corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param seekPos The seek position we want to get to
     * @return The index of the corresponding segment
     */
    unsigned long getSegmentIndexForSeekPosition(const DashAdaptationSetID &adaptationSetID, const porting::uint64_t seekPos) const;

   /**
     * Return the seek position to request for a given segment segment index relative to the start of the asset.
     * @param adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param segmentIndex The segment id to return the seek offset for.
     * @return The seek position for the given segment index (in DashMPD::m_durationTimescale units)
     */
    porting::uint64_t getSeekPositionForSegmentIndex(const DashAdaptationSetID &adaptationSetID, const unsigned int segmentIndex) const;

    /**
     * Construct the base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Populate an empty dash doc with all the MPD details
     * @param doc An empty xml document (containing the xml declaration and nothing else)
     */
    void populateDashDoc(porting::auto_ptr<porting::XMLDocument> &doc) const;

    /**
     * Returns an accurate duration for a specific chunk, or 0 if one can not be attained.
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] segmentIndex The Index of the chunk within the whole MPD, whos duration you require.
     * @return The duration of the chunk specified in milliseconds, or 0;
     */
    porting::uint64_t getAccurateSegmentDurationMs(const DashAdaptationSetID &adaptationSetID, const unsigned long segmentIndex) const;

    /**
     * Find the segment index within the MPD given a bandwidth and segment URL
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] segmentURL The segmentURL we are looking for
     * @param[in] bandwidth The bandwidth of the Representation where we expect to find it
     * @param[out] The associated segment index
     * @return A flag indicating that the segment was found
     */
    bool getSegmentIndex(const DashAdaptationSetID &adaptationSetID, 
                         const porting::string &segmentURL,
                         const BitsPerSecond bandwidth,
                         unsigned long &segmentIndex) const;

    /**
     * Resolve a seek position relative to a base
     * @param adaptationSetID The ID of the adaptationset we are seeking within
     * @param baseSegmentIndex The segment we are seeking relative to
     * @param offsetWithinBaseSegmentMs Our offset within the base segment in ms
     * @param seekRequest The seekRequest currently being processed
     * @param seekIsToVirtualLivePoint Flag indicating if we think the seek is to the virtual live point
     * @return The response details for the seek.
     */
    SeekResponse resolveSeekRequest(const DashAdaptationSetID &adaptationSetID,
                                    const unsigned int baseSegmentIndex,
                                    const unsigned int offsetWithinBaseSegmentMs,
                                    const SeekRequest &seekRequest, const int position,
                                    const unsigned long livePointGuardMs) const;

    /**
     * Return the profile string
     *
     * @return the dash mpd profile
     */
    const porting::string &getProfile() const {
        return m_profiles;
    }

private:

    /**
     * Return the segmentInfo object associated to a particular adaptationset, representation and segment index
     * @param[in] adaptationSetID The identifying criteria for the AdaptationSet we want
     * @param[in] representationID The identifying criteria for the Representation we want
     * @param[in,out] segmentRequestInfo populated with the index of the required segment. 
     * @return The related segmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfoBySegmentIndex(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const;

    /// typdef an iterator to walk through my periods
    typedef porting::vector<porting::shared_ptr<DashPeriod> >::const_iterator PeriodIter;

    /// A validity flag to indicate that the MPD structure seems sound
    Primitive<bool, false> m_valid;

    /// The duration of the MPD (in constants::m_durationTimescale)
    Primitive<porting::uint64_t> m_mediaPresentationDuration;

    /// The value of the MPD@minBufferTime attribute
    Primitive<porting::uint64_t> m_minBufferTime;

    /// The value of the MPD@profiles attribute
    porting::string m_profiles;

    /// A vector of all periods in the MPD
    porting::vector<porting::shared_ptr<DashPeriod> > m_periods;

    /// The asset type (live, VOD or growing VOD)
    DEPRECATED_ABR_ASSET_TYPE m_assetType;

    /// The value of MPD@minimumUpdatePeriod (in constants::m_durationTimescale)
    Primitive<porting::uint64_t> m_minimumUpdatePeriod;

    /// The document location
    porting::string m_documentLocation;
};

} // namespace dash

} // namespace legacy_abr

#endif

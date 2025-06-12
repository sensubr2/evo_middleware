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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashMPD.h"
#include "AbrCommon.h"
#include "DashAdaptationSet.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

DashMPD::DashMPD(const porting::string &documentLocation, unsigned long livePointGuardMs) :
    m_assetType(DEPRECATED_ABR_ASSET_TYPE_VOD),
    m_documentLocation(documentLocation) {
}

bool DashMPD::parse(const porting::vector<char> &doc) {
        
    // Do the initial parse of the xml doc
    porting::XMLDocument xmlDoc;
    if (xmlDoc.load(&(doc[0]))) {

        // Find the MPD node
        porting::XMLNode nodeMPD = xmlDoc.findChild(constants::m_nodeNameMPD);
        if (!nodeMPD.empty())    {

            // Populate my baseURL
            DashCommon::populateBaseURL(nodeMPD);

            // Find MPD@MinimumUpdatePeriod
            porting::XMLAttribute attr = nodeMPD.findAttribute(constants::m_attrNameMinimumUpdatePeriod);
            if (!attr.empty()) {

                // Store it in ms
                m_minimumUpdatePeriod = porting::xsdDurationTouint64_t(attr.valueAsString(), constants::m_durationTimescale);
            }

            // Find MPD@mediaPresentationDuration
            attr = nodeMPD.findAttribute(constants::m_attrNameMediaPresentationDuration);
            if (!attr.empty()) {

                // Store it in constants::m_durationTimescale units
                m_mediaPresentationDuration = porting::xsdDurationTouint64_t(attr.valueAsString(), constants::m_durationTimescale);
            }
        
            // Find MPD@minBufferTime
            attr = nodeMPD.findAttribute(constants::m_attrNameMinBufferTime);
            if (!attr.empty()) {

                // Store it in constants::m_durationTimescale units
                m_minBufferTime = porting::xsdDurationTouint64_t(attr.valueAsString(), constants::m_durationTimescale);
            }

            // Find the MPD@type attribute
            attr = nodeMPD.findAttribute(constants::m_attrNameType);
            if (!attr.empty()) {
                if (attr.valueAsString() == constants::m_attrValueDynamic) {
                    m_assetType = DEPRECATED_ABR_ASSET_TYPE_LIVE;
                }
            }

            // Find the MPD@profiles attribute
            attr = nodeMPD.findAttribute(constants::m_attrNameProfiles);
            if (!attr.empty()) {
                m_profiles = attr.valueAsString();
            }

            // Walk through all the period elements
            for (porting::XMLNode nodePeriod = nodeMPD.findChild(constants::m_nodeNamePeriod); 
                !nodePeriod.empty(); 
                nodePeriod = nodePeriod.nextSibling(constants::m_nodeNamePeriod)) {

                // Add a representation of this period
                porting::shared_ptr<DashPeriod> period(new DashPeriod(*this, nodePeriod));
                if (period->isValid()) {
                    m_periods.push_back(period);

                    // If we got this far then the basic structure appears to be correct
                    m_valid = true;
                }
            }
        }
    }

    // Log an error if the MPD structure is ... lacking in some way
    if (!m_valid) {
        LOG_ERROR("DASH - MPD structure is invalid"); 
    }
    return m_valid;
}

porting::XMLNode DashMPD::generateGenericDashHeader(porting::auto_ptr<porting::XMLDocument> &doc) {

    porting::XMLNode mpd = doc->appendChild(constants::m_nodeNameMPD);
    mpd.appendAttribute("xmlns:xsi").setValue(porting::string(constants::m_xmlnsXsi));
    mpd.appendAttribute("xmlns").setValue(porting::string(constants::m_xmlns));
    mpd.appendAttribute("xsi:schemaLocation").setValue(porting::string(constants::m_xsiSchemaLocation));
    
    return mpd;
}

bool DashMPD::isValid() const {
    return m_valid;
}

unsigned long DashMPD::getMinimumUpdatePeriodMs() const {
    return DashCommon::convertInternalTimeUnitsToMs<unsigned long>(m_minimumUpdatePeriod);
}

porting::uint64_t DashMPD::getMediaPresentationDuration() const { 
    return m_mediaPresentationDuration; 
}

DEPRECATED_ABR_ASSET_TYPE DashMPD::getAssetType() const { 
    return m_assetType; 
}

porting::uint64_t DashMPD::getDuration() const {

    // Initialise the return value
    porting::uint64_t duration = 0;

    // If we have the MPD@mediaPresentationDuration attribute then use it
    if (m_mediaPresentationDuration) {
        duration = m_mediaPresentationDuration;
    } else {   
        // Otherwise add up the duration of all the periods
        for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {

            //Add the segments found in this period
            duration += (*iter)->getDuration();
        }
    }

    return duration;
}

unsigned int DashMPD::getSegmentCount(const DashAdaptationSetID &adaptationSetID) const {

    // Initialise the segment count
    unsigned int segmentCount = 0;

    // Walk through all periods
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {

        //Add the segments found in this period
        segmentCount += (*iter)->getSegmentCount(adaptationSetID);
    }

    return segmentCount;
}

int DashMPD::getChunkLengthMs(const DashAdaptationSetID &adaptationSetID) const {

    //Initialise the return value
    porting::uint64_t result = 0;

    // Get the duration of the entire MPD in ms
    porting::uint64_t durationMs = DashCommon::convertInternalTimeUnitsToMs<porting::uint64_t>(getDuration());

    // Get the segment count across the MPD
    unsigned int segmentCount = getSegmentCount(adaptationSetID);

    //Work out the average
    if (segmentCount) {
        result = durationMs / segmentCount;
    }

    return static_cast<int>(result);
}

bool DashMPD::getSegmentRange(const DashAdaptationSetID &adaptationSetID, unsigned long &startChunk, unsigned long &endChunk) const {

    // Set the start number
    startChunk = 0;

    // Work out the end chunk number
    endChunk = getSegmentCount(adaptationSetID) - 1;

    return m_valid;
}

void DashMPD::getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    // Assume at this point that all periods will have the same set of representations.
    if (!m_periods.empty()) {
        m_periods[0]->getFullSubChannelDetails(adaptationSetID, subChanCollection);
    }
}

porting::string DashMPD::generateURI(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    porting::string uri;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Find the segmentInfo object that relates to this segment index
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(adaptationSetID, representationID, segmentRequestInfo);
    if (segmentInfo.get()) {

        // Generate the URI according to the segment info
        uri = segmentInfo->generateURI(segmentRequestInfo);
    } 

    //Log an error if the URI was not resolved
    if (uri.empty()) {
        LOG_ERROR("DASH - Failed to resolve a URI for the asset.");
    }

    return uri;
}

porting::string DashMPD::generateInitURI(const DashAdaptationSetID &adaptationSetID,
                                         const RepresentationID &representationID,
                                         SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    porting::string uri;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Find the segmentInfo object that relates to this segment index
    porting::shared_ptr<DashSegmentInfo> segmentInfo =
        getSegmentInfoBySegmentIndex(adaptationSetID, representationID, segmentRequestInfo);
    if (segmentInfo.get()) {

        // Generate the URI according to the segment info
        uri = segmentInfo->generateInitURI(segmentRequestInfo);
    }

    return uri;
}

unsigned long DashMPD::getSegmentIndexForSeekPosition(const DashAdaptationSetID &adaptationSetID, const porting::uint64_t seekPos) const {

    //Initialise the return value
    unsigned long segmentIndex = 0;

    // We need to find the Period that contains the seekPos so - walk through all my periods
    bool found = false;
    porting::uint64_t duration = 0;
    porting::uint64_t durationStart = 0;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && !found; ++iter) {

        // Once the duration exceeds the seekPos we are looking for then we know we have the right period
        duration += (*iter)->getDuration();
        if (duration >= seekPos) {

            // Get the period to work out the segment index where the seekPos occurs (index starts at zero)
            segmentIndex += (*iter)->getSegmentIndexForSeekPosition(adaptationSetID, seekPos - durationStart);
            found = true;
        }

        //Keep the duration start and segment count updated
        else {
            durationStart = duration;
            segmentIndex += (*iter)->getSegmentCount(adaptationSetID);
        }
    }

    //rebase the segment index
    return segmentIndex;
}

porting::uint64_t DashMPD::getSeekPositionForSegmentIndex(const DashAdaptationSetID &adaptationSetID, const unsigned int segmentIndex) const {

    // Initialise the return value
    porting::uint64_t duration = 0;

    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = segmentIndex;

    // The timeline is identical across all representations so we don't have to worry about specifying a particular representation
    RepresentationID representationID;

    // Find the SegmentInfo that relates to this segment
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(adaptationSetID, representationID, segmentRequestInfo);
    if (segmentInfo.get()) {
        duration = segmentRequestInfo.seekPosition;
    } else {
        LOG_ERROR("Unable to retrieve segment information for segment index " +
                  porting::lexical_cast<porting::string>(segmentIndex));
    }

    return duration;
}

porting::string DashMPD::getFullBaseURL() const {
    return Uri::concatenateURIs(m_documentLocation, m_baseURL);
}

void DashMPD::populateDashDoc(porting::auto_ptr<porting::XMLDocument> &doc) const {

    // Generate a root MPD node with generic attributes
    porting::XMLNode mpd = generateGenericDashHeader(doc);

    // Add my attributes
    mpd.appendAttribute(constants::m_attrNameType).setValue(porting::string(m_assetType == DEPRECATED_ABR_ASSET_TYPE_LIVE ? constants::m_attrValueDynamic : constants::m_attrValueStatic));
    mpd.appendAttribute(constants::m_attrNameMinBufferTime).setValue(porting::uint64ToXsdDuration(m_minBufferTime, constants::m_durationTimescale));
    mpd.appendAttribute(constants::m_attrNameProfiles).setValue(m_profiles);
    if (m_mediaPresentationDuration > 0) {
        mpd.appendAttribute(constants::m_attrNameMediaPresentationDuration).setValue(porting::uint64ToXsdDuration(m_mediaPresentationDuration, constants::m_durationTimescale));
    }

    // Walk through all my periods
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end(); ++iter) {
        (*iter)->populateDashDoc(mpd);
    }
}

bool DashMPD::getSegmentIndex(const DashAdaptationSetID &adaptationSetID, 
                              const porting::string &segmentURL,
                              const BitsPerSecond bandwidth,
                              unsigned long &segmentIndex) const {

    // Initialise the return flag
    bool found = false;

    // Setup the search criteria for this segment
    RepresentationID representationID;
    representationID.m_bandwidth = bandwidth;
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.baseUrl = getFullBaseURL();

    // Find the segment URL in question
    unsigned int segmentCount = getSegmentCount(adaptationSetID);
    for (segmentRequestInfo.segmentIndex = 0; 
         segmentRequestInfo.segmentIndex < segmentCount && !found; 
         ++segmentRequestInfo.segmentIndex) {
        porting::string generatedURI = generateURI(adaptationSetID, representationID, segmentRequestInfo);
        if (generatedURI == segmentURL) {
            segmentIndex = segmentRequestInfo.segmentIndex;
            found = true;
        }
    }

    return found;
}

porting::shared_ptr<DashSegmentInfo> DashMPD::getSegmentInfoBySegmentIndex(const DashAdaptationSetID &adaptationSetID,
                                                                           const RepresentationID &representationID,
                                                                           SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Initialise the seek position of the segmentrequestinfo structure - we will work it out on the way
    segmentRequestInfo.seekPosition = 0;

    // We need to find the Period that contains the specified segment index so - walk through all my periods
    unsigned int segmentStart = 0;
    unsigned int segmentCount = 0;
    for (PeriodIter iter = m_periods.begin(); iter != m_periods.end() && segmentInfo.get() == 0; ++iter) {

        // Segment index begins at zero - therefore once the segment count exceeds the   
        // required segment index then we know we have the right period
        segmentCount += (*iter)->getSegmentCount(adaptationSetID);

        if (segmentCount > segmentRequestInfo.segmentIndex) {

            // Found it - Update the segmentIndex so that it represents the index within this period
            segmentRequestInfo.segmentIndex -= segmentStart;

            // Finalise the seek position to the segment
            segmentRequestInfo.seekPosition += (*iter)->getDurationToSegmentIndex(adaptationSetID, segmentRequestInfo.segmentIndex); 

            // Get the period to find the SegmentInfo
            segmentInfo = (*iter)->getSegmentInfo(adaptationSetID, representationID, segmentRequestInfo);
            // TODO Currently this call will only return segmentInfo if a blank representationID is used
            //RepresentationID blankRepresentationID;
            //segmentInfo = (*iter)->getSegmentInfo(adaptationSetID, blankRepresentationID, segmentRequestInfo);
        }

        else {
            // Keep the segment start index updated
            segmentStart = segmentCount;

            // Keep the seek position updated
            segmentRequestInfo.seekPosition += (*iter)->getDuration();
        }
    }

    return segmentInfo;
}

porting::uint64_t DashMPD::getAccurateSegmentDurationMs(const DashAdaptationSetID &adaptationSetID, const unsigned long segmentIndex) const {

    // Initialise the return value
    porting::uint64_t duration = 0;

    // Initialise a SegmentRequestInfo structure to locate the segment of interest
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = segmentIndex;

    // The timeline is identical across all representations so we don't have to worry about specifying a particular representation
    RepresentationID representationID;

    // Find the SegmentInfo that relates to this segment
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfoBySegmentIndex(adaptationSetID, representationID, segmentRequestInfo);
    if (segmentInfo.get()) {
        duration = segmentInfo->getDurationOfSegmentIndex(segmentRequestInfo.segmentIndex);
    } else {
        LOG_ERROR("Unable to retrieve segment information for segment index " +
                  porting::lexical_cast<porting::string>(segmentIndex));
    }

    // Return it converted to milliseconds
    return DashCommon::convertInternalTimeUnitsToMs<porting::uint64_t>(duration);
}

SeekResponse DashMPD::resolveSeekRequest(const DashAdaptationSetID &adaptationSetID,
                                         const unsigned int baseSegmentIndex, 
                                         const unsigned int offsetWithinBaseSegmentMs, 
                                         const SeekRequest &seekRequest,
                                         const int position,
                                         const unsigned long livePointGuardMs) const {

    // Initialise some return bits
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;
    bool seekIsToVirtualLivePoint = false;

    // Make sure our time values are in the correct units
    const porting::int64_t offsetWithinBaseSegment = DashCommon::convertToInternalTimeUnits<porting::int64_t>(offsetWithinBaseSegmentMs, constants::m_millisecondsInOneSecond);
    const porting::int64_t seekRequestMs = DashCommon::convertToInternalTimeUnits<porting::int64_t>(position, constants::m_millisecondsInOneSecond);
    const porting::int64_t livePointGuard = DashCommon::convertToInternalTimeUnits<porting::int64_t>(livePointGuardMs, constants::m_millisecondsInOneSecond);

    // Get the seek position of the base relative to the start of the asset
    const porting::int64_t seekPosToBase = static_cast<porting::int64_t>(getSeekPositionForSegmentIndex(adaptationSetID, baseSegmentIndex)) + offsetWithinBaseSegment;

    // Get the seek position of where we want to be
    const porting::int64_t requestedSeekPos = seekPosToBase + seekRequestMs;

    // Get the maximum segment index (index starts at zero)
    unsigned int maxSegmentIndex = getSegmentCount(adaptationSetID) - 1;
    
    // for storing the maximum seek point
    porting::int64_t maxSeekPoint = 0;

    // If in playback mode and currently tuned to a live channel, adjust for live point guard and chunk usage
    if(seekRequest.getSessionType() == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK && m_assetType == DEPRECATED_ABR_ASSET_TYPE_LIVE) {
        maxSegmentIndex -= seekRequest.getSegmentRange().getMaximumClientSegmentUsage();
        maxSeekPoint = static_cast<porting::int64_t>(getSeekPositionForSegmentIndex(adaptationSetID, maxSegmentIndex)) - livePointGuard;
    } else {
        maxSeekPoint = static_cast<porting::int64_t>(getSeekPositionForSegmentIndex(adaptationSetID, maxSegmentIndex));
    }

    // Resolve the request into a segment index
    unsigned long attainedSegmentIndex = 0;
    if (requestedSeekPos > maxSeekPoint) {
        attainedSegmentIndex = getSegmentIndexForSeekPosition(adaptationSetID, maxSeekPoint);
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
        seekIsToVirtualLivePoint = true;
    } else if (requestedSeekPos < 0) {
        attainedSegmentIndex = 0;
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
    } else {
        attainedSegmentIndex = getSegmentIndexForSeekPosition(adaptationSetID, static_cast<porting::uint64_t>(requestedSeekPos));
    }

    // Work out the difference between where we wanted to seek to and where we are
    const porting::int64_t diff = static_cast<porting::int64_t>(getSeekPositionForSegmentIndex(adaptationSetID, attainedSegmentIndex)) - requestedSeekPos;

    return SeekResponse(
        // The distance between the requested and attained seek position in milliseconds.
        static_cast<long>(diff),
        // The clipping we carried out.
        boundaryClipping,
        // The attained seek segment
        attainedSegmentIndex,
        // If we think we are at the virtual live point
        seekIsToVirtualLivePoint
        );
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT


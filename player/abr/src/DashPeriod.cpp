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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashPeriod.h"
#include "AbrCommon.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashMPD.h"
#include "DashRepresentation.h"
#include "DashEventStream.h"
#include "DashSegmentInfo.h"
#include "PortableObjectsXML.h"
#include "UriCombine.h"

#include "SyncStoreSlot.h"

namespace abr {

namespace dash {

DashPeriod::DashPeriod(const DashMPD &dashMPD, const porting::XMLNode &nodePeriod, const porting::string& id, porting::uint64_t startTime, porting::uint64_t duration) :
    DashCommon(nodePeriod),
    m_dashMPD(dashMPD),
    m_startTimeNs(startTime),
    m_durationNs(duration),
    m_id(id),
    m_hasSegmentInfo(false)
{
    // Find the duration attribute
    porting::XMLAttribute attr = nodePeriod.findAttribute(constants::attrNameDuration);
    if (!attr.empty()) {
        m_durationMs = porting::xsdDurationTouint64_t(attr.valueAsString(), MILLISECONDS_IN_SECOND);
    }

    // read again if periodid is coming as empty in constructor
    if(m_id.empty()) {
        attr = nodePeriod.findAttribute(constants::attrNameId);
        if(!attr.empty()) {
            m_id = attr.valueAsString();
        }
    }

    //Check if segment template/segment base/segment list child is available under period
    if(!(nodePeriod.findChild(constants::nodeNameSegmentTemplate, constants::xmlns, porting::XmlNsCaseInsensitive).empty())
      ||!(nodePeriod.findChild(constants::nodeNameSegmentList, constants::xmlns, porting::XmlNsCaseInsensitive).empty())
      ||!(nodePeriod.findChild(constants::nodeNameSegmentBase, constants::xmlns, porting::XmlNsCaseInsensitive).empty())) {
        m_hasSegmentInfo = true;
    }


    // Build any segment info defined at this level
    porting::shared_ptr<DashSegmentInfo> nullSegmentInfo;
    m_dashSegmentInfo = DashSegmentInfo::factory(this, nodePeriod, nullSegmentInfo, m_hasSegmentInfo);

    bool anyInvalidAdaptationSets = false;
    // Walk through all the AdaptationSet elements
    for (porting::XMLNode nodeAdaptationSet = nodePeriod.findChild(constants::nodeNameAdaptationSet, constants::xmlns, porting::XmlNsCaseInsensitive);
        !nodeAdaptationSet.empty();
        nodeAdaptationSet = nodeAdaptationSet.nextSibling(constants::nodeNameAdaptationSet, constants::xmlns, porting::XmlNsCaseInsensitive)) {

        // Add a representation of this period
        porting::shared_ptr<DashAdaptationSet> adaptationSet(new DashAdaptationSet(this, nodeAdaptationSet));
        if (adaptationSet->isValid()) {
            m_adaptationSets.push_back(adaptationSet);
        }
        else {
            LOG_ERROR("DASH - Invalid AdaptationSet");
            anyInvalidAdaptationSets = true;
        }
    }


    // If there are some bad adaptation sets, the whole period set is suspect, make sure we are not valid
    if (anyInvalidAdaptationSets) {
        m_adaptationSets.clear();
    }

    // Remove segments included because a small portion™ in period for some streams but not others.
    limitSegmentCountForSynchrony();

    //find all EventStream elements
    for (porting::XMLNode nodeEventStream =
        nodePeriod.findChild(constants:: nodeNameEventStream, constants::xmlns, porting::XmlNsCaseInsensitive); ! nodeEventStream.empty();
        nodeEventStream = nodeEventStream.nextSibling(constants:: nodeNameEventStream, constants::xmlns, porting::XmlNsCaseInsensitive)){
        //Add a eventstream of this period
        porting::shared_ptr< DashEventStream > eventStream(new DashEventStream(this, nodeEventStream));
        if(eventStream->isValid()){
            m_eventStream.push_back(eventStream);
        } else{
            LOG_ERROR("DASH - Invalid EventStream");
        }
    }
}

void DashPeriod::LimitingAttributes::reduceSegmentCount()
{
    if (segmentInfo) {
        segmentInfo->overrideSegmentCount(count-1);
    } else {
        count --; // This is done only to support test. On target env, its a 'nop'.
    }
}

// Collect the meta info used for culling.
void DashPeriod::LimitingAttributes::getLimitingAttributes(DashPeriod& period, porting::vector<LimitingAttributes> &reps, porting::uint64_t &periodEnd, porting::int64_t &spread, porting::int64_t &slack)
{
    porting::uint64_t timelineBase = period.m_dashMPD.getAvailabilityStartTime() + period.getPeriodStartTime();
    periodEnd = timelineBase + period.getDuration(PrescribedDuration);
    porting::vector<DashRoutingInfo> repList = period.getAdaptationSetList(true /* reps */, false /* not iframe only */);
    porting::uint64_t endMin = porting::numeric_limits<uint64_t>::max(), endMax = porting::numeric_limits<uint64_t>::min();
    DurationMs targetDuration = 0;

    for (porting::vector<DashRoutingInfo>::iterator rep=repList.begin(); rep != repList.end(); ++rep) {
        if (rep->getAdapId().m_dashTrickModeType == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)
            continue; // Ignore iframe only segments.

        SegmentRequestInfo reqInfo;
        porting::shared_ptr<DashSegmentInfo> pSegmentInfo = period.getSegmentInfo(*rep, reqInfo);
        if (pSegmentInfo) {
            porting::uint64_t timeScale = pSegmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE);
            porting::uint64_t segmentCount = pSegmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED);
            porting::uint64_t endOfLastSegment = timelineBase, startOfLastSegment = timelineBase;
            porting::uint64_t durationOfLastSegment = 0;
            if (segmentCount > 0) {
                durationOfLastSegment = pSegmentInfo->getDurationOfSegmentIndex(static_cast<unsigned int>(segmentCount - 1));
                startOfLastSegment = DashCommon ::convertTimescaleToMs(
                    pSegmentInfo->getPresentationTimeOfSegmentIndex(
                        static_cast<unsigned int>(segmentCount - 1),
                        static_cast<porting::int64_t>(DashCommon::convertMsToTimescale(timelineBase, timeScale)), false),
                    timeScale);
                endOfLastSegment = startOfLastSegment + durationOfLastSegment;
            }
            endMin = porting::min(endMin, endOfLastSegment);
            endMax = porting::max(endMax, endOfLastSegment);
            if ((targetDuration <= 0) || (rep->getAdapId().m_contentType == "video")) {
                // last "video" or first adaptation set.
                targetDuration = static_cast<DurationMs>(durationOfLastSegment);
            }

            LimitingAttributes repMeta = { segmentCount, startOfLastSegment, durationOfLastSegment, pSegmentInfo, rep->toString() };
            reps.push_back(repMeta);
        }
    }
    spread = llabs(static_cast<porting::int64_t>(endMax) - static_cast<porting::int64_t>(endMin));
    slack = DurationHelpers::nanosToMillis(SyncStoreSlot::slotDurationSlack(NANOSECONDS_IN_MILLISECOND * targetDuration));
}

// This is an imperfect piece of code which tries to reduce likelyhood of sending one too many segments when
// clipping segments to period boundaries due to encoding quirks. The whole thing be removed once the mw can present
// partial segments correctly (or changed to incorporate any more black-magic as situation demands - which is
// (partially) why two loops).
//
//                pend     (segmentEnd  (pend
//                  :       - pend)      - segmentStart)
//                  :       A              B
// R1 ----:----:====|       :           :====|
// R2 ----:---:---:=|===:   :===:          :=|
// R3 ----:----:====|*      :           :====|
//                  :      ->   <-        -> <--
//                          (A > 0)       (B < slack)
void DashPeriod::LimitingAttributes::limitSegmentCount(porting::vector<LimitingAttributes> &reps, const porting::uint64_t periodEnd, porting::int64_t spread, porting::int64_t slack)
{
    for (porting::vector<LimitingAttributes>::iterator rep = reps.begin(); rep != reps.end(); ++rep) {
        porting::int64_t periodEndToSegmentEnd = static_cast<porting::int64_t>(rep->start+rep->duration) - static_cast<porting::int64_t>(periodEnd);
        porting::int64_t segmentStartToPeriodEnd = llabs(static_cast<porting::int64_t>(periodEnd) - static_cast<porting::int64_t>(rep->start));
        // Have some segment to ignore && no zero sized segments
        if ((rep->count > 0) && (rep->duration > 0)
            // Segment sticks out of period end
            // i.e. no clean cut segments or those ending before period end for some reason.
            && (periodEndToSegmentEnd > 0)
            // Segment does not start deep enough in side the period (B < slack in function comments).
            && (segmentStartToPeriodEnd < slack)) {
            if (spread > slack) {
                LOG_LOW("Overriding segment count (" + porting::lexical_cast<porting::string>(rep->count) +
                        ") to one less, spread=" + porting::lexical_cast<porting::string>(spread) +
                        ", slack=" + porting::lexical_cast<porting::string>(slack) + ", for " + rep->desc);
                rep->reduceSegmentCount();
            } else {
                LOG_LOW("Not Overriding segment count (" + porting::lexical_cast<porting::string>(rep->count) +
                        "), spread=" + porting::lexical_cast<porting::string>(spread) +
                        ", slack=" + porting::lexical_cast<porting::string>(slack) + ", for " + rep->desc);
            }
        }
    }
}

void DashPeriod::limitSegmentCountForSynchrony() {
    // Generally VOD segments are packed slightly more 'cleanly', don't bother with this.
    if (m_dashMPD.getAssetType() != ABR_ASSET_TYPE_LIVE) {
        return;
    }
    porting::vector<LimitingAttributes> reps;
    porting::int64_t spread = 0; // Skips culling
    porting::int64_t syncSlack = DurationHelpers::nanosToMillis(SyncStoreSlot::slotDurationSlack(0)); // Defaults to 200ms.
    porting::uint64_t periodEnd = porting::numeric_limits<uint64_t>::max(); // Include 'everything' - no culling.
    LimitingAttributes::getLimitingAttributes(*this, reps, periodEnd, spread, syncSlack);
    LimitingAttributes::limitSegmentCount(reps, periodEnd, spread, syncSlack);
}

void DashPeriod::align(porting::shared_ptr<DashPeriod> tbdPeriod) {
    // align adaptation sets

    if (m_adaptationSets.size() == tbdPeriod->m_adaptationSets.size()) {
        typedef porting::vector<porting::shared_ptr<DashAdaptationSet> >::iterator ASetIter;
        for (ASetIter iter = m_adaptationSets.begin(); iter != m_adaptationSets.end(); ++iter) {
            for (ASetIter tbdIter = tbdPeriod->m_adaptationSets.begin(); tbdIter != tbdPeriod->m_adaptationSets.end(); ++tbdIter) {
                if ((*iter)->getId() == (*tbdIter)->getId()) {
                    (*iter)->align(*tbdIter);
                }
            }
        }
    } else {
        LOG_ERROR("Same period has different adaptation sets!");
    }

}

porting::shared_ptr<DashSegmentInfo> DashPeriod::getSegmentInfo() const {
    return m_dashSegmentInfo;
}

void DashPeriod::setCalculatedDuration(const porting::uint64_t durationMs) {
    // Save only one from largest adaptationset+rep combo.
    if (durationMs > m_calculatedDurationMs) {
        m_calculatedDurationMs = durationMs;
    }
}

porting::uint64_t DashPeriod::getDuration(PeriodDurationType durationType) const {
    DashRoutingInfo defRoutingInfo;
    return getDuration(durationType, defRoutingInfo);
}

porting::uint64_t DashPeriod::getDuration(PeriodDurationType durationType, const DashRoutingInfo &routingInfo) const {
    // Initialise the return value
    porting::uint64_t durationMs = 0;
    // Use my Period@duration attribute if available
    if (m_durationMs) {
        durationMs = m_durationMs;
    } else if(m_dashMPD.getAssetType() == ABR_ASSET_TYPE_LIVE) {
        // Default for live
        if (m_calculatedDurationMs) {
            durationMs = m_calculatedDurationMs;
        }

        // In case specific stream should to used the make the duration value
        // The fall back to 'type == CalculatedDuration' is intentional (i.e. when the segment info is bad or if the
        // segment info specific calculated duration is <= 0).
        if (durationType == CalculatedDurationForStream) {
            SegmentRequestInfo requestInfo;
            porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfo(routingInfo, requestInfo);
            if (segmentInfo.get()) {
                uint64_t calcDurationPerStreamMs = segmentInfo->getCalculatedPeriodDurationMs();
                if (calcDurationPerStreamMs > 0) {
                    durationMs = calcDurationPerStreamMs;
                }
            }
        }

        // If asked for, provide prescribed duration.
        if (durationType == PrescribedDuration) {
            if (m_durationNs) {
                durationMs = static_cast<uint64_t>(DurationHelpers::nanosToMillis((DurationNanos)m_durationNs));
            } else {
                LOG_WARNING("DashPeriod::getDuration(): prescribed period duration unavailable, using 'calculated'.");
            }
        }

        // If nothing found so far:
        if (!durationMs) {
            if (m_dashMPD.getMediaPresentationDuration()) {
                // Otherwise see if we have a valid duration in the MediaPresentation
                // attribute
                durationMs = m_dashMPD.getMediaPresentationDuration();
            } else if (m_dashMPD.getLiveElapsedAvailabilityMs()) {
                // OTHERwise let's see if there's a liveElapsedPlayback time (derived
                // from the availabilityStartTime attribute).
                durationMs = m_dashMPD.getLiveElapsedAvailabilityMs();

            } else {
                LOG_ERROR("DASH - Unable to find or calculate the period duration.");
            }
        }
    } else {
        if (m_durationNs) {
            durationMs = static_cast<uint64_t>(DurationHelpers::nanosToMillis((DurationNanos)m_durationNs));
        } else if (m_dashMPD.getMediaPresentationDuration()) {
             // Otherwise see if we have a valid duration in the MediaPresentation
             // attribute
             durationMs = m_dashMPD.getMediaPresentationDuration();
        } else if (m_calculatedDurationMs) {
            // Otherwise use the calculated duration if available
            durationMs = m_calculatedDurationMs;
        } else {
            LOG_ERROR("DASH - Unable to find or calculate the period duration.");
        }
    }

    return durationMs;
}

unsigned int DashPeriod::getAdaptationSetIndex(const DashAdaptationSetID &adaptationSetID) const {
    // Initialise the return value
    porting::pair<porting::shared_ptr<DashAdaptationSet>,int> closest = closestAdaptationSet(adaptationSetID, m_adaptationSets);
    if (closest.second < 0)
    {
        porting::string asid = "P(" + m_id + ")"
            + "/" + adaptationSetID.m_contentType
            + "/" + adaptationSetID.m_lang
            + "/" + adaptationSetID.m_id;
        LOG_ERROR("getAdaptationSetIndex(): picking 0'th adaptation set when looking match for '" + asid + "', possibly wrongly.");
        return 0; // Crysis.
    }
    return static_cast<unsigned int>(closest.second);
}

unsigned int DashPeriod::getSegmentCount(const DashRoutingInfo &routingInfo) const {

    // Initialise the return value
    unsigned int segmentCount = 0;

    // Get the segment count from an appropriate SegmentInfo object
    SegmentRequestInfo segmentRequestInfo;
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfo(routingInfo, segmentRequestInfo);
    if (segmentInfo.get() != 0) {
        segmentCount = static_cast<unsigned int>(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT));
    }

    return segmentCount;
}

unsigned int DashPeriod::getSegmentCountUnaligned(const DashRoutingInfo &routingInfo) const {

    // Initialise the return value
    unsigned int segmentCount = 0;

    // Get the segment count from an appropriate SegmentInfo object
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.bandwidth = routingInfo.getRepId().m_bandwidth;
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfo(routingInfo, segmentRequestInfo);
    if (segmentInfo.get() != 0) {
        segmentCount = static_cast<unsigned int>(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED));
    }

    return segmentCount;
}

void DashPeriod::getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    // Fill the sub channel details from the appropriate AdaptationSet
    if (!m_adaptationSets.empty()) {
        m_adaptationSets[getAdaptationSetIndex(adaptationSetID)]->getFullSubChannelDetails(subChanCollection);
    }
}

porting::shared_ptr<DashSegmentInfo> DashPeriod::getSegmentInfo(const DashRoutingInfo& routingInfo, SegmentRequestInfo &segmentRequestInfo) const {

    //Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);

    // Get the SegmentInfo from the appropriate AdaptationSet
    if (!m_adaptationSets.empty()) {
        segmentInfo = m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getSegmentInfo(routingInfo.getRepId(), segmentRequestInfo);
    }

    return segmentInfo;
}

unsigned long DashPeriod::getSegmentIndexForSeekPosition(const DashRoutingInfo& routingInfo, const porting::uint64_t seekPosMs) const {

    //Initialise the return value
    unsigned long segmentIndex = 0;

    // Sanity check
    if (!m_adaptationSets.empty()) {
        // Find the relevent SegmentInfo object
        SegmentRequestInfo segmentRequestInfo;
        porting::shared_ptr<DashSegmentInfo> segmentInfo = m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getSegmentInfo(routingInfo.getRepId(), segmentRequestInfo);
        if (segmentInfo.get() != 0) {

            //Get it to work out which segment corresponds to this seek position
            segmentIndex = segmentInfo->getSegmentIndexForSeekPosition(seekPosMs);
        }
    }

    return segmentIndex;
}

porting::uint64_t DashPeriod::getDurationUntilSegmentIndex(const DashRoutingInfo& routingInfo, const unsigned int segmentIndex) const {

    //Initialise the return value
    porting::uint64_t duration = 0;

    // Sanity check
    if (!m_adaptationSets.empty()) {
        // Find the relevent SegmentInfo object
        SegmentRequestInfo segmentRequestInfo;
        porting::shared_ptr<DashSegmentInfo> segmentInfo = m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getSegmentInfo(routingInfo.getRepId(), segmentRequestInfo);
        if (segmentInfo.get() != 0) {

            //Get it to work out the duration to the specified segment
            duration = segmentInfo->getDurationUntilSegmentIndex(segmentIndex);
        }
    }

    return duration;
}

porting::string DashPeriod::getFullBaseURL() const {
    return m_dashMPD.getFullBaseURL() + m_baseURL;
}

porting::uint64_t DashPeriod::getPeriodStartTime() const {
    return static_cast<uint64_t>(DurationHelpers::nanosToMillis((DurationNanos)m_startTimeNs));
}

UtcTimeInstant DashPeriod::getAvailabilityStartTime () const {
    return m_dashMPD.getAvailabilityStartTime();
}

UtcTimeInstant DashPeriod::getNow() const {
    return m_dashMPD.getNow();
}

ABR_ASSET_TYPE DashPeriod::getAssetType() const {
    return m_dashMPD.getAssetType();
}

void DashPeriod::getAllStreamData(SegmentRequestInfo &segmentRequestInfo,
                       porting::vector<ExtMediaStreamData> &extMediaStreamData,
                       bool skipIframeStream)
{
    bool hasHadDefault[ABR_STREAM_TYPE_MAX];
    for(int i=0; i<ABR_STREAM_TYPE_MAX; ++i) {
        hasHadDefault[i] = false;
    }

    AdaptationSetIter dasIter = m_adaptationSets.begin();
    for (; dasIter!=m_adaptationSets.end(); ++dasIter) {
        //exclude iframe Stream if caller of getAllStreamData sets skipIframeStream == true
        if ((*dasIter)->getTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS && skipIframeStream) {
           continue;
        }
        ExtMediaStreamData newEMS((*dasIter)->convertToExtStreamData(segmentRequestInfo));
        int streamType = newEMS.getStreamType();
        if (streamType < ABR_STREAM_TYPE_MAX) {
            const porting::string _id = (*dasIter)->getId();
            DashAdaptationSetKey _key((*dasIter)->getMatchingId());
            int _id_num = m_streamIdMapper.keyToStreamId(_key, m_id);
            LOG_LOW("Making stream data, string id = '"+ _id+"' numeric id = " + porting::lexical_cast<porting::string>(_id_num));
            // start with what we are told by the mpd
            newEMS.setId(_id_num);
            //newEMS.setId((*dasIter)->getInternalId(RepresentationID()));
            int flags = newEMS.getMediaSelectionFlags();
            /* Each  audio, video, and subs will get a default entry */
            if (!hasHadDefault[streamType]) {
                flags |= ABR_MEDIA_SELECTION_DEFAULT;
                hasHadDefault[streamType] = true;
            }
            // all will have autoselect set
            flags |= ABR_MEDIA_SELECTION_AUTOSELECT;
            newEMS.setMediaSelectionFlags(flags);
            //Now there can always be a case that from previous period also contained same adaptation
            //set, so first check in vector if this label is already present.
            if (std::find(extMediaStreamData.begin(), extMediaStreamData.end(), newEMS) == extMediaStreamData.end()) {
                extMediaStreamData.push_back(newEMS);
            } else {
                LOG_MESSAGE("Adaptation set with label " + newEMS.getLabel() + " is already seen and hence not adding");
            }
        }
    }
    m_streamIdMapper.showKeyToId("getAllStreamData()");
    m_streamIdMapper.showIdToKey("getAllStreamData()");
}

bool DashPeriod::checkStreamData() const
{
    int contentSets = 0;
    int capabilities = 0;

    enum {
        AUDIO_STREAM = 1,
        VIDEO_STREAM = 2,
        FULL_STREAM_DATA = (AUDIO_STREAM + VIDEO_STREAM),
    };

    AdaptationSetIter dasIter = m_adaptationSets.begin();
    for (; dasIter!=m_adaptationSets.end(); ++dasIter) {

        /* Count entries that have valid contentType entries */
        ++contentSets;

        ABR_STREAM_TYPE streamType = (*dasIter)->getStreamType();

        if (streamType == ABR_STREAM_AUDIO) {
            capabilities |= AUDIO_STREAM;
        } else if (streamType == ABR_STREAM_VIDEO) {
            capabilities |= VIDEO_STREAM;
        } else {
            // feed MISRA :(
        }
    }
    // We can support video only, multiplexed, and demultiplexed, but not just audio
    return ((contentSets >= 1) && (capabilities & VIDEO_STREAM));
}


bool DashPeriod::isValid() const {
    return !m_adaptationSets.empty();
}

DashAdaptationSetID DashPeriod::matchContentType(const porting::string& contentType, const uint32_t& mediaFlags) {
    DashAdaptationSetID matchedAdaptation;
    for (size_t i = 0; i < m_adaptationSets.size(); i++) {
        if(contentType == m_adaptationSets[i]->getContentType() &&
                (mediaFlags == 0 || mediaFlags & m_adaptationSets[i]->getMatchingId().m_flags) ) {
            matchedAdaptation = m_adaptationSets[i]->getMatchingId();
            break;
        }
    }

    return matchedAdaptation;
}

DashAdaptationSetID DashPeriod::getIframeAdaptation(const ABR_DASH_TRICKMODE_TYPE trickmodetype) {
    DashAdaptationSetID matchedAdaptation;
    for (size_t i = 0; i < m_adaptationSets.size(); i++) {
        if (trickmodetype == m_adaptationSets[i]->getTrickModeType()) {
            matchedAdaptation = m_adaptationSets[i]->getMatchingId();
            break;
        }
    }

    return matchedAdaptation;
}

porting::vector<porting::vector<unsigned char> > DashPeriod::getContentProtectionKeyIds(const DashRoutingInfo& routingInfo) const {

    // Sanity check
    if (!m_adaptationSets.empty()) {
        if(DashRoutingInfo() == routingInfo) {
            porting::vector<porting::vector<unsigned char> > totalKeyIds;
            for(size_t i = 0; i < m_adaptationSets.size(); ++i) {
                porting::vector<porting::vector<unsigned char> > keyIds = m_adaptationSets[i]->getContentProtectionKeyIds();
                totalKeyIds.insert(totalKeyIds.end(), keyIds.begin(), keyIds.end());
            }
            return totalKeyIds;
        } else {
            return m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getContentProtectionKeyIds();
        }
    }
    return constants::emptyDefaultKeyIds;
}

porting::vector<porting::vector<char> > DashPeriod::getContentProtectionPsshBoxes(const DashRoutingInfo& routingInfo) const {

    // Sanity check
    if (!m_adaptationSets.empty()) {
        if(DashRoutingInfo() == routingInfo) {
            porting::vector<porting::vector<char> > totalPsshBoxes;
            for(size_t i = 0; i < m_adaptationSets.size(); ++i) {
                porting::vector<porting::vector<char> > psshBoxes = m_adaptationSets[i]->getContentProtectionPsshBoxes();
                totalPsshBoxes.insert(totalPsshBoxes.end(), psshBoxes.begin(), psshBoxes.end());
            }
            return totalPsshBoxes;
        } else {
            return m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getContentProtectionPsshBoxes();
        }
    }
    return constants::emptyPsshBoxes;

}

porting::vector<porting::string> DashPeriod::getContentProtectionDrmSystemIds(const DashRoutingInfo& routingInfo) const {
    if (!m_adaptationSets.empty()) {
        if(DashRoutingInfo() == routingInfo) {
            porting::vector<porting::string> totalDrmSystemIds;
            for(size_t i = 0; i < m_adaptationSets.size(); ++i) {
                porting::vector<porting::string> adapDrmSystemIds = m_adaptationSets[i]->getDrmSystemIds();
                totalDrmSystemIds.insert(totalDrmSystemIds.end(), adapDrmSystemIds.begin(), adapDrmSystemIds.end());
            }
            return totalDrmSystemIds;
        } else {
            return m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getDrmSystemIds();
        }
    }
    return constants::emptyDrmSystemIds;
}

bool DashPeriod::getContentFormat(const DashRoutingInfo& routingInfo, ContentFormat &contentFormat) const {
    if (!m_adaptationSets.empty()) {
        return m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->getContentFormat(contentFormat);
    }
    return false;
}

void DashPeriod::getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &infoData, DurationMs durationFromStart) const{
    if (!m_eventStream.empty()){
        for(EventStreamIter iter = m_eventStream.begin();
            iter!= m_eventStream.end();++iter){
            (*iter)->getEventStreamList(infoData,durationFromStart);
        }
    }
}

PeriodID DashPeriod::getMatchingId() const {
    PeriodID periodId;
    periodId.m_id = getId();
    return periodId;
}

porting::vector< DashRoutingInfo > DashPeriod::getAdaptationSetList(bool includeRepresentationDetails, bool iframeOnly) const {
    porting::vector< DashRoutingInfo > results;
    for (size_t i = 0; i < m_adaptationSets.size(); ++i) {
        if(iframeOnly && (m_adaptationSets[i]->getTrickModeType() != ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
            continue;
        }
        if(includeRepresentationDetails) {
            porting::vector< DashRoutingInfo > representations = m_adaptationSets[i]->getRepresentationList(iframeOnly);
            results.insert(results.end(), representations.begin(), representations.end());
        } else {
            results.push_back(DashRoutingInfo(getMatchingId(), m_adaptationSets[i]->getMatchingId(), RepresentationID(), iframeOnly));
        }
    }
    return results;
}

void DashPeriod::assignInternalId(const DashRoutingInfo& routingInfo, int id) {
    if (!m_adaptationSets.empty()) {
        m_adaptationSets[getAdaptationSetIndex(routingInfo.getAdapId())]->assignInternalId(routingInfo.getRepId(), id);
    }
}

GhostPeriod::GhostPeriod()
{
}

void GhostPeriod::copyDetailsFromPeriod(const DashPeriod& period) {
    // If its the first time a GhostPeriod is created use the dying period's
    // geometry as-is else use the reconciliation to find matching adaptation sets.
    bool ghostExists = m_adaptationSets.size() > 0;

    // for all adaptation sets...
    // for all representations... (see copyDetailsFromAdaptationSet)
    for(DashPeriod::AdaptationSetIter iter = period.m_adaptationSets.begin(); iter != period.m_adaptationSets.end(); ++iter) {
        DashAdaptationSetID id = (*iter)->getMatchingId();
        porting::pair<porting::shared_ptr<GhostAdaptationSet>,int> closest = closestAdaptationSet(id, m_adaptationSets);
        // if representation exists in ghost period, add duration and segment count
        // else create new representation and adaptation set
        if (closest.first && ghostExists) {
            LOG_LOW("Adding details to existing AdaptationSet in ghost period");
            closest.first->copyDetailsFromAdaptationSet(**iter);
        } else {
            LOG_LOW("Creating AdaptationSet details for ghost period");
            porting::shared_ptr<GhostAdaptationSet> ghost(new GhostAdaptationSet(**iter));
            m_adaptationSets.push_back(ghost);
        }
    }
    m_durationMs += period.getDuration();
    LOG_LOW("GhostPeriod: duration = " + porting::lexical_cast<porting::string>(m_durationMs));
}

unsigned int GhostPeriod::getSegmentCount(const DashRoutingInfo& routingInfo) const {
    unsigned int segmentCount = 0;
    porting::shared_ptr<GhostSegmentInfo> segmentInfo;
    porting::pair<porting::shared_ptr<GhostAdaptationSet>,int> gas = closestAdaptationSet(routingInfo.getAdapId(), m_adaptationSets);
    if (gas.first) {
        segmentInfo = gas.first->getSegmentInfo(routingInfo.getRepId());
    }
    if (segmentInfo) {
        segmentCount = segmentInfo->getSegmentCount();
    }
    return segmentCount;
}

template<typename T> porting::pair<porting::shared_ptr<T>,int> closestAdaptationSet(const DashAdaptationSetID& asID, const porting::vector<porting::shared_ptr<T> >& items)
{
    unsigned int proximity = 0; // Real thing will have > 0 proximity.
    int index = -1, selected_index = -1; // For use by getAdaptationSetIndex().
    porting::shared_ptr<T> closest;
    for(typename porting::vector<porting::shared_ptr<T> >::const_iterator iter = items.begin(); iter != items.end(); ++iter) {
        index ++;
        unsigned int i_proximity = (*iter)->proximity(asID);
        if (i_proximity > proximity) {
            closest = *iter;
            proximity = i_proximity;
            selected_index = index;
        }
    }
    return porting::make_pair(closest, selected_index);
}

void DashPeriod::setStreamIdMap(DashStreamIdMap& streamIdMap) {
    // Deep Copy
    m_streamIdMapper = streamIdMap;
}

void DashPeriod::updateStreamIdMap(DashStreamIdMap& streamIdMap) {
    DashStreamIdMap refMap;
    m_streamIdMapper = streamIdMap;

    // 1st pass: Make reference map (as if its the only period) - this is just
    // to take stock of all the adaptation set and arranged according
    // to the primary key attribs.
    for (AdaptationSetIter asIter = m_adaptationSets.begin(); asIter!=m_adaptationSets.end(); ++asIter) {
        if ((*asIter)->getTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS) {
           continue;
        }
        DashAdaptationSetKey _key((*asIter)->getMatchingId());
        refMap.addAdaptationSet(_key, m_id);
    }

    // 2nd pass: Update map passed down from parser (based on past neighbour)
    // with adaptation sets and using reference to avoid wrong map due to convergence.
    for (AdaptationSetIter asIter = m_adaptationSets.begin(); asIter!=m_adaptationSets.end(); ++asIter) {
        if ((*asIter)->getTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS) {
           continue;
        }
        DashAdaptationSetKey _key((*asIter)->getMatchingId());
        m_streamIdMapper.addAdaptationSet(_key, m_id, &refMap);
    }

    // Update the stream_id -> key (adaptation sets).
    m_streamIdMapper.makeStreamIdToKeyMap(getId());
}


} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT

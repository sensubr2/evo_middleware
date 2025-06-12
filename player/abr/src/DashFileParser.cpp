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

#include "AbrCommon.h"
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT


#include "DashFileParser.h"
#include "SegmentCount.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashMPD.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "DashCommon.h"
#include "PortableObjectsXML.h"
#include "PortableObjects.h"
#include "FileParserVistor.h"
#include "LabelStreams.h"
#include "Casts.h"
#include "UriCombine.h"

namespace abr {

namespace dash {



void DashFileParser::accept(IFileParserVisitor& visitor){
    visitor.visit(*this);
}

DashFileParser::DashFileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const DurationMs livePointGuardMs,
        const short ptsBurstAdaptationMs,
        const ABR_SESSION_TYPE) :
    FileParserBase(livePointGuardMs),
    m_manifestUri(Uri(fileLocation)/fileName),
    m_baseUri(fileLocation),
    m_ptsBurstAdaptationMs(ptsBurstAdaptationMs),
    m_dashMPD(new DashMPD(m_baseUri, livePointGuardMs)) {
}

DashFileParser::~DashFileParser() {
    // ensure m_dashMPD destructor is called with a complete DashMPD class
}

porting::vector<porting::vector<unsigned char> > DashFileParser::getContentProtectionKeyIds(const porting::string &streamLabel) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->getContentProtectionKeyIds(routingInfo);
}

porting::vector<porting::vector<unsigned char> > DashFileParser::getContentProtectionKeyIds() const {
    DashRoutingInfo routingInfo;
    return m_dashMPD->getContentProtectionKeyIds(routingInfo);
}

porting::vector<porting::vector<char> > DashFileParser::getContentProtectionPsshBoxes(const porting::string &streamLabel) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->getContentProtectionPsshBoxes(routingInfo);
}

porting::vector<porting::vector<char> > DashFileParser::getContentProtectionPsshBoxes() const {
    DashRoutingInfo routingInfo;
    return m_dashMPD->getContentProtectionPsshBoxes(routingInfo);
}

porting::vector<porting::string> DashFileParser::getContentProtectionDrmSystemIds() const {
    DashRoutingInfo routingInfo;
    return m_dashMPD->getContentProtectionDrmSystemIds(routingInfo);
}

void DashFileParser::getEventStreamList(porting::vector<ABR_DATE_RANGE_INFO> &dateRangeInfo,
                                        porting::uint64_t additionalOffset) {
    m_dashMPD->getEventStreamList(dateRangeInfo, additionalOffset);
}

bool DashFileParser::parseDocument(const porting::vector<char> &doc,
                                   const porting::string &filePath,
                                   const porting::string& responseTime,
                                   const porting::string &lastBitrate,
                                   const porting::string *currentPeriodId) {
    m_defAdaptationSetID = DashAdaptationSetID();
    logBlob(filePath, "MPD", doc);

    bool valid = m_dashMPD->parse(doc, responseTime);
    if(valid && !isProfileSupported()) {
        LOG_ERROR("DASH MPD profiles are not supported");
        valid = false;
    }
    if(valid) {
        updateDefaultVideoAdaptation(currentPeriodId);
    }
    return valid;
}

bool DashFileParser::parseDocument(const porting::vector<char> &doc,
                                   const porting::string &filePath,
                                   const porting::string& responseTime,
                                   const porting::string &lastBitrate) {
    return parseDocument(doc, filePath, responseTime, lastBitrate, NULL);
}

void DashFileParser::updateDefaultVideoAdaptation(const porting::string* nextPeriodId) {
    /**
     * The default AdaptationSetID is empty, and uses the first AdaptationSet in the MPD for video.
     * getAssetDetail() assumes it gets a video AdaptationSet with the default AdaptationSetID
     * If we have success with a video content type then make that the default, as it is less likely
     * to crash later if the first AdaptationSet is audio and the second is video.
     * @TODO_TechDebt: async DASH code should probably handle things differently
     */
    const porting::string videoContentType = "video";
    // Check if the video content type is included. No point to check more detail here.

    DashAdaptationSetID defaultAdaptation;
    size_t numMatchingPeriods = 0;

    // Check first for video adaptation set with role "Main" if all of the periods have an adaptation set like that.
    defaultAdaptation = m_dashMPD->matchContentType(videoContentType, numMatchingPeriods, nextPeriodId, ABR_MEDIA_SELECTION_DASH_MAIN);
    if ((defaultAdaptation.m_contentType == videoContentType) && (m_dashMPD->getNumberOfPeriods() == numMatchingPeriods)) {
        LOG_MESSAGE("Defaulting to \"video\" content type with role \"main\" in DASH MPD - found in all periods.");
        m_defAdaptationSetID = defaultAdaptation;
    } else if( (defaultAdaptation = m_dashMPD->matchContentType(videoContentType, numMatchingPeriods, nextPeriodId)).m_contentType == videoContentType) {
        // If there is no "Main" video consistently in all the periods, then go for the first video in the manifest
        LOG_MESSAGE("Defaulting to first \"video\" content type in DASH MPD");
        m_defAdaptationSetID = defaultAdaptation;
    }
}

ABR_ASSET_TYPE DashFileParser::getAssetType() const {
    return m_dashMPD->getAssetType();
}

bool DashFileParser::isPlaylistValid(const porting::string& labelledBitrate) const {
    return m_dashMPD->isValid();
}

void DashFileParser::getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string &streamLabel, const bool requestPreviousPlaylist) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    m_dashMPD->getSegmentRange(routingInfo, startChunk, endChunk);
}

DashSegmentRange DashFileParser::getSegmentRange(const porting::string &streamLabel, const bool requestPreviousPlaylist) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    DashSegmentRange range;
    m_dashMPD->getSegmentRange(routingInfo, range.start, range.end);
    return range;
}

void DashFileParser::mapSegmentIdtoNearestInterval(const porting::string &streamLabel, unsigned long& segmentId, DurationMs targetTime, DurationMs& timeFromStartOfBuffer){
    DurationMs segmentTime = 0;
    DurationMs segmentTimeNext = 0;
    // For the requested time get the corresponding Iframe segment.
    // Determine time from the start of buffer for the calculated
    // SegmentID as well as the subsequent Segment Id. Check which
    // is nearer Segment Id with respect to time. Send that SegmenId
    // as the response.
    this->getSegmentByTime(streamLabel, targetTime, segmentId, true);
    this->getTimeUntilSegment(streamLabel, segmentId, segmentTime, true);
    this->getTimeUntilSegment(streamLabel, (segmentId + 1), segmentTimeNext, true);
    timeFromStartOfBuffer = segmentTime;
    if((segmentTimeNext != 0) && ((segmentTimeNext - targetTime) < (targetTime - segmentTime))) {
        segmentId = segmentId + 1;
        timeFromStartOfBuffer = segmentTimeNext;
    }
    //TODO: If targetTime falls within a period where ther are no iframe segments,
    // ensure that segments from next period are not mapped to such targetTimes.
    // This  can happen at period boundaries where one period is without iframe
    // adaptation set and next period is with iframe adaptation set.
}

void DashFileParser::getIframeSegmentRange(const porting::string &streamLabel,
                                            DurationMs timeInterval,
                                            DurationMs assetDuration,
                                            porting::vector<ABR_SEGMENT_INIT_INFO>& rangeInfo,
                                            porting::vector<porting::string>& uriList,
                                            porting::vector<ABR_IFRAME_SEGMENT_INFO>& iframeSegmentList) {
    if (!timeInterval) {
        LOG_ERROR("IFrame being requested for a time interval of: 0. This will lead to division by zero.");
        return;
    }

    // Get the IFrame segment range from the MPD.
    m_dashMPD->getIframeSegmentRange(rangeInfo);
    uriList.reserve(rangeInfo.size());

    iframeSegmentList.clear();
    iframeSegmentList.reserve( (static_cast<size_t>(assetDuration / timeInterval)) + rangeInfo.size());

    unsigned long startIndexAtPeriodStart = 0;
    DurationMs interval = 0;
    DurationMs periodStart = 0;

    for(size_t i  = 0; i < rangeInfo.size(); ++i) {
        unsigned int mappedSegmentsCount = 0;
        DurationMs periodEnd = periodStart + (DurationMs)rangeInfo[i]._duration;

        if (rangeInfo[i]._count) {
            // Fetch the Init uri for the period with the start Iframe Segment number of the period.
            ByteRangeUri uri = this->generateInitURI(m_baseUri.removeFilename(), porting::string(), rangeInfo[i]._startIndex, true);
            if (!(uri.getAbsoluteUri().empty())) {
                uriList.push_back(uri.getAbsoluteUri().toString());
                rangeInfo[i]._initUri._uriLength = uriList.back().size();
                rangeInfo[i]._initUri._uri = uriList.back().c_str();

                // Build the mapping between Iframe segment number and the requested thumbnail interval
                // by traversing from the period start till end with a stride of 'timeInterval'.
                // _count and _startIndex are metadata about the mapped segments. Calculate these after segment mapping.
                for(interval = periodStart; interval < periodEnd; interval += timeInterval) {
                    DurationMs timeFromStartOfBuffer = 0;
                    unsigned long segmentId = 0;

                    this->mapSegmentIdtoNearestInterval(streamLabel, segmentId, interval, timeFromStartOfBuffer);
                    porting::string periodIdForSegment = this->getPeriodIdForTheSegment(streamLabel, segmentId, true);
                    if (!periodIdForSegment.empty()) {
                        mappedSegmentsCount++;
                        ABR_IFRAME_SEGMENT_INFO iframeSegmentInfo = {static_cast<unsigned long>(interval), segmentId, static_cast<unsigned long>(timeFromStartOfBuffer)};
                        iframeSegmentList.push_back(iframeSegmentInfo);
                    }
                }
            }
        }

        rangeInfo[i]._count = mappedSegmentsCount;
        rangeInfo[i]._startIndex = startIndexAtPeriodStart;
        periodStart = periodEnd;
        startIndexAtPeriodStart +=mappedSegmentsCount;

        LOG_LOW(" getIframeSegmentRange: i : " +porting::lexical_cast<porting::string>(i) + ", mappedSegmentsCount : " +porting::lexical_cast<porting::string>(mappedSegmentsCount) + ", rangeInfo[i]._startIndex : " +porting::lexical_cast<porting::string>(rangeInfo[i]._startIndex) + ", rangeInfo[i]._count : " +porting::lexical_cast<porting::string>(rangeInfo[i]._count) );
    }
}

void DashFileParser::getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo, porting::vector<porting::string>& uriList, porting::vector<ABR_URI>& uriListRef, const porting::string &streamLabel, porting::vector<ABR_IFRAME_SEGMENT_INFO>& iframeList) {
    if(uriRequestInfo._requestType == ABR_URI_RANGE_REQUEST) {
        ABR_RANGE_REQUEST_INFO rangeRequest = uriRequestInfo.requestInfo._segmentRangeRequest;
        uriList.reserve(static_cast<size_t>(rangeRequest._count));
        uriListRef.reserve(static_cast<size_t>(rangeRequest._count));
        unsigned long count = 0;
        // Iterate through the entire mapping list built initially. We will start fetching the URI's of the segment in the list
        // from the time initial Segment Id match happens with SegmentStart uptil the count mentioned in the request.
        for(porting::vector<ABR_IFRAME_SEGMENT_INFO>::const_iterator it = iframeList.begin() ; it != iframeList.end(); it++) {
            if(count == rangeRequest._count) {
                break;
            } else if((it->_segmentId == rangeRequest._segmentStart) || (it->_segmentId > rangeRequest._segmentStart)) {
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
                porting::string manifestUri;
                bool valid; // Unused.
                ByteRangeUri uri = this->generateURI(m_baseUri, streamLabel, it->_segmentId, decryptionKey, manifestUri, valid, true);
                if(uri.getUri().absoluteUri.empty()) {
                    LOG_WARNING("URI is empty for Segment No: " + porting::lexical_cast<porting::string>(it->_segmentId));
                } else if(!(uri.getAbsoluteUri().empty())) {
                    uriList.push_back(uri.getAbsoluteUri().toString());
                    ABR_URI refUri = {uriList.back().c_str(), uriList.back().size(), it->_segmentId};
                    uriListRef.push_back(refUri);
                    count++;
                }
            }
        }
    } else if(uriRequestInfo._requestType == ABR_URI_INDEX_LIST_REQUEST) {
        ABR_LIST_REQUEST_INFO listRequest = uriRequestInfo.requestInfo._listRequest;
        if(listRequest._segmentList) {
            uriList.reserve(static_cast<size_t>(listRequest._segmentListCount));
            uriListRef.reserve(static_cast<size_t>(listRequest._segmentListCount));
            for(unsigned long j = 0; j < listRequest._segmentListCount; ++j) {
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
                porting::string manifestUri;
                bool valid; // Unused
                ByteRangeUri uri = this->generateURI(m_baseUri, streamLabel, listRequest._segmentList[j], decryptionKey, manifestUri, valid, true);
                if(uri.getUri().absoluteUri.empty()) {
                    LOG_WARNING("URI is empty for Segment No: " + porting::lexical_cast<porting::string>(listRequest._segmentList[j]));
                } else if(!(uri.getAbsoluteUri().empty())) {
                    uriList.push_back(uri.getAbsoluteUri().toString());
                    ABR_URI refUri = {uriList.back().c_str(), uriList.back().size(), listRequest._segmentList[j]};
                    uriListRef.push_back(refUri);
                }
            }
        }
    }
}

DurationMs DashFileParser::getSegmentLengthMs(const porting::string &streamLabel) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->getChunkLengthMs(routingInfo);
}

int DashFileParser::getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const {
    DashRoutingInfo routingInfo(getRoutingInfo(labelledBitrate));
    return static_cast<int>(m_dashMPD->getSegmentsHeldByServer(routingInfo));
}

// FileParserBase::generateURI
ByteRangeUri DashFileParser::generateURI(const porting::string &baseURL,
                                         const porting::string &streamLabel,
                                         const unsigned long chunkNumber,
                                         porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                                         porting::string &manifestUri) const {
    bool valid = false; // Unused.
    return generateURI(baseURL, streamLabel, chunkNumber, decryptionKey, manifestUri, valid, false);
}

ByteRangeUri DashFileParser::generateURI(const porting::string &baseURL,
                                         const porting::string &streamLabel,
                                         const unsigned long chunkNumber,
                                         porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                                         porting::string &manifestUri,
                                         bool &valid,
                                         bool iframeSegment) const
{
    static crypt::InitializationVector emptyIv;
    static porting::shared_ptr<crypt::DecryptionKey> unknownDecryptionKey(
        new crypt::DecryptionKey(crypt::ENCRYPTION_METHOD_UNKNOWN, Uri(""), emptyIv));
    valid = false;
    decryptionKey = unknownDecryptionKey;

    /* Setup segmentRequestInfo, adaptationSetID, and representationID structs */
    SegmentRequestInfo  segmentRequestInfo;
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(chunkNumber);

    // Generate the corresponding uri with relative path
    ByteRangeUri uri = m_dashMPD->generateURI(getRoutingInfo(streamLabel, iframeSegment), segmentRequestInfo, valid);
    if(!uri.getRelativeUri().empty()) {
        // set Absolute path
        uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(baseURL, uri.getRelativeUri())));
    }
    manifestUri = m_manifestUri;
    return uri;
}

ByteRangeUri DashFileParser::generateInitURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber, bool iframeSegment) const
{
    /* Setup RepresentationID, DashAdaptationSetID, and segmentRequestInfo structs */
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.segmentIndex = static_cast<unsigned int>(chunkNumber);
    ByteRangeUri uri;
    if(iframeSegment) {
        DashAdaptationSetID adaptationSetId;
        adaptationSetId.m_dashTrickModeType = ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
        adaptationSetId.m_contentType = "video";
        DashRoutingInfo routingInfo(adaptationSetId, iframeSegment);
        uri = m_dashMPD->generateInitURI(routingInfo, segmentRequestInfo);
    } else {
        DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
        // Generate the corresponding uri with relative path
        uri = m_dashMPD->generateInitURI(routingInfo, segmentRequestInfo);
    }

    if(!uri.getRelativeUri().empty()) {
        // set Absolute path
        uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(baseURL, uri.getRelativeUri())));
    }
    return uri;
}

ByteRangeUri DashFileParser::generateIndexURI(const porting::string &streamLabel) const
{
    /* Setup RepresentationID, DashAdaptationSetID, and segmentRequestInfo structs */
    SegmentRequestInfo segmentRequestInfo;
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));

    // Generate the corresponding uri with relative path
    ByteRangeUri uri = m_dashMPD->generateIndexURI(routingInfo, segmentRequestInfo);
    if(!uri.getRelativeUri().empty()) {
        // set Absolute path
        uri.setAbsoluteUri(Uri(UriCombine::concatenateURIs(m_baseUri, uri.getRelativeUri())));
    }
    return uri;
}

bool DashFileParser::isIndexSegmentReady(const porting::string &streamLabel) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->isIndexSegmentReady(routingInfo);
}

bool DashFileParser::setIndexSegment(const porting::string &streamLabel, porting::shared_ptr<porting::vector<char> > indexSegment) {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->setIndexSegment(routingInfo, indexSegment);
}

bool DashFileParser::isValid() const {
    DashRoutingInfo routingInfo(m_defAdaptationSetID);
    bool valid = false;
    if(m_dashMPD->isValid()) {
        if(m_dashMPD->isSubsegmentVOD(routingInfo)) {
            if(m_dashMPD->getDuration() > 0) {
                // Sub-segment VOD download the sidx box after positioning
                // therefore checking the chunk length does not make sense.
                // As long as the duration looks ok, we return true
                valid = true;
            }
        } else if(m_dashMPD->getChunkLengthMs(routingInfo) > 0) {
            if(m_payloadType != MAX_PAYLOAD_TYPE) {
                valid = true;
            } else {
                LOG_WARNING("Unknown profile / bad payload type - invalid content");
            }
        } else {
            LOG_WARNING("Chunk length is 0 - invalid content");
        }
    }
    return valid;
}

class LabelBuilder
{
    porting::vector<porting::string> m_internals;
public:
    LabelBuilder() {}
    ~LabelBuilder() {}

    LabelBuilder& append(const porting::string& str) {
        m_internals.push_back(str);
        return *this;
    }

    porting::string to_string() {
        porting::string output = "Dash";
        for (porting::vector<porting::string>::const_iterator str = m_internals.begin(); str != m_internals.end(); ++str) {
            output += '|';
            output += porting::lexical_cast<porting::string>(str->size());
            output += '|';
            output += *str;
        }
        return output;
    }

    static porting::vector<porting::string> parse(const porting::string& str) {
        porting::vector<porting::string> result;
        if (str.size() > 4 && str.compare(0, 4, "Dash") == 0) {
            size_t pos = 4;
            while (pos < str.size() && str[pos] == '|') {
                size_t nextPipe = str.find('|', pos + 1);
                int len = porting::lexical_cast<int>(str.substr(pos + 1, nextPipe - (pos + 1)));
                if (len < 0) {
                    break;
                }
                if (nextPipe + 1 + len > str.size()) {
                    break;
                }
                result.push_back(str.substr(nextPipe + 1, len));
                pos = nextPipe + 1 + len;
            }
        }
        return result;
    }
};

DashRoutingInfo DashFileParser::getRoutingInfo(const porting::string& label, bool iframesOnly) const {
    porting::vector<porting::string> elements = LabelBuilder::parse(label);
    if (!elements.empty() && elements.size() >= 3) {
        PeriodID periodId;
        DashAdaptationSetID adaptationSetId;
        RepresentationID representationId;
        periodId.m_id = elements[0];
        adaptationSetId.m_id = elements[1];
        representationId.m_id = elements[2];
        return m_dashMPD->findRoutingInfoById(DashRoutingInfo(periodId, adaptationSetId, representationId, iframesOnly));
    }
    // Get adaptation set ID
    DashAdaptationSetID adaptationSetID;
    setupAdaptationSetID(label, adaptationSetID);

    if(iframesOnly) {
        DashAdaptationSetID adaptationSetID2;
        adaptationSetID2.m_contentType = adaptationSetID.m_contentType;
        return m_dashMPD->findRoutingInfoById(DashRoutingInfo(adaptationSetID2, RepresentationID(), iframesOnly));
    }
    else {
        // Get representation ID
        RepresentationID representationID;
        representationID.m_bandwidth = Label::getBitrate(label);
        // Combine
        return DashRoutingInfo(adaptationSetID, representationID);
    }
}

porting::string DashFileParser::getExtensionDetails() {
    return "mpd";
}

porting::string DashFileParser::getContentTypeDetails() {
    return "text/xml";
}

bool DashFileParser::isReloadRequired(const ReloadContext &context) {

    /* Initialise the return flag */
    bool doReload = false;

    /* Only interested in live assets */
    if (getAssetType() == ABR_ASSET_TYPE_LIVE) {
        /* Check if update interval has elapsed (dont worry about wrap-round
         * because the systemCounter starts at zero).
         */
        DurationMs elapsedTime = (context.currentTime - context.lastReadTime);
        /* Another check that's being isolated (for now) to DASH. If
         * lastReadTime is 0, than the associated manifest has been marked for
         * reload (or hasn't been loaded).
         */
        if ((context.lastReadTime == 0) ||
            (elapsedTime >= getMinimumUpdatePeriod())) {
            doReload = true;
        }
    }

    return doReload;
}


DurationMs DashFileParser::getAverageSegmentDuration(const porting::string &streamLabel){
    porting::uint64_t avgSegmentDuration = 0;
    if( !streamLabel.empty() ) {
        DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
        avgSegmentDuration = m_dashMPD->getAverageSegmentDuration(routingInfo);
    }
    return avgSegmentDuration;
}


DurationMs DashFileParser::getMinimumUpdatePeriod(const porting::string &streamLabel, bool growingVod) {
    porting::uint64_t minUpdatePeriod = m_dashMPD->getMinimumUpdatePeriodMs();

    if (streamLabel.empty()) {
        return saturating_cast<DurationMs>(minUpdatePeriod);
    }

    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    // Note (Jan-2024): Removed override of minimum update period with average segment duration.
    // Asking too frequently is fine as long as it does not result in longer delays later on.
    // Currently we dont have intentional compensation for that. i.e. Say MUP is 6s. avg says 5s. Asking 5s repeatedly
    // could introduce missed MPD update for as long as 10s. Illustration:
    //
    // MPD update :    |--1--|--2--|--3--|...
    // 5s load         |--1-|--1-|--2--|
    //
    // Feb-2024: Its back - but as a middleground, till we implment proper timing based range view.
    bool mupOverridden = false;

    if (!growingVod) {
        porting::uint64_t median = m_dashMPD->getMedianSegmentDuration(routingInfo, DashFileParser::AggregateOperationsLimit);
        if ((minUpdatePeriod > median) && (median > 0)) {
            minUpdatePeriod = median;
            mupOverridden = true;
        }
    }

    if (!mupOverridden) {
        porting::uint64_t average = m_dashMPD->getAverageSegmentDuration(routingInfo);
        if ((minUpdatePeriod > average) && (average > 0)) {
            minUpdatePeriod = average;
            mupOverridden = true;
        }
    }

    if ((!mupOverridden) && (m_dashMPD->getAssetType() == ABR_ASSET_TYPE_LIVE) && (m_configuredMinimumUpdateDuration > 0)) {
        if (minUpdatePeriod <= 0) {
            /* Set the fallback value if available */
            minUpdatePeriod = m_configuredMinimumUpdateDuration;
        }
    }

    return saturating_cast<DurationMs>(minUpdatePeriod);
}

bool DashFileParser::reposition(const porting::string &lastSegmentURL, const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    // Initialise the return flag
    bool found = false;
    // Look for the segment number of this segment
    unsigned long segmentNo = 0;
    if (m_dashMPD->getSegmentIndex(routingInfo, lastSegmentURL, segmentNo)) {
        // Reposition the chunkCount
        segmentCount->setPosition(segmentNo + 1);
        found = true;
    }

    return found;
}

UriPair DashFileParser::getPlaylistUrl(const porting::string& labelledBitrate) const {
    return make_pair(m_manifestUri, Uri());
}

MANIFEST_FILE_TYPE DashFileParser::getManifestType() {
    return MANIFEST_DASH;
}

unsigned long DashFileParser::getTuneDistanceFromLive() const {
    enum {numGuardChunksPointerDefault = 2};
    return getMaximumClientUsage() + numGuardChunksPointerDefault;

}

unsigned long DashFileParser::getMaximumClientUsage() const {
    enum { POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE = 4};
    return POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE;
    // no one is using dash love , so ive just made it the same as ptr for now
}

bool DashFileParser::isAlgorithmicNaming() const {
    return false;
}

/**
 * Map of supported DASH profiles and the payload type we should expect.
 */
const porting::map<porting::string, SEGMENT_PAYLOAD_TYPE> profileSupportMap = porting::map_list_of<porting::string, SEGMENT_PAYLOAD_TYPE>
(dash::constants::attrValueIsoffOnDemandProfile, ISO_BMFF_BOX_PAYLOAD)
(dash::constants::attrValueIsoffLiveProfile, ISO_BMFF_BOX_PAYLOAD)
(dash::constants::attrValueIsoffLiveExtProfile, ISO_BMFF_BOX_PAYLOAD)
(dash::constants::attrValueIsoffMainProfile, ISO_BMFF_BOX_PAYLOAD)
(dash::constants::attrValueMp2tSimpleProfile, TS_PAYLOAD)
(dash::constants::attrValueMp2tMainProfile, TS_PAYLOAD)
;

bool DashFileParser::isProfileSupported() {
    m_payloadType.initialise();

    const ProfileList &mpdProfiles = m_dashMPD->getProfiles();
    for(ProfileList::const_iterator profile = mpdProfiles.begin(); profile != mpdProfiles.end(); ++profile) {
        porting::map<porting::string, SEGMENT_PAYLOAD_TYPE>::const_iterator ps = profileSupportMap.find(*profile);
        if(ps != profileSupportMap.end()) {
            if(m_payloadType.isDefault()) {
                m_payloadType = ps->second;
                LOG_MESSAGE("Recognised DASH Profile: " + ps->first);
            } else {
                if(ps->second != m_payloadType) {
                    LOG_ERROR("Inconsistant profiles, can't be both ISO_BMFF_BOX_PAYLOAD and TS_PAYLOAD");
                }
            }
        }
    }
    return !m_payloadType.isDefault();
}

SEGMENT_PAYLOAD_TYPE DashFileParser::getSegmentPayloadType(const porting::string& labelledBitrate) const {
    DashRoutingInfo routingInfo(getRoutingInfo(labelledBitrate));
    SEGMENT_PAYLOAD_TYPE type = m_payloadType;
    switch (m_dashMPD->getContentFormat(routingInfo))
    {
    case CF_ISOBMFF:
        type = ISO_BMFF_BOX_PAYLOAD;
        if (type != m_payloadType) {
            LOG_WARNING("Payload type for " + labelledBitrate + " doesn't match MPD profile");
        }
        break;
    case CF_TS:
        type = TS_PAYLOAD;
        if (type != m_payloadType) {
            LOG_WARNING("Payload type for " + labelledBitrate + " doesn't match MPD profile");
        }
        break;
    case CF_TTML:
        type = SUBTITLE_TEXT;
        break;
    case CF_UNKNOWN:
    default:
        break;
    }
    return type;
}

void DashFileParser::populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData)
{
    if (m_payloadType == ISO_BMFF_BOX_PAYLOAD) {
        SegmentRequestInfo segmentRequestInfo;

        /* Iterate through all valid AdaptationSet's to create a matched set of
         * ExtMediaDataStream elements. These may be used to kick-off an early
         * stream selection with the HOST via the refreshStreams callback.
         */
        /*Setting a sentinel value indicating that we want information for all periods*/
        //segmentRequestInfo.segmentIndex = 0xFFFFFFFF;
        m_dashMPD->getAllStreamData(segmentRequestInfo, extMediaData);

        UriPair playlistUri(getPlaylistUrl(""));
        playlistUri.relativeUri = playlistUri.absoluteUri;

        /* Final stage - add the manifest URL to each of the generated stream data */
        porting::vector<ExtMediaStreamData>::iterator iter;
        for (iter=extMediaData.begin(); iter!=extMediaData.end(); ++iter) {
            iter->setUri(playlistUri);
        }
    }
}


bool DashFileParser::hasCompleteStreamDetail() {
    bool retVal = false;

    /* Currently only DASH IsoBmff manifests carry all the information needed to
     * accelerate the refreshStreamsCallback() process.
     */
    if (m_payloadType == ISO_BMFF_BOX_PAYLOAD) {

        retVal = m_dashMPD->checkStreamData();
    }

    return retVal;
}

bool DashFileParser::getTimeUntilSegment(const porting::string& streamLabel,
                                         unsigned long segmentNo,
                                         DurationMs& timeUntilSegment,
                                         bool iframeSegment) const
{
    /* To make VS-2013 happy we'll down-cast the return from
     * getSeekPositionForSegmentIndex from a uint64_t to DurationMs (which is an
     * int). This will be acceptable as the upper 32-bits of resolution are
     * unlikely to be 49 days in the future.
     */
    porting::uint64_t duration = 0;
    const bool result = m_dashMPD->getSeekPositionForSegmentIndex(getRoutingInfo(streamLabel, iframeSegment), static_cast<unsigned int>(segmentNo), duration);
    timeUntilSegment = static_cast<DurationMs>(duration);

    return result;
}


void DashFileParser::getSegmentByTime(const porting::string &streamLabel,
                                      DurationMs timeUntilSegmentMs,
                                      unsigned long &segmentNo,
                                      bool iframeSegment) const
{
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel, iframeSegment));
    segmentNo = m_dashMPD->getSegmentIndexForSeekPosition(routingInfo, timeUntilSegmentMs);
}

void DashFileParser::getSegmentIndexSkippingPeriods(const porting::string &streamLabel,
                                                    const unsigned long fromIndex,
                                                    const int periodSkipCount,
                                                    bool forward,
                                                    unsigned long &toIndex,
                                                    porting::string &toPeriod) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    m_dashMPD->getSegmentIndexSkippingPeriods(routingInfo, fromIndex, periodSkipCount, forward, toIndex, toPeriod);
}

void DashFileParser::setupAdaptationSetID(const porting::string &streamLabel,
                                          DashAdaptationSetID &adaptSetID) const
{
    if (Label::hasBitrate(streamLabel)) {
        adaptSetID = m_defAdaptationSetID;
    } else {
        uint16_t streamId = static_cast<uint16_t>(Label::getStreamId(streamLabel));

        // Empty stream label is used as a wildcard in many functions. So we don't even try setup the adaptation set ID if its the
        // case (streamId) will be 0 from the Labe::getStreamId and mostly be a valid one resulting in actual adaptation set ID.
        // being set.
        if (streamLabel != "") {
            DashStreamIdMap::StreamIdToKey::iterator asKey = m_dashMPD->getStreamIdMapper().m_idToKey.find(streamId);
            if (asKey != m_dashMPD->getStreamIdMapper().m_idToKey.end()) {
                adaptSetID.m_id = asKey->second.m_id;
            } else {
                LOG_ERROR("Could not find adaptation set mapped to " +
                          porting::lexical_cast<porting::string>(streamId));
            }
        }
        adaptSetID.m_codec = Label::getCodec(streamLabel);
        adaptSetID.m_flags = Label::getFlags(streamLabel);

        //Only interested for language for audio/subtitle streams
        if( Label::getLanguage(streamLabel) != "unknown" ) {
            adaptSetID.m_lang = Label::getLanguage(streamLabel);
        }
    }
    if (adaptSetID.m_contentType.empty()) {
        if (Label::hasVideo(streamLabel)) {
            adaptSetID.m_contentType = "video";
        } else if (Label::hasAudio(streamLabel)) {
            adaptSetID.m_contentType = "audio";
        } else if (Label::hasSubtitles(streamLabel)) {
            adaptSetID.m_contentType = "text";
        } else {
            // nothing
        }
    }
}


porting::string DashFileParser::getLabelFromRoutingInfo(const DashRoutingInfo& routingInfo) const {
    // new format
    if (!routingInfo.getPeriodId().m_id.empty() || !routingInfo.getAdapId().m_id.empty() || !routingInfo.getRepId().m_id.empty()) {
        LabelBuilder lb;
        lb.append(routingInfo.getPeriodId().m_id)
            .append(routingInfo.getAdapId().m_id)
            .append(routingInfo.getRepId().m_id)
            .append(porting::lexical_cast<porting::string>(routingInfo.getRepId().m_internalId));
        return lb.to_string();
    } else {
        LOG_WARNING("Unable to generate new format label for P '" + routingInfo.getPeriodId().m_id + "' AS '" + routingInfo.getAdapId().m_id + "' R '" + routingInfo.getRepId().m_id + "'");
    }

    // The following ladder does not have any info about the period to map the adaptation set id to a stream id.
    // -1 is set as the stream id in them - mainly to be recognizable in case of a regression.
    // TODO: Add test coverage. The following lines are currently not touched.
    if (routingInfo.getAdapId().m_contentType == "video") {
        return Label::fromVideo(-1);
    } else if (routingInfo.getAdapId().m_contentType == "audio") {
        return Label::fromAudio(routingInfo.getAdapId().m_lang, -1, routingInfo.getAdapId().m_codec, routingInfo.getAdapId().m_flags);
    } else if (routingInfo.getAdapId().m_contentType == "text") {
        return Label::fromSubtitle(routingInfo.getAdapId().m_lang, -1, routingInfo.getAdapId().m_codec, routingInfo.getAdapId().m_flags);
    } else {
        return Label::fromUnknownType(-1);
    }
}

porting::vector<ABR_SUBCHANNEL_DETAIL> DashFileParser::getSubchannelDetails()
{
    // Get the subchannel details
    DashRoutingInfo routingInfo(m_defAdaptationSetID);
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    m_dashMPD->getFullSubChannelDetails(routingInfo, subChanCollection);
    return subChanCollection;
}

porting::vector<ABR_SUBCHANNEL_DETAIL> DashFileParser::getSubchannelDetails(const porting::string& streamLabel) {
    // Get the subchannel details
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    porting::vector<ABR_SUBCHANNEL_DETAIL> subChanCollection;
    m_dashMPD->getFullSubChannelDetails(routingInfo, subChanCollection);
    return subChanCollection;
}


DurationMs DashFileParser::getTotalDuration(const porting::string& streamLabel) const {
    porting::uint64_t totalTime = m_dashMPD->getDuration();

    if (getAssetType() == ABR_ASSET_TYPE_LIVE) {
        totalTime -= getLivePointGuardMs();
    }
    return saturating_cast<DurationMs>(totalTime);
}

void DashFileParser::getLastThreeChunksDurations(const porting::string& streamLabel, DurationMs &thirdFromEndChunkDuration, DurationMs &secondFromEndChunkDuration, DurationMs &lastChunkDuration) const {
    thirdFromEndChunkDuration = 0;
    secondFromEndChunkDuration = 0;
    lastChunkDuration = 0;

    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    m_dashMPD->getSegmentRange(routingInfo, startChunk, endChunk);
    if (endChunk > 0) {
        lastChunkDuration = saturating_cast<DurationMs>(m_dashMPD->getAccurateSegmentDurationMs(routingInfo, endChunk));
    }
    if (endChunk > 1) {
        secondFromEndChunkDuration = saturating_cast<DurationMs>(m_dashMPD->getAccurateSegmentDurationMs(routingInfo, endChunk-1));
    }
    if (endChunk > 2) {
        thirdFromEndChunkDuration = saturating_cast<DurationMs>(m_dashMPD->getAccurateSegmentDurationMs(routingInfo, endChunk-2));
    }
}

void DashFileParser::getOffsetOfSegmentAtTimeShiftEdge(const porting::string &streamLabel,
                                                       const DurationMs suggestedPresentationDelay,
                                                       DurationMs &offsetOfSegmentAtTimeShiftEdge,
                                                       size_t limit) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;

    offsetOfSegmentAtTimeShiftEdge = suggestedPresentationDelay; // Fallback

    m_dashMPD->getSegmentRange(routingInfo, startChunk, endChunk);
    IndexToSegmentInfoMap segmentDetails;
    unsigned int count = m_dashMPD->getSegmentInfoForSegmentIndexRange(routingInfo, startChunk, endChunk, segmentDetails, limit);
    if (count <= 0) {
        LOG_WARNING("Not enough segment info for range.");
    } else {
        if (count < (endChunk - startChunk + 1)) {
            // Count less than what the range says, update range.
            startChunk = endChunk - count + 1;
        }
        DurationMs acc = 0;
        for (unsigned long seg = endChunk; (seg >= startChunk) && (acc < suggestedPresentationDelay); seg--) {
            IndexToSegmentInfoMap::const_iterator segInfo = segmentDetails.find(seg);
            if (segInfo != segmentDetails.end()) {
                const AssociatedDashSegmentInfo &p = segInfo->second;
                if (p.segmentInfo.get()) {
                    acc += p.segmentInfo->getDurationOfSegmentIndex((unsigned int) p.index);
                }
            }
        }
        offsetOfSegmentAtTimeShiftEdge = acc;
    }
}

DurationMs DashFileParser::getReviewBufferDepthMs() {
    porting::uint64_t totalTime = m_dashMPD->getDuration();
    //adjust live guard time
    totalTime -= getLivePointGuardMs();
    const DurationMs currentAssetDurationMs = saturating_cast<DurationMs>(totalTime);
    const DurationMs reviewBufferDepthMs = static_cast <DurationMs>(m_dashMPD->getTimeShiftBufferDepthMs());
    //For Restart/Growing VOD, we want to use entire asset duration if review buffer depth is 0.
    DurationMs bufferDepthMs = reviewBufferDepthMs == 0 ? currentAssetDurationMs :reviewBufferDepthMs;
    return bufferDepthMs;
}

DurationMs DashFileParser::getTimeShiftBufferDepthMs() {
    DurationMs timeShiftBufferDepthMs = static_cast <DurationMs>(m_dashMPD->getTimeShiftBufferDepthMs());
    return timeShiftBufferDepthMs;
}


porting::uint64_t DashFileParser::getAvailabilityStartTime() {
    porting::uint64_t result = 0;
    if(m_dashMPD) {
        result = m_dashMPD->getAvailabilityStartTime();
    }
    return result;
}

porting::uint64_t DashFileParser::getPublishTime() {
    porting::uint64_t result = 0;
    if(m_dashMPD) {
        result = m_dashMPD->getPublishTime();
    }
    return result;
}

// Use of this function other than in getLivePosition is not expected - it runs through specific ladder of
// transforms that make sense only for this specific use of MPD@suggestedPresentationdelay (i.e. only getLivePosition, not
// other places like stuff that looks like target buffer level))
DurationMs DashFileParser::conditionSpdForLivePosition(bool &limitedByConfig) const{

    // Somewhere we ought to do 'if suggestedDelay is 0 set it to minBufferTime * 1.5' - all the cool
    // kids are doing it - concensus on the meaning of 'presentation delay' does not seem to apply to our
    // MW integrations (AVCU->MS->Decoder, and others).
    DurationMs suggestedDelay = static_cast<DurationMs>(m_dashMPD->getSuggestedPresentationDelayMs());

    // Use minimum limit, this config ought to have been named m_configuredMinimumSuggestedPresentationDelay
    if (suggestedDelay < m_configuredSuggestedPresentationDelay) {
        suggestedDelay = m_configuredSuggestedPresentationDelay;
    }

    // Use max limit, set flag if it hit.
    if ((m_configuredMaximumPresentationDelay > 0) && (suggestedDelay > m_configuredMaximumPresentationDelay)) {
        suggestedDelay = m_configuredMaximumPresentationDelay;
        limitedByConfig = true;
    }

    return suggestedDelay;
}

bool DashFileParser::getLivePosition(const porting::string& labelledBitrate, DurationMs& livePosition, BaseBandwidthPolicy& policy, unsigned long* liveSequenceNumber) const {

    bool foundLivePoint = false;
    if (isPlaylistValid()) {
        unsigned long first = 0, last = 0;
        getSegmentRange(first, last, labelledBitrate);

        // find the live chunk number
        unsigned long liveSequenceNo = last;

        // If the SPD used is result of clipping to configured maximum.
        bool limitedByConfig = false;

        // SPD to be used,
        DurationMs suggestedDelay = conditionSpdForLivePosition(limitedByConfig);
        DurationMs duration = getSegmentDuration(labelledBitrate, liveSequenceNo);
        DurationMs elapsedTimeSincePT = (DurationMs)getEpochTimeElapsedSinceMpdPublishTime();
        bool forcedToLast = (m_allowTuningToLatestSegmentOfLiveMpd > 0) && (elapsedTimeSincePT >= (duration/2));

        if (forcedToLast) {
            // If we see that epoch time since MPD@publishTime is > 50% of last segment duration,
            // we want to set the live position as last segment.
            liveSequenceNo = last;
        } else if ((suggestedDelay != 0) && (policy.isStrategyPandaAlgorithm())){
            // Start at the end, and work our way back until we are reach the segment that contains the suggested live point
            liveSequenceNo = last;

            do {
                duration = getSegmentDuration(labelledBitrate, liveSequenceNo);

                if(0 == duration) {
                    break;
                }
                suggestedDelay -= duration;
                if(suggestedDelay > 0) {
                    // This condition ensures that if delay has to be limited to m_configuredMaximumPresentationDelay
                    // we will select a segment that will start playback within this limit. Else seek will happen by one more segment
                    // incase suggestedDelay is not an exact multiple of duration
                    if ((!limitedByConfig) || suggestedDelay > duration) {
                        --liveSequenceNo;
                    }
                }
            } while(suggestedDelay > 0);
        } else {
            // Default (6 segment offset).
            const unsigned int defaultTunePosition = static_cast<unsigned int>(last - getTuneDistanceFromLive() + 1);
            if (liveSequenceNo > defaultTunePosition) {
                liveSequenceNo = defaultTunePosition;
            }
        }

        if (liveSequenceNo < first) {
            liveSequenceNo = first;
        }
        if (getTimeUntilSegment(labelledBitrate, liveSequenceNo, livePosition)) {
            foundLivePoint = true;
        }
        LOG_LOW("Pos for " + porting::lexical_cast<porting::string>(liveSequenceNo) + " @ " + labelledBitrate + " is " + porting::lexical_cast<porting::string>(livePosition))
        if (NULL != liveSequenceNumber && foundLivePoint) {
            *liveSequenceNumber = liveSequenceNo;
        }
    } else {
        LOG_ERROR("Mpd is invalid, cannot determine live position.");
    }
    return foundLivePoint;
}

DurationMs DashFileParser::getSegmentDuration(const porting::string &streamLabel, unsigned long segmentNo) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return saturating_cast<DurationMs>(m_dashMPD->getAccurateSegmentDurationMs(routingInfo, segmentNo));
}

porting::uint64_t DashFileParser::getSegmentStartTime(const porting::string &streamLabel, unsigned long segmentNo) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->getSegmentStartTime(routingInfo, segmentNo);
}

bool DashFileParser::isSegmentFirstAfterDiscontinuity(const porting::string &streamLabel, unsigned long segmentNo) const {
    DashRoutingInfo routingInfo(getRoutingInfo(streamLabel));
    return m_dashMPD->isSegmentFirstAfterDiscontinuity(routingInfo, segmentNo);
}

porting::string DashFileParser::getSegmentLabel(const porting::string& referenceLabel, unsigned long referenceSegmentNo, long offsetToSegment, bool iframeSegment) {
    DashRoutingInfo routingInfo(getRoutingInfo(referenceLabel, iframeSegment));
    DashRoutingInfo newRoutingInfo = m_dashMPD->findRoutingInfoByIndex(routingInfo, referenceSegmentNo, referenceSegmentNo + offsetToSegment);
    if (newRoutingInfo == routingInfo) {
        return referenceLabel;
    } else {
        return getLabelFromRoutingInfo(newRoutingInfo);
    }
}

porting::string DashFileParser::getPeriodIdForTheSegment(const porting::string& referenceLabel, unsigned long referenceSegmentNo, bool iframeSegment) {
    DashRoutingInfo newRoutingInfo = m_dashMPD->findRoutingInfoByIndex(DashRoutingInfo(getRoutingInfo(referenceLabel, iframeSegment)), referenceSegmentNo, referenceSegmentNo);
    return newRoutingInfo.getPeriodId().m_id;
}

porting::string DashFileParser::getSegmentLabelByTime(const porting::string& referenceLabel, unsigned long referenceSegmentNo, DurationMs offsetToSegment) {
    return referenceLabel;
}

void DashFileParser::populateStreamDetailOfPeriodToWhichThisSegmentBelongsTo(unsigned long referenceSegmentNo, DashRoutingInfo& routingInfo,
                                                            porting::vector<ExtMediaStreamData>& extMediaData) {
    if (m_payloadType == ISO_BMFF_BOX_PAYLOAD) {
        SegmentRequestInfo segmentRequestInfo;
        /* Iterate through all valid AdaptationSet's to create a matched set of
         * ExtMediaDataStream elements. These may be used to kick-off an early
         * stream selection with the HOST via the refreshStreams callback.
         */
        segmentRequestInfo.segmentIndex = (unsigned int)referenceSegmentNo;
        m_dashMPD->getAllStreamData(segmentRequestInfo, extMediaData, routingInfo, true);
        UriPair playlistUri(getPlaylistUrl(""));
        playlistUri.relativeUri = playlistUri.absoluteUri;
        porting::vector<ExtMediaStreamData>::iterator iter;
        for (iter=extMediaData.begin(); iter!=extMediaData.end(); ++iter) {
            iter->setUri(playlistUri);
        }
    }
}

bool DashFileParser::checkIfFirstPeriodOfMPDIsDifferentToCurrentlyApplicablePeriod(const porting::string &streamLabel, unsigned long referenceSegmentNo) {
    bool retVal = false;
    porting::string currentPeriodId = getPeriodIdForTheSegment(streamLabel, referenceSegmentNo);
    porting::string firstPeriodId = getPeriodIdForTheSegment(streamLabel, 0);
    if( firstPeriodId != currentPeriodId ) {
        LOG_MESSAGE("Current period " + currentPeriodId + " not same as first period " + firstPeriodId);
        retVal = true;
    }
    return retVal;
}

unsigned long DashFileParser::getSegmentIndexForGivenSeekPosition(const porting::uint64_t seekPosMs, const porting::string& streamLabel,
                                                                  DurationMs& timeUntilDesiredSegmentIndex, const int leadDirection,
                                                                  const DurationMs extraFirstPeriodOffset, const DashCommon::ControlFlags flags) {
    porting::uint64_t duration = 0;
    DashRoutingInfo routingInfo;

    routingInfo = getRoutingInfo(streamLabel);

    unsigned long segIndex = m_dashMPD->findSegmentIndexByTime(seekPosMs, routingInfo, duration, leadDirection, extraFirstPeriodOffset, flags);
    timeUntilDesiredSegmentIndex = static_cast<DurationMs>(duration);
    return segIndex;
}

porting::uint64_t DashFileParser::getSegmentPresentationTimeline(const porting::string& referenceLabel, const unsigned long segmentIndex, bool addAST) {
    DashRoutingInfo routingInfo(getRoutingInfo(referenceLabel));
    return m_dashMPD->getSegmentPresentationTimeline(routingInfo, segmentIndex, addAST);
}

void DashFileParser::setDashTrickModeType(const ABR_DASH_TRICKMODE_TYPE dashTrickModeType) {
    m_dashMPD->setDashTrickModeType(dashTrickModeType);
    m_dashTrickModeType = dashTrickModeType;
}

ABR_DASH_TRICKMODE_TYPE DashFileParser::getDashTrickModeType() const {
    return m_dashTrickModeType;
}

bool DashFileParser::checkForIframeAdaptationSet(const porting::string &streamLabel, bool iframesOnly) const {
    porting::vector<porting::string> elements = LabelBuilder::parse(streamLabel);
    bool retVal = false;
    if (!elements.empty() && (elements.size() >= 3)){
        PeriodID periodId;
        DashAdaptationSetID adaptationSetId;
        RepresentationID representationId;
        periodId.m_id = elements[0];
        adaptationSetId.m_id = elements[1];
        representationId.m_id = elements[2];
        DashRoutingInfo routingInfo = m_dashMPD->findRoutingInfoById(DashRoutingInfo(periodId, adaptationSetId, representationId, iframesOnly));
        DashAdaptationSetID routedAdaptationSetId = routingInfo.getAdapId();
        if (ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS == routingInfo.getAdapId().m_dashTrickModeType){
            retVal = true;
        }
    }
    return retVal;
}

size_t DashFileParser::getNumberOfPeriods() const {
    return m_dashMPD->getNumberOfPeriods();
}


porting::int64_t DashFileParser::getSuggestedPresentationDelay() const {
    return m_dashMPD->getSuggestedPresentationDelayMs();
}

porting::int64_t DashFileParser::getMinBufferTime() const {
    return m_dashMPD->getMinBufferTimeMs();
}

porting::uint64_t DashFileParser::getEpochTimeElapsedSinceMpdPublishTime() const {
    return m_dashMPD->getEpochTimeElapsedSinceMpdPublishTime();
}

void DashFileParser::setIfTuningToLatestSegmentAllowedForDashLive(int isAllowed) {
    m_allowTuningToLatestSegmentOfLiveMpd = isAllowed;
}

bool DashFileParser::isSegmentbase() const {
    DashRoutingInfo routingInfo(m_defAdaptationSetID);
    bool segmentbase = m_dashMPD->isSubsegmentVOD(routingInfo);
    LOG_LOW("issegmentbase "+porting::lexical_cast<porting::string>(segmentbase));
    return segmentbase;
}

porting::uint64_t DashFileParser::getAbsoluteTimeFromPeriod(porting::string& period, porting::uint64_t timeInMilliseconds) const{
    return m_dashMPD->getAbsoluteTimeFromPeriod(period, timeInMilliseconds);
}

const porting::vector<porting::string>& DashFileParser::getManifestRefreshUrls() const {
    return m_dashMPD->getManifestRefreshUrls();
}

DurationMs DashFileParser::getClippedSuggestedPresentationDelay() const {
    DurationMs clippedPresentationDelay = porting::max<DurationMs>(getSuggestedPresentationDelay(), m_configuredSuggestedPresentationDelay);
    if (m_configuredMaximumPresentationDelay > 0) {
        clippedPresentationDelay = porting::min<DurationMs>(clippedPresentationDelay, m_configuredMaximumPresentationDelay);
    }
    return clippedPresentationDelay;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT


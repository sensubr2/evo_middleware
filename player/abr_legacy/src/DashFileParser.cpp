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

#include <stdlib.h>
#include <math.h>

#include "DashFileParser.h"
#include "SegmentCount.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashFileAssetDetail.h"
#include "DashMPD.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "DashCommon.h"
#include "PointerFileAssetDetail.h"
#include "PointerFileParser.h"
#include "PortableObjectsXML.h"
#include "FileParserVistor.h"
#include "LabelStreams.h"

namespace legacy_abr {

namespace dash {



void DashFileParser::accept(IFileParserVisitor& visitor){
    visitor.visit(*this);
}


DashFileParser::DashFileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs) :    
    FileParserBase(livePointGuardMs),
    m_manifestUri(fileLocation + fileName),
    m_ptsBurstAdaptationMs(ptsBurstAdaptationMs),
    m_dashMPD(new DashMPD(fileLocation, livePointGuardMs)) {
}


bool DashFileParser::parseDocument(const porting::vector<char> &doc, const porting::string &filePath, const porting::string &lastBitrate) {
    return m_dashMPD->parse(doc);
}

DEPRECATED_ABR_ASSET_TYPE DashFileParser::getAssetType() const {
    return m_dashMPD->getAssetType();
}

bool DashFileParser::getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate) const {
    return m_dashMPD->getSegmentRange(m_adaptationSetID, startChunk, endChunk);
}

int DashFileParser::getSegmentLengthMs(const porting::string& labelledBitrate) const {
    return m_dashMPD->getChunkLengthMs(m_adaptationSetID);
}

int DashFileParser::getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const {

    // At the moment we are ignoring the MPD@availabilityStartTime so we assume that all segments in the MPD
    // are available now. Therefore for both VOD and Live the ReviewBufferDepth is the total number of segments 
    // in the MPD
    int result = m_dashMPD->getSegmentCount(m_adaptationSetID);

    return result;
}

porting::auto_ptr<AssetDetail> DashFileParser::getAssetDetail(DeliveryMode &deliveryMode, const bool enableVirtualLivePoint) {

    // Get the chunk range
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    m_dashMPD->getSegmentRange(m_adaptationSetID, startChunk, endChunk);

    // Get the subchannel details
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection;
    m_dashMPD->getFullSubChannelDetails(m_adaptationSetID, subChanCollection);

    // Generate and return the DashFileAssetDetail
    return porting::auto_ptr<AssetDetail>(new DashFileAssetDetail(
        m_dashMPD,
        getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE,
        startChunk,
        endChunk,
        m_dashMPD->getChunkLengthMs(m_adaptationSetID),
        enableVirtualLivePoint,
        getLivePointGuardMs(),
        m_ptsBurstAdaptationMs,
        deliveryMode,
        subChanCollection,
        m_adaptationSetID));
}

ByteRangeUri DashFileParser::generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
                                 porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const {

    // Setup a RepresentationID
    RepresentationID representationID;
    representationID.m_bandwidth = Label::getBitrate(streamLabel) / DashCommon::getBitrateMultiplier();

    // Setup a segment request info structure
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.baseUrl = baseURL;
    segmentRequestInfo.segmentIndex = chunkNumber;

    // Generate the corresponding uri
    porting::string relativePath;
    porting::string absolutePath = m_dashMPD->generateURI(m_adaptationSetID, representationID, segmentRequestInfo);
    manifestUri = m_manifestUri;
    if(absolutePath.find(baseURL.c_str()) == 0 && manifestUri.find(baseURL.c_str()) == 0) {
        relativePath = absolutePath.substr(baseURL.size());
    } else {
        relativePath = absolutePath;
    }
    return ByteRangeUri(make_pair(Uri(absolutePath), Uri(relativePath)));
}

porting::string DashFileParser::generateInitURI(const porting::string &baseURL,
                                                const porting::string &bandwidth,
                                                const unsigned long chunkNumber) const {

    // Setup a RepresentationID
    RepresentationID representationID;
    representationID.m_bandwidth = porting::lexical_cast<int, porting::string>(bandwidth);

    // Setup a segment request info structure
    SegmentRequestInfo segmentRequestInfo;
    segmentRequestInfo.baseUrl = baseURL;
    segmentRequestInfo.segmentIndex = chunkNumber;

    // Generate the corresponding uri
    return m_dashMPD->generateInitURI(m_adaptationSetID, representationID, segmentRequestInfo);
}

bool DashFileParser::isValid() const {
    return (m_dashMPD->isValid()) && (m_dashMPD->getChunkLengthMs(m_adaptationSetID) > 0);
}

unsigned int DashFileParser::getBitrateMultiplier() const {
    return DashCommon::getBitrateMultiplier();
}

porting::auto_ptr<porting::XMLDocument> DashFileParser::generateDashMPD(const porting::string &baseURL) const {
    
    /*    
        You'd think this would be a no-brainer wouldn't you? Get DASH output from a DASH file.
        However... we do have to convert any SegmentTemplate constructs into SegmentList. The
        reason is that we have no control over where or how the host app will store the segments that
        we download, so it is impossible to generate a SegmentTemplate that will reflect the local storage.

        In addition, when the download is only part complete some of the segments will be stored locally 
        and some will still be remote, so one SegmentTemplate construct would not be able to cover both.

        Apart from the conversion of SegmentTemplate into SegmentList, the plan is to leave the original 
        DASH structure pretty much as is.
    */

    // Initialise a DASH doc with the xml declaration. Even if we can't get any further, this is enough 
    // for us to give up gracefully with an error message
    porting::auto_ptr<porting::XMLDocument> doc = porting::auto_ptr<porting::XMLDocument>(new porting::XMLDocument());
    doc->load(constants::m_xmlHeader);

    // populate the document
    if (m_dashMPD.get() != 0) {
        m_dashMPD->populateDashDoc(doc);
    }

    return doc; 
}

porting::string DashFileParser::getExtensionDetails() {
    return "mpd";
}

porting::string DashFileParser::getContentTypeDetails() {
    return "text/xml";
}

bool DashFileParser::isReloadRequired(const ReloadContext &context) {

    // Initialise the return flag
    bool doReload = false;

    // Only interested in live assets
    if (getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE) {

        // Check if update interval has elapsed (dont worry about wrap-round because the systemCounter starts at zero)
        if (context.currentTime - context.lastReadTime > m_dashMPD->getMinimumUpdatePeriodMs()) {
            doReload = true;
        }
    }

    return doReload;
}

bool DashFileParser::reposition(const porting::string &lastSegmentURL, const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {

    // Initialise the return flag
    bool found = false;
    BitsPerSecond bandwidth = Label::getBitrate(streamLabel) / DashCommon::getBitrateMultiplier();


    // Look for the segment number of this segment
    unsigned long segmentNo = 0;
    if (m_dashMPD->getSegmentIndex(m_adaptationSetID, lastSegmentURL, bandwidth, segmentNo)) {
        // Reposition the chunkCount
        segmentCount->setPosition(segmentNo + 1);
        found = true;
    }

    return found;
}

UriPair DashFileParser::getPlaylistUrl(const porting::string& labelledBitrate) const {
    return make_pair(Uri(m_manifestUri), Uri());
}

MANIFEST_FILE_TYPE DashFileParser::getManifestType() {
    return MANIFEST_DASH;
}

unsigned long DashFileParser::getTuneDistanceFromLive() const {
    return getMaximumClientUsage() + PointerFileParser::m_numGuardChunksPointerDefault;

}

unsigned long DashFileParser::getMaximumClientUsage() const {
    enum { POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE = 4};
    return POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE;
    // no one is using dash love , so ive just made it the same as ptr for now
}

bool DashFileParser::isAlgorithmicNaming() const {
    return false;
}

SEGMENT_PAYLOAD_TYPE DashFileParser::getSegmentPayloadType() const {

    const porting::string &profile = m_dashMPD->getProfile();

    if (profile == dash::constants::m_attrValueIsoffOnDemandProfile ||
        profile == dash::constants::m_attrValueIsoffLiveProfile ||
        profile == dash::constants::m_attrValueIsoffMainProfile) {
        return ISO_BMFF_BOX_PAYLOAD;

    } else if (profile == dash::constants::m_attrValueMp2tMainProfile ||
               profile == dash::constants::m_attrValueMp2tSimpleProfile) {
        return TS_PAYLOAD;

    } else {
        return MAX_PAYLOAD_TYPE;

    }
}

void DashFileParser::populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData) {

}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT


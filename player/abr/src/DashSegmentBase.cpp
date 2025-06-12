/*
 * Copyright (c) 2015: NDS Limited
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

#include "DashSegmentBase.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "PortableObjectsXML.h"
#include "Uri.h"
#include "UriCombine.h"
#include "IsoBmffFragment.h"

namespace abr {

namespace dash {

/**
 * Extracts a byte range from an XML attribute
 * @param byteRange Attribute that should contain a byte range string "X-Y"
 * @param[out] range A ByteRange structure containing the start and offset of the byte range
 * @returns true if a valid range was found and extracted
 */
bool getByteRange(const porting::XMLAttribute& byteRange, ByteRange& range);

bool getByteRange(const porting::XMLAttribute& byteRange, ByteRange& range) {
    bool result = false;
    porting::string rangeStr = byteRange.valueAsString();
    if(!rangeStr.empty()) {
        size_t dash = rangeStr.find("-");
        if(dash > 0 && dash < rangeStr.size()-1) {
            abr_uint64_t beginNum = porting::lexical_cast<int>(rangeStr.substr(0,dash));
            abr_uint64_t endNum = porting::lexical_cast<int>(rangeStr.substr(dash+1));
            if(beginNum < endNum) {
                range.setOffset(beginNum);
                range.setLength(endNum-beginNum+1);
                result = true;
            }
        }
    }
    return result;
}

DashSegmentBase::DashSegmentBase(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo)
    : DashSegmentInfo(period, node, parentSegmentInfo) {
    // set indexRangeExact flag
    // When set to 'true' specifies that for all Segments in the Representation,
    // the data outside the prefix defined by @indexRange contains the data needed to
    // access all access units of all media streams syntactically and semantically.
    porting::XMLAttribute indexRangeExact = node.findAttribute(constants::attrNameIndexRangeExact);
    if(!indexRangeExact.empty()) {
        m_indexRangeExact = indexRangeExact.valueAsBool();
    }

    // Get indexRange attribute, if it fails try to get a URI
    porting::XMLAttribute indexRange = node.findAttribute(constants::attrNameIndexRange);
    if(!getByteRange(indexRange, m_indexRange)) {
        LOG_MESSAGE("Failed to get indexRange. Try to get the URI to a separate index file");
        // Parse RepresentationIndex as available
        porting::XMLNode representationIndex = node.findChild(constants::nodeNameRepresentationIndex, constants::xmlns, porting::XmlNsCaseInsensitive);
        if(!representationIndex.empty()) {
            porting::XMLAttribute sourceUrl = representationIndex.findAttribute(constants::attrNameSourceURL);
            if(!sourceUrl.empty()) {
                m_representationIndexURL = sourceUrl.valueAsString();
            }
        }
    }

    // Parse Initialisation element
    porting::XMLNode initNode = node.findChild(constants::nodeNameInitialization, constants::xmlns, porting::XmlNsCaseInsensitive);
    if(!initNode.empty()) {
        porting::XMLAttribute sourceUrl = initNode.findAttribute(constants::attrNameSourceURL);
        if(!sourceUrl.empty()) {
            m_initURL = sourceUrl.valueAsString();
        }
        // If failed to get URL, try getting range
        if(m_initURL.empty()) {
            porting::XMLAttribute initRange = initNode.findAttribute(constants::attrNameRange);
            if(!initRange.empty()) {
                if(!getByteRange(initRange, m_initRange)) {
                    LOG_ERROR("Failed to get initRange from Initialisation node");
                }
            }
        }
    }

    if(m_initURL.empty() && !m_initRange.isValid()) {
        // We've failed to get any hint for init boxes so try default init range calculated using indexRange
        if(m_indexRange.isValid() && m_indexRange.getOffset() > 1) {
            m_initRange.setOffset(0);
            m_initRange.setLength(m_indexRange.getOffset());
            LOG_MESSAGE("Set default init range from 0-" + porting::lexical_cast<porting::string>(m_indexRange.getOffset()-1));
        } else {
            LOG_ERROR("Unable to set init range");
        }
    }

    bool isInitLocationReady = !m_initURL.empty() || m_initRange.isValid();
    bool isIndexLocationReady = !m_representationIndexURL.empty() || m_indexRange.isValid();
    if(isInitLocationReady && isIndexLocationReady) {
        // As base URL is given, we can assume there is at least one segment.
        // This is not beautiful but easy trick to keep the other logic
        setSegmentCount(1);
    } else {
         LOG_ERROR("SegmentBase is incorrect.");
    }
}

DashSegmentBase::SegmentInfoType DashSegmentBase::getType() const {
    return SEGMENT_INFO_BASE;
}

ByteRangeUri DashSegmentBase::generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const {
    ByteRangeUri uri;
    // Check we have data to support this request
    if (segmentRequestInfo.segmentIndex < m_sampleIndex.size()) {
        // Get the URI at the correct index
        uri.setRelativeUri(Uri(segmentRequestInfo.baseUrl));
        uri.setByteRange(m_sampleIndex[segmentRequestInfo.segmentIndex].byteRange);
        valid = true;
    } else {
        LOG_ERROR("DashSegmentBase - Unable to retrieve a segment uri for segment index " +
                  porting::lexical_cast<porting::string>(segmentRequestInfo.segmentIndex));
    }

    return uri;
}

ByteRangeUri DashSegmentBase::generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const {
    ByteRangeUri uri;
    if (!m_initURL.empty()) {
        // Get the segment url list
        uri.setRelativeUri(Uri(UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_initURL)));
    } else {
        if(m_initRange.isValid()) {
            // byterange
            uri.setRelativeUri(Uri(segmentRequestInfo.baseUrl));
            uri.setByteRange(m_initRange);
        }
    }
    return uri;
}

ByteRangeUri DashSegmentBase::generateIndexURI(const SegmentRequestInfo &segmentRequestInfo) const {
    ByteRangeUri uri;
    if(!m_representationIndexURL.empty()) {
        uri.setRelativeUri(Uri(UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, m_representationIndexURL)));
    } else {
        if(m_indexRange.isValid()) {
            // byterange
            uri.setRelativeUri(Uri(segmentRequestInfo.baseUrl));
            uri.setByteRange(m_indexRange);
        }
    }
    return uri;
}

bool DashSegmentBase::setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment) {
    bool result = false;
    uint64_t segmentSize = indexSegment->size();
    if (segmentSize > 0) {
        const uint8_t* segmentBlock = reinterpret_cast<uint8_t*>(&(indexSegment->front()));
        if (iso14496_12::IsoBmffBox::isValidBox(segmentBlock, segmentSize, "sidx")) {
            // Check the size of the vector matches to the size in the bmff header.
            // This is not the best way to check the validity, but BmffParser crashes when the input is broken.
            // The one of the test vector from Qualcomm has wrong index range in the mpd.
            // http://dash.edgesuite.net/dash264/TestCasesHD/1a/qualcomm/1/MultiRate.mpd
            // So we need to reject it here.
            iso14496_12::IsoBmffFragment bmffFragment;
            bmffFragment.addBuffer(segmentBlock, segmentSize);
            bmffFragment.parseFragment();
            iso14496_12::Sidx* sidx = bmffFragment.getFirstBoxWithName<iso14496_12::Sidx>("sidx");
            if (sidx && sidx->getBoxState() == iso14496_12::BOX_VALID) {
                // Prepare a vector to collect TimelineS
                porting::vector<TimelineS> timeline;
                // Clear the sample list
                m_sampleIndex.clear();
                m_sampleIndex.reserve(sidx->getSampleCount());
                // Set initial variables
                SampleInfo info;
                uint32_t sampleSize = 0;
                uint64_t startOffset = m_indexRange.getNextStart() + sidx->getFirstOffset();
                // Rebuilt the sample list
                for (uint32_t i = 0; i < sidx->getSampleCount(); ++i) {
                    // Read info from sidx box
                    sidx->sampleSize(i, sampleSize, info.type);
                    sidx->sampleDuration(i, info.duration, info.type);

                    info.byteRange.setOffset(startOffset);
                    info.byteRange.setLength(sampleSize);
                    // insert the structure to sample list
                    m_sampleIndex.push_back(info);
                    startOffset += sampleSize;

                    // Update timeline vector
                    if (timeline.empty()) {
                        TimelineS t;
                        t.time = 0;
                        t.duration = info.duration;
                        t.repeat = 0;
                        timeline.push_back(t);
                    } else {
                        TimelineS& last = timeline.back();
                        if (last.duration != info.duration) {
                            // duration is different. add new entry
                            TimelineS t;
                            t.time = last.time + last.duration * (last.repeat + 1);
                            t.duration = info.duration;
                            t.repeat = 0;
                            timeline.push_back(t);
                        } else {
                            // The same duration is repeated. just update last one
                            last.repeat++;
                        }
                    }
                }
                if (!m_sampleIndex.empty()) {
                    setTimescale(sidx->getTimescale());
                    setSegmentCount(sidx->getSampleCount());
                    swapTimeLine(timeline); // vector will be swapped so never use it again after this!
                    LOG_MESSAGE("Received sidx segment - got " + porting::lexical_cast<porting::string>(sidx->getSampleCount()) + " segments");
                    result = true;
                }
            }
        } else {
            LOG_ERROR("Received sidx segment is broken. The indexRange attribute of SegmentBase in MPD might be wrong.");
        }
    } else {
        LOG_ERROR("Received sidx segment is empty. The indexRange attribute of SegmentBase in MPD might be wrong.");
    }
    return result;
}

bool DashSegmentBase::isIndexSegmentReady() const {
    // Index segment is not applicable here
    return !m_sampleIndex.empty();
}

bool DashSegmentBase::isValid() const {
    return true;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT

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

#include "DashSegmentTemplate.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "PortableObjectsXML.h"
#include "UriCombine.h"

namespace abr {

namespace dash {

// String replacements
const porting::string DashSegmentTemplate::m_replaceDollars = "$$";
const porting::string DashSegmentTemplate::m_replaceValueDollars = "$";
const porting::string DashSegmentTemplate::m_replaceRepresentationID = "$RepresentationID$";

// Numeric replacements
const porting::string DashSegmentTemplate::m_replaceNumber = "$Number";
const porting::string DashSegmentTemplate::m_replaceBandwidth = "$Bandwidth";
const porting::string DashSegmentTemplate::m_replaceTime = "$Time";

bool DashSegmentTemplate::replace(const porting::string &input, const porting::string &search, const porting::uint64_t replace, porting::string& output) {
    // Initialise the result string
    output = "";

    bool error = false;
    if (input.empty()) {
        return true;
    }
    size_t searchPos = 0;
    while (searchPos != porting::string::npos) {
        size_t previousSearchPos = searchPos;
        searchPos = input.find(search, searchPos);
        if (searchPos != porting::string::npos) {
            output += input.substr(previousSearchPos, searchPos - previousSearchPos);
            if (search != m_replaceDollars && search != m_replaceRepresentationID) {
                // Only the identifiers below are allowed to have format tag
              size_t formatTagStart = input.find('%', searchPos + search.size());
              size_t dollarTagEnd = input.find('$', searchPos + search.size());
                if (formatTagStart == searchPos + search.size()) {
                    // next symbol is '%'
                    size_t formatTagZero = input.find('0', formatTagStart + 1);
                    if (formatTagZero != porting::string::npos) {
                        // There is %0
                        size_t formatTagEnd = input.find('d', formatTagZero + 1);
                        if (formatTagEnd != porting::string::npos) {
                            porting::string widthStr(input.substr(formatTagZero + 1, formatTagEnd - formatTagZero - 1));
                            int width = !widthStr.empty() ? atoi(widthStr.c_str()) : 0;
                            if (width >= 0 && width <= 1000) {
                                size_t dollarEnd = input.find('$', formatTagEnd + 1);
                                if (dollarEnd == formatTagEnd + 1) {
                                    porting::string format = porting::string("%0") + porting::lexical_cast<porting::string>(width) + porting::string("llu");
                                    char buf[1001];
                                    porting::abr_sprintf(buf, format.c_str(), replace);
                                    output += buf;

                                    // continue to the next occurrence of search
                                    searchPos = dollarEnd + 1;
                                }
                                else {
                                    // There is no '$' after tag format
                                    error = true;
                                    break;
                                }
                            }
                            else {
                                // Invalid width
                                error = true;
                                break;
                            }
                        }
                        else {
                            // There is "%0" but not 'd'
                            error = true;
                            break;
                        }
                    }
                    else {
                        // There is '%' but not '0'
                        error = true;
                        break;
                    }
                }
                else if ((formatTagStart == porting::string::npos) || (formatTagStart > dollarTagEnd)) {
                    // There is no tag format, so next symbol must be '$'
                    size_t dollarEnd = input.find('$', searchPos + search.size());
                    if (dollarEnd == searchPos + search.size()) {
                        output += porting::lexical_cast<porting::string>(replace);
                        searchPos = dollarEnd + 1;
                    }
                    else {
                        // There is no tag format and next symbol is not '$'
                        error = true;
                        break;
                    }
                }
            }
        }
        else {
            // There is no other occurrence of search
            output += input.substr(previousSearchPos, input.size() - previousSearchPos);
        }
    }

    return !error;
}

DashSegmentTemplate::DashSegmentTemplate(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo)
    : DashSegmentInfo(period, node, parentSegmentInfo) {

    // Retrieve the SegmentTemplate@media value
    porting::XMLAttribute attr = node.findAttribute(constants::attrNameMedia);
    if (!attr.empty()) {
        if (areIdentifiersValid(attr.valueAsString())) {
            m_media = attr.valueAsString();
        }
    }

    // Retrieve the SegmentTemplate@initialization value
    attr  = node.findAttribute(constants::attrNameInitialization) ;
    if (!attr.empty()) {
        if (isInitializationValid(attr.valueAsString())) {
            m_initialization = attr.valueAsString();
        }
    } else {
        // Retrieve the SegmentTemplate.Initialization value
        porting::XMLNode nodeInit = node.findChild(constants::nodeNameInitialization, constants::xmlns, porting::XmlNsCaseInsensitive);
        if (!nodeInit.empty()) {
            // Find the Initialization@sourceURL attribute
            porting::XMLAttribute attrSourceURL = nodeInit.findAttribute(constants::attrNameSourceURL);
            if (!attrSourceURL.empty()) {
                if (isInitializationValid(attrSourceURL.valueAsString())) {
                    m_initialization = attrSourceURL.valueAsString();
                }
            }
        }
    }

    // At this point the DashSegmentInfo constructor may already have setup m_segmentCount through a segmentTimeline construct
    // but if it hasn't we now have an opportunity to work out the segment count
    if (getTimeline().empty()) {
        porting::uint64_t timescale = getSegmentInfoItem(SEGMENT_INFO_TIMESCALE);
        // To work out segment count we need period duration and average duration of each segment
        porting::uint64_t periodDurationTimeScale = (period->getDuration() * timescale) / MILLISECONDS_IN_SECOND;
        porting::uint64_t averageSegmentDurationTimeScale = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        if (periodDurationTimeScale && averageSegmentDurationTimeScale) {
            const unsigned int segmentCount = static_cast<unsigned int>(periodDurationTimeScale / averageSegmentDurationTimeScale);
            const porting::uint64_t remainingDuration = periodDurationTimeScale - (segmentCount * averageSegmentDurationTimeScale);
            // count smaller last segment, as long as it is big enough, assumes segment duration is accurate
            setSegmentCount(segmentCount + (remainingDuration > ((timescale*50)/MILLISECONDS_IN_SECOND) ? 1 : 0));
        }
    }
}

DashSegmentTemplate::SegmentInfoType DashSegmentTemplate::getType() const {
    return SEGMENT_INFO_TEMPLATE;
}
    
porting::string DashSegmentTemplate::getMedia() const {
    
    porting::string media; 
    
    // Return my media attribute if it is known, or if I don't have a parent SegmentInfo object
    if ( (!m_media.empty()) || 
         (getParentSegmentInfo().get() == 0) ||
         (getParentSegmentInfo()->getType() != SEGMENT_INFO_TEMPLATE) ) {
        media = m_media;
    } else {
        // Otherwise return query my parent SegmentInfo
        media = static_cast<const DashSegmentTemplate*>(getParentSegmentInfo().get())->getMedia();
    }

    return media;
}

ByteRangeUri DashSegmentTemplate::generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const {

    // Initialise the return string
    porting::string uri = getMedia();

    // The order in which we replace the identifiers follows 
    // the reference client implementation for the playback of MPEG DASH.
    const porting::uint64_t count = getSegmentInfoItem(SEGMENT_INFO_SEGMENT_COUNT);
    const porting::uint64_t countUnaligned = getSegmentInfoItem(SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED);

    // Replace any $Number$ occurances in the media string
    const porting::uint64_t number =
        getSegmentInfoItem(SEGMENT_INFO_START_NUMBER)
        + static_cast<porting::uint64_t>(segmentRequestInfo.segmentIndex)
        - ((count > countUnaligned) ? (count - countUnaligned) : 0);

    porting::string output;
    if (replace(uri, m_replaceNumber, number, output)) {
        uri = output;
    }

    porting::pair<TimeAndDuration, porting::uint64_t> tnd = getTimeAndDurationOfSegmentIndex(segmentRequestInfo.segmentIndex);
    valid = tnd.first.valid;

    // Get the timeline (if there is one) and check it contains enough segments to perform a replace
    // const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (replace(uri, m_replaceTime, tnd.first.time, output)) {
        uri = output;
    }

    // Replace any $Bandwidth$ occurances in the media string
    const porting::uint64_t bandwidth = segmentRequestInfo.bandwidth;
    if (replace(uri, m_replaceBandwidth, bandwidth, output)) {
        uri = output;
    }

    // Replace any $RepresentationID$ occurances in the media string
    uri = porting::replace_all_copy(uri, m_replaceRepresentationID, segmentRequestInfo.representationID); 

    // Replace any $$ occurances in the media string
    uri = porting::replace_all_copy(uri, m_replaceDollars, m_replaceValueDollars);

    // If the URI is not absolute then we need to add on the baseURL
    uri = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, uri);

    // Set to relative URI
    ByteRangeUri byteRangeUri;
    byteRangeUri.setRelativeUri(Uri(uri));

    if (!tnd.first.valid) {
        LOG_LOW("Possible filler segment of " + porting::lexical_cast<porting::string>(tnd.first.duration) + "(ts units) - >  " +
                porting::lexical_cast<porting::string>(tnd.first.valid) + " -> " + byteRangeUri.getRelativeUri().toString());
    }

    return byteRangeUri;
}

ByteRangeUri DashSegmentTemplate::generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const {
    porting::string uri;

    if (!m_initialization.empty()) {
        uri = m_initialization;
        // Replace any $RepresentationID$ occurances in the init string
        uri = porting::replace_all_copy(uri, m_replaceRepresentationID, segmentRequestInfo.representationID);
        // Replace any $Bandwidth$ occurances in the media string
        const porting::uint64_t bandwidth = segmentRequestInfo.bandwidth;
        porting::string output;
        if (replace(uri, m_replaceBandwidth, bandwidth, output)) {
            uri = output;
        }

        // If the URI is not absolute then we need to add on the baseURL
        uri = UriCombine::concatenateURIs(segmentRequestInfo.baseUrl, uri);
    }

    // Set to relative URI
    ByteRangeUri byteRangeUri;
    byteRangeUri.setRelativeUri(Uri(uri));
    return byteRangeUri;
}

ByteRangeUri DashSegmentTemplate::generateIndexURI(const SegmentRequestInfo &segmentRequestInfo) const {
    // Do not support external indexing
    return ByteRangeUri();
}

bool DashSegmentTemplate::setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment) {
    // Do not support external indexing
    return false;
}

bool DashSegmentTemplate::isIndexSegmentReady() const {
    // Index segment is not applicable here
    return true;
}

bool DashSegmentTemplate::isInitializationValid(const porting::string& initialization) const {
    bool valid = true;
    if (initialization.find(m_replaceNumber) != porting::string::npos ||
        initialization.find(m_replaceTime) != porting::string::npos) {
        valid = false;
    }

    return valid;
}

bool DashSegmentTemplate::areIdentifiersValid(const porting::string& media) const {
    if (media.empty()) {
        return false;
    }

    bool numberExists = (media.find(m_replaceNumber) != porting::string::npos);
    bool timeExists = (media.find(m_replaceTime) != porting::string::npos);

    if (numberExists && timeExists) {
        // Spec: "Either $Number$ or $Time$ may be used but not both at the same time."
        LOG_WARNING("Even though coexistence of $TIME$ and $NUMBER$ is not allowed by DASH spec, being less restrictive here");
    }

    // Check these identifiers now left to right
    const porting::list<porting::string> identifiersToCheck = 
        porting::list_of<porting::string>(m_replaceDollars)(m_replaceRepresentationID)(m_replaceBandwidth)(m_replaceNumber)(m_replaceTime);
    
    bool valid = true;
    size_t dollarStart = 0;
    while (dollarStart != porting::string::npos) {
        // Find next $
        dollarStart = media.find('$', dollarStart);
        if (dollarStart != porting::string::npos) {
            porting::string identifier;
            // Check if next identifier is m_replaceDollars
            if(media.find(m_replaceDollars, dollarStart) == dollarStart) {
                identifier = m_replaceDollars;
            }
            // Check if next identifier is m_replaceRepresentationID
            if(media.find(m_replaceRepresentationID, dollarStart) == dollarStart) {
                identifier = m_replaceRepresentationID;
            }
            // Check if next identifier is m_replaceBandwidth
            if(media.find(m_replaceBandwidth, dollarStart) == dollarStart) {
                identifier = m_replaceBandwidth;
            }
            // Check if next identifier is m_replaceNumber
            if(media.find(m_replaceNumber, dollarStart) == dollarStart) {
                identifier = m_replaceNumber;
            }
            // Check if next identifier is m_replaceTime
            if(media.find(m_replaceTime, dollarStart) == dollarStart) {
                identifier = m_replaceTime;
            }
            if (!identifier.empty()) {
                if (identifier != m_replaceDollars && identifier != m_replaceRepresentationID) {
                    // Only the identifiers below are allowed to have format tag
                    size_t formatTagStart = media.find('%', dollarStart + identifier.size());
                    size_t endOfIdentifier = media.find('$', dollarStart + 1);
                    if( formatTagStart != porting::string::npos && formatTagStart > endOfIdentifier ) {
                        //continue to the next identifier
                        dollarStart = endOfIdentifier + 1;
                   
                    } else if (formatTagStart == dollarStart + identifier.size()) {
                        // next symbol is '%'
                        size_t formatTagZero = media.find('0', formatTagStart + 1);
                        if (formatTagZero == porting::string::npos) {
                            // There is '%' but not '0'. Format tag should be %0[width]d
                            valid = false;
                            break;
                        }
                        else {
                            // There is %0
                            size_t formatTagEnd = media.find('d', formatTagZero + 1);
                            if (formatTagEnd == porting::string::npos) {
                                // There is %0 but not 'd'. Format tag should be %0[width]d
                                valid = false;
                                break;
                            }
                            else {
                                porting::string widthStr(media.substr(formatTagZero + 1, formatTagEnd - formatTagZero - 1));
                                int width = atoi(widthStr.c_str());
                                if (width < 0) {
                                    // width must be unsigned integer
                                    valid = false;
                                    break;
                                }
                                else if (width > 1000) {
                                    // internal requirement
                                    valid = false;
                                    break;
                                }
                                else {
                                    size_t dollarEnd = media.find('$', formatTagEnd + 1);
                                    if (dollarEnd != formatTagEnd + 1) {
                                        valid = false;
                                        break;
                                    }
                                    else {
                                        // continue to the next identifier
                                        dollarStart = dollarEnd + 1;
                                    }
                                }
                            }
                        }
                    }
                    else if (formatTagStart == porting::string::npos) {
                        // There is no tag format, so next symbol must be '$'
                        size_t dollarEnd = media.find('$', dollarStart + identifier.size());
                        if(dollarEnd != dollarStart + identifier.size()) {
                            valid = false;
                            break;
                        }
                        else {
                            dollarStart = dollarEnd + 1;
                        }
                    }
                    else {
                        // '%' is found elsewhere
                        valid = false;
                        break;
                    }
                }
                else if(identifier == m_replaceDollars || identifier == m_replaceRepresentationID) {
                    // identifier is either m_replaceDollars or m_replaceRepresentationID
                    dollarStart += identifier.size();
                }
            }
            else {
                // There is a dollar without identifier. Will continue.
                valid = false;
                break;
            }
        }
    }

    return valid;
}

bool DashSegmentTemplate::isValid() const {
    return areIdentifiersValid(m_media) && isInitializationValid(m_initialization);
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif

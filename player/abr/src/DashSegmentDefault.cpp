/*
 * Copyright (c) 2016: NDS Limited 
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

#include "DashSegmentDefault.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashPeriod.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace abr {

namespace dash {


DashSegmentDefault::DashSegmentDefault(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo)
    : DashSegmentInfo(period, node, parentSegmentInfo) {
    // There can be representations without any segment information. For example TTML representation will be a single xml file.
    // In order to process these representation default segment has to be added with segment count as 1 
    setSegmentCount(1);
    
}

DashSegmentDefault::SegmentInfoType DashSegmentDefault::getType() const {
    // By default return segment info none.
    return SEGMENT_INFO_NONE; 
}
    
ByteRangeUri DashSegmentDefault::generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const {
    ByteRangeUri uri;
    // Check we have data to support this request
    uri.setRelativeUri(Uri(segmentRequestInfo.baseUrl));
    valid = true;
    return uri;
}

ByteRangeUri DashSegmentDefault::generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const {
    ByteRangeUri uri;
    // By default there is no Init URI
    return uri;
}

ByteRangeUri DashSegmentDefault::generateIndexURI(const SegmentRequestInfo &segmentRequestInfo) const {
    ByteRangeUri uri;
    // By default there is no Index URI
    return uri;
}

bool DashSegmentDefault::setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment) {
    bool result = false;
    // Return false as there is no index segment.
    return result;
}

bool DashSegmentDefault::isIndexSegmentReady() const {
    // By deafult return true as there is no need of index segemnt to start download.
    return true;
}

bool DashSegmentDefault::isValid() const {
    return true;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT

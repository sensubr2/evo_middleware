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
#ifndef DASHSEGMENTBASE_H
#define DASHSEGMENTBASE_H

#include "AbrCommon.h"
#include "DashSegmentInfo.h"
#include "ByteRangeUri.h"

namespace abr {

namespace porting {
    class XMLNode;
}

namespace dash {

/**
 * A class to implement segment functionality the way SegmentList does it...
 */
class DashSegmentBase : public DashSegmentInfo {

public:
    /**
     * Constructor
     * @param period The parent DashPeriod
     * @param node The SegmentList node
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     */
    DashSegmentBase(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo);
    
     /**
     * Return the type of this SegmentInfo object
     * @return The segmentInfo type
     */
    virtual SegmentInfoType getType() const;
    
    /**
     * Generate a URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrieved
     */
    virtual ByteRangeUri generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const;

    /**
     * Generate a URI for the Initialization segment given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    virtual ByteRangeUri generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Generate a URI to download the index box (sidx)
     * @param segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrived
     */
    virtual ByteRangeUri generateIndexURI(const SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Populate the sample index and the timeline from the sidx box
     * Additionally segment count and timescale will be also updated.
     * This function only works if there is no sample index.
     * @param[in] indexSement The raw bytes containing sidx
     * @return True if sample index is properly created with the given sidx
     */
    virtual bool setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment);
    /**
     * Check if the sample index has been already created which means that 
     * media segment urls are also available.
     * @return True if index segment is ready
     */
    virtual bool isIndexSegmentReady() const;

    /**
     * @return true if it is valid
     */
    virtual bool isValid() const;
private:
    /// Friend relationship for the further inpection in UnitTest
    friend class DashSegmentBaseTestFriend;
    /// Init segment range
    ByteRange m_initRange;
    /// Representation index range
    ByteRange m_indexRange;
    /// Represenation index URL. Only exists when no index-range is set
    porting::string m_representationIndexURL;
    /// Init segment URL. Only exists when no init-range is set
    porting::string m_initURL;
    /// indexRangeExact attribute value. Currently no usecase is defined.
    Primitive<bool, false> m_indexRangeExact;

    /// Object to hold information from Sidx
    struct SampleInfo {
        uint32_t type;
        uint32_t duration;
        ByteRange byteRange;
    };
    /// List of SampleInfo. Index of the vector matches to the sample index.
    porting::vector<SampleInfo> m_sampleIndex;
};

} // namespace dash

} // namespace abr

#endif

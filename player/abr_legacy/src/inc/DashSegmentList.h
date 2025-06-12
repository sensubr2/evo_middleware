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
#ifndef DASHSEGMENTLIST_H
#define DASHSEGMENTLIST_H

#include "AbrCommon.h"
#include "DashSegmentInfo.h"

namespace legacy_abr {

namespace porting {
    class XMLNode;
}

namespace dash {

/**
 * A class to implement segment functionality the way SegmentList does it...
 */
class DashSegmentList : public DashSegmentInfo {

public:

    /**
     * Structure to contain SegmentURL info
     */
    struct SegmentURL {

        /// The value of SegmentURL@media (which is the URL of the segment)
        porting::string m_media;
    };
    
    /**
     * Constructor
     * @param period The parent DashPeriod
     * @param node The SegmentList node
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     */
    DashSegmentList(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo);
    
     /**
     * Return the type of this SegmentInfo object
     * @return The segmentInfo type
     */
    virtual SegmentInfoType getType() const;
    
    /**
     * Locate the SegmentURL list by querying this level, then higher levels
     * @return A reference to the SegmentURL list
     */
    const porting::vector<SegmentURL> &getSegmentUrlList() const;
    
    /**
     * Generate a URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrieved
     */
    virtual porting::string generateURI(const SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Generate a URI for the Initialization segment given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    virtual porting::string generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const;

private:

    /// A vector of all SegmentURIs in the SegmentList
    porting::vector<SegmentURL> m_segmentList;

    /// Dash Initialization Segment if any
    porting::string m_initialization;
};

} // namespace dash

} // namespace legacy_abr

#endif

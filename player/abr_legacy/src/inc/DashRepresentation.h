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
#ifndef DASHREPRESENTATION_H
#define DASHREPRESENTATION_H

#include "AbrCommon.h"
#include "DashCommon.h"
#include "PortableObjectsXML.h"
#include "Primitive.h"

namespace legacy_abr {

namespace dash {

// Forward declarations
class DashSegmentInfo;
class DashAdaptationSet;
struct SegmentRequestInfo;

/**
 * A structure to identify a Representation
 */
struct RepresentationID : public NotAllocatable{

    /// The id of the representation as stated in the DASH xml
    porting::string m_id;

    // The bandwidth of the representation as stated in the DASH xml
    Primitive<porting::uint64_t> m_bandwidth;
};
    
/**
 * A class to wrap a Period in the MPD
 */
class DashRepresentation : public DashCommon, public Allocatable {

public:

    /**
     * Construct from the associated xml node
     * @param nodeRepresentation The associated xml node
     */
    DashRepresentation(const DashAdaptationSet *const dashAdaptationSet, const porting::XMLNode &nodeRepresentation);

    /**
     * Test this representation set matches specified criteria
     * @param representationID The identifying criteria for the Representation
     */
    bool operator==(const RepresentationID &representationID) const;
    
    /**
     * Return the count of segments in this representation
     * @return the number of segments found
     */
    unsigned int getSegmentCount() const;

    /**
     * Return the segment info that is relevent to this representation (searches UP the tree from this point)
     * @return the segment info 
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo() const;

    /**
     * Fill in the subChannel details
     * @param[in] subChannel: subChannel structure to hold certain representation details
     */
    void getSubChannelDetails(DEPRECATED_ABR_SUBCHANNEL_DETAIL &subChannel) const;

    /**
     * Find the segment info given the SegmentRequest data
     * @param segmentRequestInfo Contains information about the required segment
     * @return A pointer to the relevent SegmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo(SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Construct the base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Populate a DASH doc with all the details from this Representation element
     * @param parentNode The parent AdaptationSet node in the doc
     */
    void populateDashDoc(porting::XMLNode &adaptationSet) const;

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

private:

    /**
     * Retrieve an attribute that may be found either at the Representation or AdaptationSet level
     * @param nodeRepresentation The xml node corresponding to this Representation
     * @param attrName The attribute we are looking for
     * @return The xml attribute in question
     */
    porting::XMLAttribute getCommonAttribute(const porting::XMLNode &nodeRepresentation, const porting::string &attrName) const;

    /// My parent adaptation set
    const DashAdaptationSet *const m_dashAdaptationSet;

    /// Any SegmentInfo residing at this level
    porting::shared_ptr<DashSegmentInfo> m_dashSegmentInfo;

    /// The value of Representation@id 
    porting::string m_id;

    /// The value of Representation@bandwidth (kbps)
    Primitive<porting::uint64_t> m_bandwidth;

    /// The value of Representation@width
    Primitive<unsigned int> m_width;

    /// The value of Representation@height
    Primitive<unsigned int> m_height;
};

} // namespace dash

}    // namespace legacy_abr

#endif

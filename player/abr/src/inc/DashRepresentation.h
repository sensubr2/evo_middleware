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

namespace abr {

namespace dash {

// Forward declarations
class DashSegmentInfo;
class DashAdaptationSet;
struct SegmentRequestInfo;
class GhostRepresentation;
class GhostSegmentInfo;

/**
 * A structure to identify a Representation
 */
struct RepresentationID : public NotAllocatable{

    /// The id of the representation as stated in the DASH xml
    porting::string m_id;

    // The bandwidth of the representation as stated in the DASH xml
    Primitive<porting::uint64_t> m_bandwidth;

    //Width * height of this representation  as stated in DASH xml
    Primitive<porting::uint64_t> m_pixelCount;
    //Internal id assigned to this representation during parsing MPD
    Primitive<int> m_internalId;
    //Codec associated with this representation in the MPD
    porting::string m_codecs;
    
    porting::string toString() {
        return m_id + ":" + porting::lexical_cast<porting::string>(m_bandwidth) + ":" + porting::lexical_cast<porting::string>(m_pixelCount) + ":" + m_codecs;
    }
};
    
/**
 * A class to wrap a Period in the MPD
 */
class DashRepresentation : public DashCommon, public Allocatable {
    friend class GhostRepresentation;
public:

    /**
     * Construct from the associated xml node
     * @param nodeRepresentation The associated xml node
     */
    DashRepresentation(const DashAdaptationSet *const dashAdaptationSet, const porting::XMLNode &nodeRepresentation);

    /**
     * See if there is any data from the tbdRepresentation 'to be dead representation' that we will want to keep
     * @param[in] tbdRepresentation The equivilant representation that will soon me replaced
     */
    void align(porting::shared_ptr<DashRepresentation> tbdRepresentation);

    /**
     * Test this representation set matches specified criteria
     * @param representationID The identifying criteria for the Representation
     */
    bool operator==(const RepresentationID &representationID) const;

    /**
      * @return a variable of structure of RepresentationID. This variable has
      * same internal Id, bandwidth, pixel count, representation id and codec
      * as this representation
      */
    RepresentationID getMatchingId() const;
    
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
     * Return a contentType string - if populated
     * @return any contentType string associated with this representationSet.
     */
    const porting::string &getMimeType() const;

    /**
     * Fill in the subChannel details
     * @param[in] subChannel: subChannel structure to hold certain representation details
     */
    void getSubChannelDetails(ABR_SUBCHANNEL_DETAIL &subChannel) const;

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
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

    /**
     * @return The bitrate of this representation
     */
    uint64_t getBitrate() const;

    /**
     * @return The codec of this representation
     */
    porting::string getCodec() const;

    /**
     * @return The number of pixels for this representation
     */
    uint64_t getPixelCount() const;

    /**
      * Assign a generated internal id to this representation
      * @param id to be assigned to this representation
      */
    void assignInternalId(int id);
    /**
      * @return interl id assigned to this representation
      */
    int getInternalId() const;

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

    /// The value of Representation@codecs
    porting::string m_codecs;

    /// The value of Representation@width
    Primitive<unsigned int> m_width;

    /// The value of Representation@height
    Primitive<unsigned int> m_height;

    /// The value of Representation@mimeType
    porting::string m_mimeType;

    Primitive<int> m_internalId;
};

/**
 * A ghost Representation, containing the SegmentInfo copied from a live Representation
 */
class GhostRepresentation : public Allocatable
{
public:
    /**
     * Copies the details from a Representation and adds them to this object
     * @param representation DashRepresentation to extract details from
     */
    GhostRepresentation(const DashRepresentation& representation);
    GhostRepresentation(const GhostRepresentation& representation);

    /**
     * Merges the details from a Representation with this object
     * @param representation DashRepresentation to extract details from
     */
    void copyDetailsFromRepresentation(const DashRepresentation& representation);
    
    /**
     * Merges the details from a GhostRepresentation with this object
     * @param ghostRepresentation GhostRepresentation to extract details from
     */
    void copyDetailsFromRepresentation(const GhostRepresentation& ghostRepresentation);

    /**
     * Setup a RepresentationID capable of matching this
     * GhostRepresentation exactly.
     */
    RepresentationID getMatchingId() const;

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
    porting::shared_ptr<GhostSegmentInfo> getSegmentInfo() const;

    /**
     * Access function for m_bandwidth
     */
    uint64_t getBitrate() const;

private:
    /// Any SegmentInfo residing at this level
    porting::shared_ptr<GhostSegmentInfo> m_dashSegmentInfo;

    /// The value of Representation@id 
    porting::string m_id;

    /// The value of Representation@bandwidth (kbps)
    Primitive<porting::uint64_t> m_bandwidth;

    /// The value of Representation@codecs
    porting::string m_codecs;

    /// The value of Representation@width
    Primitive<unsigned int> m_width;

    /// The value of Representation@height
    Primitive<unsigned int> m_height;

    /// The value of Representation@mimeType
    porting::string m_mimeType;
};

} // namespace dash

}    // namespace abr

#endif

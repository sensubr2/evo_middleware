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
#ifndef DASHADAPTATIONSET_H
#define DASHADAPTATIONSET_H

#include "AbrCommon.h"
#include "DashCommon.h"
#include "DashAdaptationSetID.h"

namespace legacy_abr {

// Forward declatrations in the porting namesapce
namespace porting {
    class XMLNode;
}

namespace dash {

// Forward declarations
class DashPeriod;
class DashSegmentInfo;
class DashRepresentation;
struct RepresentationID;
struct SegmentRequestInfo;

/**
 * A class to wrap an AdaptationSet in the MPD
 */
class DashAdaptationSet : public DashCommon, public Allocatable {

public:

    /**
     * Construct from the associated xml node
     * @param dashPeriod The containing period of this AdaptationSet
     * @param nodeAdaptationSet The associated xml node
     */
    DashAdaptationSet(DashPeriod *const dashPeriod, const porting::XMLNode &nodeAdaptationSet);

    /**
     * Construct only for the purposes of comparison with an DashAdaptationSetID
     * Does NOT create segment info or any of the child Representation details
     * @param nodeAdaptationSet The associated xml node
     */
    explicit DashAdaptationSet(const porting::XMLNode &nodeAdaptationSet);
     
    /**
     * Test this adaptation set matches specified criteria
     * @param adaptationSetID The identifying criteria for the AdaptationSet
     * @return A flag indicating if this AdaptationSet matches the specified criteria
     */
    bool operator==(const DashAdaptationSetID &adaptationSetID) const;
    
    /**
     * return the Role this AdaptationSet belongs to (if any)
     * @return the Role this AdaptationSet belongs to (if any)
     */
    const porting::string &getRole() const;
    
    /**
     * return the containing period of this AdaptationSet
     * @return the containing period of this AdaptationSet
     */
    DashPeriod *const getPeriod() const;

    /**
     * Gets a list of all the subchannels available in the adaptation set
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Return the segment info that is relevent to this adaptation set (searches UP the tree from this point)
     * @return the segment info 
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo() const;

    /**
     * Find the segment info by searching DOWN the tree given the Representation and SegmentRequest data (searches DOWN the tree from this point)
     * @param representationID The identifying criteria for the Representation we want
     * @param segmentRequestInfo Contains information about the required segment
     * @return A pointer to the relevent SegmentInfo object
     */
    porting::shared_ptr<DashSegmentInfo> getSegmentInfo(const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Construct the full base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const;

    /**
     * Populate a DASH doc with all the details from this AdaptationSet element
     * @param parentNode The parent node in the doc
     */
    void populateDashDoc(porting::XMLNode &parentNode) const;

    /**
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

private:

    /// typedef an iterator to walk through my representations
    typedef porting::vector<porting::shared_ptr<DashRepresentation> >::const_iterator RepresentationIter;
    
    /**
     * Populate my attributes by querying the mpd
     * @param nodeAdaptationSet The AdaptationSet node in the mpd
     */
    void populateAttributes(const porting::XMLNode &nodeAdaptationSet);
    
    /// My parent period
    DashPeriod *const m_dashPeriod;
    
    /// A vector of all adaptation sets in the period
    porting::vector<porting::shared_ptr<DashRepresentation> > m_representations;

    /// Any SegmentInfo residing at this level
    porting::shared_ptr<DashSegmentInfo> m_dashSegmentInfo;

    /// The role of this AdaptationSet (if specified)
    /// There can be several roles applied to an AdaptationSet but for the moment
    /// we can assume there will only be one
    porting::string m_role;

    /// The AdaptationSet@id 
    porting::string m_id;

    /// The AdaptationSet@contentType 
    porting::string m_contentType;

    /// The AdaptationSet@lang 
    porting::string m_lang;
};

} // namespace dash

} // namespace abr

#endif

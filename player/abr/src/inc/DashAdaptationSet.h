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
#include "DashDescriptor.h"

namespace abr {

// Forward declatrations in the porting namesapce
namespace porting {
    class XMLNode;
}

namespace dash {

// Forward declarations
class DashPeriod;
class DashSegmentInfo;
class DashRepresentation;
class DashRoutingInfo;
struct RepresentationID;
struct SegmentRequestInfo;
class GhostAdaptationSet;
class GhostRepresentation;
class GhostSegmentInfo;

template<typename T> RepresentationID reconciledRepresentation(const RepresentationID& inRepID, const porting::vector<porting::shared_ptr<T> >& reps);

/// typedef an iterator to walk through vector of representations.
typedef porting::vector<porting::shared_ptr<DashRepresentation> >::const_iterator RepresentationIter;

/**
 * A class to wrap an AdaptationSet in the MPD
 */
class DashAdaptationSet : public DashCommon, public Allocatable {
    friend class GhostAdaptationSet;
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
     * See if there is any data from the tbdAdaptationSet 'to be dead adaptation set' that we will want to keep
     * @param[in] tbdAdaptationSet The equivilant adaptation set that will soon me replaced
     */
    void align(porting::shared_ptr<DashAdaptationSet> tbdAdaptationSet);

    /**
     * Test this adaptation set matches specified criteria
     * @param adaptationSetID The identifying criteria for the AdaptationSet
     * @return A flag indicating if this AdaptationSet matches the specified criteria
     */
    bool operator==(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Like the operator== except it returns an integer indicating how
     * much of the attributes match the given ID.
     */
    unsigned int proximity(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Provides the identifying criteria for this adaptation set
     * @return The identifying criteria for this AdaptationSet
     */
    DashAdaptationSetID getMatchingId() const;

    /**
     * return the Role this AdaptationSet belongs to (if any)
     * @return the Role this AdaptationSet belongs to (if any)
     */
    porting::vector<porting::shared_ptr<DashDescriptor> > &getRoleDescriptor();

    /**
     * Return the accessibility descriptor of this AdaptationSet
     * @return the accessibility descriptor of this AdaptationSet
     */
    porting::vector<porting::shared_ptr<DashDescriptor> > &getAccessibilityDescriptor();

    /**
     * return the contentType of this AdaptationSet
     * @return the contentType of this AdaptationSet
     */
    const porting::string &getContentType() const;
    
    /**
     * return the Dash trick mode type of this AdaptationSet
     * @return the Dash trick mode type of this AdaptationSet
     */
    ABR_DASH_TRICKMODE_TYPE getTrickModeType() const;

    /**
     * return the ABR_STREAM_TYPE for this AdaptationSet
     * @return the ABR_STREAM_TYPE of this AdaptationSet
     */
    ABR_STREAM_TYPE getStreamType() const;

    /**
     * extractes the ContentFormat of this AdaptationSet
     * @param[out] contentFormat Format of the data within segments on this AdaptationSet
     * @return true if a format was set
     */
    bool getContentFormat(ContentFormat &contentFormat) const;

    /**
     * return the containing period of this AdaptationSet
     * @return the containing period of this AdaptationSet
     */
    DashPeriod *const getPeriod() const;

    /**
     * return the string ID of this adaptationSet
     * @return the string ID of this adaptationSet
     */
    const porting::string getId() const;

    /**
     * Gets a list of all the subchannels available in the adaptation set
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(porting::vector<ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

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
     * @return A flag indicating that this structure seems valid
     */
    bool isValid() const;

    ExtMediaStreamData convertToExtStreamData(SegmentRequestInfo &segmentReqestInfo);

    /**
     * @return A list of all entries in ContentProtection default_KID attribute
     */
    const porting::vector<porting::vector<unsigned char> >& getContentProtectionKeyIds() const;

    /**
     * @return A list of all entries in ContentProtection pssh element
     */
    const porting::vector<porting::vector<char> >& getContentProtectionPsshBoxes() const;

    /**
     * Returns if segment template/base/list is seen at period and adaptation set level
     */
    bool checkIfSegmentInfoAvailable() const;

    /**
      * Returns list of all representations associated with this adaptation set.
      * @param iframeOnly if set to true returns reps with Iframe adaptation sets whose attribute in DashRoutingInfo is updated to true. It defaults to false.
      * @return List of representations wrapped as DashRoutingInfo's.
      */
    porting::vector<DashRoutingInfo> getRepresentationList(bool iframeOnly = false) const;

    /**
      * Assign an internal id to a representation identified to a given representation.
      * @param representationID The identifying criteria for the Representation we want
      * @param id  Internal id to be assigned to.
      */
    void assignInternalId(const RepresentationID& representationID, int id);

    /**
      * Get internal id associated with a given representation
      * @param representationID The identifying criteria for the Representation we want
      * @return internal id of relevant representation
      */
    int getInternalId(const RepresentationID& representationID) const;

    /**
      * @return DRM system ids associated with this adaptation set.
      */
    const porting::vector<porting::string>& getDrmSystemIds() const;
    /**
      * Add a DRM system Id to list.
      * @param ContentProtection@SchemeIdUrl value.
      */
    void addDrmSystemId(porting::vector<unsigned char>);

    /**
     * return the ABR_STREAM_TYPE for this AdaptationSet
     * @return the ABR_STREAM_TYPE of this AdaptationSet
     */
    static ABR_STREAM_TYPE contentTypeToStreamType(const porting::string &contentType);
private:

    /// typedef an iterator to walk through role descriptors
    typedef porting::vector<porting::shared_ptr<DashDescriptor> >::const_iterator DescriptorIter;

    /**
     * Populate my attributes by querying the mpd
     * @param nodeAdaptationSet The AdaptationSet node in the mpd
     */
    void populateAttributes(const porting::XMLNode &nodeAdaptationSet);

    /// Get the media flags associated with the period
    porting::uint32_t getMediaFlags() const;

    /// My parent period
    DashPeriod *const m_dashPeriod;

    /// A vector of all representations in the adaptation set
    porting::vector<porting::shared_ptr<DashRepresentation> > m_representations;

    /// Any SegmentInfo residing at this level
    porting::shared_ptr<DashSegmentInfo> m_dashSegmentInfo;

    /// The role of this AdaptationSet (if specified)
    // A vector of role descriptors in the adaptation set
    porting::vector<porting::shared_ptr<DashDescriptor> > m_roleDescriptor;

    // A vector of accessibility descriptors of this AdaptationSet.
    porting::vector<porting::shared_ptr<DashDescriptor> > m_accessibilityDescriptor;

    /// The AdaptationSet@id
    porting::string m_id;

    /// The AdaptationSet@group
    porting::string m_group;

    /// The AdaptationSet@contentType
    porting::string m_contentType;

    /// The AdaptationSet@lang
    porting::string m_lang;

    /// The AdaptationSet@mimeType
    porting::string m_mimeType;

    porting::string m_codec;

    /// 4cc part of m_codec
    porting::string m_codec4cc;

    /// The ContentProtection@default_KID CENC values
    porting::vector<porting::vector<unsigned char> > m_keyIds;
    /// The ContentProtection@pssh boxes
    porting::vector<porting::vector<char> > m_psshBoxes;
    ///The ContentProtection@schemeIdUri interpreted.
    porting::vector<porting::string> m_drmSystemIds;

    /// Whether the AdaptationSet has property set indicating it is a i-frame adaptation or not
    Primitive<ABR_DASH_TRICKMODE_TYPE, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS> m_dashTrickModeType;

    ///Does adaptation set contain segment list/template/base child element
    bool m_hasSegmentInfo;
};

/**
 * A ghost AdaptationSet, containing the Representations copied from a live AdaptationSet
 */
class GhostAdaptationSet : public Allocatable
{
public:
    /**
     * Copies the Representation details from an adaptation set and adds them to this object
     * @param adaptationSet DashAdaptationSet to extract details from
     */
    GhostAdaptationSet(const DashAdaptationSet& adaptationSet);

    /**
     * Test this adaptation set matches specified criteria
     * @param adaptationSetID The identifying criteria for the AdaptationSet
     * @return A flag indicating if this AdaptationSet matches the specified criteria
     */
    bool operator==(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Like the operator== except it returns an integer indicating how
     * much of the attributes match the given ID.
     */
    unsigned int proximity(const DashAdaptationSetID &adaptationSetID) const;

    /**
     * Merges the Representation details from an adaptation set with this object
     * @param adaptationSet DashAdaptationSet to extract details from
     */
    void copyDetailsFromAdaptationSet(const DashAdaptationSet& adaptationSet);

    /**
     * return the string ID of this adaptationSet
     * @return the string ID of this adaptationSet
     */
    const porting::string &getId() const;

    /**
     * return the contentType of this AdaptationSet
     * @return the contentType of this AdaptationSet
     */
    const porting::string &getContentType() const;
    
    /**
     * return the Dash trick mode type of this AdaptationSet
     * @return the Dash trick mode type of this AdaptationSet
     */
    ABR_DASH_TRICKMODE_TYPE getTrickModeType() const;

   /**
     * Find the segment info by searching DOWN the tree given the Representation and SegmentRequest data (searches DOWN the tree from this point)
     * @param representationID The identifying criteria for the Representation we want
     * @param segmentRequestInfo Contains information about the required segment
     * @return A pointer to the relevent SegmentInfo object
     */
    porting::shared_ptr<GhostSegmentInfo> getSegmentInfo(const RepresentationID &representationID) const;

private:

    /// A vector of all representations in the adaptation set
    porting::vector<porting::shared_ptr<GhostRepresentation> > m_representations;

    /// The AdaptationSet@id
    porting::string m_id;

    /// The AdaptationSet@group
    porting::string m_group;

    /// The AdaptationSet@contentType
    porting::string m_contentType;

    /// The AdaptationSet@lang
    porting::string m_lang;

    /// The AdaptationSet@mimeType
    porting::string m_mimeType;

    /// The AdaptationSet@codecs
    porting::string m_codec;

    /// The AdaptationSet@codecs (4cc) part
    porting::string m_codec4cc;

    /// Identify the trickmode 'video' adaptation set as a separate one in Ghosts.
    Primitive<ABR_DASH_TRICKMODE_TYPE, ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS> m_dashTrickModeType;
};

} // namespace dash

} // namespace abr

#endif

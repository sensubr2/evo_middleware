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
#ifndef DASHSEGMENTINFO_H
#define DASHSEGMENTINFO_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "DashConstants.h"

namespace legacy_abr {

// Forward declarations in the porting namespace
namespace porting {
    class XMLNode;
}

namespace dash {

// Forward declarations
class DashPeriod;
    
/**
 * A structure to hold segment request info
 */
struct SegmentRequestInfo : public NotAllocatable {
    /// The baseURL to be applied to any relative URLs used in the segment information
    porting::string baseUrl;
    /// The ID of the containing Representation (if there is one)
    porting::string representationID;
    /// The index of the segment
    Primitive<unsigned int> segmentIndex;
    /// The seek position of the segment
    Primitive<porting::uint64_t> seekPosition;
    /// The bandwidth of the containing Representation
    Primitive<porting::uint64_t> bandwidth;
    /// The byterange start value to be used when requesting segment data
    Primitive<porting::uint64_t> byteRangeOffset;
    /// The byterange length value to be used when requesting segment data
    Primitive<porting::uint64_t> byteRangeLength;
};
    
/**
 * DashSegmentInfo serves as a base class from which classes representing 
 * the different DASH segment information types (SegmentBase, SegmentList & SegmentTemplate)
 * can be inherited.
 */
class DashSegmentInfo : public Allocatable {

public:

    /**
     * Constructor
     * @param period The owning Period
     * @param node The xml node containing the segment information
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     */
    DashSegmentInfo(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo);

    /**
     * Virtual destructor
     */
    virtual ~DashSegmentInfo() {}

    /// Enum used to specify the various segment information types
    enum SegmentInfoType
    {
        SEGMENT_INFO_NONE,
        SEGMENT_INFO_BASE,
        SEGMENT_INFO_LIST,
        SEGMENT_INFO_TEMPLATE
    };
    
    /// Enum used to specify the various segment info items that can be queried for
    enum SegmentInfoItem
    {
        SEGMENT_INFO_AVERAGE_DURATION,
        SEGMENT_INFO_START_NUMBER,
        SEGMENT_INFO_SEGMENT_COUNT,
        SEGMENT_INFO_TIMESCALE
    };
    
    /**
     * A factory method to create the correct type of SegmentInfo
     * @param period The owning period
     * @param node An xml node containing the segnment information
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     * @return pointer to a SegmentInfo object
     */
    static porting::shared_ptr<DashSegmentInfo> factory(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo);
    
     /**
     * Return the type of this SegmentInfo object
     * @return The segmentInfo type
     */
    virtual SegmentInfoType getType() const;
    
    /**
     * Generic function to locate one of the segment info variables by querying this level, then higher levels
     * @param itemType The required item type
     * @return The value of the requested item
     */
    porting::uint64_t getSegmentInfoItem(const SegmentInfoItem itemType) const;

    /**
     * Return the parentSegmentInfo object 
     * This corresponds to the SegmentInfo (if any) that has been defined higher up the DASH xml tree
     * @return the parent SegmentInfo object
     */
    const porting::shared_ptr<DashSegmentInfo> getParentSegmentInfo() const;

    /**
     * Get the segmentID corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param seekPos The seek position we want to get to
     * @return The index of the corresponding segment (index starts at zero)
     */
    unsigned long getSegmentIndexForSeekPosition(const porting::uint64_t &seekPos) const;

    /**
     * Get the duration from the start of the period to the specified segment
     * @param segmentIndex The index of the segment in question (index starts at zero)
     * @return The duration (in constants::m_durationTimescale units)
     */
    porting::uint64_t getDurationToSegmentIndex(const unsigned int segmentIndex) const;
    
    /**
     * Get the duration of the specified segment (or zero if no timeline available)
     * @param segmentIndex The index of the segment in question
     * @return The duration (in constants::m_durationTimescale units)
     */
    porting::uint64_t getDurationOfSegmentIndex(const unsigned int segmentIndex) const;
    
    
    /**
     * Generate a URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrieved
     */
    virtual porting::string generateURI(const SegmentRequestInfo &segmentRequestInfo) const = 0;

    /**
     * Generate a URI for the Initialization segment given details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    virtual porting::string generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const = 0;

    /**
     * Populate a DASH doc with all SegmentTimeline information
     * @param segmentList A SegmentList node to be populated with SegmentTimeline information
     */
    virtual void populateDashDocWithSegmentTimeline(porting::XMLNode &segmentList) const;

    /**
     * Populate a SegmentList node
     * @param segmentList The SegmentList node to be populated with SegmentURLs
     * @param sri A SegmentRequestInfo structure containing info relevent to generating URLs for the SegmentList
     */
    void populateDashDocWithSegmentList(porting::XMLNode &segmentList, SegmentRequestInfo &sri) const;

protected:

    /**
     * Friend class and constructor for unit testing
     */
    friend class DashSegmentTemplateTest;
    DashSegmentInfo() : m_period(0) {}

    // A structure to hold S elements
    struct TimelineS
    {
        /// The value of the segmentURL@t attribute (stored in constants::m_durationTimescale units)
        Primitive<porting::uint64_t> time;
        
        /// The value of the segmentURL@d attribute (stored in constants::m_durationTimescale units)
        Primitive<porting::uint64_t> duration;
        
        /// The value of the segmentURL@r attribute
        Primitive<unsigned int> repeat;
    };

    /**
     * Locate a timeline structure by querying this level, then higher levels
     * @return A reference to the timeline structure
     */
    const porting::vector<TimelineS> &getTimeline() const;
    
    /**
     * Allow derived classes to set the segment count
     * @segmentCount The segment count
     */
    void setSegmentCount(const unsigned int segmentCount);

private:

    /**
     * Add timeline information to a DASH doc
     * @param segmentList The SegmentList node to add the timeline to
     * @param timeline The timeline info to add
     */
    void addTimelineToDoc(porting::XMLNode &segmentList, const porting::vector<TimelineS> &timeline) const;

    /// Static value to indicate an unspecified SegmentInfo item
    static const porting::uint64_t m_unspecifiedItem = 0xffffffffffffffffLL;
    
    /// A map of default values for SegmentInfo items
    static legacy_abr::porting::map<SegmentInfoItem, porting::uint64_t> m_defaultValues;

    /// My parent SegmentInfo object
    const porting::shared_ptr<DashSegmentInfo> m_parentSegmentInfo;

    /// My parent period
    DashPeriod *const m_period;

    /// The value of SegmentBase@duration - (stored in constants::m_durationTimescale units)
    Primitive<porting::uint64_t, m_unspecifiedItem> m_averageSegmentDuration;

    /// The value of SegmentBase@startNumber
    Primitive<porting::uint64_t, m_unspecifiedItem> m_startNumber;
    
    /// The value of SegmentBase@timescale
    Primitive<porting::uint64_t, m_unspecifiedItem> m_timescale;

    /// The number of segments in this context
    Primitive<porting::uint64_t, m_unspecifiedItem> m_segmentCount;

    /// A vector of all timeline elements
    porting::vector<TimelineS> m_timeline;
};

} // namespace dash

} // namespace legacy_abr

#endif

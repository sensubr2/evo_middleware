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
#ifndef DASHSEGMENTTEMPLATE_H
#define DASHSEGMENTTEMPLATE_H

#include "AbrCommon.h"
#include "DashSegmentInfo.h"

namespace legacy_abr {

namespace porting {
    class XMLNode;
}
    
namespace dash {

/**
 * A class to implement segment functionality the way SegmentTemplate does it...
 */
class DashSegmentTemplate : public DashSegmentInfo {

public:

    /**
     * Constructor
     * @param period The parent DashPeriod
     * @param node The SegmentTemplate node
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     */
    DashSegmentTemplate(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo);
    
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
    virtual porting::string generateURI(const SegmentRequestInfo &segmentRequestInfo) const;

    /**
     * Generate the initialization URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    virtual porting::string generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const;

private:

    
    /**
     * Friend class and private constructor for unit testing
     * @see UnitTests\DashSegmentTemplateTest.cpp
     */
    friend class DashSegmentTemplateTest;
    DashSegmentTemplate() {}
    
    /**
     * Replace a substring with a number (may be formatted with a width specifier like "$number%08$")
     * @param strSource The source string to be searched
     * @param substrOut The string to be replaced
     * @param numberIn The replacement number 
     * @return The altered string
     */
    static porting::string replace(const porting::string &input, const porting::string &search, const porting::uint64_t replace);

    /**
     * Locate the SegmentTemplate@media attribute by querying this level, then higher levels
     * @return The SegmentTemplate@media attribute
     */
    porting::string getMedia() const;
    
    /// Static values for the possible string replacements in the template url
    static const porting::string m_replaceDollars;
    static const porting::string m_replaceValueDollars;
    static const porting::string m_replaceRepresentationID;
    
    /// Static values for the possible numeric replacements in the template url
    static const porting::string m_replaceNumber;
    static const porting::string m_replaceBandwidth;
    static const porting::string m_replaceTime;
    
    /// The SegmentTemplate@media value
    porting::string m_media;

    /// the SegmentTemplate@initialization
    porting::string m_initialization;
};

} // namespace dash

} // namespace legacy_abr

#endif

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

namespace abr {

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
    DashSegmentTemplate(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo);
    
     /**
     * Return the type of this SegmentInfo object
     * @return The segmentInfo type
     */
    virtual SegmentInfoType getType() const;
    /**
     * Generate a URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @param valid [out] reference to a bool variable which would be set to false if the
     *        segment URI being generated is not described by MPD but inserted artificially. It
     *        would also be set to false of the URI could not be generated.
     * @return The URI of the asset to be retrieved
     */
    virtual ByteRangeUri generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const;

    /**
     * Generate the initialization URI for an asset given some details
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
     * Deliver index segment
     * @param[in] indexSement The raw bytes containing segment index
     */
    virtual bool setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment);
    /**
     * Check if index segment is ready. DashSegmentList and DashSegmentTemplate must always return true.
     * @return True if There is no need to get an external index segment
     */
    virtual bool isIndexSegmentReady() const;

    /**
     * @return true if it is valid
     */
    virtual bool isValid() const;
private:
    
    /**
     * Friend class and private constructor for unit testing
     * @see UnitTests\DashSegmentTemplateTest.cpp
     */
    friend class DashSegmentTemplateTest;
    DashSegmentTemplate() {}
    
    /**
     * Replace a substring with a number (may be formatted with a width specifier like "$number%08$")
     * @param[in] strSource The source string to be searched
     * @param[in] substrOut The string to be replaced
     * @param[in] numberIn The replacement number 
     * @param[out] output The altered string
     * @return true for success. False otherwise
     */
    static bool replace(const porting::string &input, const porting::string &search, const porting::uint64_t replace, porting::string& output);

    /**
     * Locate the SegmentTemplate@media attribute by querying this level, then higher levels
     * @return The SegmentTemplate@media attribute
     */
    porting::string getMedia() const;

    /**
     * Checks validation of initialization string
     * @param initialization is the string to be checked
     * @return true if the initialization string is valid. False otherwise.
     */
    bool isInitializationValid(const porting::string& initialization) const;

    /**
     * Checks validation of the identifiers
     * @param media is the string to be checked
     * @return true if all the identifiers and their combinations are valid in the media input. False otherwise.
     */
    bool areIdentifiersValid(const porting::string& media) const;
    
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

} // namespace abr

#endif

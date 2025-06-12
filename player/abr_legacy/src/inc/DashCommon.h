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
#ifndef DASHCOMMON_H
#define DASHCOMMON_H

#include "AbrCommon.h"

namespace legacy_abr {

// Forward declarations
namespace porting {
    class XMLNode;
}

namespace dash {

/**
 * A class to hold data and functionality common to all main DASH elements (MPD, Period, AdaptationSet & Representation)
 */
class DashCommon {

public:

    /**
     * Default constructor
     */
    DashCommon();

    /**
     * Constructor to set the baseurl on instantiation
     * @param nodeParent A node in the DASH doc that may or may not have a BaseURL child node  
     */ 
    explicit DashCommon(const porting::XMLNode &dashNode);

    /**
     * Virtual destructor
     */
    virtual ~DashCommon() {}

    /**
     * Convert numeric time or duration value in to our internal units (constants::m_durationTimescale)
     * @param value The numeric time or duration value to be converted
     * @param timescale The timescale of value 
     * @return The time or duration value expressed in our internal units
     */
    template<typename TypeTo, typename TypeFrom>    
    static TypeTo convertToInternalTimeUnits(const TypeFrom value, const porting::uint64_t &timescale);

    /**
     * Convert from our internal time units to milliseconds
     * @param value The numeric time or duration value to be converted
     * @return The time or duration value expressed in milliseconds
     */
    template<typename TypeTo, typename TypeFrom>    
    static TypeTo convertInternalTimeUnitsToMs(const TypeFrom value);

    /**
     * Convert a value from one timescale into another
     * @param value The numeric time or duration value to be converted
     * @param timescaleFrom The timescale of the from value
     * @param timescaleTo The timescale of the return value
     * @return The time or duration value expressed in timescaleTo units
     */
    template<typename TypeTo, typename TypeFrom>    
    static TypeTo convertTimescales(const TypeFrom value, const porting::uint64_t &timescaleFrom, const porting::uint64_t &timescaleTo);
    
    /**
     * Access the base url at this level
     * @return the base url
     */
    const porting::string &getBaseURL() const;

    /**
     * Construct the full base url at this element
     * @return The base url
     */
    virtual porting::string getFullBaseURL() const = 0;

    /**
     * Used to convert the bit rate
     * @return The bit rate multiplier
     */
    static unsigned int getBitrateMultiplier();

protected:

    /**
     * Populate my base url by querying the xml node provided
     * @param dashNode A node in the DASH doc that may or may not have a BaseURL child node  
     */
    void populateBaseURL(const porting::XMLNode &dashNode);

    /// The BaseURL as defined at this level of the DASH doc
    porting::string m_baseURL;

private:

    /// The multiplier used to convert bit rate values in the pointer file to bits-per-second
    static const unsigned int m_bitrateMultiplier;
};

} // namespace dash

} // namespace abr

#include "DashCommonInline.h"

#endif

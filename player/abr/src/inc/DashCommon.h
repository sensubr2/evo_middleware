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
#include "ExtMediaStreamData.h"

namespace abr {

// Forward declarations
namespace porting {
    class XMLNode;
}

namespace dash {

    /**
     * The type of data you will find inside segments
     */
    enum ContentFormat {
        CF_UNKNOWN, /// Unknown value
        CF_TS,      /// Transport Stream data
        CF_ISOBMFF, /// ISO BMFF data
        CF_TTML,    /// TTML XML data
    };

/**
 * A class to hold data and functionality common to all main DASH elements (MPD, Period, AdaptationSet & Representation)
 */
class DashCommon {
public:
    /// Bunch of options as bit-field to sway the behaviour of certain
    /// functions like those that lookup segment by time or vice-versa.
    ///
    ///               |----------- MPD --------|
    /// FP            P    PA
    /// | - - - - - - | - - |:::::::|:::::|::::| --> Time and indices
    ///               |<----P1----->|--P2-|-P3-|
    /// |<-- Ghost--->|
    ///             ->|             |<- Declared duration of first period in MPD
    ///             ->|     |<- expired segments in first period (i.e. diff between aligned and unaligned counts).
    ///
    /// FP : Beginning of first playlist
    /// P  : Beginning of current playlist.
    /// PA : Beginning of first active (not expired) segment in current playlist.
    typedef porting::uint64_t ControlFlags;

    /// Options for conveying or interpreting time parameters (seek time).
    /// Time interperted or set relative to start of first in the sesion
    static const ControlFlags CF_TIME_REL_FIRST_PLAYLIST       = 1 << 0;
    /// Time is relative to current playlist including expired portion of oldest period in the playlist.
    static const ControlFlags CF_TIME_REL_PLAYLIST             = 1 << 1;
    /// Time is relative to current playlist excluding expired portion of oldest period in the playlist.
    static const ControlFlags CF_TIME_REL_PLAYLIST_ACTIVE_ONLY = 1 << 2;

    /// Options controlling interpretation of input index value or meaning output index value
    /// Index param is or is to be interpreted relative to first playlist ever seen.
    static const ControlFlags CF_INDICES_REL_FIRST_PLAYLIST = 1 << 4;
    /// Index param is or is to be interpreted relative to current playlist (including expired segments)
    static const ControlFlags CF_INDICES_REL_PLAYLIST = 1 << 5;
    /// Index param is or is to be interpreted relative to curretn playlist (discounting expired segments)
    static const ControlFlags CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY = 1 << 6;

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
     * Convert numeric time or duration value with provided denominator (timescale) to be converted
     * to milliseconds.
     * @param value The numeric time or duration value to be converted from `timescale` units.
     * @param timescale The timescale of value.
     * @param round rounds instead of trimming the fraction while making the result.
     * @return The time or duration value expressed in our internal units
     */
    template<typename TypeFrom, typename TypeTimescale>
    static porting::uint64_t convertTimescaleToMs(const TypeFrom value, const TypeTimescale &timescale, bool round=true);

    /**
     * Convert numeric time or duration value in milliseconds to scale described by provided timescale.
     * @param value The numeric time or duration value to be converted (expressed in ms)
     * @param timescale The timescale of value being returned.
     * @param round rounds instead of trimming the fraction while making the result.
     * @return The time or duration value expressed in our internal units
     */
    template<typename TypeFrom, typename TypeTimescale>
    static porting::uint64_t convertMsToTimescale(const TypeFrom value, const TypeTimescale &timescale, bool round=true);

    /**
     * Similar to convertTimescaleToMs but additionally accepts writable errorAccumulator which can be used to spread
     * the rounding errors over a range of conversions.  The sub ms portion is added to the accumulator and if it
     * crosses 1.0 another ms is addedd to duration in ms and this addition is removed from the accumulator.
     * @param value The numeric time or duration value to be converted
     * @param timescale The timescale of value
     * @param errorAccumulator Writable 'double' variable which used as a register of propogated error - Typically the
     *        caller initialize it to once 0 for a sequence of calls where the rounding error is to be spread.
     * @return The time or duration value expressed in our internal units
     */
    template<typename TypeFrom, typename TypeTimescale>
    static porting::uint64_t convertTimescaleToMsWithErrorDiffusion(const TypeFrom value, const TypeTimescale &timescale, double& errorAccumulator);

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

protected:

    /**
     * Populate my base url by querying the xml node provided
     * @param dashNode A node in the DASH doc that may or may not have a BaseURL child node  
     */
    void populateBaseURL(const porting::XMLNode &dashNode);

    /// The BaseURL as defined at this level of the DASH doc
    porting::string m_baseURL;

private:

};

/// Return the fourCC part of rfc 6381 style codec string.
/// @param codec6381 codec string as defined in rfc 6381 and found in codecs attribute in MPD elements.
/// @return the substring till first '.', typically matches the fourCC
///         codec identifier. Returns the unchanged codec string if '.' could not be found
porting::string codecFourCCFromRfc6381(porting::string codec6381);

class DashAdaptationSetID;

class DashAdaptationSetKey {
  public:
    ABR_STREAM_TYPE m_streamType;
    porting::string m_codecFourCC;
    porting::string m_lang;
    unsigned int m_flags;
    porting::string m_id;

    DashAdaptationSetKey(const DashAdaptationSetID &id);
    bool operator<(const DashAdaptationSetKey &o) const;
    porting::string toString(bool primaryOnly=false) const;
};

/// Entity that binds an DashAdaptationSetKey to a stream id for a
/// specific period.
class DashStreamAssociation {
public:
    /// Identity of the adaptation set.
    DashAdaptationSetKey m_key;

    /// Period ID for which the mapping of the adaptation set to the
    /// stream id is valid;
    porting::string m_periodId;

    /// Numeric stream ID to which a particular Adaptation set is mapped.
    unsigned short m_streamId;

    DashStreamAssociation(DashAdaptationSetKey &key, const porting::string &periodId, unsigned short streamId);

    /// @brief Change the association stored - usually done when an existing
    // stream ID to key makes sense when a new period is considered.
    //
    // @param key new value for m_key member
    // @param periodId new value for the member m_periodId.
    void update(DashAdaptationSetKey &key, const porting::string &periodId);

    /// Make a logging string representation.
    // @returns string representaiton for logging.
    porting::string toString() const;
};

/// class to help association of tuple of key attributes of an adaptation set to numeric ids
// and vice-versa while trying to maintaining the statbility of the
// numeric ids when the adaptation sets for a different period is loaded.
class DashStreamIdMap {
public:
    typedef abr::porting::vector<DashStreamAssociation> StreamGroup;
    typedef abr::porting::map<DashAdaptationSetKey, StreamGroup> StreamKeyToId;
    typedef abr::porting::map<unsigned short, DashAdaptationSetKey> StreamIdToKey;

    /// Counter for allocating numeric stream ids
    unsigned short stream_id_sequence;
    /// Map from (stream type, codec 4cc, language) -> list of (key, periodId, streamid)
    StreamKeyToId m_keyToId;
    /// Map from numeric ID to key
    StreamIdToKey m_idToKey;

    DashStreamIdMap();

    /// @brief Adds an entry to the m_keyToId along with adding or replacing DashStreamAssociation
    // as needed.
    unsigned short addAdaptationSet(DashAdaptationSetKey &k, porting::string periodId, DashStreamIdMap *refPassMap=NULL);
    unsigned short keyToStreamId(DashAdaptationSetKey &k, porting::string periodId);
    /// Inverts the m_keyToId considering entries matching provided
    /// periodId only.
    int makeStreamIdToKeyMap(porting::string periodId);

    // Logging helpers
    void showIdToKey(const porting::string &logPrefix);
    void showKeyToId(const porting::string &logPrefix);
};


} // namespace dash

} // namespace abr

#include "DashCommonInline.h"

#endif

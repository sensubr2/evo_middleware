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
#ifndef M3U8TAG_H
#define M3U8TAG_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "M3u8Types.h"
#include "M3u8TagDetails.h"
#include "PortableObjects.h"
#include "StaticPolicy.h"
#include "StringOverlay.h"

namespace abr {

namespace m3u8 {

// Forward declaration of document scoping.
class M3u8DocumentScope;

// Specific marker for VG-DRM EXT-X-KEY KEYFORMAT
//TODO Find the syamedia link or can we just delete?
// see EDCS-10680902 for references (https://synamedia.sharepoint.com/:w:/r/sites/DMS-ENG/DC/Products/ABR%20Encryptor/Documents/Documents/VG%20DRM%20content%20protection.docx?d=wa50a598b624f49819e0ca071a6f5f6da&csf=1&e=sWy02f)
static const porting::string VGDRM_KEYFORMAT = "A68129D3-575B-4F1A-9CBA-3223846CF7C3";

/**
 * Represents an M3u8 tag and declares its constraints.
 */
class M3u8Tag {
public:
    /// The type of a map of all tag details, indexed by tag name.
    typedef porting::map<porting::string, M3u8TagDetails> TagMapType;

    /**
     * Create a new M3u8Tag.
     * If this tag is scoped by URL, then open the scope for that tag.
     * @param tag The tag being created.
     * @param tagMap A map of all available tags.
     * @param urlScope The URL scoping object.
     * @param currentScope The current document scope.
     * @param errorHandler The error handler to report parse errors to.
     */
    M3u8Tag(const StringOverlay &tag, TagMapType &tagMap, M3u8DocumentScope &urlScope, Scoping currentScope, M3u8ParserErrorHandler &errorHandler);

    /**
     * Return the enumerated type of this tag.
     * @return The enumerated type of this tag.
     */
    TagType getType() const;

    /**
     * Return whether this is an extension tag.
     * @return True if this is an extension tag.
     */
    bool isExtension() const;

    /** 
     * Parse the tag parameter as a given parameter type.
     * @return True if the parsing was successful.
     */
    template<typename Formatter>
    bool parameterAs(typename Formatter::ResultType &result) const;

    /**
     * Create a tag map describing all known tag types.
     * @return A tag map containing all known tag types.
     */
    static TagMapType createTagMap();


    /// Formatter to return tag parameter as a plain, unaltered string.
    struct StringParam;
    /// Formatter to return tag parameter as an integer.
    struct IntegerParam;
    /// Formatter to return tag parameter as a list of comma-separated values.
    template<char separator = ','>
    struct CSVListParameter;
    /// Formatter to return tag parameter as a comma-separated list of name/value pairs.
    struct NVPCSVListParameter;
    /// Formatter to return tag parameter as a decimal resolution.
    struct DecimalResolutionParameter;
    /// Formatter to return tag parameter as a byte range.
    struct ByteRangeParameter;


     /**
     *  parse a boolean value from the parameters list (should be YES or NO).
     * @param[in] paramName the name of the parameter to parse .
     * @param[in] paramMap list of parsed parameters from input line.
     * @param[out] res The result value.
     * @return true is parsing succeed and 0 in case of an error.
     */
    static bool parseBooleanValue(const porting::string &paramName,porting::map<StringOverlay, StringOverlay> &paramMap,bool &res) ;


private:
    /**
     * Static function to return just the tag name portion of a tag line.
     * @param tagLine The line containing the tag.
     * @return The name portion of the tag.
     */
    static StringOverlay getTagName(StringOverlay tagLine);

    /**
     * Status function to return just the parameter portion of a tag line.
     * @param tagLine The line containing the tag.
     * @return The parameter portion of a tag line.
     */
    static StringOverlay getTagParams(const StringOverlay &tagLine);

    /**
     * Return a reference to the tag details associated with a tag line.
     * @param tagLine The tag line to retrieve the tag details for.
     * @param tagMap The tag map to return the reference from, if found
     * @return A reference to a tag in the tag map, or m_unknownTag if not found.
     */
    static M3u8TagDetails &getTagDetails(const StringOverlay &tagLine, TagMapType &tagMap);

    /// A static entry for unrecognised tags.
    static Static<M3u8TagDetails, ABR_STATIC_POLICY> m_unknownTag;

    /// Details for this tag.
    M3u8TagDetails &m_tagDetails;

    /// The tag parameters.
    const StringOverlay m_tagParams;
};

/**
 * Formatter that returns the tag parameter as a string.
 */
struct M3u8Tag::StringParam {
    /// The interpreted type of the formatted parameter.
    typedef StringOverlay ResultType;

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return False on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};


/**
 * Formatter that returns the tag parameter as an integer.
 */
struct M3u8Tag::IntegerParam {
    /// The interpreted type of the formatted parameter.
    typedef int ResultType;

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return False on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};

/**
 * Formatter that returns the tag parameter as a comma-separated list of strings.
 */
template<char separator>
struct M3u8Tag::CSVListParameter {
    /// The interpreted type of the formatted parameter.
    typedef porting::vector<StringOverlay> ResultType;

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return False on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};

/**
 * Formatter that returns the tag parameter as a map of name/value pairs.
 */
struct M3u8Tag::NVPCSVListParameter {
    /// The interpreted type of the formatted parameter.
    typedef porting::map<StringOverlay, StringOverlay> ResultType;

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return False on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};

struct M3u8Tag::DecimalResolutionParameter {
    /// The interpreted type of the formatted parameter.
    typedef porting::pair<int, int> ResultType;

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return FAlse on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};

struct M3u8Tag::ByteRangeParameter {
    /// The interpreted type of the formatted parameter.
    struct ResultType {
        abr_uint64_t length;
        abr_uint64_t offset;
        bool hasOffset;
    };

    /**
     * Interpret the parameter portion of a tag and extract the result.
     * @param[in] tagParams The parameter portion of a tag.
     * @param[out] The interpreted result.
     * @return FAlse on parsing failure, true on parsing success.
     */
    bool operator()(const StringOverlay &tagParams, ResultType &result);
};

} // namespace m3u8

} // namespace abr

#include "M3u8TagInline.h"

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

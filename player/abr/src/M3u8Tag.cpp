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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Tag.h"

#include "M3u8DocumentScope.h"
#include "M3u8TagDetails.h"
#include "Primitive.h"

#include <stdlib.h>

namespace abr {

namespace m3u8 {

bool M3u8Tag::StringParam::operator()(const StringOverlay &tagParams, ResultType &result) {
    result = tagParams;
    return true;
}

bool M3u8Tag::IntegerParam::operator()(const StringOverlay &tagParams, ResultType &result) {
    return tagParams.asInt(result);
}

bool M3u8Tag::NVPCSVListParameter::operator()(const StringOverlay &tagParams, ResultType &result) {
    result.clear();

    porting::vector<StringOverlay> csvList;
     
    bool parseOk = CSVListParameter<>()(tagParams, csvList);

    for (CSVListParameter<>::ResultType::const_iterator i = csvList.begin(); i != csvList.end() && parseOk; ++i) {
        const StringOverlay &line = *i;

        if (line.empty()) {
            // Ignore empty lines that are the last in the list.
            CSVListParameter<>::ResultType::const_iterator iNext = i;
            ++iNext;
            if (iNext != csvList.end()) {
                parseOk = false;
            }
        } else {
            const char *idx = line.find('=');

            if (idx == line.end()) {
                parseOk = false;
            } else {
                StringOverlay key = line.substr(0, idx);
                StringOverlay value = line.substr(idx + 1);
                key.trim();
                value.trim();
                result[key] = value;
            }
        }
    }

    return parseOk;
}


bool M3u8Tag::DecimalResolutionParameter::operator()(const StringOverlay &tagParams, ResultType &result) {
    enum { sizeOfXAndYCoordinateList = 2 };

    porting::vector<StringOverlay> csvList;

    bool parseOk = M3u8Tag::CSVListParameter<'x'>()(tagParams, csvList);

    parseOk &= csvList.size() == sizeOfXAndYCoordinateList;

    if (parseOk) {
        parseOk &=
            csvList[0].asInt(result.first) &&
            csvList[1].asInt(result.second);
    }

    return parseOk;
};

bool M3u8Tag::ByteRangeParameter::operator()(const StringOverlay &tagParams, ResultType &result) {
    result.hasOffset = false;
    result.length = 0;
    result.offset = 0;

    porting::vector<StringOverlay> csvList;

    bool parseOk = M3u8Tag::CSVListParameter<'@'>()(tagParams, csvList);

    parseOk &= (csvList.size() == 1) || (csvList.size() == 2);

    if (parseOk) {
        parseOk &= csvList[0].asUnsigned(result.length);
        if(parseOk && (csvList.size() == 2)) {
            result.hasOffset = true;
            parseOk &= csvList[1].asUnsigned(result.offset);
        }
    }

    return parseOk;
}

Static<M3u8TagDetails, ABR_STATIC_POLICY> M3u8Tag::m_unknownTag;

M3u8Tag::M3u8Tag(const StringOverlay &tag, TagMapType &tagMap, M3u8DocumentScope &urlScope, Scoping currentScope, M3u8ParserErrorHandler &errorHandler) :
    m_tagDetails(getTagDetails(tag, tagMap)),
    m_tagParams(getTagParams(tag)) {

    if (m_tagDetails.m_scoping == SCOPED_SINGLETON_PER_URL || m_tagDetails.m_scoping == SCOPED_MULTIPLE_PER_URL) {
        // Open URL scope if it isn't already open by a previous scope.
        urlScope.enterScope();
        currentScope = SCOPED_SINGLETON_PER_URL;
    }

    m_tagDetails.incrementInstanceCount(currentScope, errorHandler);
}

static void addToTagMap(M3u8Tag::TagMapType &tagMap, const M3u8TagDetails &tag) {
    tagMap[tag.getTagName()] = tag;
}

M3u8Tag::TagMapType M3u8Tag::createTagMap() {
    M3u8Tag::TagMapType tagMap;

    addToTagMap(tagMap, M3u8TagDetails("EXTM3U", TAG_EXTM3U, false, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXTINF", TAG_EXTINF, false, SCOPED_SINGLETON_PER_URL, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-BYTERANGE", TAG_EXT_X_BYTERANGE, true, SCOPED_SINGLETON_PER_URL, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-TARGETDURATION", TAG_EXT_X_TARGETDURATION, true, SCOPED_SINGLETON_PER_FILE, MANDATORY_IN_PLAYLIST));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-MEDIA-SEQUENCE", TAG_EXT_X_MEDIASEQUENCE, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-KEY", TAG_EXT_X_KEY, true, SCOPED_MULTIPLE_PER_URL, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-MAP", TAG_EXT_X_MAP, true, SCOPED_SINGLETON_PER_URL, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-PROGRAM-DATE-TIME", TAG_EXT_X_PROGRAM_DATE_TIME, true, SCOPED_SINGLETON_PER_URL, NOT_MANDATORY));/// @TODO: Does this need to be a singleton per URL?
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-DATERANGE", TAG_EXT_X_DATERANGE, true, SCOPED_MULTIPLE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-ALLOW-CACHE", TAG_EXT_X_ALLOW_CACHE, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-PLAYLIST-TYPE", TAG_EXT_X_PLAYLIST_TYPE, true, SCOPED_SINGLETON, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-STREAM-INF", TAG_EXT_X_STREAM_INF, true, SCOPED_SINGLETON_PER_URL, MANDATORY_IN_STREAM_INF_FILE));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-I-FRAME-STREAM-INF", TAG_EXT_X_I_FRAME_STREAM_INF, true, SCOPED_MULTIPLE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-I-FRAMES-ONLY", TAG_EXT_X_I_FRAMES_ONLY, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-MEDIA", TAG_EXT_X_MEDIA, true, SCOPED_MULTIPLE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-ENDLIST", TAG_EXT_X_ENDLIST, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-DISCONTINUITY", TAG_EXT_X_DISCONTINUITY, true, SCOPED_SINGLETON_PER_URL, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-DISCONTINUITY-SEQUENCE", TAG_EXT_X_DISCONTINUITY_SEQUENCE, true, SCOPED_MULTIPLE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-VERSION", TAG_EXT_X_VERSION, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-SOURCE", TAG_EXT_X_SOURCE, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-REMOTE", TAG_EXT_X_REMOTE, true, SCOPED_MULTIPLE, NOT_MANDATORY));
    addToTagMap(tagMap, M3u8TagDetails("EXT-X-START", TAG_EXT_X_START, true, SCOPED_SINGLETON_PER_FILE, NOT_MANDATORY));

    return tagMap;
}

/**
 * Do an inline replacement of the tag line, removing leading whitespace.
 * If the line is formatted as expected, then does not modify or copy the
 * contents.
 */
static void removeLeadingWhitespace(StringOverlay &tagLine) {
    
    size_t firstNonMatchingChar = 0;

    while (
        firstNonMatchingChar < tagLine.size() && 
        (tagLine[firstNonMatchingChar] == ' ' || 
        tagLine[firstNonMatchingChar] == '\t')) {
        ++firstNonMatchingChar;
    }

    if (firstNonMatchingChar) {
        if (firstNonMatchingChar == tagLine.size()) {
            tagLine.clear();
        } else {
            tagLine = tagLine.substr(tagLine.begin() + firstNonMatchingChar);
        }
    }
}

StringOverlay M3u8Tag::getTagName(StringOverlay tagLine) {
    removeLeadingWhitespace(tagLine);

    // Ignore # tag.
    const char *firstChar = tagLine.begin() + ((!tagLine.empty() && tagLine[0] == '#') ? 1 : 0);
    const char *lastChar = tagLine.find(':');

    return tagLine.substr(firstChar, lastChar);
}

StringOverlay M3u8Tag::getTagParams(const StringOverlay &tagLine) {
    const char *firstChar = tagLine.find(':');
    return tagLine.substr(firstChar == tagLine.end() ? tagLine.end() : firstChar + 1);
}

M3u8TagDetails &M3u8Tag::getTagDetails(const StringOverlay &tagLine, TagMapType &tagMap) {
    const StringOverlay tagName = getTagName(tagLine);

    TagMapType::iterator i = tagMap.begin();
    
    while (i != tagMap.end() && tagName != i->first) {
        ++i;
    }

    return i == tagMap.end() ? m_unknownTag : i->second;
}

TagType M3u8Tag::getType() const {
    return m_tagDetails.m_tagType;
}

bool M3u8Tag::isExtension() const {
    return m_tagDetails.m_isExtension;
}

bool M3u8Tag::parseBooleanValue(const porting::string &paramName,porting::map<StringOverlay, StringOverlay> &paramMap,bool &res) {
    bool ret = true;

    StringOverlay valStr = paramMap[StringOverlay(paramName.c_str(), paramName.size())];
    valStr.dequote('\"');
    if (!valStr.empty()) {
        if (valStr  == "YES") {
            (res) = true;
        } else if (valStr == "NO") {
            (res) = false;
        } else {
            ret = false;
        }
    } else {
        ret = false;
    }

    return ret;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

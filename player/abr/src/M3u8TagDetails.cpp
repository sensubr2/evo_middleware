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

#include "M3u8TagDetails.h"

namespace abr {

namespace m3u8 {

M3u8TagDetails::M3u8TagDetails()
    : m_tagType(TAG_UNKNOWN)
    , m_tagName(0)
    , m_referenceCounts(SCOPED_SINGLETON_PER_URL + 1) {
}

M3u8TagDetails::M3u8TagDetails(const char *const tagName, const TagType tagType, const bool isExtension, const Scoping scoping, const Mandation mandation)
    : m_tagType(tagType)
    , m_isExtension(isExtension)
    , m_scoping(scoping)
    , m_mandation(mandation)
    , m_tagName(tagName)
    , m_referenceCounts(SCOPED_SINGLETON_PER_URL + 1) {
}

const char *M3u8TagDetails::getTagName() const {
    return m_tagName;
}

void M3u8TagDetails::incrementInstanceCount(const Scoping scoping, M3u8ParserErrorHandler &errorHandler) {
    // Increment the multiplicity of this tag for all scopes up to the current one.
    for (int count = 0; count <= scoping; ++count) {
        ++m_referenceCounts[count];
    }

    // Check we havent exceeded the multiplicity constraints.
    switch (static_cast<Scoping>(m_scoping)) {
        case SCOPED_SINGLETON:
        case SCOPED_SINGLETON_PER_FILE:
        case SCOPED_SINGLETON_PER_URL:
            if (m_referenceCounts[scoping] > 1) {
                errorHandler.logM3u8Error("Multiplicity constraints of tag exceeded.");
            }
            break;
        case SCOPED_MULTIPLE_PER_URL:
        case SCOPED_MULTIPLE:
        default: // default case required for MISRA compliance
            // Do nothing.
            break;
    }
}

void M3u8TagDetails::exitScope(const Scoping scoping, M3u8ParserErrorHandler &errorHandler, const URL_TYPE documentType) {
    // Is the scope being exited the same as the defined scoping of the tag?
    if (m_scoping == scoping) {
        switch (static_cast<Mandation>(m_mandation)) {
            case MANDATORY_IN_PLAYLIST:
                if (documentType == URL_TYPE_MEDIA_PLAYLIST && m_referenceCounts[scoping] == 0) {
                    errorHandler.logM3u8Error(porting::string("Mandatory tag ") + m_tagName + " is not present in M3u8 document.");
                }
                break;
            case MANDATORY_IN_STREAM_INF_FILE:
                if (documentType == URL_TYPE_MASTER_PLAYLIST && m_referenceCounts[scoping] == 0) {
                    errorHandler.logM3u8Error(porting::string("Mandatory tag ") + m_tagName + " is not present in M3u8 document.");
                }
                break;
            case MANDATORY_ALWAYS:
                if (m_referenceCounts[scoping] == 0) {
                    errorHandler.logM3u8Error(porting::string("Mandatory tag ") + m_tagName + " is not present in M3u8 document.");
                }
                break;
            case NOT_MANDATORY:
            default: // default case required for MISRA compliance
                // Do nothing.
                    break;
        }
    }

    for (size_t count = scoping; count < m_referenceCounts.size(); ++count) {
        // Clear scoping count for this scope.
        m_referenceCounts[count] = 0;
    }
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

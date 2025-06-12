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

#include "M3u8DocumentScope.h"

#include "M3u8TagDetails.h"

namespace abr {

namespace m3u8 {

M3u8DocumentScope::M3u8DocumentScope(
    const Scoping scoping,
    M3u8Tag::TagMapType &tagMap,
    M3u8ParserErrorHandler &errorHandler,
    const URL_TYPE &documentType,
    const bool beginInScope) :
    m_scoping(scoping),
    m_tagMap(tagMap),
    m_errorHandler(errorHandler),
    m_documentType(documentType) {

    if (beginInScope) {
        enterScope();
    }
}

M3u8DocumentScope::~M3u8DocumentScope() {
    exitScope(m_documentType);
}

void M3u8DocumentScope::enterScope() {
    if (!m_scoped) {
        m_scoped = true;
    }
}

void M3u8DocumentScope::exitScope(const URL_TYPE documentType) {
    if (m_scoped) {
        for (M3u8Tag::TagMapType::iterator i = m_tagMap.begin(); i != m_tagMap.end(); ++i) {
           i->second.exitScope(m_scoping, m_errorHandler, documentType);
        }
        m_scoped = false;
    }
}

bool M3u8DocumentScope::inScope() const {
    return m_scoped;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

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
#ifndef M3U8DOCUMENTSCOPE_H
#define M3U8DOCUMENTSCOPE_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "M3u8ParserErrorHandler.h"
#include "M3u8Tag.h"
#include "Primitive.h"

namespace legacy_abr {

namespace m3u8 {

/**
 * Enforces scoping of tags within a document to ensure that minimum and 
 * maximum multiplicity of each tag is not exceeded for its tag type.
 */
class M3u8DocumentScope : private porting::noncopyable {
public:
    /**
     * Declare a new scoping of tags.
     * @param scoping The scope type to open.
     * @param tagMap The tag map to apply the scoping to.
     * @param errorHandler The error handler to reporting parsing errors to.
     * @param documentType A reference to the identifier of the document type.
     * @param beginInScope When true, opens the current scope on construction.
     */
    M3u8DocumentScope(
        const Scoping scoping,
        M3u8Tag::TagMapType &tagMap,
        M3u8ParserErrorHandler &errorHandler,
        const URL_TYPE &documentType,
        const bool beginInScope);
    
    /**
     * Exits the current document scope if it is still open.
     */
    ~M3u8DocumentScope();

    /**
     * Enters the declared scope for this document if it has not been opened.
     */
    void enterScope();

    /**
     * Exits the declared scope for this document if it is open.
     * @param documentType The identified type of the document.
     */
    void exitScope(const URL_TYPE documentType);

    /**
     * Return true if we are currently in scope.
     * @return True if we are currently in scope.
     */
    bool inScope() const;

private:
    /// The declared scope of this document.
    const Scoping m_scoping;

    /// The tag map to apply the scoping to.
    M3u8Tag::TagMapType &m_tagMap;

    /// Whether the scope is currently open.
    Primitive<bool> m_scoped;

    /// A place to complain to.
    M3u8ParserErrorHandler &m_errorHandler;

    /// A reference to the document type.
    const URL_TYPE &m_documentType;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

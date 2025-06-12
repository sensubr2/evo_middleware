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
#ifndef M3U8TAGDETAILS_H
#define M3U8TAGDETAILS_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "M3u8ParserErrorHandler.h"
#include "M3u8Types.h"
#include "Primitive.h"

namespace legacy_abr {

namespace m3u8 {

/**
 * Encapsulate the details of a tag type.
 */
struct M3u8TagDetails  {
    /// The enumerated type of the tag.
    TagType m_tagType;

    /// Whether this is an extension tag.
    Primitive<bool> m_isExtension;
    /// How often may this tag appear.
    Primitive<Scoping, SCOPED_MULTIPLE> m_scoping;
    /// Whether this tag is mandatory.
    Primitive<Mandation, NOT_MANDATORY> m_mandation;

    /**
     * Default constructor required for placing in a map.
     */
    M3u8TagDetails();

    /**
     * Construction for singleton.
     * @param tagName The name of the tag.
     * @param tagType The type of this tag.
     * @param isExtension Whether this is an extension tag.
     * @param scoping level The level of the file hierarchy this tag scoped is to.
     * @param mandation Whether this tag is required to appear.
     */
    M3u8TagDetails(const char *const tagName, const TagType tagType, const bool isExtension, const Scoping scoping, const Mandation mandation);

    /**
     * Return the name of this tag.
     * @return The name of this tag.
     */
    const char *getTagName() const;

    /**
     * Increment the number of instances of this tag type in the current scope.
     * @param scope The current scoping of the document.
     * @param errorHandler The error handler to report errors to.
     */
    void incrementInstanceCount(const Scoping scope, M3u8ParserErrorHandler &errorHandler);

    /**
     * Determine whether the mandation requirements for this tag have been met for
     * the current scope.
     * @param scope The scope being exited.
     * @param errorHandler The error handler to use for error reporting.
     * @param documentType The identified type of the document.
     */
    void exitScope(const Scoping scope, M3u8ParserErrorHandler &errorHandler, const URL_TYPE documentType);

private:
    /// The name of the tag.
    const char *m_tagName;

    /// A reference count for each declared scope.
    porting::vector<int> m_referenceCounts;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

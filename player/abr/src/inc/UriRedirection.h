/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef URIREDIRECTION_H
#define URIREDIRECTION_H

#include "PortableObjects.h"
#include "Primitive.h"
#include "ByteRangeUri.h"

namespace abr {

/// Object holding url information for downloads
struct UriRedirection
{
    /// Byte range information for the request
    ByteRange m_byteRange;
    /// Original absolute url for the request
    porting::string m_sourceUri;
    /// Current absolute url before DRM tokenisation
    porting::string m_redirectedUri;
    /// Current absolute url after DRM tokenisation, used for Http request
    porting::string m_tokenisedUri;
    /// Counter for number of redirects followed
    Primitive<int> m_redirectionCounter;

    /// A reference string for the request, formed up by the protocol with information
    /// to uniquely identify the request
    porting::string m_referenceId;

    /// @returns string suitable for logging, uses m_tokenisedUri and m_byteRange
    porting::string toString() const {
        return m_tokenisedUri + (m_byteRange.isValid()
            ? porting::string(" ") + m_byteRange.toString()
            : porting::string());
    }

    void setReferenceId(porting::string & referenceId) {
        m_referenceId = referenceId;
    }
};

};

#endif // URIREDIRECTION_H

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

#include "Uri.h"
#include "StringOverlay.h"

#include <ctype.h>

namespace legacy_abr {

template<typename T>
static Uri::URI_TYPE getUriType(const T &uri) {
    Uri::URI_TYPE uriType = Uri::URI_TYPE_FRAGMENT;
    // Relative URI's start with /.
    if (!uri.empty() && uri[0] == '/') {
        uriType = Uri::URI_TYPE_RELATIVE;
    // Absolute URI's have an access protocol.
    } else {
        enum CHAR_MODE {
            JUST_BEGUN,
            PROTOCOL,
            COLON,
            SLASH1,
            SLASH2,
            INVALID
        } charMode = JUST_BEGUN;

        typename T::const_iterator i = uri.begin();
        while (charMode < SLASH2 && i != uri.end()) {
            // isalpha asserts on ms windows if *i > 0x7f.
            if (((*i & 0x7f) == *i) && isalpha(*i) && (charMode == JUST_BEGUN || charMode == PROTOCOL)) {
                // Characters form part of protocol.
                charMode = PROTOCOL;
            } else if (*i == ':' && charMode == PROTOCOL) {
                // Protocol has finished now, expecting ://.
                charMode = COLON;
            } else if (*i == '/' && charMode >= COLON) {
                // Anything after protocol is valid.
                charMode = static_cast<CHAR_MODE>(static_cast<int>(charMode) + 1);
            } else {
                // Invalid.
                charMode = INVALID;
            }
            ++i;
        }

        // If we found something that started with protocol:// then treat this as an absolute URI.
        if (charMode == SLASH2) {
            uriType = Uri::URI_TYPE_ABSOLUTE;
        }
    }

    return uriType;
}

static StringOverlay removePathFragment(const porting::string &baseUri) {
    static const porting::string protocolSeparator = "://";

    size_t currPos = baseUri.find(protocolSeparator.c_str());
    currPos += protocolSeparator.size();
    currPos = baseUri.find("/", currPos);
    return StringOverlay(baseUri.c_str(), currPos);
}

static StringOverlay removeFilenameFragment(const porting::string &baseUri) {
    size_t currPos = baseUri.rfind('/');
    return StringOverlay(baseUri.c_str(), currPos == porting::string::npos ? 0 : currPos + 1);
}

Uri::Uri(const porting::string &uri) : m_uri(uri) {
}

Uri::Uri(const StringOverlay &fullRelativeOrFragmentUri, const Uri &baseUri) {
    switch (getUriType(fullRelativeOrFragmentUri)) {
        case URI_TYPE_ABSOLUTE:
            // It's already a full URI.
            m_uri = fullRelativeOrFragmentUri.str();
            break;
        case URI_TYPE_RELATIVE:
            StringOverlay::concatenateAndStore(removePathFragment(baseUri), fullRelativeOrFragmentUri, m_uri);
            break;
        case URI_TYPE_FRAGMENT:
            StringOverlay::concatenateAndStore(removeFilenameFragment(baseUri.m_uri), fullRelativeOrFragmentUri, m_uri);
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
}

char Uri::getPathSeparator(const porting::string &path) {

    // default to a forward slash
    char separator = '/';

    // Look for both types of path separator
    size_t pos1 = path.rfind('/');
    size_t pos2 = path.rfind('\\');

    // Set to back slash if only if its present and the last separator
    if (((pos1 == porting::string::npos) && (pos2 != porting::string::npos)) ||
        ((pos1 != porting::string::npos) && (pos2 != porting::string::npos) && (pos2 > pos1))) {
        separator = '\\';
    }
    
    return separator;
}
 
porting::string Uri::concatenateURIs(const porting::string &first, const porting::string &second) {

    // Initialise the return string
    porting::string concatenatedURI;

    if (first.empty()) {
        // When the first uri is empty just use the second
        concatenatedURI = second;
    } else if (second.empty()) {
        // When the second uri is empty just use the first
        concatenatedURI = first;
    } else if (getUriType(second) == URI_TYPE_ABSOLUTE) {
        // When the second URI is absolute just use it - don't try to concatenate
        concatenatedURI = second;
    } else {
        // Otherwise we need to generate the concatenated uri
        const char separator = getPathSeparator(first);
        unsigned int firstLen = *first.rbegin() == separator ? first.length() - 1 : first.length();
        unsigned int secondPos = *second.begin() == separator ? 1 : 0;
        concatenatedURI = first.substr(0, firstLen) + separator + second.substr(secondPos);
    }

    return concatenatedURI;
}

Uri::URI_TYPE Uri::getType() const {
    return getUriType(m_uri);
}

Uri::operator const porting::string &() const {
    return m_uri;
}

porting::string Uri::getExtension() const {

    porting::string ext;

    // Make sure that we ignore any query string on the end of fileURL
    size_t endPos = m_uri.rfind('?');
    porting::string path = (endPos != porting::string::npos) ? m_uri.substr(0, endPos) : m_uri;

    size_t posPeriod = path.rfind('.');
    size_t posSlash = path.rfind(getPathSeparator(m_uri));
   
    if (posPeriod != porting::string::npos &&
        (posSlash < posPeriod ||
        posSlash == porting::string::npos)) {
        // Make sure matching case
        ext = path.substr(posPeriod + 1);
    }
    return ext;
}

Uri Uri::removeFilename() const {
    // Make sure that we ignore any query string on the end of fileURL
    size_t endPos = m_uri.rfind('?');
    porting::string path = (endPos != porting::string::npos) ? m_uri.substr(0, endPos) : m_uri;

    size_t posSlash = path.rfind(getPathSeparator(m_uri));

    if (posSlash != porting::string::npos) {
        return Uri(path.substr(0, posSlash+1));
    } else {
        return Uri();
    }
}


porting::string Uri::getFileName() const {
    // Make sure that we ignore any query string on the end of fileURL
    porting::string  name;
    size_t endPos = m_uri.rfind('?');
    porting::string path = (endPos != porting::string::npos) ? m_uri.substr(0, endPos) : m_uri;

    size_t posSlash = path.rfind(getPathSeparator(m_uri));

    if (posSlash != porting::string::npos) {
        name =  path.substr(posSlash+1,path.size());
    }
    return name;
}

void Uri::ensureTrailingSlash() {
    if(!m_uri.empty()) {
        const char separator = Uri::getPathSeparator(m_uri);
        if (*m_uri.rbegin() != separator) {
            m_uri += separator;
        }
    }
}

void Uri::removeDotSegments() {
    porting::string noDots;
    size_t endPos = m_uri.rfind('?');
    porting::string path = (endPos != porting::string::npos) ? m_uri.substr(0, endPos) : m_uri;
    porting::string query = (endPos != porting::string::npos) ? m_uri.substr(endPos+1) : porting::string();
    const char pathSep = getPathSeparator(path);

    porting::list<porting::string> inputSegments;
    while(!path.empty()) {
        size_t posSlash = path.find(pathSep);
        inputSegments.push_back(path.substr(0, posSlash));
        if(posSlash != porting::string::npos) {
            path = path.substr(posSlash+1);
        } else {
            path.clear();
        }
    }
    
    porting::list<porting::string> outputSegments;
    while(!inputSegments.empty()) {
        porting::string segment = inputSegments.front();
        inputSegments.pop_front();
        if(segment.empty()) {
            if(!outputSegments.empty() && outputSegments.back().empty()) {
                // drop double slash
            } else {
                outputSegments.push_back(segment);
            }
        } else {
            if(segment == ".") {
                // drop
            } else if(segment == "..") {
                if(!outputSegments.empty()) {
                    outputSegments.pop_back();
                }
            } else {
                outputSegments.push_back(segment);
            }
        }
    }

    m_uri.clear();
    while(!outputSegments.empty()) {
        porting::string segment = outputSegments.front();
        outputSegments.pop_front();
        if(segment.empty()) {
            m_uri += pathSep;
        } else {
            m_uri += segment;
            if(!outputSegments.empty()) {
                m_uri += pathSep;
            }
        }
    }

    if(!query.empty()) {
        m_uri += '?';
        m_uri += query;
    }
}
    
Uri Uri::operator / (const porting::string &path) const {
    return *this / Uri(path);
}

Uri Uri::operator / (const Uri &uri) const {
    return Uri(concatenateURIs(m_uri, uri.m_uri));
}

bool Uri::empty() const {
    return m_uri.empty();
}

bool operator== (const Uri &l, const Uri &r) {
    return l.m_uri == r.m_uri;
}

UriPair make_pair(const Uri& absolute, const Uri& relative) {
    UriPair result;
    result.absoluteUri = absolute;
    result.relativeUri = relative;
    return result;
}

} // namespace legacy_abr 


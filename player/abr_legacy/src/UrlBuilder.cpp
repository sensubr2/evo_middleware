/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "UrlBuilder.h"
#include "Uri.h"

namespace legacy_abr {

UrlBuilder::UrlBuilder() {
}

UrlBuilder::~UrlBuilder() {
}

void UrlBuilder::setRedirectionDetails(const porting::string &fullUrl, const porting::string &redirectedLocation) {
    porting::map<porting::string, porting::string>::iterator existingEntry = m_redirectionMap.find(fullUrl);
    if (redirectedLocation.empty()) { // If the redirection URL is empty, existing entries against that fullUrl will be removed.
        if (existingEntry != m_redirectionMap.end()) {
            m_redirectionMap.eraseBadly(existingEntry);
        }
    } else {
        if (existingEntry == m_redirectionMap.end()) {
            m_redirectionMap.insert(porting::pair<porting::string, porting::string>(fullUrl, redirectedLocation));
        } else {
            existingEntry->second = redirectedLocation;
        }
    }
}

UrlBuilderStatus UrlBuilder::prependBaseUrl(const porting::string &path, porting::string &absoluteUrl ) const {
    absoluteUrl = path;
    return Ok;
}

porting::string UrlBuilder::getRedirectedUrl(const porting::string &fullUrl, const porting::string &objectUrl, const porting::string &relativePath, bool persistRedirect) {
    porting::string result;
    if (objectUrl.empty()) {
        result = fullUrl;
    } else if(relativePath.empty()) {
        LOG_ERROR("Cannot map url: relativePath is empty.");
        result = fullUrl;
    } else {
        //check that objectUrl is a valid absolute path
        Uri uri = Uri(objectUrl); 
        Uri relativeUri = Uri(relativePath); 
        if (uri.getType() == Uri::URI_TYPE_ABSOLUTE && relativeUri.getType() != Uri::URI_TYPE_ABSOLUTE) {
            porting::map<porting::string, porting::string>::const_iterator entry = m_redirectionMap.find(objectUrl);
            Uri baseUrl;
            bool foundRedirect = false;
            if (entry != m_redirectionMap.end()) {
                baseUrl = Uri(entry->second);
                foundRedirect = true;
            } else {
                baseUrl = uri;
            }

            result = (baseUrl.removeFilename() / relativePath);

            if(foundRedirect && persistRedirect) {
                setRedirectionDetails(fullUrl, result);
            }
        } else {
            if(relativeUri.getType() == Uri::URI_TYPE_ABSOLUTE) {
                LOG_ERROR("Cannot map url: relativePath is an absolute path.");
            } else {
                LOG_ERROR("Cannot map url: objectUrl is not an absolute path.");
            }
            result = fullUrl;
        }
    }
    
    // check for redirection of this object instead of the parent object
    porting::map<porting::string, porting::string>::const_iterator entry = m_redirectionMap.find(result);
    if (entry != m_redirectionMap.end()) {
        // this url is also redirected!
        // no need to handle path again, result already contains the path
        result = entry->second;
    }

    return result;
}

void UrlBuilder::appendQueryString(const porting::string &redirectedUrl, porting::string &tokenUrl) const {
    tokenUrl = redirectedUrl;
}

void UrlBuilder::handleHttpErrorStatusCode(const porting::string &objectUrl, const int httpStatusCode) {
    clearMap();
}

void UrlBuilder::clearMap() {
    m_redirectionMap.clear();
}

}


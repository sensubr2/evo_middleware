/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ResponseHandler.h"
#include "AbrCommon.h"

namespace abr {

ResponseHandler::ResponseHandler(int maxConsecutiveRedirections) 
    : m_maxConsecutiveRedirections(maxConsecutiveRedirections)
{
    // Normally this is handled by session construction, but unit tests bypass that logic so double-check here
    LOG_ASSERT(maxConsecutiveRedirections > 0, "ResponseHandler must be called with maxConsecutiveRedirections > 0");
}

void ResponseHandler::initialiseUrlBuilder(ABR_USER_DATA data) {
    m_urlBuilder.reset(UrlBuilderFactory::CreateUrlBuilder(data));
}

void ResponseHandler::resetRedirectionState() {
    m_urlBuilder->clearMap();
}

void ResponseHandler::resetRedirectionForSingleUrl(const Uri& uri) {
    porting::string uriToClear;
    UrlBuilderStatus urlStatus = (m_urlBuilder.get() != NULL) ? m_urlBuilder->prependBaseUrl(uri, uriToClear) : abr::NotReady;
    if (urlStatus == abr::Ok) {
        m_urlBuilder->setRedirectionDetails(uriToClear, porting::string());
    }
}

UrlBuilderStatus ResponseHandler::getRedirectedUrl(const ByteRangeUri &uri, const porting::string &parentPath, const bool isPlaylist, UriRedirection &results) {
    porting::string fullParentUrl;
    results.m_sourceUri.clear();
    results.m_redirectedUri.clear();
    results.m_tokenisedUri.clear();
    results.m_byteRange = uri.getByteRange();
    // add any base url to path we have

    UrlBuilderStatus urlStatus = (m_urlBuilder.get() != NULL) ? m_urlBuilder->prependBaseUrl(uri.getAbsoluteUri(), results.m_sourceUri) : abr::NotReady;
    // Use a seperate status for the second call so we don't override a potential one shot return.
    UrlBuilderStatus parentStatus = abr::Ok;

    if((urlStatus == abr::Ok) || (urlStatus == abr::StateChanged)) {
        if(!parentPath.empty()) { // no need to add a base url if we have no parent
            parentStatus = m_urlBuilder->prependBaseUrl(parentPath, fullParentUrl);
        }
        if((parentStatus == abr::Ok) || (parentStatus == abr::StateChanged)) {
            results.m_redirectedUri = m_urlBuilder->getRedirectedUrl(results.m_sourceUri, fullParentUrl, uri.getRelativeUri(), isPlaylist);
            m_urlBuilder->appendQueryString(results.m_redirectedUri, results.m_tokenisedUri);

            if ((parentStatus == abr::StateChanged) && (urlStatus == abr::Ok)) {
                urlStatus = parentStatus;
            }
        }

        // If the state channged and this was not a playlist/mediaplaylist then we need to reload the parent rather than the fragment
        if (urlStatus == abr::StateChanged) {
            results.m_tokenisedUri = fullParentUrl;
        }
    }
    return urlStatus;
}

bool ResponseHandler::handleRedirectionResponse(UriRedirection& request, const porting::string& location) {
    bool redirectAllowed = true;
    if(++request.m_redirectionCounter < m_maxConsecutiveRedirections) {
        const porting::string& startingUrl = request.m_redirectedUri;
        porting::string newLocation = location;
        if (startingUrl.find("://") != porting::string::npos || newLocation.find("://") != porting::string::npos) {
            if(newLocation.find("://") == porting::string::npos) { // can't find a scheme/authority separator, probably relative redirect
                if(newLocation[0] == '/') { // redirect is relative to original host
                    // find first slash after the scheme/authority separator in the original url
                    porting::string::size_type host = startingUrl.find('/', startingUrl.find("://")+3);
                    // cut off url after host and attach new location
                    newLocation = startingUrl.substr(0, host) + newLocation;
                } else {
                    // redirection is relative to url location (can this happen?)
                    porting::string::size_type lastSlash = startingUrl.find_last_of("/");

                    // cut off url filename and attach new location
                    newLocation = (lastSlash == porting::string::npos) ? startingUrl + newLocation : startingUrl.substr(0, lastSlash+1) + newLocation;
                }
                LOG_PROD_MILESTONE("Requested to redirect from " + startingUrl + " to " + location + " now using " + newLocation);
            } else {
                LOG_PROD_MILESTONE("Requested to redirect from " + startingUrl + " to " + newLocation);
            }
            request.m_redirectedUri = newLocation;
            m_urlBuilder->appendQueryString(newLocation, request.m_tokenisedUri);
        } else {
            redirectAllowed = false;
            m_urlBuilder->handleHttpErrorStatusCode(request.m_sourceUri, 307);
        }
    } else { // too many redirects
        redirectAllowed = false;
        m_urlBuilder->handleHttpErrorStatusCode(request.m_sourceUri, 307);
    }
    return redirectAllowed;
}

void ResponseHandler::documentTransferComplete(const UriRedirection& request) {
    m_urlBuilder->setRedirectionDetails(request.m_sourceUri, request.m_redirectedUri);
}

void ResponseHandler::handleServerError(const UriRedirection& request) {
    m_urlBuilder->handleHttpErrorStatusCode(request.m_sourceUri, 500);
}
}; // namespace abr // LCOV_EXCL_LINE

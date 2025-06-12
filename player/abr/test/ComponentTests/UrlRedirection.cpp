/*
 * Copyright (c) 2019: Synamedia
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Synamedia and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Synamedia. Use of this material without an express
 * licence from Synamedia shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "UrlRedirection.h"

namespace abr {
    UrlRedirection::UrlRedirection() {}

    UrlRedirection::~UrlRedirection() {}

    void UrlRedirection::addRewriteUrl(const porting::string& source, const porting::string& destination) {
        m_rewriteMap[source] = destination;
    }

    porting::string UrlRedirection::getRewriteUrl(const porting::string& original) const {
        porting::string result = original;
        size_t matchLength = 0;
        porting::map<porting::string, porting::string>::const_iterator rewriteUrl = m_rewriteMap.begin();
        while (rewriteUrl != m_rewriteMap.end()) {
            if (original.size() >= rewriteUrl->first.size()) {
                const porting::string uriStem = original.substr(0, rewriteUrl->first.size());
                if (uriStem == rewriteUrl->first) {
                    const porting::string newUrl = rewriteUrl->second + original.substr(rewriteUrl->first.size());
                    if (matchLength < rewriteUrl->first.size()) {
                        matchLength = rewriteUrl->first.size();
                        result = newUrl;
                    }
                }
            }
            ++rewriteUrl;
        }
        return result;
    }

    void UrlRedirection::addRedirectSpecificUrl(const porting::string& source, const porting::string& destination) {
        m_specificRedirectMap[source] = destination;
    }
    void UrlRedirection::addRedirectStemUrl(const porting::string& source, const porting::string& destination) {
        m_stemRedirectMap[source] = destination;
    }

    porting::string UrlRedirection::getRedirectUrl(const porting::string& original) const {
        porting::string redirect;
        porting::map<porting::string, porting::string>::const_iterator specificRedirect = m_specificRedirectMap.find(original);
        if (specificRedirect != m_specificRedirectMap.end()) {
            redirect = specificRedirect->second;
        } else {
            for (porting::map<porting::string, porting::string>::const_iterator stem = m_stemRedirectMap.begin(); stem != m_stemRedirectMap.end(); ++stem) {
                if (original.find(stem->first.c_str()) == 0) {
                    redirect = stem->second + original.substr(stem->first.size());
                    break;
                }
            }
        }
        return redirect;
    }

    bool UrlRedirection::setLastDownloadLocation(const porting::string& url, ABR_HTTP_HANDLE handle) {
        return !(m_redirectionDownloadLocation[handle] = getRedirectUrl(url)).empty();
    }

    const char* UrlRedirection::getLocationHeader(ABR_HTTP_HANDLE handle) const {
        porting::map<ABR_HTTP_HANDLE, porting::string>::const_iterator it = m_redirectionDownloadLocation.find(handle);
        if (it != m_redirectionDownloadLocation.end()) {
            return it->second.c_str();
        }
        return NULL;
    }
} // namespace abr

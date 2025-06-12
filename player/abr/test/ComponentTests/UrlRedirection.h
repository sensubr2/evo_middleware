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
#ifndef COMPONENTTESTS_URLREDIRECTION_H
#define COMPONENTTESTS_URLREDIRECTION_H

#include "RedirectionHelpers.h"
#include "PortableObjects.h"

namespace abr {

    /**
     * Implement redirection support.
     */
    struct UrlRedirection : UrlRewriterInterface, UrlRedirectionInterface, UrlRedirectionHeaderInterface
    {
        UrlRedirection();
        ~UrlRedirection();

        virtual void addRewriteUrl(const porting::string& source, const porting::string& destination);

        virtual porting::string getRewriteUrl(const porting::string& original) const;

        virtual void addRedirectSpecificUrl(const porting::string& source, const porting::string& destination);
        virtual void addRedirectStemUrl(const porting::string& source, const porting::string& destination);

        virtual porting::string getRedirectUrl(const porting::string& original) const;

        virtual bool setLastDownloadLocation(const porting::string& url, ABR_HTTP_HANDLE handle);

        virtual const char* getLocationHeader(ABR_HTTP_HANDLE handle) const;

    private:
        porting::map<porting::string, porting::string> m_rewriteMap;
        porting::map<porting::string, porting::string> m_specificRedirectMap;
        porting::map<porting::string, porting::string> m_stemRedirectMap;

        porting::map<ABR_HTTP_HANDLE, porting::string> m_redirectionDownloadLocation;
    };

} // namespace abr

#endif // COMPONENTTESTS_URLREDIRECTION_H

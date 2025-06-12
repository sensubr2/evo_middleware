
#include "ABR.h"
#include "Frameworks/CallbackProxy.h"
#include "Frameworks/CallbackProxySingleton.h"

#ifndef REDIRECTION_HELPERS
#define REDIRECTION_HELPERS


namespace abr {
/**
 * Interface for proxies to rewrite one url-stem with another
 * Eg. convert http://server1/content/ +anything to http://server2/files/ +anything
 */
struct UrlRewriterInterface
{
    virtual ~UrlRewriterInterface() {}
    
    /**
     * Rewrites all URLs that start with this base url to a different URL
     * @param[in] source Base URL to match and remove in getRewriteUrl
     * @param[in] destination Base URL that getRewriteUrl will prepend instead of source
     */
    virtual void addRewriteUrl(const porting::string& source, const porting::string& destination) = 0;

    /**
     * Get the rewritten URL for a given source
     * @param[in] original Complete URL to match
     * @returns Redirected URL if addRewriteUrl has a rule for this URL
     * Example: rule = "http://source/ -> file://directory/", original = http://source/content/file, result = file://directory/content/file
     */
    virtual porting::string getRewriteUrl(const porting::string& original) const = 0;
};

/**
 * Interface for redirecting one url to another
 * Used to generate redirection headers
 */
struct UrlRedirectionInterface
{
    virtual ~UrlRedirectionInterface() {}

    /**
     * Redirect this exact URL to a different URL
     * @param[in] source Complete URL to match
     * @param[in] destination Complete URL that getRedirectUrl will return when passed source
     */
    virtual void addRedirectSpecificUrl(const porting::string& source, const porting::string& destination) = 0;
    /**
     * Redirect all URLs that start with this base url to a different URL
     * @param[in] source Base URL to match and remove in getRedirectUrl
     * @param[in] destination Base URL that getRedirectUrl will prepend instead of source
     */
    virtual void addRedirectStemUrl(const porting::string& source, const porting::string& destination) = 0;
    
    /**
     * Get the redirected URL for a given source
     * @param[in] original Complete URL to match
     * @returns Redirected URL if addRedirectStemUrl or addRedirectSpecificUrl have a rule for this URL
     * @returns Empty string if no redirection occurs for this URL
     * Example: rule = "http://source/file -> http://redirect/file", original = http://source/file, result = http://redirect/file
     */
    virtual porting::string getRedirectUrl(const porting::string& original) const = 0;
};

/**
 * Interface for returning Location headers in AbrGetResponseHeader calls
 */
struct UrlRedirectionHeaderInterface
{
    virtual ~UrlRedirectionHeaderInterface() {}

    /**
     * Saves location of download for next call to getLocationHeader
     * @param[in] url Complete URL to match
     * @param[in] handle HTTP Client handle to allow parallel downloads to be processed separately
     * @returns true if url is redirected
     */
    virtual bool setLastDownloadLocation(const porting::string& url, ABR_HTTP_HANDLE handle) = 0;
    /**
     * Returns location for Location header response, based on last call to setLastDownloadLocation
     * @param[in] handle HTTP Client handle to allow parallel downloads to be processed separately
     * @returns pointer to location string that is valid until the next call to setLastDownloadLocation
     */
    virtual const char* getLocationHeader(ABR_HTTP_HANDLE handle) const = 0;
};

};

#endif // REDIRECTION_HELPERS

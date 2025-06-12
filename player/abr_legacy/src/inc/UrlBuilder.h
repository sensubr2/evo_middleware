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

#ifndef URLBUILDER_H
#define URLBUILDER_H

#include "AbrCommon.h"

namespace legacy_abr {

enum UrlBuilderStatus {
    NotReady,      ///< State not available, wait for notification
    Ok,            ///< State available
    StateChanged   ///< State changed, reset processing
};

/**
 * Basic HTTP redirection handler.
 * This class exposes virtual functions to allow extension on desktop to support CDN selection via VGDRM.
 * prependBaseUrl, appendQueryString and handleHttpErrorStatusCode should be implemented in derived classes.
 */
class UrlBuilder : public legacy_abr::Allocatable, private porting::noncopyable {

public:
    /**
     * Create an instance of UrlBuilder.
     * State (e.g. redirection) is persisted at most for the lifetime of the UrlBuilder.
     */
    UrlBuilder();

    virtual ~UrlBuilder();

    /**
     * Pass details of the last network redirection response seen to the UrlBuilder.
     * Relative redirection headers must be converted to absolute headers before being passed in.
     * @param[in] fullUrl The URL of the originally requested object. (Before appending anything)
     * @param[in] redirectedLocation The last redirection location (set to empty string to clear previous location).
     */
    void setRedirectionDetails(const porting::string &fullUrl, const porting::string &redirectedLocation);

    /**
     * Construct a full absolute URL for the given path or url fragment.
     * This URL will be used in redirection mappings.
     * If the path is absolute it will be returned without change.
     * Default implementation just sets absoluteUrl to path and returns Ok
     * 
     * Examples:
     *  Base URL = "http://base", prependBaseUrl with "/content1/master.m3u8" returns "http://base/content1/master.m3u8"
     *  Base URL not in use, prependBaseUrl with "http://nobase/content1/master.m3u8" returns "http://nobase/content1/master.m3u8"
     *
     * @param[in] path Path or URL fragment from AbrSetSourceURI or subsequent content mappings
     * @param[out] absoluteUrl URL generated from Base URL and incoming path
     * @returns NotReady if Base URL or token information is not available yet and is required, processing will stop and wait for ChangeNotifier call
     * @returns Ok if all state is available
     * @returns StateChanged if all state has just changed, processing of Urls should be reset - same as handleUrlBuilderUpdate() callback
     */
    virtual UrlBuilderStatus prependBaseUrl(const porting::string &path, porting::string &absoluteUrl ) const;

    /**
     * Generate a new full URL by applying stored redirection information to URLs from prependBaseUrl.
     * Because HLS playlists have 2 levels of parent URLs, redirects of variant playlists must be persisted here.
     * If no redirection is known this function just returns baseUrl.
     *
     * Examples:
     *  Redirection map "http://base/content1/master_A.m3u8" -> "http://redirect/content2/master_B.m3u8"
     *   getRedirectedUrl("http://base/content1/master_A.m3u8", "", "http://base/content1/master_A.m3u8", true) returns "http://redirect/content2/master_B.m3u8" (no need to store a mapping because it already exists)
     *   getRedirectedUrl("http://base/content1/HLS1/sub1.m3u8", "http://base/content1/master_A.m3u8", "HLS1/sub1.m3u8", true) returns "http://redirect/content2/HLS1/sub1.m3u8" and also stores the mapping "http://base/content1/HLS1/sub1.m3u8" -> "http://redirect/content2/HLS1/sub1.m3u8"
     *   getRedirectedUrl("http://base/content1/HLS1/1.ts", "http://base/content1/HLS1/sub1.m3u8", "1.ts", false) returns "http://redirect/content2/HLS1/1.ts", but doesn't store a mapping
     *  Redirection map "http://base/content1/HLS1/sub1.m3u8" -> "http://redirect/content2/HLS1/sub1.m3u8"
     *   getRedirectedUrl("http://base/content1/master.m3u8", "", "http://base/content1/master.m3u8", true) returns "http://base/content1/master.m3u8" (no redirection so no mapping stored)
     *   getRedirectedUrl("http://base/content1/HLS1/sub1.m3u8", "http://base/content1/master.m3u8", "HLS1/sub1.m3u8", true) returns "http://redirect/content2/HLS1/sub1.m3u8" (no need to store a mapping because it already exists)
     *   getRedirectedUrl("http://base/content1/HLS1/1.ts", "http://base/content1/HLS1/sub1.m3u8", "1.ts", false) returns "http://redirect/content2/HLS1/1.ts", but doesn't store a mapping
     *
     * @param[in] fullUrl URL returned from prependBaseUrl for this item
     * @param[in] objectUrl URL returned from prependBaseUrl for the object/playlist that owns this item (or empty string if no parent object exists)
     * @param[in] relativePath path fragment from parent object for this item, or absolute URL if no parent object exists or object contained absolute paths
     * @param[in] persistRedirect boolean flag to say if redirection should be stored so child objects use the same redirection
     * @returns full redirected URL
     */
    porting::string getRedirectedUrl(const porting::string &fullUrl, const porting::string &objectUrl, const porting::string &relativePath, bool persistRedirect);

    /**
     * Constructs a full URL with Token added (query string or other changes)
     * This is the URL that will be used for download attempts.
     * Default implementation just sets tokenUrl to redirectedUrl
     * 
     * Examples:
     *  Token = "?t1=7&t2=9", appendQueryString with "http://base/content1/master.m3u8" returns "http://base/content1/master.m3u8?t1=7&t2=9"
     *  Token not in use, appendQueryString with "http://base/content1/master.m3u8" returns "http://base/content1/master.m3u8"
     *
     * @param[in] redirectedUrl Absolute URL after any redirection applied
     * @param[out] tokenUrl Absolute URL with any Token information embedded
     */
    virtual void appendQueryString(const porting::string &redirectedUrl, porting::string &tokenUrl) const;

    /**
     * Specifies that a 5XX status code was received for the URL specified. (httpStatusCode = 500)
     * Specifies that a infinite redirection loop (10+ redirects) was detected for the URL specified. (httpStatusCode = 307)
     * @param[in] objectUrl The url for the error code.
     * @param[in] httpStatusCode Status code to use.
     */
    virtual void handleHttpErrorStatusCode(const porting::string &objectUrl, const int httpStatusCode);

    /**
     * Clear the map of redirection information.
     */
    void clearMap();

private:

    /// The map for storing redirection details.
    porting::map<porting::string, porting::string> m_redirectionMap;
};

class UrlBuilderFactory {
public:
    /**
     * Factory to create UrlBuilder instances suitable for the current system, reimplement to provide custom versions of UrlBuilder
     * @param[in] user_data User data pointer for the current session
     * @returns a pointer to a new UrlBuilder object, must be suitable for deleting
     */
    static UrlBuilder* CreateUrlBuilder(DEPRECATED_ABR_USER_DATA user_data);
};

} // namespace abr

#endif

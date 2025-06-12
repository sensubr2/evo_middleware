/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef RESPONSEHANDLER_H
#define RESPONSEHANDLER_H

#include "UrlBuilder.h"
#include "PortableObjects.h"
#include "ByteRangeUri.h"
#include "UriRedirection.h"

namespace abr {
    /// Handles UrlBuilder redirection
    class ResponseHandler
    {
        porting::auto_ptr<UrlBuilder> m_urlBuilder;
        const int m_maxConsecutiveRedirections;
    public:
        /**
         * Constructor
         * @param maxConsecutiveRedirections Maximum number of consecutive redirections before giving up (redirect loop)
         */
        explicit ResponseHandler(int maxConsecutiveRedirections);

        /**
         * Creates a new UrlBuilder for a new channel
         * @param data Session user data for UrlBuilder calls
         */
        void initialiseUrlBuilder(ABR_USER_DATA data);

        /**
         * Clears current redirection data, use after UrlBuilderStatus::StateChanged signalled
         */
        void resetRedirectionState();

        /**
         * Clears redirection data for given uri
         * @param uri Url state information from playlist/channel location
         */
        void resetRedirectionForSingleUrl(const Uri& uri);

        /**
         * Generates url based on stored redirection data
         * @param uri Url state information from playlist/channel location
         * @param parentPath Url of parent playlist, or an empty string for the master playlist
         * @param isPlaylist Flag specifying this request is for a playlist or media segment
         * @param results Url state information for request, updated based on redirect location
         * @returns Ok if the request should be made, StateChanged if the master playlist needs to be downloaded again, NotReady if the request should be delayed
         */
        UrlBuilderStatus getRedirectedUrl(const ByteRangeUri &uri, const porting::string &parentPath, const bool isPlaylist, UriRedirection &results);

        /**
         * Generates new url based on redirection response, handles redirect loops
         * @param request Url state information for request, updated based on redirect location
         * @param location Url server redirected to
         * @returns true if request should be retried with new location, false if the request should be cancelled
         */
        bool handleRedirectionResponse(UriRedirection& request, const porting::string& location);

        /**
         * Indicates to UrlBuilder that we completed a transfer, records the final location for the download.
         * Only needed for Playlist downloads.
         * @param request Url state information for request that succeeded
         * @see {UrlBuilder::setRedirectionDetails}
         */
        void documentTransferComplete(const UriRedirection& request);

        /**
         * Indicates to UrlBuilder that we got a server error response
         * @param request Url state information for request that failed
         * @see {UrlBuilder::handleHttpErrorStatusCode}
         */
        void handleServerError(const UriRedirection& request);
    };
};

#endif // PROTOCOLSELECTOR_H

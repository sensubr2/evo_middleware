//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_content_info.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014

/// @defgroup ccl_content_info ccl_content_info
/// @{
/// @brief Encapsulates all content metadata for a Conviva monitoring session.

#ifndef CCLCONTENTINFO_H
#define CCLCONTENTINFO_H

/// @note All strings should be allocated and deallocated by the application.
typedef struct {

    /// Required. A unique, human-readable identifier for the content.
    ///
    /// Default value is NULL (not available).
    char                *asset_name;

    /// @brief A string identifying the CDN used to stream video content.
    ///
    /// Example values: "LEVEL3", "AKAMAI", "EDGECAST", ...
    ///
    /// Work with your Conviva representative to ensure the CDN values you send are recognized by the Conviva platform.
    ///
    /// Default value is NULL (not available).
    char                *default_cdn;

    /// @brief A string identifying the resource used to stream video content.
    ///
    /// Provides more granularity than default_cdn.<br>
    /// Example values: "LEVEL3-PREMIUM", "AKAMAI-CN-CACHE"<br>
    /// Default value is NULL (not available).<br>
    ///
    /// Work with your Conviva representative to ensure the CDN values you send are recognized by the Conviva platform.
    ///
    /// @note When NULL, the value of default_cdn is used for reporting instead.
    char                *default_resource;

    /// @brief The default bitrate to report for this content
    ///
    /// Use when the bitrate for the video content is known in advance (usually for progressive download).<br>
    /// For adapative bitrate technologies, use set_stream() to report peak bitrate
    ///
    /// Default value is -1 (not available).
    int                 default_bitrate;

    /// @brief The default average bitrate to report for this content
    ///
    /// Use when the average bitrate for the video content is known in advance (usually for progressive download).<br>
    /// For adapative bitrate technologies, use set_average_bitrate() to report the average bitrate.
    ///
    /// Default value is -1 (not available).
    int                default_average_bitrate;

    /// An optional string identifying the viewer.
    ///
    /// Default value is NULL (not available).
    char                *viewer_id;

    /// A human-readable string identifying the current application/video player.
    ///
    /// Default value is NULL (not available).
    char                *player_name;

    /// Required. The URL from which the video is loaded.<br>
    /// For manifest-based streaming technologies, use the URL to the top-level manifest.
    ///
    /// Default value is NULL (not available).
    char                *stream_url;

    /// Required. Set to true if the content is streamed live, and false otherwise.
    ///
    /// Default value is false.
    int                 is_live;

    /// Duration of the content, in seconds.
    ///
    /// Default value is -1 (not available).
    int                 duration;

    /// Custom metadata enabling powerful data filtering based on critical business dimensions.<br>
    /// Common examples include the subscription type of the current user, content genres...<br>
    /// Refer to the Conviva metadata spreadsheet for more information.<br>
    /// Contact your Conviva representative to obtain the metadata spreadsheet for your integration.
    ccl_dictionary_t	*tags;

} ccl_content_info_t;

/// @brief Creates a new ccl_content_info_t.
/// @note All fields are set to their default values.
extern ccl_content_info_t *ccl_content_info_create (void);

/// @brief Destroy an existing ccl_content_info_t.
extern void ccl_content_info_destroy (ccl_content_info_t * metadata);

#endif /* CCLCONTENTINFO_H */

/// @}

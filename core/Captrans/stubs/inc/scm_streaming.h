/*
 * Copyright (c) Cisco Systems 2014
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in Cisco
 * Systems and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco Systems.  Use of
 * this material without an express licence from Cisco Systems shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        scm_streaming.h
 */

#ifndef SCM_STREAMING_H_
#define SCM_STREAMING_H_

/** @defgroup SCM_STRM Streaming Support Interface
 *  @ingroup SCM_GATEWAY
 *
 * The module provides functions to retrieve relevant CDS information for export
 * as part of the streaming of content.
 *
 * This module encompasses URI parsing responsibilities:
 *  @li Provide the base URI for all shared content.
 *  @li Parse incoming URIs and extract CDS ID
 *  @li Create CDS locator based on a CDS ID
 *  @li Convert a CDS locator to a corresponding content locator
 *  @li Extract and create a corresponding CDS ID from a content locator
 *
 * A CDS locator contains a CDS identifier which can be mapped to either a
 * recorded or live content.
 *
 * The types of locators supported by these functions are e.g.
 * SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM, SYSTEMLOCATOR_TYPE_SERVICE,
 * SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE.
 *
 */

/** @addtogroup SCM_STRM
 *
 * @{
 */

/*****************************************************************************
 * Include files
 *****************************************************************************/

#include <stdint.h>

#include "system_common.h"
#include "systemlocator.h"
#include "systemstring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Resource URI type enumerations */
typedef enum SCM_URI_TYPE_TAG
{
    URI_INVALID = 0u,
    URI_STREAM,           /*!< Normal stream */
    URI_INTERNAL,         /*!< Internal */
    URI_NFF,              /*!< NFF */
    URI_SMOOTH_STREAM,    /*!< Smooth stream */
    URI_TRANSCODE,        /*!< Transcoding */
    URI_TRANSCODE_CAPTION,/*!< Transcoding Captions */
    URI_SIDELOADING,      /*!< Sideloading */
    URI_LAST_VALUE
} SCM_URI_TYPE;

/** Resource URI type enumerations */
typedef enum SCM_CONTENT_PROTECTION_TYPE_TAG
{
    SCM_CONTENT_PROTECTION_TYPE_UNDEF   = 0u,
    SCM_CONTENT_PROTECTION_TYPE_INTERNAL,       /*!< default nds internal protection  */
    SCM_CONTENT_PROTECTION_TYPE_DTCP_IP,        /*!< DTCP-IP protection */
    SCM_CONTENT_PROTECTION_TYPE_LAST_VALUE
} SCM_CONTENT_PROTECTION_TYPE;


/** Transcoding properties */
typedef struct URI_TRANSCODE_PROPS_TAG
{
    uint32_t profile_index; /*!< Transcoding profile index */
} URI_TRANSCODE_PROPS;

/** Maximum length of a content format string. */
#define SCM_MAX_CONTENT_FORMAT_SIZE 512u

/** Maximum length of an additional info string. */
#define SCM_MAX_ADDITIONAL_INFO_SIZE 512u

/** Protocol Information properties */
typedef struct SCM_PROTOCOL_INFO_TAG{
    SYSTEMSTRING_Handle content_format; /**< Contains the MIME type information. */
    SYSTEMSTRING_Handle additional_info; /**< DLNA and other parameters from the additional info field. */
}SCM_PROTOCOL_INFO;

#define URI_TRANS_CAPT_EXTENSION_MAX_LEN (8u)
#define URI_TRANS_CAPT_MIME_TYPE_MAX_LEN (64u)

/** Transcoding Captions properties */
typedef struct URI_TRANSCODE_CAPTION_PROPS_TAG
{
    uint32_t profile_index; /*!< Transcoding profile index */
    uint8_t extension[URI_TRANS_CAPT_EXTENSION_MAX_LEN]; /*!< Null terminated URL extension */
    uint8_t mime_type[URI_TRANS_CAPT_MIME_TYPE_MAX_LEN]; /*!< MIME-type of resource */
} URI_TRANSCODE_CAPTION_PROPS;

/** Sideloading properties */
typedef struct URI_SIDELOADING_PROPS_TAG
{
    uint32_t transcoding_id; /*!< PCAT id of transcoding booking for sideloaded content */
    SYSTEMLOCATOR_Handle transcoding_catalogue_locator; /*!< Corresponding catalogue locator for sideloaded content */
} URI_SIDELOADING_PROPS;

/** URL properties - <SCM_URI_TYPE>_PROPS */
typedef struct SCM_URL_PROPS_TAG
{
    SCM_PROTOCOL_INFO protocol_info; /*!< The information that would have been
                                      * exposed via CDS in the res@protocolInfo
                                      * attribute for the parsed URL. */

    union
    {
        URI_TRANSCODE_PROPS transcode; /*!< Transcoding properties */
        URI_TRANSCODE_CAPTION_PROPS transcode_caption; /*!< Transcoding captions
                                                        *  properties */
        URI_SIDELOADING_PROPS sideloading; /*!< Sideloading properties */
    } uri_type;
} SCM_URL_PROPS;

/** URL query fields */
typedef struct SCM_URL_QUERY_PROPS_TAG
{
    SCM_CONTENT_PROTECTION_TYPE protection_type;
    uint32_t dtcpip_version;
} SCM_URL_QUERY_PROPS;

/** Maximum string length of the dtcp ip version part of uri query. */
#define SCM_MAX_DTCP_VERSION_STR_SIZE 10u

/** Initialise the API for use.
 *
 * @retval #SCM_STATUS_OK
 * @retval #SCM_STATUS_FAILED
 */
SYSTEM_STATUS SCM_STRM_Init(void);

/** Terminates the use of the API.
 *
 * @retval #SCM_STATUS_OK
 * @retval #SCM_STATUS_FAILED
 */
SYSTEM_STATUS SCM_STRM_Term(void);

/** Parse a CDS URI
 *
 * @param[in] uri - this is a URI of one of the following formats:
 *  - A full path including a leading http://host
 *  - A relative path that does not include http://host. Must start with a
 *  leading '/'
 * @param[out] cds_loc - CDS locator which contains the CDS ID
 * @param[out] type - Type of URI (Smooth Streaming/NFF/etc)
 * @param[out] props - Properties extracted from the URI related to the type.
 *
 * For sideloading URIs - \p type will be set to #URI_SIDELOADING
 *                        \p props.uri_type.transcode will contain the profile index.
 * @retval #SCM_STATUS_OK if URI is valid and CDS locator created successfully
 * @retval #SCM_STATUS_FAILED could not retrieve STB preference settings
 * @retval #SCM_STATUS_ACCESS_DENIED no entitlements to use shared content service
 * @retval #SCM_STATUS_CONTENT_NOT_FOUND in all other failure cases including:
 * NULL handles passed in, a malformed URI string, an invalid PCAT item and
 * failure to create the locator
 */
SYSTEM_STATUS SCM_STRM_ParseURI(SYSTEMSTRING_Handle uri,
                                SYSTEMLOCATOR_Handle *cds_loc,
                                SCM_URI_TYPE *type,
                                SCM_URL_PROPS *props);

/** @cond SHOW_DEPRECATED */

/** Retrieve the designated URI prefix of a HTTP streaming request
 *
 * @deprecated This method is obsolete . This part is available from systemcommon config file.
 * @param[out] str_path - designated URI prefix
 * @retval #SCM_STATUS_OK upon successful retrieval of URI prefix
 * @retval #SCM_STATUS_FAILED upon failure to retrieve the URI prefix
 */
SYSTEM_STATUS SCM_STRM_GetStreamingPath(SYSTEMSTRING_Handle *str_path);

/** @endcond */

/** Generate a CDS locator given an URI
 *
 * @param[in] uri - this is a URI of one of the following formats:
 *  - A full path including a leading http://host
 *  - A relative path that does not include http://host. Must start with a
 *  leading '/'
 * @param[out] cds_loc - CDS locator which contains the CDS ID
 * @retval #SCM_STATUS_OK if URI is valid and CDS locator created succesfully
 * @retval #SCM_STATUS_FAILED could not retrieve STB preference settings
 * @retval #SCM_STATUS_ACCESS_DENIED no entitlements to use shared content service
 * @retval #SCM_STATUS_CONTENT_NOT_FOUND in all other failure cases including:
 * NULL handles passed in, a malformed URI string, an invalid PCAT item and
 * failure to create the locator
 */
SYSTEM_STATUS SCM_STRM_CreateCDSLocatorFromURI(SYSTEMSTRING_Handle uri,
                                               SYSTEMLOCATOR_Handle *cds_loc);

/** Create a content locator, given a CDS locator
 *
 * @param[in] cds_loc - the CDS locator of the content
 * @param[out] content_loc - the corresponding content locator
 * @retval #SCM_STATUS_OK if content locator created succesfully
 * @retval #SCM_STATUS_FAILED if content locator is not created successfully
 */
SYSTEM_STATUS SCM_STRM_CreateContentLocFromCDSLoc(SYSTEMLOCATOR_Handle cds_loc,
                                                  SYSTEMLOCATOR_Handle *content_loc);

/** Extracts the CDS ID from a content locator
 *
 * @param[in] content_loc - the content locator supplied
 * @param[out] cds_id - corresponding CDS ID
 * @retval #SCM_STATUS_OK if successful in extracting the CDS ID
 * @retval #SCM_STATUS_FAILED if fails to extract the CDS ID
 */
SYSTEM_STATUS SCM_STRM_GetCDSIdFromContentLocator(SYSTEMLOCATOR_Handle content_loc,
                                                  SYSTEMSTRING_Handle *cds_id);

/** Generate a CDS locator given a CDS ID
 *
 * @param[in] cds_id - the CDS ID of the content
 * @param[out] cds_loc - CDS locator created based on the CDS ID
 *
 * @retval #SCM_STATUS_OK if CDS ID is valid and CDS locator created successfully
 * @retval #SCM_STATUS_FAILED if CDS ID is invalid or failure to create CDS locator
 */
SYSTEM_STATUS SCM_STRM_CreateCDSLocatorFromCDSId(SYSTEMSTRING_Handle cds_id,
                                                 SYSTEMLOCATOR_Handle *cds_loc);

/**Generate protocol info for use by the Connection Manager Service
 *
 * @param[out] protocol_info - Generated protocol info
 *
 * @retval #SCM_STATUS_OK if successful in generating the protocol info string
 * @retval #SCM_STATUS_FAILED if failed to generate the protocol info string
 */
SYSTEM_STATUS SCM_STRM_GetProtocolInfo(SYSTEMSTRING_Handle *protocol_info);

/** Parse a query segment of a CDS URI
 *
 * @param[in] query - this is a query part of URI
 * @param[out] query_props - Properties extracted from the query.
 * @retval #SCM_STATUS_OK if URI is valid and CDS locator created successfully
 * @retval #SCM_STATUS_FAILED could not retrieve protection type
 */
SYSTEM_STATUS SCM_STRM_ParseURIQuerySegment(SYSTEMSTRING_Handle query,
                                    SCM_URL_QUERY_PROPS *query_props);


/** @cond SHOW_DEPRECATED */

/** @deprecated This method has been replaced by #SCM_STRM_GetStreamingPath */
#define SCM_GetStreamingPath(str_path)          \
    SCM_STRM_GetStreamingPath(str_path)

/** @deprecated This method has been replaced by #SCM_STRM_CreateCDSLocatorFromURI */
#define SCM_CreateCDSLocatorFromURI(uri, cds_loc)       \
    SCM_STRM_CreateCDSLocatorFromURI((uri), (cds_loc))

/** @deprecated This method has been replaced by #SCM_STRM_CreateContentLocFromCDSLoc */
#define SCM_CreateContentLocFromCDSLoc(cds_loc, content_loc)            \
    SCM_STRM_CreateContentLocFromCDSLoc((cds_loc), (content_loc))

/** @deprecated This method has been replaced by #SCM_STRM_GetCDSIdFromContentLocator */
#define SCM_GetCDSIdFromContentLocator(content_loc, cds_id)             \
    SCM_STRM_GetCDSIdFromContentLocator((content_loc), (cds_id))

/** @deprecated This method has been replaced by #SCM_STRM_CreateCDSLocatorFromCDSId */
#define SCM_CreateCDSLocatorFromCDSId(cds_id, cds_loc)          \
    SCM_STRM_CreateCDSLocatorFromCDSId((cds_id), (cds_loc))

/** @endcond */

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* SCM_STREAMING_H_ */

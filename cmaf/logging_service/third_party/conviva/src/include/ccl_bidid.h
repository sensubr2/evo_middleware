//
// Copyright (c) 2021 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_bidid.h
/// @author Shikhar Jain <shikjain@conviva.com>
/// @date March 2021

/// @defgroup ccl_bidid ccl_bidid
/// @{
/// @brief API's for Bid Id feature
///
/// These API's allow the application to generate Conviva Bid Id
/// and associate the Bid Id with the video session

#ifndef CCLBIDID_H
#define CCLBIDID_H

#include <stdint.h>

/// @brief Max size of Bid Id
#define CCL_BIDID_MAX_SIZE 512

/// @brief Conviva monitoring session
typedef struct ccl_session ccl_session_t;

/// @brief Stream type
typedef enum {
    /// Unknown stream type
    CCL_BIDID_STREAM_TYPE_UNKNOWN,
    /// live stream type
    CCL_BIDID_STREAM_TYPE_LIVE,
    /// live linear stream type
    CCL_BIDID_STREAM_TYPE_LIVE_LINEAR,
    /// vod stream type
    CCL_BIDID_STREAM_TYPE_VOD,
    /// dvr stream type
    CCL_BIDID_STREAM_TYPE_DVR,
    /// catchup stream type
    CCL_BIDID_STREAM_TYPE_CATCHUP
} ccl_bidid_stream_type_t;

/// @brief Bid Id generation status
typedef enum {
    /// Bid Id generation success
    CCL_BIDID_GEN_SUCCESS = 0,

    /// No inputs are availble to genereate Bid Id (ContentId,
    /// ChannelId,StreamType,(Internal fields - ClientId and SessionId))
    CCL_BIDID_EMPTY_RESULT = 1,

    /// Bid Id generation is disabled from server
    CCL_BIDID_ID_GEN_DISABLED = 2,

    /// All IDs are disabled from server
    CCL_BIDID_ALL_IDS_DISABLED = 3,

    /// Customer key invalid
    CCL_BIDID_CUSTOMER_KEY_INVALID = 4
} ccl_bidid_gen_status_t;

/// @brief Bid Id Association status
typedef enum {
    /// Bid Id association success
    CCL_BIDID_ASSOCIATE_SUCCESS = 0,

    /// Invalid session id
    CCL_BIDID_INVALID_SESSION_ID = 1,

    /// Invalid  Bid Id
    CCL_BIDID_INVALID_BIDID = 2,

    /// Uninitalized SDK
    CCL_BIDID_SDK_UNINITIALIZED = 3
} ccl_bidid_associate_status_t;

/// @brief Conviva's Bid Id Input Information
typedef struct {

    /// Uniquely identifiable content id
    char *content_id;

    /// Channel id of the program
    char *channel_id;

    /// Type of the stream like live,vod,dvr,catchup
    ccl_bidid_stream_type_t stream_type;
} ccl_bidid_input_info_t;

/// @brief Holds the Bid Id data
typedef struct {
    /// Holds status/error info incase of any failures
    ccl_bidid_gen_status_t status;

    /// Bid Id as per the protocol
    /// Bid Id will be null terminated string
    char bidid[CCL_BIDID_MAX_SIZE];
} ccl_bidid_data_t;

/// @brief Creates the Bid Id and associates with session if session instance is available
///
/// @param session Pointer to a ccl_session_t, if not available then pass NULL
/// @param input Input info for Bid Id creation
/// @return
/// - Returns Bid Id and its status
extern ccl_bidid_data_t ccl_create_bidid(ccl_session_t *session,
                                        const ccl_bidid_input_info_t *input);

/// @brief Associates the Bid Id with Video session.
///
/// @param session Pointer to a ccl_session_t
/// @param bidid Bid Id to be associated with the session
/// @return
/// - Returns status of Bid Id association
/// @note This API shall be called when Bid Id is generated before session creation
extern ccl_bidid_associate_status_t ccl_session_associate_bidid(ccl_session_t *session,
                                const char *bidid);

#endif /* CCLBIDID_H */

/// @}

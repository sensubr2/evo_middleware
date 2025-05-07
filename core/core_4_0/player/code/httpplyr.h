/*****************************************************************************
*  Copyright (c) 2009  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Http Player (Core) (Player)
*  File Name           :  httpplyr.h
*  Author              :  Abdul Shukur
*  Originated          :  03/09/2009
*
*  Description         :  Macros and structures required for HTTP Player.
*                      :
******************************************************************************/
#ifndef HTTPPLYR_H
#define HTTPPLYR_H

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "tnl_api.h"
#endif


#define MAX_HTTP_PLAYER_SESSIONS (1)

    /*! \brief   Default Event Reference for HTTP streams (SPTS) */
#define HTTP_PLAYER_DEFAULT_SERVICE_ID          (0xFFFF)

    /*! \brief  Default transport stream Identifier for HTTP Streams*/
#define HTTP_PLAYER_DEFAULT_TRANSPORT_STREAM_ID (0xFFFF)

    /*! \brief  Default network identifier for HTTP Streams*/
#define HTTP_PLAYER_DEFAULT_NETWORK_ID          (0xFFFF)

    /*! \brief  Default Average bit rate */
#define HTTP_PLAYER_DEFAULT_AVG_BITRATE                (48000)
    /*CQ961001*/
    /*! \brief  Default http timeout */
#define HTTP_PLAYER_DEFAULT_HTTP_NO_RESPONSE_TIMEOUT   (5000)

    /*! \brief  Default position value (in byte) */
#define HTTP_PLAYER_DEFAULT_POSITION_IN_STRING_FORMAT  ("0")

#define SPACE_FOR_TERMINATING_NULL_CHAR (1)

#define GET_POSITION                0
#define SET_POSITION                1

/* CQ961001 */
/* Convert Bytes to Bits per second (Byte = bit * 8)*/
#define PLAYER_CONV_BYTES_TO_BITS(Bps)  ((Bps) << 3)

/*! \brief   This enum holds the player HDCP status
             can be used to represent the hdcp status. */
typedef enum _http_player_hdcp_state
{
    PLAYER_HDCP_STATE_UNDEFINED = -1,        /*! \brief  hdcp status is undefined */
    PLAYER_HDCP_STATE_ENGAGED = 0,           /*! \brief  hdcp is engaged */
    PLAYER_HDCP_STATE_NOT_SUPPORTED,         /*! \brief  For MAX version, HDCP is not supported by the device; for current version,
                                                    HDCP is not supported by the device and/or any connected display */
    PLAYER_HDCP_STATE_NOT_ENGAGED,           /*! \brief  hdcp cannot be engaged */
    PLAYER_HDCP_STATE_NO_DIGITAL_OUTPUT      /*! \brief  Analog output is used*/
}HTTP_PLAYER_HDCP_STATE;

/*! \brief   This structure holds the last viewed byte position which
             can be used to play the content from that particular position. */
typedef struct _http_player_parameter_last_viewed_byte_position
{
    MEMORY_TAG position_tag;        /*! \brief  Memory tag to point to last viewed byte position in string
                                                (To play from last viewed position)
                                                Should contain only Decimal character(i.e. digit) */

    UBYTE   length;                 /*! \brief  string length of the above parameter (i.e. position)
                                                excluding the terminating NULL character */
}HTTP_PLAYER_PARAMETER_LAST_VIEWED_BYTE_POSITION;

typedef struct _http_player_play_header_info
{
    uint32_t http_header_len;        /*! \brief  http header len */
    char *header;
}HTTP_PLAYER_PLAY_HEADER_INFO;       /*! \brief  http header */

typedef struct _http_player_play_header_params
{
    uint32_t num_of_header_info;                    /*! \brief  number of http headers in the list */
    HTTP_PLAYER_PLAY_HEADER_INFO *http_header_info; /*! \brief  http header list */
}HTTP_PLAYER_PLAY_HEADER_PARAMS;

typedef struct http_player_session
{
    PLAYER_SESSION_CLASS                        session_object;
    PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS     bitrate;
    PLAYER_PARAMETER_CONTENT_DURATION           content_duration;
    PLAYER_PARAMETER_CONTENT_SIZE               content_size;
    PLAYER_PARAMETER_CONTENT_FORMAT             content_format;
    PLAYER_PARAMETER_HTTP_NO_RESPONSE_TIMEOUT   http_timeout;
    BOOLEAN                                     destroy_in_progress;
    IP_DELIVERY_DESC_EX                         ip_delivery_param;
    SERVICE_REF                                 http_player_serv_ref;
    BOOLEAN                                     get_or_set_position;
    HTTP_PLAYER_PARAMETER_LAST_VIEWED_BYTE_POSITION last_viewed_position; /* CQ961001 */
#ifdef ENABLE_MPEG_DASH
    AVCU_API_SESSION_CREATION_INFO              avcu_session_info;
#ifdef ENABLE_DRM_SUPPORT
    AVCU_CDM_API_INSTANCE_HANDLE                *avcu_cdm_session_handle;
    AVCU_CDM_API_DECRYPTER_HANDLE               avcu_cdm_decrypter_handle;
    BOOLEAN                                     drm_license_update_pending;
#endif /*ENABLE_DRM_SUPPORT*/
#endif /*ENABLE_MPEG_DASH*/
    PLAYER_PARAMETER_CURRENT_VIEWING_VIDEO_PROFILE current_video_profile;
    PLAYER_PARAMETER_CURRENT_PLAYBACK_OBSERVED_BANDWIDTH_BPS  current_plbk_obs_bandwidth;
    HTTP_PLAYER_PLAY_HEADER_PARAMS              http_play_header_params;
}HTTP_PLAYER_SESSION;




typedef struct http_player_class
{
    /* Parent classes */
    PLAYER_CLASS player;
    HTTP_PLAYER_SESSION http_player_session[MAX_HTTP_PLAYER_SESSIONS];

}HTTP_PLAYER_CLASS;

typedef struct _http_player_playback_parameters
{
    ULONG start_position;
    SHORT speed_numerator;
    USHORT speed_denominator;

}HTTP_PLAYER_PLAYBACK_PARAMETERS;

extern HTTP_PLAYER_CLASS g_http_player;

/**************************************************************************************************
 *
 *  Function Name : Player_Notify_HDCP_Status
 *  Description   : This routine is called from the client thread in MW process to update and notify
 *                  the http player about HDCP changes in version or status.
 *
 *  @param[in]     current_state             The current HDCP state. See HDCP states table for valid values.
 *  @param[in]     current_major_version     The major version number of the current HDCP version.
 *  @param[in]     current_minor_version     The minor version number of the current HDCP version.
 *
 *  Returns       : void
 *************************************************************************************************/
void Player_Notify_HDCP_Status(HTTP_PLAYER_HDCP_STATE current_state, uint32_t current_major_version, uint32_t current_minor_version);

#ifdef ENABLE_THUMBNAIL_SCRUBBING
/**************************************************************************************************
 *
 *  Function Name : Player_DecodeAndCleanUp_Thumbnail
 *  Description   : This routine is called from service provider to decode thumbnails
 *                  for thumbnail scrubbing.
 *
 *  @param[in]     start_segment_index        index of the segment from where scrubbing should start.
 *  @param[in]     segemnt_count              total number of thumbnail segments to be decoded.
 *  @param[in]     frame_limit                maximum number of frames to be decoded.
 *  @param[in]     del_start_segment          index of the segment from where frames should be deleted.
 *  @param[in]     del_segemnt_count          total number of thumbnail segments to be deleted.
 *  @param[out]    decode_resp                requested frames' url,position and index.
 *
 *  Returns       : status
 *
 *************************************************************************************************/
STATUS Player_DecodeAndCleanUp_Thumbnail(TNL_DCANDCL_REQ *dcandcl_req,TNL_DECODE_RESP *decode_resp);
#endif

/*******************************************************************************
 *
 *  Function Name : ConvertSHIMErrCodetoPlayerErrCode
 *  Description   : Converts SHIM Error codes to HTTP Player related error code
 *                  to pass to EPGE.
 *
 *  Parameters    : SHIM_MS_STATUS status
 *                  USHORT *player_error
 *  Changes       : USHORT *player_error
 *  Returns       : Nil
 *
 ******************************************************************************/
void ConvertSHIMErrCodetoPlayerErrCode(SHIM_MS_STATUS status, USHORT *player_error);
extern STATUS NwPlbGetFileDuration(XCONNECTION xconnection);



#endif /* End of #ifndef HTTPPLYR_H */

/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    : VWS Transcode
*  File Name           : vwss_transcoder.h
*  Author              : Ramneek Grover
*  Originated          : 02-DEV-2015
*
*  Description         : This file provides profile id for transcode profile string.
*
******************************************************************************/
#ifndef __VWSS_TRANSCODE_H__
#define __VWSS_TRANSCODE_H__

/* TODO:: Below macro is in sync with upnp macro we need to use that
macro/need to move both macros to common place */
#define VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH       (128)
#define VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH   (30)

#define VWSS_TRANSCODING_CONFIG_FILE              "systemcommon.cfg"
/* Configuration Session defines */
#define VWSS_TRANSCODING_CONF_SECTION_NAME        "NETWORK_STREAMING"
#define VWSS_TRANSCODING_CONFIG_CONTENT_STREAMING_URI_PREFIX_ITEM "TRANSCODE_URI_PATH"
#define VWSS_TRANSCODING_CONFIG_CONTENT_STREAMING_PORT_NUMBER     "TRANSCODE_PORT_NUMBER"
#define VWSS_TRANSCODING_CONFIG_CONTENT_TRANSFER_URI_PREFIX_ITEM    "SIDELOAD_URI_PATH"
#define VWSS_TRANSCODING_CONFIG_CONTENT_TRANSFER_PORT_NUMBER    "SIDELOAD_PORT_NUM"
#define VWSS_TRANSCODING_CONFIG_LIVE_STREAMING_URI_PREFIX_ITEM "LIVE_STREAMING_URI_PATH"
#define VWSS_TRANSCODING_CONFIG_LIVE_STREAMING_PORT_NUMBER     "LIVE_STREAMING_PORT_NUM"
#define VWSS_TRANSCODING_CONFIG_SUBTITLE_QUERY_URI_PREFIX_ITEM "TRANSCODE_CAPTION_URI_PATH"
#define VWSS_TRANSCODING_CONFIG_SUBTITLE_QUERY_PORT_NUMBER     "TRANSCODE_CAPTION_PORT_NUMBER"

#define VWSS_TRANSFER_CONF_SECTION_NAME        "TRANSFER"
#define VWSS_TRANSFER_CONFIG_SUBTITLE_QUERY_URI_PREFIX_ITEM "TRANSFER_CAPTION_URI_PATH"
#define VWSS_TRANSFER_CONFIG_SUBTITLE_QUERY_PORT_NUMBER "TRANSFER_CAPTION_PORT_NUMBER"

#define VWSS_LIVE_STREAMING_URL_SCHEME                "http://"
#define VWSS_CONTENT_TRANSFER_URL_SCHEME              "http://"
#define VWSS_CONTENT_STREAMING_URL_SCHEME             "http://"

#define VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH     64

typedef struct vwss_transcoder_profile
{
    ULONG    profile_id;        /* Profile id */
    UBYTE    profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH];   /* Profile name string: Formed by CORE */
}VWSS_TRANSCODER_PROFILE;

/* Content streaming related configuration */
typedef struct vwss_content_streaming_config
{
    UBYTE   uri_prefix[VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;
}VWSS_CONTENT_STREAMING_CONFIG;
/* Content live streaming related configuration */
typedef struct vwss_content_live_streaming_config
{
    UBYTE   uri_prefix[VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;
}VWSS_CONTENT_LIVE_STREAMING_CONFIG;

/* Transcode download url related configuration */
typedef struct vwss_content_transfer_config
{
    UBYTE   uri_prefix[VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   port_no;
}VWSS_CONTENT_TRANSFER_CONFIG;

typedef struct vwss_subtitle_config
{
    UBYTE   transcode_uri_prefix[VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   transcode_port_no;
    UBYTE   transfer_uri_prefix[VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH];
    ULONG   transfer_port_no;
}VWSS_SUBTITLE_CONFIG;

/* Transcoder related configuration */
typedef struct vwss_transcoder_config
{
    USHORT                          num_profiles;  /* Number of transcoding profiles */
    VWSS_TRANSCODER_PROFILE         *profiles;  /* transcoder profiles information */
    VWSS_CONTENT_STREAMING_CONFIG   content_streaming;  /* Content streaming related information */
    VWSS_CONTENT_TRANSFER_CONFIG    content_transfer;  /*Contains transcode item downloading information */
    VWSS_CONTENT_LIVE_STREAMING_CONFIG    content_live_streaming;  /*Content live streaming related information */
    VWSS_SUBTITLE_CONFIG subtitle_config;
}VWSS_TRANSCODER_CONFIG;

/* VWSS Container Types */
typedef enum _vwss_container_type
{
    VWSS_CONTAINER_TYPE_NONE,
    VWSS_CONTAINER_TYPE_EPG,
    VWSS_CONTAINER_TYPE_PVR,
    VWSS_CONTAINER_TYPE_TUNER,
    VWSS_CONTAINER_TYPE_MAX
}VWSS_CONTAINER_TYPE;

typedef enum vwss_pvr_uri_type
{
    VWSS_PVR_URI_TYPE_INVALID = 0x00000000,
    VWSS_PVR_URI_TYPE_FILE = 0x00000001,
    VWSS_PVR_URI_TYPE_ARA = 0x00000002,
    VWSS_PVR_URI_TYPE_CONTENT_STREAMING = 0x00000004,
    VWSS_PVR_URI_TYPE_CONTENT_TRANSFER = 0x00000008
}VWSS_PVR_URI_TYPE;

/* Recorded Content streaming uri extract */
typedef struct vwss_content_streaming_uri_extract
{
    ULONG    profile_id;
    ULONG    program_id;

}VWSS_CONTENT_STREAMING_URI_EXTRACT;

/* Content transfer uri extract */
typedef struct vwss_content_transfer_uri_extract
{
    ULONG    program_id;

}VWSS_CONTENT_TRANSFER_URI_EXTRACT;

typedef struct vwss_live_streaming_uri_extract
{
    ULONG       profile_id;
    USHORT      ser_id;
    USHORT      nw_id;
    USHORT      ts_id;
}VWSS_LIVE_STREAMING_URI_EXTRACT;

typedef union vwss_uri_extract_union
{
    VWSS_CONTENT_STREAMING_URI_EXTRACT    content_streaming;
    VWSS_CONTENT_TRANSFER_URI_EXTRACT     content_transfer;
    VWSS_LIVE_STREAMING_URI_EXTRACT       live_streaming;
}VWSS_URI_EXTRACT_UNION;

typedef struct
{
    VWSS_CONTAINER_TYPE       container_type;
    VWSS_PVR_URI_TYPE         uri_type;
    VWSS_URI_EXTRACT_UNION    extract;

}VWSS_URI_EXTRACT;

typedef enum vwss_tuner_uri_type
{
    VWSS_TUNER_URI_TYPE_INVALID = 0x00000000,
    VWSS_TUNER_URI_TYPE_SERVICE = 0x00000001,
    VWSS_TUNER_URI_TYPE_ALTERNATE_SERVICE = 0x00000002,
    VWSS_TUNER_URI_TYPE_SERVICE_STREAMING = 0x00000004,
    VWSS_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING = 0x00000008,
    VWSS_TUNER_URI_TYPE_LIVE_STREAMING = VWSS_TUNER_URI_TYPE_SERVICE_STREAMING | VWSS_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING,

}VWSS_TUNER_URI_TYPE;

typedef SYSTEM_STATUS (*VWSS_PARSE_URI)(UBYTE *uri,
                                    VWSS_URI_EXTRACT *extract);


/******************************************************************************
 *  Function Name : VWSS_TranscodingInit
 *****************************************************************************/
 /*!
 *  \brief          To get supported transcoded profiles info
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_TranscodingInit(void);

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetTranscodeProfileName
 *****************************************************************************/
 /*!
 *  \brief          To get transcode profile name from Profile Id
 *
 *  \param[IN]      profileId
 *
 *  \param[OUT]     profile_name
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_TRANSCODE_GetTranscodeProfileName(ULONG profileId,  UBYTE *profile_name);

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetProfileIdFromProfileName
 *****************************************************************************/
 /*!
 *  \brief          To get transcode profile Id from Profile name string
 *
 *  \param[IN]      profile_strs
 *
 *  \param[OUT]     profile_id
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_TRANSCODE_GetProfileIdFromProfileName(UBYTE *profile_str,ULONG *profile_id);

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetTranscoderConfig
 *****************************************************************************/
 /*!
 *  \brief          To get transcoder config
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     VWSS_TRANSCODER_CONFIG *
 *
 *  \return         VWSS_TRANSCODER_CONFIG *.
 *
 *****************************************************************************/
 VWSS_TRANSCODER_CONFIG *VWSS_TRANSCODE_GetTranscoderConfig(void);

/******************************************************************************
 *  Function Name : VWSS_IF_ParseUri
 *****************************************************************************/
 /*!
 *  \brief          VWS utility for uri parsing.
 *
 *  \param[IN]      uri & uri_extract.
 *
 *  \param[OUT]     None.
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_IF_ParseUri(UBYTE *uri, VWSS_URI_EXTRACT *extract);

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_IsValidTranscoderProfile
 *****************************************************************************/
 /*!
 *  \brief          VWS utility for verifying the Transcoding profile is correct or not.
 *
 *  \param[IN]      uri .
 *
 *  \param[OUT]     None.
 *
 *  \return         BOOLEAN - Upon success.
 *                  FALSE - Otherwise.
 *****************************************************************************/
BOOLEAN VWSS_TRANSCODE_IsValidTranscoderProfile(UBYTE *uri);


/******************************************************************************
 *  Function Name : VWSS_Transcode_ParseUri
 *****************************************************************************/
 /*!
 *  \brief          VWS utility for parshing URi.
 *
 *  \param[IN]      uri .
 *
 *  \param[OUT]      uri_extract.
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *****************************************************************************/
SYSTEM_STATUS VWSS_Transcode_ParseUri(UBYTE *uri, VWSS_URI_EXTRACT *extract);

#endif/*end of __VWSS_TRANSCODE_H__*/


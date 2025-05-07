/*
    Copyright (c) NDS Limited 2006-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SYSTEMJOB_H_
#define SYSTEMJOB_H_

/**
 * @addtogroup SYSTEM_COMMON
 *
 * @{
 */

/** @brief System job types */
typedef enum SYSTEMJOB_TYPE_TAG
{
    SYSTEMJOB_TYPE_UNDEF = 0,

    SYSTEMJOB_TYPE_SCAN,               /*!< @brief manual or frequential scan to acquire SI */
    SYSTEMJOB_TYPE_CAPTURE,            /*!< @brief generic job for SI, carousel, software downloads */
    SYSTEMJOB_TYPE_LIVE_VIEWING,       /*!< @brief live viewing job */
    SYSTEMJOB_TYPE_IP_VOD_PLAYBACK,    /*!< @brief IP VOD playback job */
    SYSTEMJOB_TYPE_RB_RECORD,          /*!< brief review buffer record job */
    SYSTEMJOB_TYPE_RB_PLAY,            /*!< brief review buffer play job */
    SYSTEMJOB_TYPE_RECORD,             /*!< @brief record job */
    SYSTEMJOB_TYPE_REMINDER,           /*!< @brief reminder job */
    SYSTEMJOB_TYPE_PLAYBACK,           /*!< @brief playback job */
    SYSTEMJOB_TYPE_LIVE_RESERVATION,   /*!< @brief live reservation job type */
    SYSTEMJOB_TYPE_DOWNLOAD,           /*!< @brief download job */
    SYSTEMJOB_TYPE_DOWNLOAD_RESET_JOB, /*!<@brief sw download reset job */
    SYSTEMJOB_TYPE_PASSIVE_STANDBY,    /*!<@brief Passive Standby job */
    SYSTEMJOB_TYPE_AUTOMATIC_SYSTEM_MAINTAINANCE_TASK,    /*!<@brief scheduled system maintenance job */
    SYSTEMJOB_TYPE_MANUAL_SYSTEM_MAINTAINANCE_TASK,    /*!<@brief scheduled system maintenance job */
    SYSTEMJOB_TYPE_SW_UPDATE_SCAN,     /*!<@brief sw download scan job  */
    SYSTEMJOB_TYPE_BDL_RECORD,         /*!< @brief BDL (Broadcast Download) record job */
    SYSTEMJOB_TYPE_LIVE_TO_HTTP,       /*!< @brief destination of this job will be a Network Destination Locator */
    SYSTEMJOB_TYPE_PLAY_TO_HTTP,       /*!< @brief destination of this job will be a Network Destination Locator */
    SYSTEMJOB_TYPE_STREAM_FROM_HTTP,   /*!< @brief destination of this job will be an Output Device Locator. This job type has been DEPRECATED */
    SYSTEMJOB_TYPE_PLAY_FROM_HORIZONTAL_FILE,     /*!< @brief play from horizontal file */
    SYSTEMJOB_TYPE_OTT_ABR_LIVE,       /*!< @brief OTT(Over the Top) adaptive bitrate live job */
    SYSTEMJOB_TYPE_PLAY_NFF_TO_HTTP,   /*!< @brief play NFF to HTTP */
    SYSTEMJOB_TYPE_HEALTH_CHECK,       /*!< @brief job type health check */
    SYSTEMJOB_TYPE_PLAY_NFF_FROM_HTTP,         /*!< @brief play NFF from HTTP */
    SYSTEMJOB_TYPE_MP2TS_IP_CAPTURE,           /*!< @brief MPEG2 Transport Stream IP Capture job */
    SYSTEMJOB_TYPE_RB_PLAY_TO_HTTP,                  /*!< @brief play a Review Buffer recording to an IP Client using the PLAY_TO_HTTP Media Connection */
    SYSTEMJOB_TYPE_LIVE_FROM_HTTP,                   /*!< @brief for managing live viewing on IP client */
    SYSTEMJOB_TYPE_PLAY_FROM_HTTP,                   /*!< @brief for managing playback on IP client */
    SYSTEMJOB_TYPE_RB_PLAY_FROM_HTTP,                /*!< @brief for managing Review Buffer playback on IP Client */
    SYSTEMJOB_TYPE_OTT_ABR_VOD,                      /*!< @brief OTT(Over the Top) adaptive bitrate VOD job*/
    SYSTEMJOB_TYPE_IPTV_LIVE ,                 /*!< @brief IPTV live*/
    SYSTEMJOB_TYPE_IPTV_LIVE_TO_HTTP ,         /*!< @brief IPTV live to HTTP*/
    SYSTEMJOB_TYPE_IPTV_RECORD ,               /*!< @brief IPTV Record*/
    SYSTEMJOB_TYPE_VOD,                        /*!< @brief job type VOD */
    SYSTEMJOB_TYPE_VOD_TO_HTTP,                /*!< @brief job type VOD to HTTP */
    SYSTEMJOB_TYPE_VOD_FROM_HTTP,              /*!< @brief job type VOD from HTTP */
    SYSTEMJOB_TYPE_GATEWAY_STANDBY,            /*!< @brief Gateway Standby job */
    SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_VOD,    /*!< @brief for managing Smooth Streaming VOD playback */
    SYSTEMJOB_TYPE_MS_SMOOTH_STREAM_TO_HTTP,   /*!< @brief job type smooth stream to http */
    SYSTEMJOB_TYPE_SEGMENTED_DOWNLOAD,            /*!< @brief Segmented Download job  */
    SYSTEMJOB_TYPE_TRANSCODE_RECORDING_TO_HTTP,    /*!< @brief job type transcode recording to HTTP */
    SYSTEMJOB_TYPE_TRANSCODE_RB_PLAY_TO_HTTP,  /*!< @brief job type for Transcode review buffer Play to HTTP */
    SYSTEMJOB_TYPE_MS_SMOOTH_STREAMING_LIVE,   /*!< @brief for managing Smooth Streaming LIVE playback */
    SYSTEMJOB_TYPE_IPTV_RB_RECORD,             /*!< @brief for IPTV Review Buffer record*/
    SYSTEMJOB_TYPE_IPTV_VOD,                   /*!< @brief job type for IPTV VOD */
    SYSTEMJOB_TYPE_TRANSCODING_RECORDING,      /*!< @brief job type for Transcoding recording */
    SYSTEMJOB_TYPE_SOFTWARE_DOWNLOAD,          /*!< @brief job type for Software download*/
    SYSTEMJOB_TYPE_TRANSCODED_CONTENT_TRANSFER,      /*!< @brief job type for Starting a transcoded content transfer*/
    SYSTEMJOB_TYPE_ES_PLAYBACK,                /*!< @brief job type for ES PLAYBACK */
    SYSTEMJOB_TYPE_EPG_ITEM,                   /*!< @brief job type for EPG ITEM */
    SYSTEMJOB_TYPE_LAST
} SYSTEMJOB_Type;

/* @} */

#endif /* SYSTEMJOB_H_ */

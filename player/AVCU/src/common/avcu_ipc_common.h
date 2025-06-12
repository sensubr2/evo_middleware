/*
  Copyright (c) NDS Limited 2015

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_IPC_COMMON_H_
#define AVCU_IPC_COMMON_H_

#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "system_common.h"
#endif
#include "systemlocator.h"
#include "nds/xstd.h"

#define AVCU_IPC_MAX_CLIENTS 1 /* There is only one client player in APP process */

#define AVCU_IPC_COMPONENT_NAME "AVCU"

#define AVCU_CONFIG_FILE_NAME  "avcu.cfg"


#define AVCU_IPC_EVENTID_THREAD_EXIT 0x1
#define AVCU_IPC_EVENTID_DISCONNECT_REQUEST 0x2
#define AVCU_IPC_EVENTID_SESSION_MSG 0x3
#define AVCU_IPC_MAX_URI_SIZE (4096u)
#define AVCU_IPC_MAX_FILE_PATH_SIZE (128u)

/* Defines the types of message passed between AVCU client and server */
typedef enum AVCU_IPC_MESSAGE_TYPE_Tag
{
    AVCU_IPC_MSG_UNDEF                      = 0U,
    AVCU_IPC_MSG_CREATE_SESSION             = 1U, /* AVCU client request to create a new session */
    AVCU_IPC_MSG_DESTROY_SESSION            = 2U, /* AVCU client request to destroy the specified session */
	AVCU_IPC_MSG_SESSION_SEND_SAMPLES       = 3U, /* AVCU client updates sample info of the samples copied in contiguous memory */
	AVCU_IPC_MSG_SESSION_EVENT              = 4U, /* Session event from server to client, could be error or requesting more samples */
	AVCU_IPC_MSG_CREATE_SESSION_REPLY       = 5U, /* AVCU server response for client's create session request */
	AVCU_IPC_MSG_DESTROY_SESSION_REPLY      = 6U, /* AVCU server response for client's destroy session request. */
	AVCU_IPC_MSG_SESSION_SEND_SAMPLES_REPLY = 7U, /* AVCU server response for client's send samples request */
	AVCU_IPC_MSG_UPDATE_STREAM_INFO			= 8U, /* AVCU client request to update ES Stream Info */
	AVCU_IPC_MSG_UPDATE_STREAM_INFO_REPLY 	= 9U, /* AVCU server response for client's update ES Stream Info request */
	AVCU_IPC_MSG_FLUSH_AUDIO                = 10U,
	AVCU_IPC_MSG_FLUSH_AUDIO_REPLY          = 11U,
 	AVCU_IPC_MSG_LAST                       = 12U
}AVCU_IPC_MESSAGE_TYPE;

/* Structure representing data for session creation */
typedef struct AVCU_API_SESSION_CREATE_CONFIG_Tag
{
	AVCU_API_SOURCE_TYPE    sourceType;
	uint32_t                numStreams;
	AVCU_API_ES_STREAM_INFO streamInfo[MAX_MSE_STREAMS];
    uint32_t                uri_of_manifest_size;
    char                    uri_of_manifest[AVCU_IPC_MAX_URI_SIZE];
    bool                    cbListener_set; // true if PLAYER provided a callback, false otherwise.
    uint8_t                 isSecure;    /* !< @brief the flag indicate, use secure video pipeline for playback */
}AVCU_API_SESSION_CREATE_CONFIG;

typedef struct AVCU_API_SESSION_FLUSH_AUDIO_INFO_Tag
{
    uint32_t                sampleNumberToIgnore;
    uint32_t                requestID;
    AVCU_API_TIME_STAMP position;
}AVCU_API_SESSION_FLUSH_AUDIO_INFO;

/* Structure representing the session sample info */
typedef struct AVCU_API_SESSION_SAMPLE_INFO_Tag
{
    uint32_t numSamples;
    uint32_t requestId;
    AVCU_API_STREAM_STATUS stream_status;
}AVCU_API_SESSION_SAMPLE_INFO;

/* Structure used for AVCU client server message communication */
typedef struct AVCU_IPC_MESSAGE_Tag
{
    AVCU_IPC_MESSAGE_TYPE type; /* Represents the type of message */
    uint32_t sessionHandle;
    SYSTEM_STATUS status; /* Valid only for *REPLY* type of messages */
    union {
        AVCU_API_SESSION_CREATE_CONFIG sessionCreateInfo;    /* Valid if message type is CREATE_SESSION */
        AVCU_API_SESSION_FLUSH_AUDIO_INFO sessionFlushInfo;    /* Valid if message type is CREATE_SESSION */
        AVCU_API_SESSION_CREATION_INFO sessionInfo; /* Valid if message type is CREATE_SESSION_REPLY */
        AVCU_API_SESSION_SAMPLE_INFO sessionSampleInfo; /* Valid if message type is SESSION_SEND_SAMPLES */
        AVCU_API_SESSION_EVENT sessionEvent; /* Valid if message type is SESSION_EVENT */
    }sessionData;
}AVCU_IPC_MESSAGE;

SYSTEM_STATUS initIpcDiagSegments(void);
#endif /* AVCU_IPC_COMMON_H_ */

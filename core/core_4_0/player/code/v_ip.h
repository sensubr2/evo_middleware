/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : VOD over IP
*  Task/Module Name    : PLAYER
*  File Name           : v_ip.h
*  Author              : J Harish Prabhu
*  Originated          : Sep 14, 2005
*
*  Description         : IP Player internal data structures and prototypes
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef V_IP_H
#define V_IP_H

#define MAX_VOD_IP_PLAYER_SESSIONS  (1)

#define VOD_SERVER_URL_LENGTH (254)

#ifndef MAX_IPV4_ADDR_LENGTH
#define MAX_IPV4_ADDR_LENGTH (16)
#endif

#define DEFAULT_STB_STRM_PORT (2300)

typedef struct vod_ip_player_tag
{
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_CLASS *session_object;
}VOD_IP_PLAYER_VCAL_TAG;

/*streaming protocol*/
typedef enum vod_streaming_protocol
{
    VOD_STRM_PROTOCOL_RTP = 0,
    VOD_STRM_PROTOCOL_UDP
}VOD_STEAMING_PROTOCOL;

typedef enum ready_to_play_status
{
    CW_OK = 0,
    CW_NOT_OK,
    AWAITING_CW
}READY_TO_PLAY_STATUS;

/* Session data structure */
typedef struct vod_ip_player_session
{
    PLAYER_SESSION_CLASS session_object;
    VOD_IP_PLAYER_VCAL_TAG vcal_tag;
    UBYTE   dest_ip_addr[MAX_IPV4_ADDR_LENGTH];
    UBYTE src_ip_addr[MAX_IPV4_ADDR_LENGTH];
    MEMORY_TAG   playlist_buffer_tag;
    ULONG   playlist_buff_size;
    ULONG   ssrc;
    ULONG   prev_pts;
    ULONG   prev_position;
    READY_TO_PLAY_STATUS cw_status;
    BOOLEAN jump_and_set_speed;
    VOD_STEAMING_PROTOCOL streaming_protocol;
    UBYTE   *fecm;
    UBYTE   *assetID;
    USHORT  fecm_len;
    USHORT  assetID_len;
    USHORT  src_strm_port;
    USHORT  dest_strm_port;
    USHORT prev_speed_denominator;
    SHORT prev_speed_numerator;
    ULONG   flags;
    /* CQ899404 */
    ULONG   content_duration;
    ULONG group_id; /* this is needed in case of SCTV IP VOD */
}VOD_IP_PLAYER_SESSION;

typedef struct vod_ip_player_class
{
    /* Parent classes */
    PLAYER_CLASS player;
    VOD_IP_PLAYER_SESSION vod_ip_session[MAX_VOD_IP_PLAYER_SESSIONS];

    /* VOD-IP Player Specific stuff needs to go here */

}VOD_IP_PLAYER_CLASS;

extern VOD_IP_PLAYER_CLASS g_vod_ip_player;

#endif /*!V_IP_H*/


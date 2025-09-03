
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_client.h
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Data structures and enumerations needed for 
*                             Client-Server communication
*
******************************************************************************/

#ifndef __RFB_CLIENT_H__
#define __RFB_CLIENT_H__
 

#define RFB_SETPIXELFORMAT_CMD           (1)  /* set pixel format */
#define RFB_SETENCODINGS_CMD             (2)  /* set encodings */
#define RFB_FRAMEBUFFERUPDATEREQUEST_CMD (3)  /* Frame buffer update Request */
#define RFB_KEYEVENT_CMD                 (4)  /* Key event */
#define RFB_POINTEREVENT_CMD             (5)  /* Pointer event */
#define RFB_CLIENTCUTTEXT_CMD            (6)  /* Client cut text */

/* Mapping of the protocol versions to integers */
#define RFB_PROTOCOL_3_3 33  /* Version 3.3 */
#define RFB_PROTOCOL_3_5 33  /* 3.5 also maps to 3.3 */
#define RFB_PROTOCOL_3_7 37  /* version 3.7 */
#define RFB_PROTOCOL_3_8 38  /* Version 3.8 */

#define RFB_ERROR_STRING_LENGTH 30
#define RFB_HANDSHAKE_BUFFER_LENGTH  16
#define RFB_RFB_VERSION_STRING_LENGTH  12

/* Server init message - Sent by server*/
typedef struct RFB_Init_Message_t
{
    uint16_t framebuffer_width;  /* Width of the frame buffer */
    uint16_t framebuffer_height; /* Height of the frame buffer */
    RFB_IF_PixelFormat server_pixel_format; /* server’s natural pixel format */
    uint32_t name_length;  /* Length of the server name */
    char  name_string[20]; /* name of the server */
}RFB_Init_Message;


/* Set Pixel fromat command and associated data -- Sent by Client */
typedef struct RFB_SetPixelFormatCmd_t
{
    uint8_t message_type;   /* RFB_SETPIXELFORMAT_CMD */
    uint8_t padding[3];     /* Padding Bytes */
    RFB_IF_PixelFormat pixel_format; /* Pixel format requested by client */
}RFB_SetPixelFormatCmd;


/* Set Encoding Command and associated data - sent by cllient */
typedef struct RFB_SetEncodingCmd_t
{
    uint8_t message_type; /* RFB_SETENCODINGS_CMD */
    uint8_t padding;      /* Padding bytes */
    uint16_t nb_encodings; /* Nb of encodings */
}RFB_SetEncodingCmd;


/* Frame buffer update request - sent by cllient */
typedef struct RFB_FBUpdateRequestCmd_t
{
    uint8_t message_type;  /* RFB_FRAMEBUFFERUPDATEREQUEST_CMD */
    uint8_t incremental;   /* Need incremantal FB updates or complete FB Updates */
    uint16_t x_position;   /* Starting X Co-ordinate */
    uint16_t y_position;   /* Starting Y Co-ordinate */
    uint16_t width;         /* Width of the frame buffer */
    uint16_t height;        /* Height of the frame buffer */
    uint32_t port_nb;
}RFB_FBUpdateRequestCmd;


/* Key Event command - sent by cllient*/
typedef struct RFB_KeyEventCmd_t
{
    uint8_t message_type;  /* RFB_KEYEVENT_CMD */
    uint8_t down_flag;     /* Key down or key up flag */
    uint8_t padding;        /* Padding Bytes */
    uint32_t key;           /* Key value */
}RFB_KeyEventCmd;


/* Pointer event */
typedef struct RFB_PointerEventCmd_t
{
    uint8_t message_type;  /* RFB_POINTEREVENT_CMD */
    uint8_t button_mask;    /* Button mask */
    uint16_t x_position;    /* X pos */
    uint16_t y_position;    /* Y Pos */
}RFB_PointerEventCmd;


/* RFB_POINTEREVENT_CMD */
typedef struct RFB_ClientCutTxtCmd_t
{
    uint8_t message_type;   /* RFB_POINTEREVENT_CMD */
    uint8_t padding[3];     /* Padding bytes */
    uint32_t length;        /* Length of the copied text */
    /* length U8 array text -- is not added. shall be read seperately */
}RFB_ClientCutTxtCmd;

/* Union of all the expected commands from the RFB Client */
typedef union RFB_ClientCmds_t
{
    RFB_SetPixelFormatCmd pixel_fmt_cmd; /* Set Pixel Format */
    RFB_SetEncodingCmd    encoding_cmd;  /* Set Encoding Command */
    RFB_FBUpdateRequestCmd  fbupdate_req_cmd; /* Frame buffer update request */
    RFB_KeyEventCmd       key_event_cmd;  /* key event Command */
    RFB_PointerEventCmd   pointer_event_cmd;  /* pointer Event Command */
    RFB_ClientCutTxtCmd   client_cut_text_cmd; /* Client cut text command */
}RFB_ClientCmds;

/*
RFB_SessionInfo
The session information which has the details regarding RFB clients shall use the below prototype
*/
typedef struct RFB_SessionInfo_t
{
    int32_t                client_sock_fd; /* Socket fd returned by accept () for a each new session */
    RFB_IF_SessionID       session_id_info;      /* Session id associated with the session */
    RFB_Protocol           protocol;       /* vnc protocol used for this session*/
    RFB_TextMessage        client_cut_text; /* Client cut text for the session */
    uint32_t               wakeup_time; /* session would be woken up when this time expires */
}RFB_SessionInfo;

/* Data structure used for managing the client sessions */
typedef struct RFB_SessionList_t
{
    RFB_SessionInfo          session;  /* Structure holding the session information */
    struct RFB_SessionList_t *next_session;  /* Next pointer for traversing the list */
    struct RFB_SessionList_t *prev_session;  /* Prev pointer for traversing the list */
}RFB_SessionList;

/* Display the session list for free or active sessions - used for debugging alone */
typedef struct RFB_FBUpdateRequestInfo_t
{
    uint32_t fb_update_request_id;
//    RFB_SessionInfo *client_session;
//    RFB_IF_ScreenInfo rfb_fb;
//    RFB_IF_SessionID       client_id;
//    bool  is_incremental;
}RFB_FBUpdateRequestInfo;
void display_session_list(RFB_SessionList *session_list,const char *caption_str);

/* get the memory for a session */
RFB_SessionList *rfb_allocate_session (void);

/* Reset all the active sessions and the lists*/
void rfb_setup_session(void);

/* Free the session asociated with the client */
void rfb_free_session (RFB_SessionList *session);

SYSTEM_STATUS rfb_get_session_info( RFB_IF_SessionID *  SessionID, uint32_t *pNbSession );
SYSTEM_STATUS rfb_close_client_connection(RFB_SessionList *client_id);

/* read the requests from the RFB clients and handle them */
SYSTEM_STATUS fb_handle_client_request(int32_t client_fd);

/* Will be invoked for any new client. It sets up the RFB handshaking and initialisation process */
SYSTEM_STATUS  rfb_handle_client_connection(void);
SYSTEM_STATUS rfb_add_pending_requests(RFB_FBUpdateRequestCmd *fb_update_req, RFB_SessionInfo *client_session);
/* retrieves the session details of the required clients */
SYSTEM_STATUS rfb_handle_fb_update_request(int32_t set_request_id);
int32_t rfb_send_fb_to_client();
SYSTEM_STATUS rfb_handle_client_request(int32_t client_fd);
#endif

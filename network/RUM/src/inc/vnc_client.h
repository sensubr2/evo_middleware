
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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_client.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Data structures and enumerations needed for 
*                             Client-Server communication
*
******************************************************************************/

#ifndef __VNC_CLIENT_H__
#define __VNC_CLIENT_H__


#define VNC_SETPIXELFORMAT_CMD           (1)  /* set pixel format */
#define VNC_SETENCODINGS_CMD             (2)  /* set encodings */
#define VNC_FRAMEBUFFERUPDATEREQUEST_CMD (3)  /* Frame buffer update Request */
#define VNC_KEYEVENT_CMD                 (4)  /* Key event */
#define VNC_POINTEREVENT_CMD             (5)  /* Pointer event */
#define VNC_CLIENTCUTTEXT_CMD            (6)  /* Client cut text */

/* Mapping of the protocol versions to integers */
#define VNC_PROTOCOL_3_3 33  /* Version 3.3 */
#define VNC_PROTOCOL_3_5 33  /* 3.5 also maps to 3.3 */
#define VNC_PROTOCOL_3_7 37  /* version 3.7 */
#define VNC_PROTOCOL_3_8 38  /* Version 3.8 */

#define VNC_ERROR_STRING_LENGTH 30
#define VNC_HANDSHAKE_BUFFER_LENGTH  16
#define VNC_RFB_VERSION_STRING_LENGTH  12

/* Server init message - Sent by server*/
typedef struct VNC_Init_Message_t
{
    uint16_t framebuffer_width;  /* Width of the frame buffer */
    uint16_t framebuffer_height; /* Height of the frame buffer */
    VNC_IF_PixelFormat server_pixel_format; /* server’s natural pixel format */
    uint32_t name_length;  /* Length of the server name */
    char  name_string[20]; /* name of the server */
}VNC_Init_Message;


/* Set Pixel fromat command and associated data -- Sent by Client */
typedef struct VNC_SetPixelFormatCmd_t
{
    uint8_t message_type;   /* VNC_SETPIXELFORMAT_CMD */
    uint8_t padding[3];     /* Padding Bytes */
    VNC_IF_PixelFormat pixel_format; /* Pixel format requested by client */
}VNC_SetPixelFormatCmd;


/* Set Encoding Command and associated data - sent by cllient */
typedef struct VNC_SetEncodingCmd_t
{
    uint8_t message_type; /* VNC_SETENCODINGS_CMD */
    uint8_t padding;      /* Padding bytes */
    uint16_t nb_encodings; /* Nb of encodings */
}VNC_SetEncodingCmd;


/* Frame buffer update request - sent by cllient */
typedef struct VNC_FBUpdateRequestCmd_t
{
    uint8_t message_type;  /* VNC_FRAMEBUFFERUPDATEREQUEST_CMD */
    uint8_t incremental;   /* Need incremantal FB updates or complete FB Updates */
    uint16_t x_position;   /* Starting X Co-ordinate */
    uint16_t y_position;   /* Starting Y Co-ordinate */
    uint16_t width;         /* Width of the frame buffer */
    uint16_t height;        /* Height of the frame buffer */
}VNC_FBUpdateRequestCmd;


/* Key Event command - sent by cllient*/
typedef struct VNC_KeyEventCmd_t
{
    uint8_t message_type;  /* VNC_KEYEVENT_CMD */
    uint8_t down_flag;     /* Key down or key up flag */
    uint8_t padding;        /* Padding Bytes */
    uint32_t key;           /* Key value */
}VNC_KeyEventCmd;


/* Pointer event */
typedef struct VNC_PointerEventCmd_t
{
    uint8_t message_type;  /* VNC_POINTEREVENT_CMD */
    uint8_t button_mask;    /* Button mask */
    uint16_t x_position;    /* X pos */
    uint16_t y_position;    /* Y Pos */
}VNC_PointerEventCmd;


/* VNC_POINTEREVENT_CMD */
typedef struct VNC_ClientCutTxtCmd_t
{
    uint8_t message_type;   /* VNC_POINTEREVENT_CMD */
    uint8_t padding[3];     /* Padding bytes */
    uint32_t length;        /* Length of the copied text */
    /* length U8 array text -- is not added. shall be read seperately */
}VNC_ClientCutTxtCmd;

/* Union of all the expected commands from the VNC Client */
typedef union VNC_ClientCmds_t
{
    VNC_SetPixelFormatCmd pixel_fmt_cmd; /* Set Pixel Format */
    VNC_SetEncodingCmd    encoding_cmd;  /* Set Encoding Command */
    VNC_FBUpdateRequestCmd  fbupdate_req_cmd; /* Frame buffer update request */
    VNC_KeyEventCmd       key_event_cmd;  /* key event Command */
    VNC_PointerEventCmd   pointer_event_cmd;  /* pointer Event Command */
    VNC_ClientCutTxtCmd   client_cut_text_cmd; /* Client cut text command */
}VNC_ClientCmds;

/*
VNC_SessionInfo
The session information which has the details regarding VNC clients shall use the below prototype
*/
typedef struct VNC_SessionInfo_t
{
    int32_t                client_sock_fd; /* Socket fd returned by accept () for a each new session */
    VNC_IF_SessionID       session_id_info;      /* Session id associated with the session */
    VNC_Protocol           protocol;       /* vnc protocol used for this session*/
    uint32_t               nb_leftover_fb_updates;   /* nb of unhandled FB update requests */
    VNC_FBUpdateRequest    leftover_fb_updates[MAX_NB_FB_UPDATE_REQUEST]; /* list of rectangles that's requested by client */
    uint32_t               nb_dirty_rectangles; /* Nb of dirty rectangles */
    VNC_IF_Rectangle       dirty_rect[MAX_NB_DIRTY_RECTANGLES];    /* List of dirty rectangles */
    VNC_IF_KeyEvents       key_down_buf[MAX_NB_KEYDOWN_EVENTS];   /* Unreleased keys */
    uint32_t               nb_key_down_events; /* Non-posted key up events  */
    VNC_TextMessage        client_cut_text; /* Client cut text for the session */
    uint32_t               wakeup_time; /* session would be woken up when this time expires */
}VNC_SessionInfo;

/* Data structure used for managing the client sessions */
typedef struct VNC_SessionList_t
{
    VNC_SessionInfo          session;  /* Structure holding the session information */
    struct VNC_SessionList_t *next_session;  /* Next pointer for traversing the list */
    struct VNC_SessionList_t *prev_session;  /* Prev pointer for traversing the list */
}VNC_SessionList;

/* Display the session list for free or active sessions - used for debugging alone */
void display_session_list(VNC_SessionList *session_list,const char *caption_str);

/* get the memory for a session */
VNC_SessionList *vnc_allocate_session (void);

/* Reset all the active sessions and the lists*/
void vnc_setup_session(void);

/* Free the session asociated with the client */
void vnc_free_session (VNC_SessionList *session);

/* Closes the client connection */
SYSTEM_STATUS close_client_connection(VNC_SessionList *client_id);

/* read the requests from the VNC clients and handle them */
SYSTEM_STATUS handle_client_request(int32_t client_fd);

/* Will be invoked for any new client. It sets up the RFB handshaking and initialisation process */
SYSTEM_STATUS  handle_client_connection(void);

/* retrieves the session details of the required clients */
SYSTEM_STATUS vnc_get_active_session_list( VNC_IF_SessionID *  SessionID, uint32_t *pNbSession );

#endif

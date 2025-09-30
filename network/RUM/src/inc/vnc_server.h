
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
*  File Name           		: vnc_server.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the interface for VNC Server operations
******************************************************************************/

#ifndef __VNC_SERVER_H__
#define __VNC_SERVER_H__

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define MAX_IPV6_ADDRESS_STRING_LENGTH (48)
#define MAX_INTERFACE_STRING_LENGTH (16)
#endif
/*
VNC_ServerInfo
VNC Server shall use the below structure for managing its data structures 
*/
typedef struct VNC_ServerInfo_t
{
    MEMMAN_API_MemoryPoolHandle     *vnc_mem_pool;  /* Memory pool handle */
    VNC_IF_SERVER_STATUS            server_state;   /* State of vnc server */
    char                            server_name[VNC_SERVER_NAME_LENGTH]; /* Server name as given in config */
    int32_t                         vnc_fifo_rd; /* Read fd for the fifo */
    int32_t                         vnc_fifo_wr; /* Write fd for the fifo */
    uint32_t                        nb_semaphores; /* nb of semaphores available in pool */
    VNC_Sempool                     *sem_pool;   /* Pool of semaphores */
    sem_t                           server_sem;  /* Semaphore to protect the sem pool */
    struct pollfd                   *pollfds;    /* Memory for the poll operation */
    SYSTEMITC_API_QUEUE             vnc_queue;  /* Needs to be CMC complaint   */
    int32_t                         server_soc_fd;      /* server socket */
    uint16_t                        port_no;            /* Port number */
    VNC_Protocol                    server_protocol;    /* VNC Protocol version */
    VNC_IF_AUTHENTICATION           vnc_auth;           /* Authentication */
    uint32_t                        max_nb_session;     /* Maximum number of session allowed */
    VNC_SessionList                 *base_address;    /* Number of unused sessions */
    VNC_SessionList                 *free_session_list;    /* Number of unused sessions */
    VNC_SessionList                 *active_session_list;      /* List of Active client sessions */
    uint32_t                        encoding_supported; /* Hardcoded by vnc lib based on its capability */
    VNC_TextMessage                 server_cut_message; /* Any text copied from server */
    VNC_KEY_EVENT_HANDLING          event_handling;     /* Will be fixed to passthru for processing CDI keys */
    VNC_IF_ScreenInfo               screen;             /* Associated frame buffer */
    uint32_t                        connection_timeout; /* Timeout for a connection in seconds */
    VNC_KeyEventCallback            key_notify_fn;      /* On receiving a key from remote client */
    VNC_SessionStartCallback        session_start_fn;   /* callback to notify, If a client is accepted */
    VNC_SessionStopCallback         session_stop_fn;    /* callback to notify, If a client connection is closed/Rejected */
    VNC_FBUpdateRequestCallback     fb_update_fn;       /* Callback for FB update request */
    uint32_t                        nb_pending_fb_requests;
    VNC_FBUpdateRequestInfo         *pending_fb_requests; // [MAX_NB_FB_UPDATE_REQUEST*MAX_ALLOWED_CLIENTS]
     uint32_t                        nb_temp_dirty_rect; /* Nb of dirty rectangles */
    VNC_IF_Rectangle                temp_dirty_rect[MAX_NB_DIRTY_RECTANGLES];    /* List of dirty rectangles */
    uint32_t                        last_update_time;         /* last handled FB update request time in units of ticks */
    /* TBD - Handling of client cut text */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    char                            ipAddress[MAX_IPV6_ADDRESS_STRING_LENGTH];  /*Array to store the IP address */
    char                            interfaceName[MAX_INTERFACE_STRING_LENGTH]; /*Array to store the Interface name */
    int                             operating_mode;
#endif	  
}VNC_ServerInfo;

/* Starts the VNC server to listen */
SYSTEM_STATUS  vnc_server_start (void);

/* Stops the server and closes all the current clients */
SYSTEM_STATUS vnc_server_stop(void);

/* terminates the server  */
SYSTEM_STATUS vnc_server_term(void);

#endif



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
*  File Name                   : rfb_server.h
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the interface for RFB Server operations
******************************************************************************/

#ifndef __RFB_SERVER_H__
#define __RFB_SERVER_H__


#include "rfb_if.h"
#include "rfb_common.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_config.h"
#include "rfb_debug.h"
#include "rfb_client.h"
#include "rfb_task.h"
/*#include "rfb_version.h"*/

/*
RFB_ServerInfo
RFB Server shall use the below structure for managing its data structures 
*/
typedef struct RFB_ServerInfo_t
{
    MEMMAN_API_MemoryPoolHandle     *rfb_mem_pool;  /* Memory pool handle */
    RFB_IF_SERVER_STATUS            server_state;   /* State of vnc server */
    char                            server_name[RFB_SERVER_NAME_LENGTH]; /* Server name as given in config */
    char                            fifo_name[RFB_FIFO_NAME_LENGTH];
    int32_t                         rfb_fifo_rd; /* Read fd for the fifo */
    int32_t                         rfb_fifo_wr; /* Write fd for the fifo */
    uint32_t                        nb_semaphores; /* nb of semaphores available in pool */
    RFB_Sempool                     *sem_pool;   /* Pool of semaphores */
    sem_t                           server_sem;  /* Semaphore to protect the sem pool */
    struct pollfd                   *pollfds;    /* Memory for the poll operation */
    SYSTEMITC_API_QUEUE             rfb_queue;  /* Needs to be CMC complaint   */
    int32_t                         server_soc_fd;      /* server socket */
    uint16_t                        port_no;            /* Port number */
    RFB_Protocol                    server_protocol;    /* RFB Protocol version */
    RFB_IF_AUTHENTICATION           rfb_auth;           /* Authentication */
    uint32_t                        max_nb_session;     /* Maximum number of session allowed */
    RFB_SessionList                 *allocated_session_list;    /* Number of unused sessions */
    RFB_SessionList                 *free_session_list;    /* Number of unused sessions */
    RFB_SessionList                 *session_info;      /* List of Active client sessions */
    uint32_t                        encoding_supported; /* Hardcoded by vnc lib based on its capability */
    RFB_TextMessage                 server_cut_message; /* Any text copied from server */
    RFB_KEY_EVENT_HANDLING          event_handling;     /* Will be fixed to passthru for processing CDI keys */
    RFB_IF_ScreenInfo               screen;             /* Associated frame buffer */
    uint32_t                        connection_timeout; /* Timeout for a connection in seconds */
    RFB_KeyEventCallback            key_notify_fn;      /* On receiving a key from remote client */
    RFB_SessionStartCallback        session_start_fn;   /* callback to notify, If a client is accepted */
    RFB_SessionStopCallback         session_stop_fn;    /* callback to notify, If a client connection is closed/Rejected */
    RFB_FBUpdateRequestCallback     fb_update_fn;       /* Callback for FB update request */
    uint32_t                        nb_pending_fb_requests;
    RFB_FBUpdateRequestInfo         pending_fb_requests; // [MAX_NB_FB_UPDATE_REQUEST*MAX_ALLOWED_CLIENTS]
    uint32_t                        last_update_time;         /* last handled FB update request time in units of ticks */
    uint32_t                        auto_refresh_period;
    uint32_t                        num_clients;
    uint32_t                        vid_status;
    /* TBD - Handling of client cut text */ 
}RFB_ServerInfo;

/* Starts the RFB server to listen */
SYSTEM_STATUS  rfb_server_start (void);

/* Stops the server and closes all the current clients */
SYSTEM_STATUS rfb_server_stop(void);

/* terminates the server  */
SYSTEM_STATUS rfb_server_term(void);

#endif


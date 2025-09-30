/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MOR
*  Task/Module Name    : Network Wrapper
*  File Name           : sockcbint.h
*  Author              : Felix J
*  Originated          : 15/02/2008
*
*  Description         : Socket Callback internal header.
*
******************************************************************************
*
*  Last Modification  (Ref. CC for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 01 2008 15:15:10  $
*
******************************************************************************/
#ifndef _SOCK_CB_INT_H
#define _SOCK_CB_INT_H

/* Needs to be moved later into the
   component header in which socket callback
   would be a part of */

#define SOCKET_CALLBACK_TASK_PRIORITY (230)
#define SOCKET_CALLBACK_STACK_SIZE (2048 * 3)
#define SOCKET_REGISTER_LOCK_TIMEOUT (200)

extern OS_EVENT *task_sync_sem;

typedef struct _sock_cb_data
{
    int socket_fd;
    int flags;
    NW_SOCKET_CALLBACK_FN_PTR callback_fn;
    int start_connect_monitor;
    int start_send_monitor;
    int socket_closing_state;
    NW_SOCKET_CALLBACK_PARAM_FN_PTR callback_param_fn;
    void *user_param_ptr;
}SOCK_CB_DATA;

typedef enum _sock_cb_event_code
{
    SOCK_CB_EVENT_REGISTER = 0,
    SOCK_CB_EVENT_UNREGISTER,
    SOCK_CB_EVENT_CONNECT_ISSUED,
    SOCK_CB_EVENT_SEND_CALLED,
    SOCK_CB_EVENT_SEND_PERMITTED_NOW,
    SOCK_CB_EVENT_CLOSING_SOCKET,
    SOCK_CB_EVENT_CLOSING_CONTROL_PIPES
}SOCK_CB_EVENT_CODE;

typedef struct _sock_cb_pl_register
{
    int socket_fd;
    NW_SOCKET_CALLBACK_FN_PTR callback_fn;
    int flags;
    int *error_code;
    NW_SOCKET_CALLBACK_PARAM_FN_PTR callback_param_fn;  
    void *user_param_ptr;
}SOCK_CB_PL_REGISTER;

typedef struct _sock_cb_pl_unregister
{
    int socket_fd;
    int *error_code;
}SOCK_CB_PL_UNREGISTER;

typedef struct _sock_cb_pl_update
{
    int socket_fd;
}SOCK_CB_PL_UPDATE;

typedef struct _sock_cb_message
{
    SOCK_CB_EVENT_CODE event_code;

    union
    {
        SOCK_CB_PL_REGISTER register_pl;
        SOCK_CB_PL_UNREGISTER unregister_pl;
        SOCK_CB_PL_UPDATE update_pl;
    }event_pl;
}SOCK_CB_MESSAGE;

static int SocketCallbackInitialise(void);
static int CheckControlMessages(void);
static int CheckEventsAndNotifyCallbacks(int max_fds);
static SOCK_CB_DATA *GetSocketCbDataFromSockFd(int socket_fd);
static int AddSocketForMonitoring(int socket_fd,
                                  NW_SOCKET_CALLBACK_FN_PTR fn_ptr,
                                  int flags);
static int AddSocketForMonitoringEx(int socket_fd,
                                  NW_SOCKET_CALLBACK_PARAM_FN_PTR cb_param_fn_ptr,
                                  void *user_param_ptr,
                                  int flags);
static int RemoveSocketFromMonitorList(int socket_fd);
static int UpdatePollFds(void);
static void SocketCallbackTask(void *pdata);
static unsigned short SocketCBTaskTerminate(void);
static unsigned short SocketPipesTerminate(void);
unsigned short SocketCallbackPipesTerminatePowerMgrCB(OPERATING_MODES op_mode);
#endif


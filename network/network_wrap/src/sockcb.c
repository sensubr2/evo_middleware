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
*  File Name           : sockcb.c
*  Author              : Felix J
*  Originated          : 15/02/2008
*
*  Description         : Socket Callback implementation.
*
******************************************************************************
*
*  Last Modification  (Ref. CC for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 01 2008 15:15:10  $
*
******************************************************************************/
/* ULive01271204 */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e578 -e148 -e38*/

#include <stdio.h>
#include <string.h>
#ifndef STBS
#include <sys/poll.h>
#else
#include <poll.h>
#endif
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>

#include "ucos.h"
#include "nwtype.h"
#include "nwapi.h"
#include "sockcbint.h"
#include "pipeipc.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e578 +e148 +e38*/


/*
    Local Makros
*/
#ifndef E_NOERROR
#define E_NOERROR 0
#endif


/* Stack for Socket Callback Task */
static ULONG sock_cb_task_stack[SOCKET_CALLBACK_STACK_SIZE / 4];

static SOCK_CB_DATA sock_cb_data[NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED];
static struct pollfd poll_fd_list[NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED + 1]; /*max no. of sockets + pipe */

static int control_pipe_read_fd = -1, control_pipe_write_fd = -1;

/* Semaphores used for socket callback */
static OS_EVENT *sock_cb_unregister_sync_sem = NULL,
                *sock_cb_register_sync_sem = NULL,
                *sock_cb_register_lock_sem = NULL,
                *sock_cb_unregister_lock_sem = NULL,
                *sock_cb_task_terminate_sem = NULL;

/* Init flag */
static int f_sock_cb_initialised = 0;

/* Forward prototypes*/
static int UpdateConnectSocketEntry(int socket_fd);
static int UpdateSendEntry(int socket_fd);
static int UpdateCloseSocketEntry(int socket_fd);

extern void RegisterSocketCbWithPowerMgr(void);

/*******************************************************************************
 *
 *  Function Name : SocketCallbackInitialise
 *  Description   : Initialises the socket callback module. Creates
 *                  synchronisation semaphores, socket callback task & creates
 *                  the control pipe for control messages.
 *
 *  Parameters    : void
 *
 *  Changes       : Internal Datastructures.
 *  Returns       : void
 *
 ******************************************************************************/
static int SocketCallbackInitialise(void)
{
    int i = 0, ret_val = -1;
    OS_STATUS os_status;

    /* do...while(0) is to avoid if-else nestings */
    do
    {
        /* Create control pipe */
        ret_val = PipeCreate(&control_pipe_read_fd, &control_pipe_write_fd, "sock_cb_pipe");

        if(ret_val == -1)
        {
            SOCK_CB_ERR(("SocketCallbackInitialise() - ERROR !!! Unable to create pipe \n"));
            break;
        }


        /* Create synchrnoisation semaphores */
        sock_cb_unregister_sync_sem = OSSemCreate(0);
        sock_cb_register_sync_sem = OSSemCreate(0);
        sock_cb_register_lock_sem = OSSemCreate(1);
        sock_cb_unregister_lock_sem = OSSemCreate(1);
        sock_cb_task_terminate_sem = OSSemCreate(0);

        if((NULL == sock_cb_unregister_sync_sem) ||
           (NULL == sock_cb_register_sync_sem) ||
           (NULL == sock_cb_register_lock_sem) ||
           (NULL == sock_cb_unregister_lock_sem) ||
           (NULL == sock_cb_task_terminate_sem))
        {
            ret_val = -1;
            SOCK_CB_ERR(("SocketCallbackInitialise() - ERROR !!! Semaphore creation failure \n"));
            break;
        }

        /* Initialise internal data structures */
        for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
        {
            sock_cb_data[i].socket_fd = -1;
            sock_cb_data[i].callback_fn = NULL;
            sock_cb_data[i].flags = 0;
            sock_cb_data[i].start_connect_monitor = 0;
            sock_cb_data[i].start_send_monitor = 0;
            sock_cb_data[i].socket_closing_state = 0;
            sock_cb_data[i].callback_param_fn = NULL;
            sock_cb_data[i].user_param_ptr = NULL;
        }

        /* Create the socket callback task */
        os_status = OSAddTask(SocketCallbackTask,
                              SOCKET_CALLBACK_TASK_PRIORITY,
                              sock_cb_task_stack,
                              SOCKET_CALLBACK_STACK_SIZE);

        if(os_status != OS_NO_ERR)
        {
            ret_val = -1;
            SOCK_CB_ERR(("SocketCallbackInitialise() - ERROR !!! Task creation failure \n"));
            break;
        }
        RegisterSocketCbWithPowerMgr(); /* CQ1289146 */
        ret_val = 0;

    }while(0);

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SocketCBTaskTerminate
 *  Description   : Terminates the socket callback task by posting an event to
 *                  the task itself. On reading this event, the task exits.
 *                  CQ1289146
 *
 *  Parameters    : void
 *
 *  Returns       : unsigned short
 *
 ******************************************************************************/
static unsigned short SocketCBTaskTerminate(void)
{
    SOCK_CB_MESSAGE msg = {0};
    unsigned short ret_val = 1;
    UBYTE err = 0xFF;

    if(1 == f_sock_cb_initialised)
    {
        msg.event_code = SOCK_CB_EVENT_CLOSING_CONTROL_PIPES;
        /* Writing onto a pipe requires the below semaphore, so that only one write can happen at a time. */
        OSSemPend(sock_cb_unregister_lock_sem, OS_NO_TIMEOUT, &err);

        if(OS_NO_ERR == err)
        {
            if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
            {
                /* To make sure the event is read by the socket callback task and the task termiantes before the
                 * callback returns, used the below semaphore. Sync activity is a must for power mgr sequence. */
                OSSemPend(sock_cb_task_terminate_sem, OS_NO_TIMEOUT, &err);
                if((err != OS_NO_ERR))
                {
                    SOCK_CB_ERR(("SocketCBTaskTerminate() - terminate sem ERROR !!! Lock Timedout \n"));
                }
                else
                {
                    ret_val = 0;
                    f_sock_cb_initialised = 0;
                }
            }
            else
            {
                SOCK_CB_ERR(("SocketCBTaskTerminate() - ERROR !!! Lock Timedout \n"));
            }
            OSSemPost(sock_cb_unregister_lock_sem);
        }
        else
        {
            SOCK_CB_ERR(("SocketCBTaskTerminate() - ERROR !!! Lock Timedout \n"));
        }
    }
    else
    {
        SOCK_CB_ERR(("SocketCBTaskTerminate() - ERROR !!! sock cb not initialised \n"));
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SocketPipesTerminate
 *  Description   : Closes the pipe read fd and write fd.  CQ1289146
 *
 *  Parameters    : none
 *
 *  Changes       : Internal Datastructures.
 *  Returns       : ret_val
 *
 ******************************************************************************/
static unsigned short SocketPipesTerminate(void)
{
    unsigned short ret_val = 0xFF;

    /* Closes the control pipes */
    if((-1 != control_pipe_read_fd) && (-1 != control_pipe_write_fd))
    {
        ret_val = PipeClose(control_pipe_read_fd, control_pipe_write_fd);
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SocketCallbackPipesTerminatePowerMgrCB
 *  Description   : Terminates socket cb task and closes the control pipe read fds.
 *                  CQ1289146
 *
 *  Parameters    : op_mode
 *
 *  Changes       : Internal Datastructures.
 *  Returns       : op_mode
 *
 ******************************************************************************/
unsigned short SocketCallbackPipesTerminatePowerMgrCB(OPERATING_MODES op_mode)
{
    unsigned short ret_val = OK;

    /* Perform: 1.SocketCBTask terminate  2.Close control pipes. */
    if((SHUTDOWN_MODE == op_mode) || (PASSIVE_STANDBY_MODE == op_mode))
    {
        ret_val = SocketCBTaskTerminate();
        if(0 == ret_val)
        {
            ret_val = SocketPipesTerminate();
        }
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : NWSocketCallbackRegister
 *  Description   : Registers a socket to be monitored for events.
 *
 *  Parameters    : socket_fd - Socket Descriptor
 *                  callback - Callback function to be notified of events.
 *                  flags - Flag containing the events to be monitored.
 *
 *  Changes       : None.
 *  Returns       : 0 - Success
 *                  1 - Failure
 *
 ******************************************************************************/
NW_STATUS NWSocketCallbackRegister(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_FN_PTR callback,
                                   NW_INT32_T flags)
{
    SOCK_CB_MESSAGE msg;
    NW_STATUS ret_val = NWS_NOT_OK;
    int error_code = 0;
    UBYTE err;

    if(f_sock_cb_initialised == 0)
    {
        if(SocketCallbackInitialise() == 0)
            f_sock_cb_initialised = 1;
    }

    /* Only RECV, CONNECT_COMPLT, SOCKET_ERROR and WRITE_READY
     notifications are supported presently */
    /* Doesnt check for the flags here as sanity. Caller should
        be responsible for testing and knowing the flags supported*/
    if((socket_fd != -1) &&
       (callback != NULL) &&

  /*     (flags & (NW_SOCK_CB_RECV|NW_SOCK_CB_CONNECT_COMPLT|NW_SOCK_CB_WRITE_READY) )&& */
       (f_sock_cb_initialised))
    {
        msg.event_code = SOCK_CB_EVENT_REGISTER;
        msg.event_pl.register_pl.callback_fn = callback;
        msg.event_pl.register_pl.socket_fd = socket_fd;
        msg.event_pl.register_pl.flags = flags;
        msg.event_pl.register_pl.error_code = &error_code;
        msg.event_pl.register_pl.callback_param_fn = NULL;
        msg.event_pl.register_pl.user_param_ptr = NULL;

        OSSemPend(sock_cb_register_lock_sem, SOCKET_REGISTER_LOCK_TIMEOUT, &err);

        if(OS_NO_ERR == err)
        {
            if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
            {
                OSSemPend(sock_cb_register_sync_sem, OS_NO_TIMEOUT, &err);

                if((err != OS_NO_ERR) && (error_code != 0))
                {
                    SOCK_CB_MSG(("NWSocketCallbackRegister() - ERROR !! for fd = %d \n", socket_fd));
                }
                else
                {
                    ret_val = NWS_OK;
                    SOCK_CB_MSG(("NWSocketCallbackRegister() - registered for fd = %d flags = %d\n",
                                                                                    socket_fd,
                                                                                    flags));
                }
            }
            else
            {
                SOCK_CB_ERR(("NWSocketCallbackRegister() - ERROR !! fd = %d flags = %d\n", socket_fd, flags));
            }
            OSSemPost(sock_cb_register_lock_sem);
        }
        else
        {
            SOCK_CB_ERR(("NWSocketCallbackRegister() - ERROR !! Lock Timedout \n"));
        }
    }
    else
    {
        SOCK_CB_ERR(("NWSocketCallbackRegister() - ERROR !! Parameter Validation error \n"));
    }
    return(ret_val);
}

/*******************************************************************************
 *  ULive01115466
 *  Function Name : NWSocketCallbackRegisterEx
 *  Description   : Registers a socket to be monitored for events. It also allows
 *                       the user to specify a user parameter that will be passed as a
 *                       parameter to the call back function. User parameter argument
 *                       contains event queue to send event to.
 *
 *  Parameters    : socket_fd - Socket Descriptor
 *                         callback - Callback function to be notified of events.
 *              user_param_ptr - event queue to send event to
 *                         flags - Flag containing the events to be monitored.
 *
 *  Changes       : None.
 *  Returns       : 0 - Success
 *                  1 - Failure
 *
 ******************************************************************************/
NW_STATUS NWSocketCallbackRegisterEx(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_PARAM_FN_PTR callback_param,
                                   NW_VOID_T *user_param_ptr,
                                   NW_INT32_T flags)
{
    SOCK_CB_MESSAGE msg;
    NW_STATUS ret_val = NWS_NOT_OK;
    int error_code = 0;
    UBYTE err;

    if(f_sock_cb_initialised == 0)
    {
        if(SocketCallbackInitialise() == 0)
            f_sock_cb_initialised = 1;
    }

    /* Only RECV, CONNECT_COMPLT, SOCKET_ERROR and WRITE_READY
     notifications are supported presently */
    /* Doesnt check for the flags here as sanity. Caller should
        be responsible for testing and knowing the flags supported*/
    if((socket_fd != -1) &&
       (callback_param != NULL) &&

  /*     (flags & (NW_SOCK_CB_RECV|NW_SOCK_CB_CONNECT_COMPLT|NW_SOCK_CB_WRITE_READY) )&& */
       (f_sock_cb_initialised))
    {
        msg.event_code = SOCK_CB_EVENT_REGISTER;
        msg.event_pl.register_pl.callback_fn = NULL;
        msg.event_pl.register_pl.socket_fd = socket_fd;
        msg.event_pl.register_pl.flags = flags;
        msg.event_pl.register_pl.error_code = &error_code;
        msg.event_pl.register_pl.callback_param_fn = callback_param;
        msg.event_pl.register_pl.user_param_ptr = user_param_ptr;

        OSSemPend(sock_cb_register_lock_sem, SOCKET_REGISTER_LOCK_TIMEOUT, &err);

        if(OS_NO_ERR == err)
        {
            if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
            {
                OSSemPend(sock_cb_register_sync_sem, OS_NO_TIMEOUT, &err);

                if((err != OS_NO_ERR) && (error_code != 0))
                {
                    SOCK_CB_MSG(("NWSocketCallbackRegisterEx() - ERROR !! for fd = %d \n", socket_fd));
                }
                else
                {
                    ret_val = NWS_OK;
                    SOCK_CB_MSG(("NWSocketCallbackRegisterEx() - registered for fd = %d flags = %d\n",
                                                                                    socket_fd,
                                                                                    flags));
                }
            }
            else
            {
                SOCK_CB_ERR(("NWSocketCallbackRegisterEx() - ERROR !! fd = %d flags = %d\n", socket_fd, flags));
            }
            OSSemPost(sock_cb_register_lock_sem);
        }
        else
        {
            SOCK_CB_ERR(("NWSocketCallbackRegisterEx() - ERROR !! Lock Timedout \n"));
        }
    }
    else
    {
        SOCK_CB_ERR(("NWSocketCallbackRegisterEx() - ERROR !! Parameter Validation error \n"));
    }
    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : SocketCallbackUnRegister
 *  Description   : Removes a socket from the monitor list.
 *
 *  Parameters    : socket_fd - Socket Descriptor
 *
 *  Changes       : None.
 *  Returns       : 0 - Success
 *                  1 - Failure
 *
 ******************************************************************************/
NW_STATUS NWSocketCallbackUnRegister(NW_INT32_T socket_fd)
{
    SOCK_CB_MESSAGE msg;
    NW_STATUS ret_val = NWS_NOT_OK;
    int error_code = 0;
    UBYTE err;

    if((1 == f_sock_cb_initialised) &&
       (socket_fd != -1))
    {
        msg.event_code = SOCK_CB_EVENT_UNREGISTER;
        msg.event_pl.unregister_pl.socket_fd = socket_fd;
        msg.event_pl.unregister_pl.error_code = &error_code;

        OSSemPend(sock_cb_unregister_lock_sem, OS_NO_TIMEOUT, &err);

        if(OS_NO_ERR == err)
        {
            if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
            {
                OSSemPend(sock_cb_unregister_sync_sem, OS_NO_TIMEOUT, &err);

                if((err != OS_NO_ERR) && (error_code != 0))
                {
                    SOCK_CB_MSG(("NWSocketCallbackUnRegister() - ERROR !! for fd = %d \n", socket_fd));
                }
                else
                {
                    ret_val = NWS_OK;
                    SOCK_CB_MSG(("NWSocketCallbackUnRegister() - unregistered for fd = %d \n",
                                                                                socket_fd));
                }
            }
            else
            {
                SOCK_CB_ERR(("NWSocketCallbackUnRegister() - ERROR !! \n"));
            }
            OSSemPost(sock_cb_unregister_lock_sem);
        }
        else
        {
            SOCK_CB_ERR(("NWSocketCallbackUnRegister() - ERROR !! Lock Timedout \n"));
        }
    }

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : NWUpdateSocketStatus
 *  Description   : Updates a socket in the monitor list.
 *
 *  Parameters    : socket_fd - Socket Descriptor
 *                : flag : Current State of socket
 *
 *  Changes       : None.
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - Failure
 *
 ******************************************************************************/

NW_STATUS NWUpdateSocketStatus(NW_INT32_T socket_fd, NW_INT32_T flag)
{
    SOCK_CB_MESSAGE msg;
    NW_STATUS ret_val = NWS_NOT_OK;
    UBYTE err;
    int event_code;
    SOCK_CB_DATA *sock_data_ptr = NULL;

    SOCK_CB_MSG(("NWUpdateSocketStatus() fd = %d flag = %d ",socket_fd, flag));

    sock_data_ptr = GetSocketCbDataFromSockFd(socket_fd);

    if(NULL != sock_data_ptr)
    {
        if((flag == NW_SOCK_CB_MONITOR_CONNECT) ||(flag == NW_SOCK_CB_MONITOR_SEND))
        {
            event_code = flag & NW_SOCK_CB_MONITOR_CONNECT ? SOCK_CB_EVENT_CONNECT_ISSUED: SOCK_CB_EVENT_SEND_CALLED;

            if(1 == f_sock_cb_initialised)
            {
                msg.event_code = event_code;
                msg.event_pl.update_pl.socket_fd = socket_fd;

                OSSemPend(sock_cb_unregister_lock_sem, OS_NO_TIMEOUT, &err);

                if(OS_NO_ERR == err)
                {
                    if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
                    {
                            ret_val = NWS_OK;
                    }
                    else
                    {
                        SOCK_CB_ERR(("NWUpdateSocketStatus Error in writing pipe"));
                    }
                    OSSemPost(sock_cb_unregister_lock_sem);
                }
                else
                {
                    SOCK_CB_ERR(("NWUpdateSocketStatus() - ERROR !! Lock Timedout \n"));
                }
            }
        }
        else if(flag == NW_SOCK_CB_SEND_SUCCESS)
        {
            event_code = SOCK_CB_EVENT_SEND_PERMITTED_NOW;

            if(1 == f_sock_cb_initialised)
            {
                msg.event_code = event_code;
                msg.event_pl.update_pl.socket_fd = socket_fd;

                OSSemPend(sock_cb_unregister_lock_sem, OS_NO_TIMEOUT, &err);

                if(OS_NO_ERR == err)
                {
                    if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
                    {
                        /*
                            We dont require to wait for sock_cb_*_sync semaphore here. This would
                            stop the SOCKET user to be blocked until data is processed by socket
                            callback task.
                        */
                          ret_val = NWS_OK;
                    }
                    else
                    {
                        SOCK_CB_ERR(("Pipe Write Error\n"));
                    }
                    OSSemPost(sock_cb_unregister_lock_sem);
                }
                else
                {
                    SOCK_CB_ERR(("NWUpdateSocketStatus() - ERROR !! Lock Timedout \n"));
                }
            }
        }
        else if(NW_SOCK_CB_CLOSE_SUCCESS == flag)
        {
           if(1 == f_sock_cb_initialised)
           {
               msg.event_code = SOCK_CB_EVENT_CLOSING_SOCKET;
               msg.event_pl.update_pl.socket_fd = socket_fd;

               OSSemPend(sock_cb_unregister_lock_sem, OS_NO_TIMEOUT, &err);

               if(OS_NO_ERR == err)
               {
                   if(PipeWrite(control_pipe_write_fd, (const void *)&msg, sizeof(msg)) == sizeof(msg))
                   {
                       /*
                           We wait for sock_*_sync sem here, this is sync call.
                           Update the closing flag before we call close system call.
                           Dont want to call close before updating this flag.
                           else we might get a socket error before we update this
                           flag.
                       */
                       OSSemPend(sock_cb_unregister_sync_sem, OS_NO_TIMEOUT, &err);

                       if((err != OS_NO_ERR))
                       {
                           SOCK_CB_ERR(("NWUpdateSocketStatus()lock error\n"));
                       }
                       else
                       {
                           ret_val = NWS_OK;
                       }
                   }
                   else
                   {
                       SOCK_CB_ERR(("Pipe Write Error\n"));
                   }
                   OSSemPost(sock_cb_unregister_lock_sem);
               }
               else
               {
                   SOCK_CB_ERR(("NWUpdateSocketStatus() - ERROR !! Lock Timedout \n"));
               }
           }
        }
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SocketCallbackTask
 *  Description   : Tasks which polls for events on the socket.
 *
 *  Parameters    : void * - Task parameters - unused.
 *
 *  Changes       : None.
 *  Returns       : No.
 *
 ******************************************************************************/
static void SocketCallbackTask(void *pdata)
{
    UBYTE err;
    int max_fd = 0, num_events = 0;
    int is_task_terminate = 0;

    /* Wait for the task synchronisation semaphore */
    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);

    (void)OSSemPost(task_sync_sem);

    while(1)
    {
        max_fd = UpdatePollFds();

        /* Wait indefinitely for events */
        num_events = poll(poll_fd_list, max_fd, -1);

        if(num_events < 0)
        {
            /* Print error except if interrupted system call error */
            if (errno != EINTR)
            {
                /* otherwise report and raise error */
                /* TODO: Should we add MS general fatal error */
                SOCK_CB_ERR(("SocketCallbackError() - ERROR in Event manager : \n"));
            }
            continue;
        }
        else if(num_events > 0)
        {
            is_task_terminate = CheckEventsAndNotifyCallbacks(max_fd);
            /* CQ1289146: Terminate the task when the stb goes to passive standby off. */
            if(1 == is_task_terminate)
            {
                SOCK_CB_MSG(("SocketCallbackTask   is_task_terminate %d\n", is_task_terminate));
                break;
            }
        }
        else
        {
            /* Time out case - should not happen */
        }
    }
    OSSemPost(sock_cb_task_terminate_sem);
}

/*******************************************************************************
 *
 *  Function Name : CheckControlMessages
 *  Description   : Reads control messages(register & unregister) and
 *                  processes them.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : Returns 1 if the pipe needs to be closed. Otherwise 0
 *
 ******************************************************************************/
static int CheckControlMessages(void)
{
    SOCK_CB_MESSAGE msg;
    int num_bytes_read = -1;
     SOCK_CB_DATA *data_ptr;
     int ret_code = 0;
     int is_close_pipe = 0;

    /* Should we do this in a for loop? */
    {
        num_bytes_read = PipeRead(control_pipe_read_fd, (void *)&msg, sizeof(msg));

        if(num_bytes_read == sizeof(msg))
        {
            switch(msg.event_code)
            {
                case SOCK_CB_EVENT_REGISTER:
                    SOCK_CB_MSG(("CheckControlMessages() - Registered socket fd %d for monitoring \n",
                                                                        msg.event_pl.register_pl.socket_fd));
                    if((msg.event_pl.register_pl.callback_param_fn != NULL) &&
                                (msg.event_pl.register_pl.user_param_ptr != NULL))
                    {
                        *(msg.event_pl.register_pl.error_code) = AddSocketForMonitoringEx(msg.event_pl.register_pl.socket_fd,
                                                                                          msg.event_pl.register_pl.callback_param_fn,
                                                                                          msg.event_pl.register_pl.user_param_ptr,
                                                                                          msg.event_pl.register_pl.flags);
                    }
                    else
                    {
                        *(msg.event_pl.register_pl.error_code) = AddSocketForMonitoring(msg.event_pl.register_pl.socket_fd,
                                                                                    msg.event_pl.register_pl.callback_fn,
                                                                                    msg.event_pl.register_pl.flags);
                    }
                    OSSemPost(sock_cb_register_sync_sem);
                    break;

                case SOCK_CB_EVENT_UNREGISTER:
                    SOCK_CB_MSG(("CheckControlMessages() - Unregistered socket fd %d for monitoring \n",
                                                                        msg.event_pl.unregister_pl.socket_fd));

                    *(msg.event_pl.unregister_pl.error_code) = RemoveSocketFromMonitorList(msg.event_pl.unregister_pl.socket_fd);

                    OSSemPost(sock_cb_unregister_sync_sem);
                    break;
                 /*
                    Fix me :- In some of the cases we dont know whether is interested in these flags
                              but still we reach till this point. Need to have a mechanism to do so.
                */
                case SOCK_CB_EVENT_CONNECT_ISSUED:

                       SOCK_CB_MSG(("CheckControlMessages() - updating connect flag for socket fd %d for monitoring \n",
                                                                      msg.event_pl.update_pl.socket_fd));

                       ret_code = UpdateConnectSocketEntry(msg.event_pl.update_pl.socket_fd);

                       SOCK_CB_MSG(("UpdateConnectSocketEntry() - returned status = %d \n",ret_code));

                       break;

                case SOCK_CB_EVENT_SEND_CALLED:

                       SOCK_CB_MSG(("CheckControlMessages() - updating send flag for socket fd %d for monitoring \n",
                                                                      msg.event_pl.update_pl.socket_fd));

                       ret_code = UpdateSendEntry(msg.event_pl.update_pl.socket_fd);

                       SOCK_CB_MSG(("UpdateSendEntry() - returned status = %d \n",ret_code));

                       break;

                case SOCK_CB_EVENT_SEND_PERMITTED_NOW:

                       data_ptr = GetSocketCbDataFromSockFd(msg.event_pl.update_pl.socket_fd);

                       if((data_ptr != NULL) && ((data_ptr->callback_fn != NULL) || (data_ptr->callback_param_fn != NULL)))
                       {
                            if(data_ptr->flags & NW_SOCK_CB_WRITE_READY)
                            {
                                if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                                {
                                   data_ptr->callback_param_fn(msg.event_pl.update_pl.socket_fd, data_ptr->user_param_ptr,
                                                               NW_SOCK_CB_WRITE_READY);
                                }
                                else
                                {
                                    data_ptr->callback_fn(msg.event_pl.update_pl.socket_fd, NW_SOCK_CB_WRITE_READY);
                                }
                            }
                            else
                            {
                                   SOCK_CB_MSG(("APp is not interested in write ready"));
                            }
                       }
                       else
                       {
                          SOCK_CB_MSG(("CheckControlMessages() This socket is not registered with sockcb data structures"));
                       }

                     break;

                case SOCK_CB_EVENT_CLOSING_SOCKET:

                       {
                           /*Update the socket to closing socket*/
                           /*After socket is closed we would get ERROR
                           while polling update the same to caller and unregister thyself*/
                          ret_code  = UpdateCloseSocketEntry(msg.event_pl.update_pl.socket_fd);

                          OSSemPost(sock_cb_unregister_sync_sem);

                          SOCK_CB_MSG(("UpdateCloseSocketEntry() - returned status = %d \n",ret_code));
                       }

                       break;

                case SOCK_CB_EVENT_CLOSING_CONTROL_PIPES:
                    is_close_pipe = 1;
                    SOCK_CB_MSG(("SocketCallbackTask in case SOCK_CB_EVENT_CLOSING_CONTROL_PIPES\n"));
                    break;
                default:
                    SOCK_CB_ERR(("CheckControlMessages() - Unknown message received \n"));
                    break;
            }
        }
    }
    ret_code = ret_code; /* Lint */
    return is_close_pipe;
}

/*******************************************************************************
 *
 *  Function Name : CheckEventsAndNotifyCallbacks
 *  Description   : This function is called whenever there is an event on a
 *                  socket which is being monitored. Calls the callback function
 *                  registered and notifies about the events received if the
 *                  registerer is interested in.
 *
 *  Parameters    : fd_list - List of sockets that are being monitored.
 *                  max_fds - Number of socket fd's that are being
 *                            monitored.
 *
 *  Changes       : None.
 *  Returns       : Returns 1 if the pipe needs to be closed. Otherwise 0
 *
 ******************************************************************************/
static int CheckEventsAndNotifyCallbacks(int max_fds)
{
    int i = 1; /* Starting from the data fds */
    /*Socket option variables*/
    int option_value = -1, option_len = 0;
    /*Return values from socket system calls*/
    int errornumber = -1;
    int event_handled = 0;
    SOCK_CB_DATA *data_ptr;
    int is_close_pipe_event = 0;

    if(poll_fd_list[0].revents)
       is_close_pipe_event = CheckControlMessages();

    /* CQ1291529: Avoid executing the functionality when the task is supposed to terminate;
     *            on request from shutdown handler callback. */
    /* In case of close pipe event, we shall not poll rest of the fd's. */
    if(1 != is_close_pipe_event)
    {
        for(; i < max_fds; i++)
        {
            if(poll_fd_list[i].revents)
            {
                /* Map socket_fd to sock_cb_data */
                data_ptr = GetSocketCbDataFromSockFd(poll_fd_list[i].fd);

                if((data_ptr != NULL) && ((data_ptr->callback_fn != NULL) || (data_ptr->callback_param_fn != NULL)))
                {
                    if((poll_fd_list[i].revents & POLLIN) ||
                       (poll_fd_list[i].revents & POLLPRI))
                    {
                        /* Call the callback if NOT NULL */
                        event_handled = 1;
                        if(data_ptr->flags & NW_SOCK_CB_RECV)
                        {
                            if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                            {
                                data_ptr->callback_param_fn(poll_fd_list[i].fd, data_ptr->user_param_ptr, NW_SOCK_CB_RECV);
                            }
                            else
                            {
                                data_ptr->callback_fn(poll_fd_list[i].fd, NW_SOCK_CB_RECV);
                            }
                            SOCK_CB_MSG(("CheckEventsAndNotifyCallbacks() - INFO !! - Data arrived for FD = %d", poll_fd_list[i].fd));
                        }
                        else
                            SOCK_CB_ERR(("CheckEventsAndNotifyCallbacks() - ERROR !! Either NULL CB or FLAG not set \n"));
                    }

                    if((poll_fd_list[i].revents & POLLERR) ||
                            (poll_fd_list[i].revents & POLLHUP) ||
                /* After calling Socket close(), poll() will recieve POLLNVAL revent for the closed fd. Hence we need to handle it as well*/
                            (poll_fd_list[i].revents & POLLNVAL))
                    {
                        event_handled = 1;

                        if(data_ptr->flags & NW_SOCK_CB_SOCKET_ERROR)
                        {
                            SOCK_CB_ERR(("CheckEventsAndNotifyCallbacks() - ERROR !! \
                                         Error caught on socket fd = %d \n", poll_fd_list[i].fd));
                            if(0 == data_ptr->socket_closing_state)
                            {
                                if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                                {
                                    data_ptr->callback_param_fn(poll_fd_list[i].fd, data_ptr->user_param_ptr,
                                                                NW_SOCK_CB_SOCKET_ERROR);

                                SOCK_CB_ERR(("CheckEventsAndNotifyCallbacks() - notifying (3 param) NW_SOCK_CB_SOCKET_ERROR for \
                                                 fd = %d \n", poll_fd_list[i].fd));
                                }
                                else
                                {
                                    data_ptr->callback_fn(poll_fd_list[i].fd, NW_SOCK_CB_SOCKET_ERROR);
                                    SOCK_CB_ERR(("CheckEventsAndNotifyCallbacks() - notifying (2 param) NW_SOCK_CB_SOCKET_ERROR for \
                                                     fd = %d \n", poll_fd_list[i].fd));

                                }
                            }
                            else if(1 == data_ptr->socket_closing_state)
                            {
                                if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                                {
                                    /* On close() success, NW_SOCK_CB_CLOSE_COMPLT should be notified to client */
                                    data_ptr->callback_param_fn(poll_fd_list[i].fd, data_ptr->user_param_ptr,
                                                                NW_SOCK_CB_CLOSE_COMPLT);
                                    SOCK_CB_MSG(("CheckEventsAndNotifyCallbacks() - notifying (3 param) NW_SOCK_CB_CLOSE_COMPLT for \
                                                     fd = %d \n", poll_fd_list[i].fd));

                                }
                                else
                                {
                                    data_ptr->callback_fn(poll_fd_list[i].fd, NW_SOCK_CB_CLOSE_COMPLT);
                                    SOCK_CB_MSG(("CheckEventsAndNotifyCallbacks() - notifying (2 param) NW_SOCK_CB_CLOSE_COMPLT for \
                                                     fd = %d \n", poll_fd_list[i].fd));

                                }
                            }

                            RemoveSocketFromMonitorList(poll_fd_list[i].fd);

                        }
                    }
    /*
        Please note :- We are testing for same flags POLLOUT and POLLWRNORM for both
        connect complete and send, the only difference being is socket state. This is
        updated from salforlx.
    */
#ifndef STBS
                    if(((poll_fd_list[i].revents & POLLOUT)||(POLLWRNORM &poll_fd_list[i].revents))
                            && (data_ptr->flags & NW_SOCK_CB_CONNECT_COMPLT))
#else
                    if((poll_fd_list[i].revents & POLLOUT) &&
                       (data_ptr->flags & NW_SOCK_CB_CONNECT_COMPLT))
#endif
                    {
                        option_len = sizeof(option_value);

/* to fix the warning type [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                        errornumber = getsockopt(poll_fd_list[i].fd,
                                         SOL_SOCKET,
                                         SO_ERROR,
                                         &option_value,
                                         (socklen_t *)&option_len);
#else
                        errornumber = getsockopt(poll_fd_list[i].fd,
                                         SOL_SOCKET,
                                         SO_ERROR,
                                         &option_value,
                                         &option_len);
#endif /* ENABLE_LP64_SUPPORT */						
                        event_handled = 1;

                        if(-1 == errornumber)
                        {
                            /*This is serious error, system call is failing*/
                        }
                        else if(E_NOERROR == option_value)
                        {
                            /* Connect succeeds notify to registrar*/
                            if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                            {
                                data_ptr->callback_param_fn(poll_fd_list[i].fd, data_ptr->user_param_ptr,
                                                                NW_SOCK_CB_CONNECT_COMPLT);
                            }
                            else
                            {
                                data_ptr->callback_fn(poll_fd_list[i].fd,NW_SOCK_CB_CONNECT_COMPLT);
                            }

                            data_ptr->flags &= ~NW_SOCK_CB_CONNECT_COMPLT;

                            /*clear the connect complete flag, this would be set
                              and checked again and again */

                            data_ptr->start_connect_monitor = 0;
                            /*
                                Update the poll fds
                            */
                            UpdatePollFds();
                        }
                        else if(EALREADY == option_value)
                        {
                            /*
                                This is error do we need to notify the same
                            */
                            SOCK_CB_ERR(("CheckEventsAndNotifyCallbacks() - ERROR !! \
                                         EALREADY == option_value fd = %d \n", poll_fd_list[i].fd));

                        }
                    }

#ifndef STBS
                    if(((poll_fd_list[i].revents & POLLOUT)||(POLLWRNORM &poll_fd_list[i].revents))
                            && (data_ptr->flags & NW_SOCK_CB_WRITE_READY))
#else
                    if((poll_fd_list[i].revents & POLLOUT) &&
                       (data_ptr->flags & NW_SOCK_CB_WRITE_READY))
#endif
                    {
                        if((data_ptr->callback_param_fn != NULL) && (data_ptr->user_param_ptr != NULL))
                        {
                            data_ptr->callback_param_fn(poll_fd_list[i].fd, data_ptr->user_param_ptr,
                                                                NW_SOCK_CB_WRITE_READY);
                        }
                        else
                        {
                            data_ptr->callback_fn(poll_fd_list[i].fd,NW_SOCK_CB_WRITE_READY);
                        }
                        data_ptr->start_send_monitor = 0;
                        event_handled = 1;
                        UpdatePollFds();

                    }

                    if(!event_handled)
                    {
                        SOCK_CB_ERR(("Unhandled POLL event returned %d \n", poll_fd_list[i].revents));
                    }
                }
            }
        }
    }
    return is_close_pipe_event;
}

/*******************************************************************************
 *
 *  Function Name : GetSocketCbDataFromSockFd
 *  Description   : Maps the socket descriptor to the socket_cb data structure,
 *                  which holds more information like callback fn ptr etc..
 *
 *  Parameters    : socket_fd - Socket Descriptor.
 *
 *
 *  Changes       : None.
 *  Returns       : SOCK_CB_DATA * - Pointer to the socket cb data structure.
 *
 ******************************************************************************/
static SOCK_CB_DATA *GetSocketCbDataFromSockFd(int socket_fd)
{
    int i = 0;
    SOCK_CB_DATA *ptr = NULL;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == socket_fd)
        {
            ptr = &sock_cb_data[i];
            break;
        }
    }

    if(i == NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("GetSocketCbDataFromSockFd() - ERROR !!! - Unable to find fd %d",
                                                                        socket_fd));
    }

    return ptr;
}

/*******************************************************************************
 *
 *  Function Name : AddSocketForMonitoring
 *  Description   : Adds a socket to the monitoring list
 *
 *  Parameters    : socket_fd - Socket Descriptor,
 *                  fn_ptr - Callback function.
 *                  flags - Flag parameter.
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/
static int AddSocketForMonitoring(int socket_fd,
                                  NW_SOCKET_CALLBACK_FN_PTR fn_ptr,
                                  int flags)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == -1)
        {
            sock_cb_data[i].socket_fd = socket_fd;
            sock_cb_data[i].callback_fn = fn_ptr;
            sock_cb_data[i].flags = flags;
            sock_cb_data[i].callback_param_fn = NULL;
            sock_cb_data[i].user_param_ptr = NULL;
            break;
        }
    }

    if(i > NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("AddSocketForMonitoring() - ERROR !!! - Unable to find fd %d",
                                                                        socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;

}

/*******************************************************************************
 *
 *  Function Name : AddSocketForMonitoringEx
 *  Description   : Adds a socket to the monitoring list
 *
 *  Parameters    : socket_fd - Socket Descriptor,
 *                  fn_ptr - Callback function.
 *                  flags - Flag parameter.
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/
static int AddSocketForMonitoringEx(int socket_fd,
                                  NW_SOCKET_CALLBACK_PARAM_FN_PTR cb_param_fn_ptr,
                                  void *user_param_ptr,
                                  int flags)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == -1)
        {
            sock_cb_data[i].socket_fd = socket_fd;
            sock_cb_data[i].callback_fn = NULL;
            sock_cb_data[i].flags = flags;
            sock_cb_data[i].callback_param_fn = cb_param_fn_ptr;
            sock_cb_data[i].user_param_ptr = user_param_ptr;
            break;
        }
    }

    if(i > NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("AddSocketForMonitoringEx() - ERROR !!! - Unable to find fd %d",
                                                                        socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;

}


/*******************************************************************************
 *
 *  Function Name : RemoveSocketFromMonitorList
 *  Description   : Removes a socket from the monitoring list.
 *
 *  Parameters    : socket_fd - Socket Descriptor,
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/
static int RemoveSocketFromMonitorList(int socket_fd)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == socket_fd)
        {
            sock_cb_data[i].socket_fd = -1;
            sock_cb_data[i].callback_fn = NULL;
            sock_cb_data[i].flags = 0;
            sock_cb_data[i].start_send_monitor = 0;
            sock_cb_data[i].start_connect_monitor = 0;
            sock_cb_data[i].socket_closing_state = 0;
            sock_cb_data[i].callback_param_fn = NULL;
            sock_cb_data[i].user_param_ptr = NULL;
            break;
        }
    }

    if(i > NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("RemoveSocketFromMonitorList() - ERROR !!! - Unable to find fd %d",
                                                                             socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;
}

/*******************************************************************************
 *
 *  Function Name : UpdatePollFds
 *  Description   : Updates the fd list with the list of file descriptorst to be
 *                  monitored.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/
static int UpdatePollFds(void)
{
    int i = 0, j = 0;

    OSTimeDly(1);
    memset(poll_fd_list, 0, sizeof(poll_fd_list));

    poll_fd_list[j++].fd = control_pipe_read_fd;
    poll_fd_list[j - 1].events = POLLIN | POLLPRI;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd != -1)
        {
            poll_fd_list[j++].fd = sock_cb_data[i].socket_fd;
            poll_fd_list[j - 1].events = POLLIN | POLLPRI;

            if(sock_cb_data[i].flags&NW_SOCK_CB_CONNECT_COMPLT)
            {
                if(sock_cb_data[i].start_connect_monitor == 1)
                {
                    poll_fd_list[j - 1].events |= POLLOUT;
                }
            }

            if(sock_cb_data[i].flags&NW_SOCK_CB_WRITE_READY)
            {
                if(sock_cb_data[i].start_send_monitor == 1)
                {
                    poll_fd_list[j - 1].events |= POLLOUT;
                }
            }
        }
    }

    for(i = 0; i < j; i++)
    {
        SOCK_CB_MSG(("UpdatePollFds() - MaxFd = %d [%d] FD = %d Events = %d \n", j,
                                                              i,
                                                              poll_fd_list[i].fd,
                                                              poll_fd_list[i].events));
    }

    return j;
}

/*******************************************************************************
 *
 *  Function Name : UpdateConnectSocketEntry
 *  Description   : Updates the FD list with current socket state( Connect). This helps
                    in updating the monitoring flag
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/

static int UpdateConnectSocketEntry(int socket_fd)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == socket_fd)
        {
            if(sock_cb_data[i].flags&NW_SOCK_CB_CONNECT_COMPLT)
            {
                sock_cb_data[i].start_connect_monitor = 1;
                UpdatePollFds();
                break;
            }
        }
    }

    if(i >= NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("UpdateConnectSocketEntry() - ERROR !!! - Unable to find fd %d",
                                                                             socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;
}

/*******************************************************************************
 *
 *  Function Name : UpdateSendEntry
 *  Description   : Updates the FD list with current socket state( Send). This helps
                    in updating the monitoring flag
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : 0  - Success.
 *                  -1 - Failure.
 *
 ******************************************************************************/

static int UpdateSendEntry(int socket_fd)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == socket_fd)
        {
            if(sock_cb_data[i].flags&NW_SOCK_CB_WRITE_READY)
            {
                sock_cb_data[i].start_send_monitor = 1;
                UpdatePollFds();
            }
        }
    }

    if(i >= NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("UpdateSendEntry() - ERROR !!! - Unable to find fd %d",
                                                                             socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;
}

static int UpdateCloseSocketEntry(int socket_fd)
{
    int i = 0;

    for(; i < NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED; i++)
    {
        if(sock_cb_data[i].socket_fd == socket_fd)
        {
            if(sock_cb_data[i].flags&NW_SOCK_CB_CLOSE_COMPLT)
            {
                sock_cb_data[i].socket_closing_state = 1;
                break;
            }
        }
    }

    if(i >= NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED)
    {
        SOCK_CB_ERR(("UpdateConnectSocketEntry() - ERROR !!! - Unable to find fd %d",
                                                                             socket_fd));
        i = -1;
    }
    else
        i = 0;

    return i;
}


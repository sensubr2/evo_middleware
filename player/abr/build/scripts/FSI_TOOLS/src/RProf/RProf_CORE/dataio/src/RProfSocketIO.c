/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <sys/select.h>
#include <sys/socket.h>
#include <errno.h>
#include <string.h>

#include <RProfTools.h>
#include <RProfSocketIO.h>

rprof_status RProf_readFullySocket(int rprof_socket,char *buffer,short length)
{
	RPROF_PRINT_DEBUG(" RProf_readFullySocket enterred [socket %d] [buffer %p] [len %d]",rprof_socket,buffer,length);

    int nbRead = 0;
    int status;
    fd_set rfds;
    int len = length;

    FD_ZERO(&rfds);
    FD_SET(rprof_socket, &rfds);

    while (len > 0)
    {
        do
        {            
            status  = select(rprof_socket + 1, &rfds, NULL, NULL, NULL);
        }
        while ((status < 0) && (errno == EINTR));

        if (status <= 0) goto return_socket_error;
        
        if (!FD_ISSET(rprof_socket, &rfds)) goto return_socket_error;

        nbRead = recv(rprof_socket, buffer, len, 0);

        if (nbRead <= 0) goto return_socket_error;

        len -= nbRead;

        buffer += nbRead;
    }

    RPROF_PRINT_DEBUG(" RProf_readFullySocket exited - success ");
	return RPROF_STATUS_OK;

return_socket_error:
	RPROF_PRINT_ERROR(" RProf_readFullySocket [status %d] [FD_ISSET %d] [nbRead %d] [errno %d  %s]",status,FD_ISSET(rprof_socket, &rfds),nbRead,errno,strerror(errno));
	return RPROF_STATUS_EXIT;
}

rprof_status RProf_writeFullySocket(int rprof_socket, char*buffer, short length)
{
	RPROF_PRINT_DEBUG(" RProf_writeFullySocket enterred [socket %d] [buffer %p] [len %d]",rprof_socket,buffer,length);

    int nbSend = 0;
    int status;
    fd_set wfds;
    int len = length;

    FD_ZERO(&wfds);
    FD_SET(rprof_socket, &wfds);

    while (len > 0)
    {
        do
        {
            status  = select(rprof_socket + 1, NULL, &wfds, NULL, NULL);
        }
        while ((status < 0) && (errno == EINTR));

        if (status <= 0) goto return_socket_error;

        if (!FD_ISSET(rprof_socket, &wfds)) goto return_socket_error;

        nbSend = send(rprof_socket, buffer, len, 0);

        if (nbSend <= 0) goto return_socket_error;

        len -= nbSend;

        buffer += nbSend;
    }

    RPROF_PRINT_DEBUG(" RProf_writeFullySocket exited - success ");

    return RPROF_STATUS_OK;

return_socket_error:
    RPROF_PRINT_ERROR(" RProf_writeFullySocket [status %d] [FD_ISSET %d] [nbRead %d] [errno %d  %s]",status,FD_ISSET(rprof_socket, &wfds),nbSend,errno,strerror(errno));
    return RPROF_STATUS_EXIT;
}

#endif


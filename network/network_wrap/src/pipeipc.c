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
*  Description         : Implements the interface which can be used for utilising
*                        pipe IPC mechanism.
*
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
#include <sys/socket.h>
#include <sys/types.h> /* for mkfifo */
#include <sys/stat.h> /* for mkfifo */
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include "pipeipc.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e578 +e148 +e38*/

#define PIPE_IPC_ERR printf

/*******************************************************************************
 *
 *  Function Name : PipeCreate
 *  Description   : Create a new pipe.
 *
 *  Parameters    : p_read_fd - ptr to the read_fd.
 *                  p_write_fd - ptr to the write fd.
 *
 *  Changes       : p_read_fd, p_write_fd.
 *  Returns       : -1 - FAILURE
 *                  >= 0 - SUCCESS
 *
 ******************************************************************************/
int PipeCreate(int *p_read_fd,
               int *p_write_fd,
               char *pipe_name)
{
    int uniq_id = 0;
    int res = -1;
    char file_name[PIPE_NAME_MAX_STRING_LENGTH + 1] = "/fifo/netwrap_fifo";

    /* do...while(0) is to avoid if-else nestings */
    do
    {
        if(pipe_name != NULL)
        {
            if((strlen("/fifo/")+strlen(pipe_name)) <= PIPE_NAME_MAX_STRING_LENGTH)
             {
                  memset(file_name, 0, (PIPE_NAME_MAX_STRING_LENGTH+1));
                  sprintf(file_name, "/fifo/%s", pipe_name);
             }
            /* Else Using the default name */
        }

        /* create fifo */
        while (((res = mkfifo(file_name, S_IRWXU)) < 0)
                && (errno == EEXIST))  /* while it fails because of existing file */
        {

            uniq_id++;

            /* create new file name */
            sprintf(file_name, "%s%d", "/fifo/netwrap_fifo", uniq_id);
        }

        if (res < 0)   /* if have an error other than EEXIST */
        {
            PIPE_IPC_ERR("PipeCreate() - ERROR !! mkfifo failure \n");
            break;
        }

        *p_read_fd = open(file_name, (unsigned)O_RDONLY | (unsigned)O_NONBLOCK);
        if (*p_read_fd == -1)
        {
            PIPE_IPC_ERR("PipeCreate() - ERROR !! fifo open for read failed: \n");
            break;
        }

        res = fcntl(*p_read_fd, F_SETFL, O_RDONLY); /* remove the o_nonblock flag */

        if (res < 0)
        {
            PIPE_IPC_ERR("PipeCreate() - ERROR !! changing fifo read to blocking failed \n");
            break;
        }

        *p_write_fd = open(file_name,(unsigned) O_WRONLY |(unsigned) O_NONBLOCK);
        if (*p_write_fd == -1)
        {
	    PIPE_IPC_ERR("PipeCreate() - ERROR !! fifo open for write failed: %s",file_name);
            break;
        }

        res = fcntl(*p_write_fd, F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
        if (res < 0)
        {
            PIPE_IPC_ERR("PipeCreate() - ERROR !! changing fifo write to blocking failed: \n");
            break;
        }

        /* unlink the file */
        res = unlink(file_name);

        if (res < 0)
        {
            PIPE_IPC_ERR("PipeCreate() - ERROR !! ");
            break;
        }

    }while(0);

    return res;
}

/*******************************************************************************
 *
 *  Function Name : PipeClose
 *  Description   : Closes the pipe read fd & write fd.
 *
 *  Parameters    : fd - Read or write fd.
 *
 *  Changes       : None.
 *  Returns       : -1 on Failure
 *                  0 on Success
 *
 ******************************************************************************/
int PipeClose(int read_fd, int write_fd)
{
    int res = -1;

    /* do...while(0) is to avoid multiple if-else nestings */
    do
    {
        res = close(read_fd);

        if (res < 0)
        {
            PIPE_IPC_ERR("PipeClose() - close read descriptor %d  failed: \n", read_fd);
            break;
        }

        res = close(write_fd);

        if (res < 0)
        {
            PIPE_IPC_ERR("PipeClose() - close write descriptor %d  failed: \n", write_fd);
            break;
        }

    }while(0);

    return res;
}

/*******************************************************************************
 *
 *  Function Name : PipeRead
 *  Description   : Reads specified number of bytes from the read fd of the pipe.
 *
 *  Parameters    : read_fd - Read fd.
 *                  p_buffer - Buffer pointer.
 *                  number_of_bytes - Length of buffer supplied.
 *
 *  Changes       : None.
 *  Returns       : Number of bytes read from the pipe.
 *
 ******************************************************************************/
int PipeRead(int read_fd,
             void *p_buffer,
             unsigned int number_of_bytes)
{
    unsigned int amount_read;

    /* do...while(0) is to avoid multiple if-else nestings */
    do
    {
        amount_read = read(read_fd, p_buffer, number_of_bytes);

        if (amount_read < 0)
        {
            PIPE_IPC_ERR("PipeRead() - ERROR !! failed to read from pipe: \n");
            break;
        }

        if (amount_read != number_of_bytes)
        {
            PIPE_IPC_ERR("PipeRead() - ERROR !! failed to read all data from pipe \n");
        }

    }while(0);

    return amount_read;
}

/*******************************************************************************
 *
 *  Function Name : PipeWrite
 *  Description   : Writes the specified number of bytes into the write-fd of
 *                  the pipe.
 *
 *  Parameters    : write_fd - Write fd.
 *                  p_buffer - Buffer pointer.
 *                  number_of_bytes - Number of bytes to write.
 *
 *  Changes       : None.
 *  Returns       : Number of bytes written into the pipe.
 *
 ******************************************************************************/
int PipeWrite(int write_fd,
              const void *p_buffer,
              unsigned int number_of_bytes)
{
    unsigned int amount_written;

    /* do...while(0) is to avoid multiple if-else nestings */
    do
    {
        amount_written = write(write_fd, p_buffer, number_of_bytes);

        if (amount_written < 0)
        {
            PIPE_IPC_ERR("PipeRead() - ERROR !! failed to write to pipe \n");
            break;
        }

        if (amount_written != number_of_bytes)
        {
            PIPE_IPC_ERR("PipeRead() - ERROR !! failed to write all data to pipe");
        }
    }while(0);

    return amount_written;
}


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
*  File Name           : pipeipc.h
*  Author              : Felix J
*  Originated          : 15/02/2008
*
*  Description         : Pipe IPC Interface.
*
******************************************************************************
*
*  Last Modification  (Ref. CC for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 01 2008 15:15:10  $
*
******************************************************************************/
#ifndef _PIPE_IPC_H
#define _PIPE_IPC_H

#define PIPE_NAME_MAX_STRING_LENGTH (26)

/*
   Creates a pipe using the name specified,
   Name is a null terminated string whose length
   should not exceed PIPE_NAME_MAX_STRING_LENGTH bytes
*/
int PipeCreate(int *p_read_fd,
               int *p_write_fd,
               char *pipe_name);

/* Reads data from pipe and returns the
   number of bytes read */
int PipeRead(int read_fd,
             void *p_buffer,
             unsigned int number_of_bytes);

/* Writes data into the pipe and returns the
   number of bytes written to */
int PipeWrite(int write_fd,
              const void *p_buffer,
              unsigned int number_of_bytes);

/* Closes the pipe read & write fd supplied s*/
int PipeClose(int read_fd, int write_fd);

#endif


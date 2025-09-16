/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/
/* system include files */

#include <stdio.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

/* project include files */
#include "ms_xdebug.h"
//#include "xsockopt.h" /* for xsetsockopt */

/*****************************************************************************\
\Definitions
\*****************************************************************************/


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/



/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*****************************************************************************/
/** @name Simulated API Functions                                            */
/* @{                                                                        */
/*****************************************************************************/

int xsetsockopt(int a_SocketFd, int a_SocketType, int a_SocketPriority, int *a_pSocketOpt, int a_SocketOptSize)
{
    /* Return OK */
    return 0;
}

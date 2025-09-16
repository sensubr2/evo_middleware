/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Porting layer header file

  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef MS_PORT_POSIX_H
#define MS_PORT_POSIX_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
/* #include "ms_types.h" */
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>

/* YB: was needed in ms.h */
#include <sys/types.h> /* types required by socket.h which is included from in.h */
#include <netinet/in.h> /* define max ip address */
#include <poll.h>


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* on POSIX no need to implement our own poll */
#define MS_PORT_POLLIN      POLLIN    /* There is data to read */
#define MS_PORT_POLLPRI     POLLPRI    /* There is urgent data to read */
#define MS_PORT_POLLOUT     POLLOUT    /* Writing now will not block */
#define MS_PORT_POLLERR     POLLERR    /* Error condition */
#define MS_PORT_POLLHUP     POLLHUP    /* Hung up */
#define MS_PORT_POLLNVAL    POLLNVAL    /* Invalid request: fd not open */

#define MS_PORT_POLLFD      pollfd

#endif /* MS_PORT_POSIX_H */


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

#ifndef MS_PORT_NONPOSIX_H
#define MS_PORT_NONPOSIX_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"

/* the below system includes are for uXXX_t system types.
   VxWorks platform doesn't have stdint.h file. 
   Instead, the uXXX_t data types are defined in 
   vxTypes header file. */
#ifndef XTVSER_CONFIG_OS_VXWORKS 
#include <stdint.h>
/* @todo are there other non-posix platforms that 
   doesn't have stdint.h in their toolchain ? 
   if yes, need to add the defines:
   typedef XULONG  uint32_t;
   typedef XLONG   int32_t;
   typedef XUSHORT uint16_t; 
   unless there is another system-header that define 
   them.
*/
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* POSIX definitions */
/* POLL events */
#define MS_PORT_POLLIN      0x0001    /* There is data to read */
#define MS_PORT_POLLPRI     0x0002    /* There is urgent data to read */
#define MS_PORT_POLLOUT     0x0004    /* Writing now will not block */
#define MS_PORT_POLLERR     0x0008    /* Error condition */
#define MS_PORT_POLLHUP     0x0010    /* Hung up */
#define MS_PORT_POLLNVAL    0x0020    /* Invalid request: fd not open */

struct MS_PORT_POLLFD {
    int   fd;         /* file descriptor */
    short events;     /* requested events */
    short revents;    /* returned events */
};

/* CDI definitions */
#define NDS_MAX_DEV_LENGTH (64) /* instead of taking if from common.h */


#endif /* MS_PORT_NONPOSIX_H */

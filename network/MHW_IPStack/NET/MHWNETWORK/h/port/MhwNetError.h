/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : MhwNetError.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwNetError.h,v 1.6 2006/07/03 13:44:58 lelalem Exp $
**
**  CREATION     : XX Octobre 2003 (12:49) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 31 Mai 2006 (17:00) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
** 
*/
#ifndef _MHWNETERROR_H_
#define _MHWNETERROR_H_

extern void net_perror (int code);
extern void   net_panic (const char*, ...);
#define       NET_ASSERT(exp,msg)        do { if (!(exp)) net_panic msg; } while (0)

/* ERRORs */
/* ------ */
#define       NET_EPERM            (-1)              /* Operation not permitted */
#define       NET_ENOENT           (-2)              /* No such file or directory */
#define       NET_ESRCH            (-3)              /* No such process */
#define       NET_EINTR            (-4)             /* Interrupted system call */
#define       NET_EIO              (-5)              /* Input/output error */
#define       NET_ENXIO            (-6)              /* Device not configured */
#define       NET_E2BIG            (-7)              /* Argument list too long */
#define       NET_EBADF            (-9)              /* Bad file descriptor */
#define       NET_ENOMEM          (-12)              /* Cannot allocate memory */
#define       NET_EACCES          (-13)              /* Permission denied */
#define       NET_EFAULT          (-14)              /* Bad address */
#define       NET_EBUSY           (-16)              /* Device busy */
#define       NET_EEXIST          (-17)              /* File exists */
#define       NET_ENODEV          (-19)              /* Operation not supported by device */
#define       NET_EINVAL          (-22)              /* Invalid argument */
#define       NET_ENFILE          (-23)              /* Too many open files in system */
#define       NET_EMFILE          (-24)              /* Too many open files */
#define       NET_ENOTTY          (-25)              /* Inappropriate ioctl for device */
#define       NET_ENOSPC          (-28)              /* No space left on device */
#define       NET_EPIPE           (-32)              /* Broken pipe */
#define       NET_EDOM            (-33)              /* Numerical argument out of domain */
#define       NET_ERANGE          (-34)              /* Result too large */
#define       NET_EAGAIN          (-35)              /* Resource temporarily unavailable */
#define       NET_EWOULDBLOCK     NET_EAGAIN           /* Operation would block */
#define       NET_EINPROGRESS     (-36)              /* Operation now in progress */
#define       NET_EALREADY        (-37)              /* Operation already in progress */
#define       NET_ENOTSOCK        (-38)              /* Socket operation on non-socket */
#define       NET_EDESTADDRREQ    (-39)              /* Destination address required */
#define       NET_EMSGSIZE        (-40)              /* Message too long */
#define       NET_EPROTOTYPE      (-41)              /* Protocol wrong type for socket */
#define       NET_ENOPROTOOPT     (-42)              /* Protocol not available */
#define       NET_EPROTONOSUPPORT (-43)              /* Protocol not supported */
#define       NET_EOPNOTSUPP      (-45)              /* Operation not supported */
#define       NET_EPFNOSUPPORT    (-46)              /* Protocol family not supported */
#define       NET_EAFNOSUPPORT    (-47)              /* Address family not supported by protocol family */
#define       NET_EADDRINUSE      (-48)              /* Address already in use */
#define       NET_EADDRNOTAVAIL   (-49)              /* Can't assign requested address */
#define       NET_ENETDOWN        (-50)              /* Network is down */
#define       NET_ENETUNREACH     (-51)              /* Network is unreachable */
#define       NET_ENETRESET       (-52)              /* Network dropped connection on reset */
#define       NET_ECONNABORTED    (-53)              /* Software caused connection abort */
#define       NET_ECONNRESET      (-54)              /* Connection reset by peer */
#define       NET_ENOBUFS         (-55)              /* No buffer space available */
#define       NET_EISCONN         (-56)              /* Socket is already connected */
#define       NET_ENOTCONN        (-57)              /* Socket is not connected */
#define       NET_ETOOMANYREFS    (-59)              /* Too many references: can't splice */
#define       NET_ETIMEDOUT       (-60)              /* Operation timed out */
#define       NET_ECONNREFUSED    (-61)              /* Connection refused */
#define       NET_ENAMETOOLONG    (-63)              /* File name too long */
#define       NET_EHOSTDOWN       (-64)              /* Host is down */
#define       NET_EHOSTUNREACH    (-65)              /* No route to host */
#define       NET_EDQUOT          (-69)              /* Disc quota exceeded */

#define       NET_ERESTART       (-100)              /* restart syscall */
#define       NET_ENOIOCTL       (-101)              /* ioctl not handled by this layer */

/* Log Error */
#define      NET_LOG_ERR         3       /* error conditions */
#define      NET_LOG_WARNING     4       /* warning conditions */
#define      NET_LOG_DEBUG       7       /* debug-level messages */
#define      NET_LOG_INFO        6       /* informational */
#define      NET_SPECIAL_LOG_INFO        NET_LOG_INFO       /* added for MhwTraces : temporary */
#define      NET_LOG_SECURITY    (13<<3) /* security subsystems (firewalling, etc.) */
#define      NET_LOG_NOTICE      5       /* normal but significant condition */


#endif /* _MHWNETERROR_H_ */



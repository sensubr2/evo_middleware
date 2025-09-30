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
**  COMPOSANT    : MhwStrError.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwStrError.c,v 1.4 2005/07/01 16:09:37 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 01 Juin 2005 (12:52) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/MhwNetError.h>

void MhwTraces (int type, const char* msg, ...);

#define ERROR_CODE_LIMIT 256

static struct ErrorMsg {
  int error;
  char msg[128];
} ErrorTab [ERROR_CODE_LIMIT] = {
  {NET_EPERM           , "Operation not permitted"},
  {NET_ENOENT          , "No such file or directory"},
  {NET_ESRCH           , "No such process"},
  {NET_EINTR           , "Interrupted system call"},
  {NET_EIO             , "Input/output error"},
  {NET_ENXIO           , "Device not configured"},
  {NET_E2BIG           , "Argument list too long"},
  {NET_EBADF           , "Bad file descriptor"},
  {NET_ENOMEM          , "Cannot allocate memory"},
  {NET_EACCES          , "Permission denied"},
  {NET_EFAULT          , "Bad address"},
  {NET_EBUSY           , "Device busy"},
  {NET_EEXIST          , "File exists"},
  {NET_ENODEV          , "Operation not supported by device"},
  {NET_EINVAL          , "Invalid argument"},
  {NET_ENFILE          , "Too many open files in system"},
  {NET_ENOTTY          , "Inappropriate ioctl for device"},
  {NET_ENOSPC          , "No space left on device"},
  {NET_EPIPE           , "Broken pipe"},
  {NET_EDOM            , "Numerical argument out of domain"},
  {NET_ERANGE          , "Result too large"},
  {NET_EAGAIN          , "Resource temporarily unavailable"},
  {NET_EWOULDBLOCK     , "Operation would block"},
  {NET_EINPROGRESS     , "Operation now in progress"},
  {NET_EALREADY        , "Operation already in progress"},
  {NET_ENOTSOCK        , "Socket operation on non-socket"},
  {NET_EDESTADDRREQ    , "Destination address required"},
  {NET_EMSGSIZE        , "Message too long"},
  {NET_EPROTOTYPE      , "Protocol wrong type for socket"},
  {NET_ENOPROTOOPT     , "Protocol not available"},
  {NET_EPROTONOSUPPORT , "Protocol not supported"},
  {NET_EOPNOTSUPP      , "Operation not supported"},
  {NET_EPFNOSUPPORT    , "Protocol family not supported"},
  {NET_EAFNOSUPPORT    , "Address family not supported by protocol family"},
  {NET_EADDRINUSE      , "Address already in use"},
  {NET_EADDRNOTAVAIL   , "Can't assign requested address"},
  {NET_ENETDOWN        , "Network is down"},
  {NET_ENETUNREACH     , "Network is unreachable"},
  {NET_ENETRESET       , "Network dropped connection on reset"},
  {NET_ECONNABORTED    , "Software caused connection abort"},
  {NET_ECONNRESET      , "Connection reset by peer"},
  {NET_ENOBUFS         , "No buffer space available"},
  {NET_EISCONN         , "Socket is already connected"},
  {NET_ENOTCONN        , "Socket is not connected"},
  {NET_ETOOMANYREFS    , "Too many references: can't splice"},
  {NET_ETIMEDOUT       , "Operation timed out"},
  {NET_ECONNREFUSED    , "Connection refused"},
  {NET_ENAMETOOLONG    , "File name too long"},
  {NET_EHOSTDOWN       , "Host is down"},
  {NET_EHOSTUNREACH    , "No route to host"},
  {NET_EDQUOT          , "Disc quota exceeded"},

  {NET_ERESTART        , "restart syscall"},
  {NET_ENOIOCTL        , "ioctl not handled by this layer"}
};

void net_perror (int code) {
  code = code > 0 ? code : -code;
  if (code >= ERROR_CODE_LIMIT) {
	MhwTraces (0, "UNKNOWN ERROR\n");
	return;
  }
  MhwTraces (0, ErrorTab [code].msg);
}

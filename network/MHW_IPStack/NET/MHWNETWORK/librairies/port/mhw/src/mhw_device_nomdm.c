/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhw
**
**  COMPOSANT    : mhw_device_nomdm.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_device_nomdm.c,v 1.3 2006/05/03 12:15:31 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 02 Mai 2006 (14:27) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h>
#include <port/os_dep.h>
#include <MhwEdliDefs.h>
#include "common.h"
#include "serial.h"

#include "mhw_device.c"

long do_open(const char *pathname, int flags, void (*notify)(int)) {
  return (serial_open (SERIAL_DEVICE_ID, 60 /* idle time in sec*/, notify));
}

int do_connect (int desc, const char *target) {
  PMESSAGE(1, "do_connect ...\n");
  return 0;
}

int do_disconnect(int fd) {
  PMESSAGE(1, "do_disconnect ...\n");
  return 0;
}

__inline struct common_desc *net_getDeviceInstance () {
  return serial_getDeviceInstance ();
}

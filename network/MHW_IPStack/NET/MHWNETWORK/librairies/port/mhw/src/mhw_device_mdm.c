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
**  COMPOSANT    : mhw_device_mdm.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_device_mdm.c,v 1.3 2006/05/03 12:15:31 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 02 Mai 2006 (14:58) 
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
#include "modem.h"

#include "mhw_device.c"

long do_open(const char *pathname, int flags, void (*notify)(int)) {
  return (mdm_open (UNIMODEM_DEVICE_ID, 0, "ATE0M0", 60 /* idle time in sec*/, 0/*use default rate*/, notify));
}

int do_connect (int desc, const char *target) {
  char trgt [256];
  int len;

  PMESSAGE(1, "do_connect ...\n");

  if (desc != (net_getDeviceInstance ())->clientID) {
	PMESSAGE (1, "do_connect error : unknown client ID\n");
	return -1;
  }
#ifdef TARGET_WITHOUT_PREFIX
  memcpy (trgt, "ATDT", 4);
  len = strlen (target);
  memcpy (&trgt[4], target, len);
  len +=4;
#else  /* !0 */
  memcpy (trgt, target, len = strlen (target));
#endif /* 0 */
  trgt[len++] = '\n';
  trgt[len] = 0;
  DISPLAY (1, "\nTarget : [%s]\n", trgt);
  return mdm_connect ((char*)trgt, 120/*sec*/);
}

int do_disconnect(int fd) {
  PMESSAGE(1, "do_disconnect ...\n");
  if (fd != (net_getDeviceInstance ())->clientID)
	return -1;

  return mdm_disconnect ();
}

__inline struct common_desc *net_getDeviceInstance () {
  return mdm_getDeviceInstance ();
}


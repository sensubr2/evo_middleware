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
**  COMPOSANT    : mhw_device.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_device.c,v 1.10 2005/11/22 15:15:56 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 22 Novembre 2005 (15:30) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

/* see "mhw_device_mdm.c" & "mhw_device_nomdm.c" files for more informations */

/* il faut partager cet appel, c'est proteger par un mutex */
void MhwTraces (int level, const char* format, ...);
#define DISPLAY MhwTraces

/**
 * do nothing. all uis done by "do_open" method
 */
int do_setup (int fd, int local) {
  return 0;
}

int do_write(int desc, const char* buf, unsigned int count) {
  if (desc != (net_getDeviceInstance ())->clientID) {
	return -1;
  }

  return (net_getDeviceInstance ())->write (buf, count);
}
 
int do_read (int desc, char* buff, int len, int to) {
  if (desc != (net_getDeviceInstance ())->clientID) {
	return -1;
  }
  return (net_getDeviceInstance ())->read (buff, len, to);
}

int do_close(int desc) {
  register struct common_desc *obj = net_getDeviceInstance ();
  if (desc != obj->clientID)
	return -1;
  return (net_getDeviceInstance ())->close (desc, obj->deviceID);
}


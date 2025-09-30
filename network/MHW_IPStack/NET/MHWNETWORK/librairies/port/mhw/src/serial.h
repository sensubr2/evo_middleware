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
**  COMPOSANT    : serial.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: serial.h,v 1.6 2005/11/22 15:15:56 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 22 Novembre 2005 (15:16) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _PORT_MHW_SERIAL_H_
#define _PORT_MHW_SERIAL_H_

#include <MhwEdliTypes.h>

long serial_open (long deviceID /* SERIAL_DEVICE_ID */, int idle /* idle time in sec*/, void (*notify) (int));
int serial_close (long clientID, long deviceID);
int serial_write (const char *data, short length);
int serial_read  (char *data, int length, int to);
int setFlowControl (void);
/* La déclaration de l'Objet Serial */
struct SerialDescriptor {
  struct common_desc common;
  unsigned char      timeout; /* x 100 msec */
};

__inline struct common_desc *serial_getDeviceInstance (void);

#endif /* _PORT_MHW_SERIAL_H_ */


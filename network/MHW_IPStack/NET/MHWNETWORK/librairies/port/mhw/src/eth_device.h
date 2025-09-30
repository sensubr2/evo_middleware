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
**  COMPOSANT    : eth_device.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: eth_device.h,v 1.3 2006/07/03 14:20:31 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 29 Juin 2006 (13:07) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _PORT_MHW_ETHERNET_H_
#define _PORT_MHW_ETHERNET_H_

#ifdef ETHERNET_DEVICE

#include <MhwEdliTypes.h>
#include "common.h" /* !! */

#define ETHERNET_DEVICE_ID 64

long ethernet_open  (long deviceID /* ETHERNET_DEVICE_ID */, unsigned long circular_buffer_size, unsigned char *mac_addr, unsigned int filtre);
int  ethernet_close (long clientID, long deviceID);
int  ethernet_write (const char *data, short length);
int  ethernet_read  (char **data);

int getMACAddress (char* address);

/*  struct common_desc *getDeviceInstance (); */

/* La déclaration de l'Objet Serial */
struct EthernetDescriptor {
  long          deviceID; /* XXXX_DEVICE_ID */
  long          clientID;
  unsigned long circular_buffer_size;
  /* Mhedli IOs IDs */
  t_MhwEdliIOIdent sendready_ID;
  t_MhwEdliIOIdent frameready_ID;
};

#endif /* ETHERNET_DEVICE */

#endif /* _PORT_MHW_ETHERNET_H_ */


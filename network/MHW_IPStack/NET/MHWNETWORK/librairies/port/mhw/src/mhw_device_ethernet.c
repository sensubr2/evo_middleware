/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: mhw_device_ethernet.c,v 1.3 2006/05/04 15:11:47 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 04 Mai 2006 (16:47) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#include <stdarg.h>
#include <port/os_dep.h>
#include "eth_device.h"

/**
 * do nothing. 
 * la connection avec les vrais fcts sera faite +tard
 */
int do_setup (int fd, int local) {
  (void)fd;
  (void)local;
  return 0;
}

long do_open(const char *pathname, int flags, void (*notify)(int)) {
  (void)pathname;
  (void)flags;
  (void)notify;
  return -1;
}

int do_write(int desc, const char* buf, unsigned int count) {
  (void)desc;
  (void)buf;
  (void)count;
  return -1;
}

int do_read (int desc, char* buff, int len, int to) {
  (void)desc;
  (void)buff;
  (void)len;
  return -1;
}

int do_close(int desc) {
  (void) desc;
  return -1;
}

int do_connect (int desc, const char *target) {
  (void)desc;
  (void)target;
  return -1;
}

int do_disconnect(int fd) {
  (void)fd;
  return -1;
}


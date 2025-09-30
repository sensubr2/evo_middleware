/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : linux
**
**  COMPOSANT    : linux_time.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: linux_time.c,v 1.6 2006/05/03 12:17:53 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 25 Avril 2006 (17:58) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <stdarg.h>
#include <time.h>

#include <sys/time.h>
/*  #define  __USE_BSD */
/*  #define __USE_XOPEN_EXTENDED */
#include <unistd.h>

#include <port/os_dep.h>

/*
 * time : renvoie l'heure actuelle sous forme du nombre de secondes écoulées depuis le 1er Janvier 1970.
 * ====== 
 * renvoie l'heure actuelle sous forme du nombre de secondes écoulées depuis le 1er Janvier 1970.
 * Si t n'est pas NULL, la valeur renvoyée y est également stockée.
 * en cas d'erreur, la valeur ((long)-1) est renvoyée.
 */

long MhwTime (long *t) {
    return time (t);
}

long  MhwGetTimeOfDay (struct net_timespec *t) {
  struct timeval result;
  long error = gettimeofday(&result, NULL);
  if (error == 0) {
	t->tv_sec  = result.tv_sec;
	t->tv_nsec = result.tv_usec * 1000;
  }
  return error;
}

void   MhwGetMicroTime (struct net_timespec *t) {
  MhwGetTimeOfDay (t);
}

/*
 * MhwNetSleep - Endormir le processus pour une durée déterminée(en secondes).
 *               Elle  endort le processus jusqu'à ce que nb_sec secondes se soient écoulées, 
 *
 * MhwNetUSleep à le même comportement que MhwNetSleep mais la durée est exprimée en micro-secondes
 */

void MhwNetSleep (unsigned long nb_sec) {
  sleep (nb_sec);
}

void MhwNetUSleep (unsigned long nb_usec) {
  usleep (nb_usec);
}

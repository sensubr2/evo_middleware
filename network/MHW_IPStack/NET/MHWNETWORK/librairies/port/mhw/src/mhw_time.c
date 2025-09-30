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
**  COMPOSANT    : mhw_time.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: mhw_time.c,v 1.4 2004/10/27 15:40:05 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 03 Septembre 2004 (11:15) 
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

//#include <MHOK.h>
#include <MhwEdliProto.h>

/*
 * time : renvoie l'heure actuelle sous forme du nombre de secondes écoulées depuis le 1er Janvier 1970.
 * ====== 
 * renvoie l'heure actuelle sous forme du nombre de secondes écoulées depuis le 1er Janvier 1970.
 * Si t n'est pas NULL, la valeur renvoyée y est également stockée.
 * en cas d'erreur, la valeur ((long)-1) est renvoyée.
 */

long MhwTime (long *t) {
//  MHOK_time_t date;
//
//  date = MHOK_time ((MHOK_time_t*)0);
//  if (date != -1) {
//	if (t != (long*)0) *t = (long) date;
//	return (long) date;
//  }
//  return -1;
long ms = 0;
  ms = NDS_OS_Get_Time_In_Ticks()/1000; /*1000 ticks par second david*/
	if (t) *t = ms;
	MhwTraces(1, "MhwTime = %l", ms);
  return ms;
}

/**
 * renvoie le nombre de tick. un tick = 1 msec
 * la structure passée en argument est mise à jour si non NULL 
 */
long  MhwGetTimeOfDay (struct net_timespec *t) {
  long ms = 0;
  //MhwEdliGetTickTime (&ms); /* ms = nombre multiple de 10 msec depuis le boot de la STB */
  ms = NDS_OS_Get_Time_In_Ticks();

  if (t != (struct net_timespec*)0) {
	((struct net_timespec*)t)->tv_sec  = ms  /1000;
	((struct net_timespec*)t)->tv_nsec = (ms % 1000) * 10000000;
  }
  return ms;

}

void   MhwGetMicroTime (struct net_timespec *tv) {
  MhwGetTimeOfDay (tv);
}

/*
 * MhwNetSleep - Endormir le processus pour une durée déterminée(en secondes).
 *               Elle  endort le processus jusqu'à ce que nb_sec secondes se soient écoulées, 
 *
 * MhwNetUSleep à le même comportement que MhwNetSleep mais la durée est exprimée en micro-secondes
 */

void MhwNetSleep (unsigned long nb_sec) {
  if (nb_sec > 0xffffffff / 1000000)
	MhwNetUSleep (0xffffffff); /* maximum delay = 4294 sec / 71 min / 1h11min */
  else
	MhwNetUSleep (nb_sec * 1000000);
}

void MhwNetUSleep (unsigned long nb_usec) {
X_NDS_OS_Time_Delay((nb_usec*(NDS_OS_Time_Tick_Per_Sec())/1000000));
//  struct MHOK_timespec ts;
//  ts.tv_sec = nb_usec / 1000000;
//  ts.tv_nsec = (nb_usec % 1000000) * 1000;
//
//  MHOK_nanosleep (&ts, (struct MHOK_timespec*)0);
}

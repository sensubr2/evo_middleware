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
**  COMPOSANT    : MhwSpl.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwSpl.c,v 1.4 2006/08/08 08:59:19 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 04 Aout 2006 (18:36) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <port/types.h>
#include <port/internal.h>
#include <port/os_dep.h>
#include <port/rt_api.h>

/**
 *
 */
/* !! */

/*  #define DBG_SPL 1 */

int  splhigh (void);
int  splimp (void);
int  spltty (void);
int  splnet (void);
void splx (int level);

unsigned int net_layers_lock;

int splhigh (void) {
#ifdef DBG_SPL
  MhwTraces (1, "\n\t>> splhigh\n");
#endif
  mhw_net_lock ();
#ifdef DBG_SPL
  MhwTraces (1, "\n\t<< splhigh\n");
#endif
  return 0;
}

int splimp (void) {
#ifdef DBG_SPL
  MhwTraces (1, "\n\t>> splimp\n");
#endif
  mhw_net_lock ();
#ifdef DBG_SPL
  MhwTraces (1, "\n\t<< splimp\n");
#endif
  return 0;
}

int spltty (void) {
#ifdef DBG_SPL
  MhwTraces (1, "\n\t>> spltty\n");
#endif
  mhw_net_lock ();
#ifdef DBG_SPL
  MhwTraces (1, "\n\t<< spltty\n");
#endif
  return 0;
}

int splnet (void) {
#ifdef DBG_SPL
  MhwTraces (1, "\n\t>> splnet\n");
#endif
  mhw_net_lock ();
#ifdef DBG_SPL
  MhwTraces (1, "\n\t<< splnet\n");
#endif
  return 0;
}

void splx (int level) {
 #ifdef DBG_SPL
  if (level != 0) {
	MhwTraces (1, "\n\t>> splx : bad level\n");
	for (;;);
  }
  MhwTraces (1, "\n\t>> splx\n");
#endif 
  mhw_net_unlock ();
#ifdef DBG_SPL
  MhwTraces (1, "\n\t<< splx\n");
#endif
}

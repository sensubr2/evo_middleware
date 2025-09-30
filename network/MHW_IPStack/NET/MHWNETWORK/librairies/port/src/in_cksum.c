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
**  COMPOSANT    : in_cksum.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: in_cksum.c,v 1.3 2006/07/07 15:35:42 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 06 Juillet 2006 (13:30) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
/*
 * pour chaque processeur (assembleur) il faut rajouter les lignes nécessaire pour l'inclusion du bon fichier
 */
#ifndef PORTABLE_CKSUM

/* i386 */
#ifdef LINUX_PORT
#include <linux/src/linux_in_cksum.c>
#endif

/* os21 */
#ifdef OS21_PORT
#include <mhw/src/mhw_in_cksum.c>
#endif

#endif /* ! PORTABLE_CKSUM */

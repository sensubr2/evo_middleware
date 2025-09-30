/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : util
**
**  COMPOSANT    : io_proc.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: io_proc.c,v 1.2 2004/06/17 14:46:49 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 17 Juin 2004 (16:43) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
/* zone de mémoire utiliée lors de l'appel à MhEdliProc */
/* c'est protege par la couche au-dessus (par un mutex)*/
#ifdef NET_DEBUG
#define IO_DATA_AREA_SIZE  4096
char dump_io_data_area [IO_DATA_AREA_SIZE];
#endif

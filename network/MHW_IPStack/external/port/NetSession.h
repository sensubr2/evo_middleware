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
**  COMPOSANT    : NetSession.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: NetSession.h,v 1.2 2004/02/03 20:12:18 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 02 Fevrier 2004 (22:04) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

typedef struct NetSession {
  /*
   * memory management
   */
  int quota;
  char * base;
  char * mbuf;
  char * cluster;
} NetSession;


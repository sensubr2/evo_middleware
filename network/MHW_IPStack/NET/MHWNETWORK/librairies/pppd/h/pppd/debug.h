/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : pppd
**
**  COMPOSANT    : debug.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: debug.h,v 1.3 2005/02/15 15:01:34 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 02 Fevrier 2005 (14:20) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _H_PPPD_DEBUG_H_
#define _H_PPPD_DEBUG_H_

#include <port/stdarg.h>

void pr_log (void *, char *, ...);

/* Format a packet in human-readable form */
void format_packet (unsigned char *, int, void (*) (void *, char *, ...), void *);

/* Format a packet and log it with MhwTraces */
void log_packet (unsigned char *, int, char *, int);

/* Format a string for output */
void print_string (char *, int,  void (*) (void *, char *, ...), void *);

/* sprintf++ */
int  fmtmsg (char *, int, char *, ...);

/* vsprintf++ */
int  vfmtmsg (char *, int, char *, va_list);

#if defined (DEBUG_PPP)
#define PPPTraces(msg) MhwTraces msg
#else
#define PPPTraces(msg)
#endif

#endif /* _H_PPPD_DEBUG_H_ */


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
**  COMPOSANT    : MhwMath.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwMath.h,v 1.3 2004/04/13 17:34:32 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 09 Avril 2004 (13:53) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _H_MHW_MATH_
#define _H_MHW_MATH_

#ifndef imax
#define imax(a,b)  ((a) > (b) ? (a) : (b))
#endif
#ifndef imin
#define imin(a,b)  ((a) < (b) ? (a) : (b))
#endif
#ifndef lmin
#define lmin(a,b)  ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a,b)   ((a) > (b) ? (a) : (b))
#endif
#ifndef min
#define min(a,b)   ((a) < (b) ? (a) : (b))
#endif
#ifndef ulmin
#define ulmin(a,b) ((a) < (b) ? (a) : (b))
#endif

/* Macros for counting and rounding. */
#define powerof2(x)     ((((x) - 1) & (x)) == 0)
#define roundup(x, y)   ((((x) + ((y) - 1)) / (y)) * (y))  /* to any y */

#endif

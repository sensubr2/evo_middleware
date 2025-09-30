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
**  IDENTIFIER	 : $Id: cpu_use_calculation.h,v 1.1 2006/02/21 11:37:52 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 15 Fevrier 2006 (18:07) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#ifndef _CPU_USE_CALCULATION_H_
#define _CPU_USE_CALCULATION_H_

/**
 * si interruption pendant les macros => bruit inquantifiable il peut être grand comme il prut etre très petit
 * si les autres interruptions autre que le controlleur ethernet sont autorisées => bruit énorme
 */
#ifdef CPU_USE_CALCULATION
extern void get_dli_ticks (long *);

extern long cpu_use_base, cpu_use_;
extern long cpu_use_total, cpu_use_last, cpu_use_unit;
extern long cpu_use_interval_begin, cpu_use_interval_end;
extern int in_interrupt;

#define CPU_USE_GET_TICKS()                  \
  if (in_interrupt == 0) {                   \
    cpu_use_interval_end = 0;                \
    get_dli_ticks (&cpu_use_interval_begin); \
  }

#define CPU_USE_ADD_TICKS() {                                         \
  if (in_interrupt == 0 && cpu_use_interval_begin != 0) {             \
    get_dli_ticks (&cpu_use_interval_end);                            \
    cpu_use_last = cpu_use_total;                                     \
    cpu_use_total += (cpu_use_interval_end - cpu_use_interval_begin); \
    cpu_use_interval_end = cpu_use_interval_begin = 0;                \
    if (cpu_use_total < cpu_use_last)                                 \
	  cpu_use_unit++;                                                 \
  }                                                                   \
}

#define CPU_USE_ADD_TICKS_IT()     \
  if (cpu_use_interval_end == 0) { \
    CPU_USE_ADD_TICKS();           \
  }

#define CPU_USE_GET_TICKS_IT()              \
  if (cpu_use_interval_end == 0) {          \
    get_dli_ticks (&cpu_use_interval_begin) \
  }

#else /*! CPU_USE_CALCULATION */

#define CPU_USE_ADD_TICKS()
#define CPU_USE_GET_TICKS()
#define CPU_USE_ADD_TICKS_IT()
#define CPU_USE_GET_TICKS_IT()

#endif /* CPU_USE_CALCULATION */

#endif /* _CPU_USE_CALCULATION_H_ */


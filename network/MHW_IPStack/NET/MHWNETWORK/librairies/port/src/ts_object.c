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
**  IDENTIFIER	 : $Id: ts_object.c,v 1.1 2006/05/03 11:48:45 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 03 Avril 2006 (10:05) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
typedef struct {
  unsigned char  sync_byte;
  unsigned short pid; 
#define PID_MASK                            0x1FFF
#define TRANSPORT_ERROR_INDICATOR_MASK      0x8000
#define PLAYLOAD_UNIT_START_INDICATOR_MASK  0x4000
#define TRANSPORT_PRIORITY_MASK             0x2000
  unsigned char continuity_control;
#define TRANSPORT_SCRAMBLING_CONTROL_MASK 0xC0
#define ADAPTATION_FIELD_CONTROL_MASK     0x30
#define CONTINUITY_CONTROL_MASK           0x0F
} ts;

static char         *trp_start = 0;
static char         *trp_limit = 0;
static unsigned int  trp_count = 0;

void ts_analyser (unsigned char *data) {
  unsigned short pid;
  unsigned char continuity, start, error, priority, scrambling, adaptation;
  unsigned char *p = trp_start;
  ts *pts;

  while (p < trp_limit) {
	if (*p == 0x47) {
	  pts = (ts*)p;
	  pid = pts->pid & PID_MASK;
	  error = pts->pid & TRANSPORT_ERROR_INDICATOR_MASK;
	  start = pts->pid & PLAYLOAD_UNIT_START_INDICATOR_MASK;
	  priority = pts->pid & TRANSPORT_PRIORITY_MASK;
	  
	  scrambling = pts->continuity_control & TRANSPORT_SCRAMBLING_CONTROL_MASK;
	  adaptation = pts->continuity_control & ADAPTATION_FIELD_CONTROL_MASK;
	  continuity = pts->continuity_control & CONTINUITY_CONTROL_MASK;

	  
	}
  }
}

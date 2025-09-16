/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 1994 - 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : OS
*  File Name           : ucosdrv.h
*  Author              : Jean J. Labrosse
*
*  Description         :                        uCOS
*                      : Microcomputer Real-Time Multitasking Operating System
*                      :                        KERNEL
*                      : Additional modifications (c) Digimedia Vision Ltd
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Skroner $$Date: 4/13/04 7:55p $
*
******************************************************************************/


#ifndef UCOSST20_INCLUDED
#define UCOSST20_INCLUDED
/* #include <rmclib.h> */
typedef unsigned int enables_word_t;
/*#include "hditype.h"*/

#define PID_TABLE_SLOTS                                 (8)
/* The previous definitions here were invalid, and were necessary only because of
errors in the demux code. This number is now tied to the number of stream types handled; these
are Video, Audio, Teletext, Lowspeed, Subtitle & SI Sections.  Additionally, one array element
is deliberately unused at all times [See the demux code to understand this point]; another
is used for PCRs.  Mick Collyer. */
#undef UCOS
#define  UCOS  0xF1     /* Context switch vector number */

#define DISABLE_INTERRUPTS  0xE0
/*
************************************************************
*                        MACROS
************************************************************
*/
extern unsigned int   OSCriticalNesting;
extern unsigned int   OSEnables;

#define  ST20_ENTER_LOCK()     __optasm {ldc (-1); gintdis; st Enables;}
#define  ST20_EXIT_LOCK()      __optasm {ld Enables; gintenb;}

#define  OS_ENTER_CRITICAL()                               \
{                                                          \
  enables_word_t  TempEnables;                             \
  __asm {ldc DISABLE_INTERRUPTS; gintdis; st TempEnables;} \
  if (++OSCriticalNesting == 1)                            \
    OSEnables = TempEnables;                               \
}

#define  OS_EXIT_CRITICAL()                                \
if (--OSCriticalNesting == 0)                              \
  __asm {ld OSEnables; gintenb;}                           \

/*
 _____________________________________________________________________
| This macro triggers the scheduling interrupt to preempt the current |
| task. The context switch is performed in the interrupt handler. The |
| function is entered inside a critical region  which must be exited  |
| before the interrupt will happen.                                   |
|_____________________________________________________________________|
*/
#define  OS_TASK_SW()  raise_interrupt (OS_SCHEDULER_INTERRUPT);

#define  OS_MIN_STACK_SIZE      1024


/*
***********************************************************
*                 uCOS Externals
***********************************************************
*/


extern const NDS_UBYTE    OSMapTbl[];



#endif
/* end of if UCOSST20_INCLUDED */


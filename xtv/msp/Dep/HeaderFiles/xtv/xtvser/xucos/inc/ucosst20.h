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

#ifndef DCU_TOOLSET
#include <rmclib.h>
#else
#include <interrup.h>
#include <intregs.h>

typedef union status_register_u
        {
          struct 
          {
            unsigned int trap_reason                   : 14;
            unsigned int unknown1                      : 1;
            unsigned int status_trap_causeerror        : 1;
            unsigned int scheduler_trap_priority       : 2;
            unsigned int trap_group                    : 2;
            unsigned int timeslice_enable              : 1;
            unsigned int unknown2                      : 5;
            unsigned int interrupted_operation_code    : 5;
            unsigned int process_valid                 : 1;
          }   bits;
          unsigned int word;
        } status_register_t;

typedef unsigned int enables_word_t;

#endif /* DCU_TOOLSET */

#include "hditype.h"

#define PID_TABLE_SLOTS                                 (8)
/* The previous definitions here were invalid, and were necessary only because of
errors in the demux code. This number is now tied to the number of stream types handled; these
are Video, Audio, Teletext, Lowspeed, Subtitle & SI Sections.  Additionally, one array element
is deliberately unused at all times [See the demux code to understand this point]; another
is used for PCRs.  Mick Collyer. */

#define  UCOS  0xF1     /* Context switch vector number */

#ifdef E0INTMASK 
#define DISABLE_INTERRUPTS  0xE0
#else
#define DISABLE_INTERRUPTS  0xFF
#endif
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
{                                                          \
  __asm {ld OSEnables; gintenb;}                           \
}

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


extern const UBYTE    OSMapTbl[];


/*
***********************************************************
*                 uCOS GLOBAL VARIABLES
***********************************************************
*/

typedef struct signal_s
{
  int          signal_count;
  OS_EVENT*    signal_event;
} signal_t;

#define OS_SCHEDULER_INTERRUPT   0  /* lowest level */

#ifndef DCU_TOOLSET
#define OS_HIGH_POST( Slot )                   \
{                                              \
  extern unsigned int OSSignalMask;            \
  extern signal_t     OSSignalList[];          \
  enables_word_t      Enables;                 \
                                               \
  OSSignalList[Slot].signal_count += 1;        \
  OSSignalMask |= 1 << Slot;                   \
  ST20_ENTER_LOCK()                            \
  icb->set_pending_register = (1 << OS_SCHEDULER_INTERRUPT);         \
  ST20_EXIT_LOCK()                             \
}
#else
#define OS_HIGH_POST( Slot )                   \
{                                              \
  extern unsigned int OSSignalMask;            \
  extern signal_t     OSSignalList[];          \
  enables_word_t      Enables;                 \
                                               \
  OSSignalList[Slot].signal_count += 1;        \
  OSSignalMask |= 1 << Slot;                   \
  ST20_ENTER_LOCK()                            \
  icb->int_controller_set_pending_register = (1 << OS_SCHEDULER_INTERRUPT);         \
  ST20_EXIT_LOCK()                             \
}
#endif

/* Prototypes. */

void OSSignalInit (int Slot, void* Event);

#ifdef DCU_TOOLSET
/* prototype for DCU_TOOLSET only for function in rmcint.c */
extern int install_interrupt_handler( int interrupt_x,
						       interrupt_trigger_mode_t trigger_mode,
						       status_register_t status,
						       void *ws,
						       size_t ws_size,
						       void (*handler_fn)(void));
#endif /* DCU_TOOLSET */


#endif
/* end of if UCOSST20_INCLUDED */


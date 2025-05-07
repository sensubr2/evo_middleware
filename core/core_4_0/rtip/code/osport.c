/*                                                                      */
/* OSPORT.C - OS PORTING functions                                      */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module consists of all the routines that need porting      */
/*      to the different operating systems                              */

/* 
** ks_get_ticks            - Return unsigned long representation of the
                             period in dword format. 
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_ticks_p_sec          - Return the number of system ticks in a second
                             in word format.
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_msec_p_tick          - Return the number of milliseconds per system 
                             tick in word format.
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_sleep                - Suspend the current task for a number of ticks.
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_get_task_handle      - Returns a handle to current task.
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_invoke_input         - Queue input packets to the IP layer. This
                             routine is called from the interrupt service 
                             layer of device drivers. This routine takes 
                             in a pointer to IFACE and a pointer to a 
                             message. It must queue the msg onto the ifaces
                             IP exchange.
                             Most kernels allow signalling from the interrupt
                             service layers. In these cases 
                             you may call OS_SNDX_IP_EXCHG() directly. For
                             kernels that don't support signalling from 
                             interrupts we place the MSG on the iface's
                             input list and invoke a kernel specific 
                             link service routine. When the link service 
                             routine executes it can remove the MSG from
                             the input list and place it on the IP exchange
                             by executing the macro INPUT_TO_IP_EXCHANGE().
                             Note: - ks_invoke_input filters out packets that
                             can not be processed at a higher level.
** ks_invoke_output        - Signal completion of a network packet send. 
                             Device driver send routines may queue a packet
                             for sending and then call os_test_output_signal
                             to wait for the interrupt service routine to
                             signal completion. To signal completion the
                             interrupt service routine calls ks_invoke_output.
                             which must cause a chain of events which 
                             eventually cause OS_SET_OUTPUTSIGNAL() to be
                             called. If signals may be set directly from 
                             interrupt service ks_invoke_output() may call
                             OS_SET_OUTPUTSIGNAL() directly, otherwise '
                             it should invoke a link service routine to 
                             make the call.
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_invoke_interrupt     - Signal interrupt needs processing.  Only minimal
                             amount of processing is done at the interrupt
                             level, the rest is done at the task level.
** ks_hook_interrupt       - This is called by device drivers to install 
                             their interrupt service routines in the interrupt
                             vector table and enable the inerrupts. The 
                             routine takes the hardware interrupt number and
                             the address of the interrupt handler. In the 
                             PC based reference port the handler is installed
                             in the interrupt table and the irq is enabled
                             through the 8259. To make interrupt management
                             more portable we provide typing macros for 
                             interrupts:
                                KS_INTFN_DECLARE(x)
                                KS_INTFN_POINTER(x)
                                KS_INTFN_CASTE
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
** ks_restore_interrupts   - If the RTIP application ever exits it may call 
                             xn_rtip_exit which calls this routine to clean
                             up interrupt vector table. 
                             This routine has implementations for each 
                             supported kernel seperated by #ifs.
*/


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "os.h"
#include "inlines.h"


#ifdef _UCOS

#include "ipEvent.h"
#include "hdiEvent.h"
#include "hdiCable.h"
#include "coretask.h"
#include "xtype.h"
#include "xt_t048.h" /* needed for rtc.h */
#include "apiType.h"
#include "apiOfs.h"
#include "apirtc.h"
#include "ip_util.h"
#include "rtc.h"
#include "apimodem.h"
#include "in_modem.h"


typedef struct ip_pl_interpret_struct
{
  PIFACE pi;
  DCU    dcu;
} IP_PL_INTERPRET;

typedef struct ip_pl_xmit_done_struct
{
  PIFACE pi;
} IP_PL_XMIT_DONE;

OS_EVENT *IP_EV_QUEUE; /* Initialised by InitCore.c */

#endif /* ifdef _UCOS */



#ifndef DEBUG_TIMER
#define DEBUG_TIMER 0
#endif

extern dword  timer_freq;

#ifndef DEBUG_TIME_TASK
#define DEBUG_TIME_TASK 0
#endif

#if (DEBUG_TIME_TASK)
long time_task_loop = 0;
#endif



extern int      resource_initialized;
extern int      allow_udp_broadcasts;

BOOLEAN resource_init(void);
BOOLEAN is_resource_initted(void);

/* ********************************************************************   */
/* NOTE: the following macros are used by this file only;                 */
/*       THESE DO NOT NEED PORTING                                        */
/* ********************************************************************   */

#if (defined(ECOS) || defined(NOSTRIP))
/* ********************************************************************   */
/* os_rcvx_input_list() - remove the first DCU from input list            */
/*                                                                        */
/*   This function removes the first DCU in the end of the doubly         */
/*   input list for the interface pi.                                     */
/*                                                                        */
/*   Returns the DCU which was removed.                                   */
/*                                                                        */

DCU  os_rcvx_input_list(PIFACE pi)               /*__fn__*/
{
DCU msg;

    msg = 0;
    OS_ENTER_CRITICAL(); /* Disable interrupts */
    if (pi->ctrl.list_input)
    {
        msg = (DCU) pi->ctrl.list_input;
        pi->ctrl.list_input = os_list_remove_off(pi->ctrl.list_input, 
                                                 pi->ctrl.list_input, 
                                                 PACKET_OFFSET);
    }
    OS_EXIT_CRITICAL();
    return(msg);
}

/* Kernel independent macro that dequeues a message from the input list and
   places it on the ip exchange
   NOTE: !! - This macro is only used by link service routines of real time kernels
   that can signal directly from the interrupt service layer */

#define INPUT_TO_IP_EXCHANGE(PI, MSG) \
    if ( PI && ((MSG = os_rcvx_input_list(PI)) != (DCU)0) ) OS_SNDX_IP_EXCHG(PI, MSG);

#endif /* (SMXNET || PLUS || ECOS || NOSTRIP) */

/* Kernel independent macro that signals IP later (kernel independent)   */
#define SIGNAL_OUTPUT(PI) if (PI) OS_SET_IP_SIGNAL(PI);

/* Kernel independent macro that signals INTERRUPT task (kernel independent)   */
#define SIGNAL_INTERRUPT(PI) OS_SET_INTERRUPT_SIGNAL(PI);


/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */

#ifndef _UCOS
void tc_ip_(void);
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY || INCLUDE_TASK_ISRS)
void tc_interrupt_(void);
#endif      /* SLIP || CSLIP || INCLUDE_PPP || BUILD_BINARY || INCLUDE_TASK_ISRS */


void tc_timer_(void);
void tc_timer_main(void);
#endif  /* ifndef _UCOS */

void ks_yield(void);

/* ********************************************************************   */
/* EXTERNAL DATA                                                          */


#if (defined(MC68K) || defined(LINKLOC) || defined(POLMSE1) || defined(POLBCE1) || defined(LL386) || defined(DJGPP))
extern dword  timer_tick;
#endif

#if (defined(EBSMC860TMR))
extern UWORD *dec_tick;
#endif


/* ********************************************************************   */
/*
**  Kernel dependent routines - These routines provide link services 
**  and task entry points. A smapl number of lines of code (30 or so)
**  are required per kernel. These sections are seperated by #if
**  statements. To add another kernel a new kernel specific section
**  should be added.
** 
**  The following services are required:
**  1. A timer task - This high priority task will be started by 
**                    ks_resource_init(). It should immediately
**                    call the kernel independent function timer_main().
**  2. IP tasks     - One IP dispatch task is required per interface.
**                    There should be one IP task started per interface.
**                    The task should immediately call tc_ip_main() 
**                    with interface number as an argument. These
**                    tasks will be started by ks_resource_int(). 
**  3. Link services- If the kernel requires special link services 
**                    to implement ks_invoke_input() and 
**                    ks_invoke_output() those routines should be 
**                    placed here.
**/
#if (defined(ECOS))

#define DSRQUEUESIZE 128

#define DSROUTPUT       0
#define DSRINPUT        1
#define DSRINTERRUPT    2
#define DSRIDE          3
#define DSRFLOPPY       4

struct dsr_queue {
    struct dsr_queue *pnext;
    int dsrtype;
    void *arg0;
};

struct dsr_queue *pgoesin;
struct dsr_queue *pgoesout;
struct dsr_queue queue_core[DSRQUEUESIZE];


cyg_dsr_queue_init(void)
{
int i;
    for (i = 0; i < DSRQUEUESIZE-1; i++)
    {
        queue_core[i].pnext = &(queue_core[i+1]);
    }
    queue_core[DSRQUEUESIZE-1].pnext = &(queue_core[0]);
/*  queue_core[DSRQUEUESIZE/2].pnext = &(queue_core[0]);   */
    pgoesin = pgoesout = &(queue_core[0]);
}

void cyg_dsr_queue(int dsrtype, void *arg0)
{
    OS_ENTER_CRITICAL();  /* Disable interrupts */
    pgoesin->dsrtype = dsrtype;
    pgoesin->arg0 = arg0;
    /* Don't come up on the output pointer otherwise it will freeze   */
    if (pgoesin->pnext != pgoesout)
        pgoesin = pgoesin->pnext;
/*  else                      */
/*      printf("Wrapped \n"); */
    OS_EXIT_CRITICAL();
}
void cyg_dsr_dequeue(void)
{
int i = 0;
    while(pgoesout != pgoesin)
    {
        if (pgoesout->dsrtype == DSROUTPUT)
        {
            SIGNAL_OUTPUT((PIFACE) pgoesout->arg0)
        }
        else if (pgoesout->dsrtype == DSRINPUT)
        {
            DCU msg;
            INPUT_TO_IP_EXCHANGE((PIFACE) pgoesout->arg0, msg)
        }
        else if (pgoesout->dsrtype == DSRINTERRUPT)
        {
            SIGNAL_INTERRUPT((PIFACE) pgoesout->arg0)
        }
#if (defined(INCLUDE_ERTFS))
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
        if (pgoesout->dsrtype == DSRIDE)
        {
            OS_IDE_SIGNAL_SET((int) pgoesout->arg0); /* Arg 0 is the controller number */
        }
#endif
#if (defined(USE_FLOPPY))
        if (pgoesout->dsrtype == DSRFLOPPY)
        {
            OS_FLOPPY_SIGNAL_SET((int) pgoesout->arg0); /* Arg 0 is the controller number */
        }
#endif
#endif
        pgoesout = pgoesout->pnext;
    }
}

#endif

/* ********************************************************************           */
/* RESOURCE INITIALIZATION                                                        */
/* ********************************************************************           */
/* ks_resource_init  -  This routine must activate the kernel services            */
/* required by RTIP. When this routine is completed the following                 */
/* services must be available:                                                    */
/*      semaphores -                                                              */
/*                         -   RTIPSEM ifsem[]     - One per interface            */
/*                         -   RTIPSEM criticalsem - One                          */
/*                         -   RTIPSEM tablesem      - One                        */
/*                         -   RTIPSEM memfilesem  - One                          */
/*                         -   RTIPSEM tcpsem      - One                          */
/*                         -   RTIPSEM udpsem      - One                          */
/*      If ERTFS is included the following semaphores are created                 */
/*                         -   RTIPSEM fs_drivesem[]    - One per logical drive   */
/*                         -   RTIPSEM fs_iosem[]       - One per logical drive   */
/*                         -   RTIPSEM fs_critsem       - One                     */
/*      signals    -  Each interface requires a few signals as does each          */
/*                    UDP and TCP socket. There also is one signal for INTERRUPT  */
/*                         -    RTIPSIG ifsig[][]                                 */
/*                         -    RTIPSIG portsig[][]                               */
/*                                                                                */
/*      tasks       - There must be one timer task runnning and one               */
/*                    IP task per interface.                                      */
/*                                                                                */
/*      link service routines -  If your kernel requires link service routines    */
/*                    to send signals from interrupt service routines, they       */
/*                    should be initialized from os_kernel_init().                */
/*                                                                                */

BOOLEAN ks_resource_init(void)   /*__fn__*/
{
BOOLEAN ret_val;

    /* if already initialized, do nothing; this is not considered an   */
    /* error                                                           */
    if (is_resource_initted())
        return(TRUE);

    /* initialize global data   */
    ret_val = resource_init();
    resource_initialized = INIT_DONE;
    return(ret_val);
}

/* ********************************************************************   */
/* is_resource_initted() - perform synchronization of initializing RTIP   */
/* returns TRUE if initialization done by another task; returns           */
/* FALSE if caller needs to perform the initialization                    */
BOOLEAN is_resource_initted(void)
{
BOOLEAN ret_val;
int i;

    ret_val = TRUE;     /* initialization done by another task */
    OS_ENTER_CRITICAL(); /* Disable interrupts */

    /* check if initialization has not been started, then it should   */
    /* be done by the caller                                          */
    if (resource_initialized == INIT_NOT_DONE)
    {
        resource_initialized = INIT_IN_PROG;
        ret_val = FALSE;    /* caller should initialize */
    }

    OS_EXIT_CRITICAL();

    /* if another task is initializing, wait at most 5 seconds for it   */
    /* to complete                                                      */
    if (ret_val)
    {
        for (i=0; i < 5; i++)
        {
            if (resource_initialized == INIT_DONE)
                break;
            ks_sleep(ks_ticks_p_sec());
        }
        DEBUG_ASSERT(i<5, "is_resource_initted: rtip not init withing 5 seconds",
            NOVAR, 0, 0);
    }

    return(ret_val);
}

/* ********************************************************************   */
BOOLEAN resource_init(void)
{
int i;
int j;

#if (defined(NEWSEMMETHOD))
    /* Initialize the semaphore and signal tables   */
    if (!ks_kernel_semalloc_init())
        return(FALSE);
    if (!ks_kernel_sigalloc_init())
        return(FALSE);
#endif

#if (defined(INCLUDE_ERTFS))
    /* Build RTFS Semaphores if the file system is included;   */
    /* one per drive for accessing the fat and finodes         */
    /* one per drive to keep IO single threaded.               */
    /* NOTE: Since two logical drives can share the same       */
    /* interface at run time we calculate which semaphore to   */
    /* wait on when before we access the controller.           */
    
    for (i = 0; i < NDRIVES; i++)
    {
        KS_SEMAPHORE_BUILD(fs_drivesem[i])
        KS_SEMAPHORE_BUILD(fs_iosem[i])
    }
    /* Semaphores for exclusive access to the buffer pool and other   */
    /* critical regions..                                             */
    KS_SEMAPHORE_BUILD(fs_critsem)
#endif


#if (defined(PEGRTIP))
    for (i = 0; i < NUM_PEG_SEM; i++)
    {
        KS_SEMAPHORE_BUILD(ks_peg_sem[i])
    }
    for (i = 0; i < NUM_PEG_EVENTS; i++)
    {
        KS_SIGNAL_BUILD(ks_peg_sig[i])
    }

#endif



    /* Create a semaphore for critical sections   */
    KS_SEMAPHORE_BUILD(criticalsem)

#if (INCLUDE_MFS)
    /* Create a semaphore the memory file system  */
    KS_SEMAPHORE_BUILD(memfilesem)
#endif

    /* Create UDP, TCP, and TABLE semaphores for critical sections   */
    KS_SEMAPHORE_BUILD(tablesem)
    KS_SEMAPHORE_BUILD(udpsem)
    KS_SEMAPHORE_BUILD(tcpsem)

    if (!(criticalsem
#if (INCLUDE_MFS)
          && memfilesem 
#endif
          && tablesem 
          && udpsem 
          && tcpsem))
    {
        DEBUG_ERROR("resource_init() - KS_SEMAPHORE_BUILD failure", NOVAR, 0, 0);
    }
    
    for (i = 0; i < CFG_NIFACES; i++)
    {
        /* IFACE semaphore for critical sections   */
        KS_SEMAPHORE_BUILD(ifsem[i])

        /* Create IP RARP PING and OUTPUT signals   */
        for (j = 0; j < NUM_SIG_PER_IFACE; j++)
        {
            KS_SIGNAL_BUILD(ifsig[i][j])
            if (ifsig[i][j] == NULL)
            {
                DEBUG_ERROR("resource_init() - KS_SIGNAL_BUILD failure (ifsig)", NOVAR, 0, 0);
                break;
            }
        }

    }

    /* Create write read send & select signals for each port   */
    for (i = 0; i < CFG_NUDPPORTS+CFG_NTCPPORTS; i++)
    {
        for (j = 0; j < NUM_SIG_PER_PORT; j++)
        {
            KS_SIGNAL_BUILD(portsig[i][j])
            if (portsig[i][j] == NULL)
            {
                DEBUG_ERROR("resource_init() - KS_SIGNAL_BUILD failure (portsig)", NOVAR, 0, 0);
                break;
            }
        }
    }


#if (defined(INCLUDE_ERTFS))
    /* Build RTFS Interrupt signals if the file system is included   */
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    for (i = 0; i < N_ATA_UNITS; i++)
    {
         KS_SIGNAL_BUILD(idesig[i])
    }
#endif

#if (defined(USE_FLOPPY))
    for (i = 0; i < N_FLOPPY_UNITS; i++)
    {
         KS_SIGNAL_BUILD(floppysig[i])
    }
#endif
#endif

#ifdef _UCOS
    for (i = 0; i < NO_OF_TASKS; i++)
    {
      task_errno[i] = 0;
    }
#else
    /* start the IP tasks   */
    for (i = 0; i < CFG_NIFACES; i++)
    {
        if (!os_spawn_task(TASKCLASS_IP,tc_ip_, 0,0,0,0))
        {

            DEBUG_ERROR("ks_resource_init - spawn IP task failed - IP task no = ",
                EBS_INT1, i, 0);
            return(FALSE);
        }

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP) || BUILD_BINARY || INCLUDE_TASK_ISRS)
        /* spawn interrupt processing tasks   */
        if (!os_spawn_task(TASKCLASS_INTERRUPT,tc_interrupt_, 0,0,0,0))
        {
            DEBUG_ERROR("ks_resource_init - spawn INTERRUPT task failed - INTERRUPT task no = ",
                EBS_INT1, i, 0);
            return(FALSE);
        }
#endif      /* SLIP || CSLIP || INCLUDE_PPP || BUILD_BINARY || INCLUDE_TASK_ISRS */
    }

    /* start the timer task   */
    if (!os_spawn_task(TASKCLASS_TIMER,tc_timer_, 0,0,0,0))
    {
        DEBUG_ERROR("ks_resource_init - spawn timer task failed",
            NOVAR, 0, 0);
        return(FALSE);
    }


#if (defined(ECOS))
    /* Initialize the queue we use to post interrupt processing requests 
    to be handled by the dsr layer */
    cyg_dsr_queue_init();
#endif
#endif /* UCOS */

    return(TRUE);
}


/* ********************************************************************   */
/* TICK AND SLEEP ROUTINES                                                */
/* ********************************************************************   */

/* ********************************************************************   */
/* ks_get_ticks() - get period since system startup                       */
/*                                                                        */
/*   Returns number of ticks since system startup                         */
/*                                                                        */

dword ks_get_ticks(void)
{
#if (defined(ECOS))
  { 
    cyg_tick_count_t t; /* This is uint64 under cygnus. we truncate to 32 bits */
    t = cyg_counter_current_value(cyg_real_time_clock());
    return((dword) t);
  }
#elif (defined(_UCOS))
  {
    return (dword)OSTimeGet();
  }
#endif
}


#ifndef ks_ticks_p_sec
/* ********************************************************************   */
/* ks_ticks_p_sec(void) - ticks per second                                */
/*                                                                        */
/*   Returns number of ticks per second                                   */
/*                                                                        */
word ks_ticks_p_sec(void)
{
#if (defined(ECOS))
  {
    cyg_resolution_t res;
    dword t;
    /* cygnus defines resolution as nanoseconds per tic. To get to
    tickspsec we need:
    1 billion nan/sec * ticks/nan == 1 bi * divisor/divident
    make this static later */
    res = cyg_clock_get_resolution(cyg_real_time_clock());
    /* res.dividend / res.divisor == ns/tic   */
    t = (dword) ((cyg_uint64) 1000000000UL * res.divisor / res.dividend);
    return((word) (t));
  }
#endif
}
#endif /* ks_ticks_p_sec */

#ifndef ks_msec_p_tick
/* ********************************************************************   */
/* ks_msec_p_tick() - milliseconds per tick                               */
/*                                                                        */
/*   Returns number of milliseconds per tick                              */
/*                                                                        */
word ks_msec_p_tick(void)       /*__fn__*/
{
#if (defined(ECOS))
  return((word)((1000 + ks_ticks_p_sec() - 1)/ks_ticks_p_sec()));
#endif
}
#endif

/* ********************************************************************   */
/* ks_sleep() - sleep number of ticks                                     */
/*                                                                        */
/*   Seeps number of ticks specified.  If ticks is 0, task yields.        */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */
void ks_sleep(word no_ticks)
{
  if (no_ticks == 0)
  {
    ks_yield();
    return;
  }

#if (defined(ECOS))
  cyg_thread_delay((dword) no_ticks);
#elif (defined(_UCOS))
  OSTimeDly(no_ticks);
#endif
}

/* ********************************************************************   */
/* ks_yield() - yields                                                    */
/*                                                                        */
/*   Current task yield to any scheduled tasks.                           */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */
void ks_yield(void)
{
#if (defined(ECOS))
  cyg_thread_yield();
#elif (defined(_UCOS))
  OSTimeDly(OS_MINIMUM_WAIT);
#endif
}


/* ********************************************************************   */
/* INVOKE                                                                 */
/* ********************************************************************   */
#if (defined(INCLUDE_ERTFS))
    /* Build RTFS Interrupt signals if the file system is included   */
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
void ks_invoke_ide_interrupt(int controller_no)
{
#if (defined(ECOS))
  cyg_dsr_queue(DSRIDE, (void *) controller_no);
#else
  OS_IDE_SIGNAL_SET(controller_no); /* Set the signal directly from the ISR */
                                    /* because signals are legal from isr   */
#endif
}
#endif  /* USE_PCMCIA_ATA || USE_TRUE_IDE */


#if (defined(USE_FLOPPY))
void ks_invoke_floppy_interrupt(int controller_no)
{
#if (defined(ECOS))
  cyg_dsr_queue(DSRFLOPPY, (void *) controller_no);
#else
  OS_FLOPPY_SIGNAL_SET(controller_no); /* Set the signal directly from the ISR */
                                  /* because signals are legal from isr   */
#endif
}
#endif /* USE_FLOPPY */
#endif /* defined(INCLUDE_ERTFS) */


/* ********************************************************************   */

void ks_invoke_input(PIFACE pi, DCU msg)
{
  PETHER pe;
  PARPPKT pa;
  PIPPKT  pip;
  word pkt_type;
  BOOLEAN toss_it;
  int cause = 0;

  
  /* Default to toss_it equal true   */
  toss_it = TRUE;
  
  if (msg->length < ETH_HLEN_BYTES)
  {
    INCR_INFO(pi, interface_errors_in)  /* count it 'cos it ends here */
    /* toss_it = TRUE; */
    cause = 1;
  }
  else
  {
    /* First filter the packet   */
    pe = DCUTOETHERPKT(msg);
    pkt_type = net2hs(pe->eth_type); /* get type in host order */
    
    if (pkt_type == EIP)
    {
      if (msg->length >= ETH_HLEN_BYTES + IP_HLEN_BYTES)
      {
        pip = (PIPPKT)((PFBYTE)(msg->data) + ETH_HLEN_BYTES);

        if (msg->length >= ETH_HLEN_BYTES + net2hs(pip->ip_len))
        {
          /* Toss UDP broadcast that we aren't looking for */
          if ((!allow_udp_broadcasts) &&
              pip->ip_proto == PROTUDP && 
              tc_comparen(pe->eth_dest, broadaddr, ETH_ALEN))
          {
            INCR_INFO(pi, rcv_nucast)  /* count it 'cos it ends here */
            /* toss_it = TRUE; */
            cause = 2;
          }
          else
          {
            /* At last... a packet we can use! */
            toss_it = FALSE;
          }
        }
        else
        {
          /* toss_it = TRUE; */
          cause = 3;
        }
      }
      else
      {
        INCR_INFO(pi, interface_errors_in)  /* count it 'cos it ends here */
        /* toss_it = TRUE; */
        cause = 4;
      }
    }
    else if (pkt_type == EARP)
    {
      if (msg->length >= ETH_HLEN_BYTES + ARP_HLEN_BYTES) /* (minimum size) */
      {
        /* Toss arp requests if they are not for us   */
        pa = ((PARPPKT)  (((PFBYTE)(msg->data))+ETH_HLEN_BYTES) );
        if ((pa->ar_opcode == hs2net(ARPREQ)) && !tc_cmp4(pi->addr.my_ip_addr, pa->ar_tpa, 4) )
        {
          INCR_INFO(pi, rcv_arp_packets)  /* count it 'cos it ends here */
          toss_it = TRUE;
          cause = 5;
        }
        else
        {
          toss_it = FALSE;
        }
      }
      else
      {
        INCR_INFO(pi, interface_errors_in)  /* count it 'cos it ends here */
        /* toss_it = TRUE; */
        cause = 6;
      }
    }
    else if (pkt_type == ERARP)
    {
      if (msg->length >= ETH_HLEN_BYTES + ARP_HLEN_BYTES) /* (minimum size) */
      {
        /* assume these rarely happen so let it pass   */
        toss_it = FALSE;
      }
      else
      {
        INCR_INFO(pi, interface_errors_in)  /* count it 'cos it ends here */
        /* toss_it = TRUE; */
        cause = 7;
      }
    }
    else
    {
      INCR_INFO(pi, unk_packets)  /* count it 'cos it ends here */
      /* toss_it = TRUE; */
      cause = 8;
    }
  }
  
  if (toss_it == FALSE)
  {
    /* Send the message directly to the IP task   */
    IP_PL_INTERPRET pl;
    pl.pi = pi;
    pl.dcu = msg;
    if (OSQEasyPost(&pl, sizeof(IP_PL_INTERPRET), IP_EV_QUEUE, OSGetTaskID(), IP_TASK, IP_EV_INTERPRET) != OS_NO_ERR)
    {
      toss_it = TRUE;
      cause = 9;  /* Queue full */
    }
  }

  if (toss_it)
  {
    DEBUG_ERROR("ks_invoke_input discarding dcu, cause", DINT2, msg, cause);
    os_free_packet(msg);
  }

}

/* ********************************************************************   */
/* signal IP layer that send is done; can be called from ISR              */

/* NB. For uC/OS, this is called at task level, so merely needs to        */
/*     prevent the ipTask from getting a look-in while updating           */
/*     xmit_done (-it does the same).                                     */

void ks_invoke_output(PIFACE pi)
{
  IP_PL_XMIT_DONE pl_xmit_done;
  
  OS_ENTER_CRITICAL();

  /* signal IP layer that send is done   */
  pi->xmit_done++;

  OS_EXIT_CRITICAL();

  pl_xmit_done.pi = pi;

  OSQEasyPostDlyLoop(&pl_xmit_done, sizeof(IP_PL_XMIT_DONE), IP_EV_QUEUE, 
                     OSGetTaskID(), IP_TASK, IP_EV_XMIT_DONE, 1, 0);
}

/* ********************************************************************   */

#ifndef _UCOS
void ks_invoke_interrupt(PIFACE pi)     /*__fn__*/
{
#if (defined(ECOS))
  cyg_dsr_queue(DSRINTERRUPT, (void *) pi);
#else
  SIGNAL_INTERRUPT(pi)        /* Signal directly  because signals are  */
                              /* legal from isr   */
#endif
}
#endif /* ifndef(UCOS)*/




#if (defined(_UCOS))
/*===============================================================*/
/* NDS addition: Additional Semaphore functions for uC/OS        */
/*===============================================================*/

/*===============================================================
 * ks_signal_clear
 *
 * Called using the macro KS_SIGNAL_CLEAR, this NDS implementation 
 * for uC/OS pokes around in the OS_EVENT structure to do the job!
 *
 * WARNING: THIS REALLY BELONGS IN THE KERNEL!
 *
 * Inputs:   pEvent      pointer to semaphore
 * Returns:  none
 * Side effects:  none
 *=============================================================*/
void ks_signal_clear(OS_EVENT *pEvent)
{
  OS_ENTER_CRITICAL();
  pEvent->OSEventCnt = 0;
  OS_EXIT_CRITICAL();
}

/*===============================================================
 * ks_signal_get
 *
 * Called using the macro KS_SIGNAL_GET, this NDS implementation 
 * for uC/OS handles the different semantics of the Timeout 
 * parameter between RTIP and uC/OS.
 *
 * The difficulty here is that RTIP uses timeout values
 *    0       meaning   no wait
 *    0xFFFF  meaning   wait forever
 *    other   meaning   timeout value (ticks)
 * whereas uC/OS takes timeout values
 *    0       meaning   wait forever
 *    other   meaning   timeout value (ticks)
 * and has no 'no wait' value.
 * Consequently, we are forced to use a minimum timeout
 * value (1) where 'no wait' is requested.
 *
 * If this proves inadequate, we will have to provide a
 * parallel version of OSSemPend to do the job.
 *
 * Inputs:   pEvent      pointer to semaphore
 *           rtipTimeout 0 = no wait
 *                       0xFFFF = wait forever
 *                       other = timeout ticks
 * Returns:  TRUE        signal received
 *           FALSE       timeout
 * Side effects:  none
 *=============================================================*/
BOOLEAN ks_signal_get(OS_EVENT *pEvent, USHORT rtipTimeout)
{
  UBYTE err;
  USHORT uCosTimeout;

  if (rtipTimeout)
  {
    uCosTimeout = (rtipTimeout == RTIP_INF) ? OS_WAIT_FOREVER : rtipTimeout;
  }
  else
  {
    uCosTimeout = OS_MINIMUM_WAIT;  /* fudge by using minimum timeout */
  }

  OSSemPend(pEvent, uCosTimeout, &err);

  return (err == OS_NO_ERR);
}

/*===============================================================
 * ks_semaphore_get
 *
 * Called using the macro KS_SEMAPHORE_GET, this NDS  
 * implementation for uC/OS handles the error parameter used
 * by uC/OS.
 *
 * If this proves inadequate, we will have to provide a
 * parallel version of OSSemPend to do the job.
 *
 * Inputs:   pEvent      pointer to semaphore
 * Returns:  TRUE        signal received
 *           FALSE       timeout (cannot occur!)
 * Side effects:  none
 *=============================================================*/
BOOLEAN ks_semaphore_get(OS_EVENT *pEvent)
{
  UBYTE err;

  OSSemPend(pEvent, OS_WAIT_FOREVER, &err);

  return (err == OS_NO_ERR);
}


/*===============================================================
 * ks_restore_interrupts
 *
 * Normally in osint.c which we don't have, this NDS  
 * implementation for uC/OS is just an empty function.
 *
 * Inputs:   none
 * Returns:  none
 * Side effects:  none
 *=============================================================*/
void ks_restore_interrupts(void)
{
  /* do nothing */
}


/*===============================================================
 * ks_get_task_index
 *
 * This NDS implementation for uC/OS is used only for indexing
 * task_errno[] array, and simply returns the priority of the
 * active task.
 *
 * Inputs:        none
 * Returns:       task priority (0..63)
 * Side effects:  none
 *=============================================================*/
int ks_get_task_index(void)
{
  return OSGetTaskID();
}


/*===============================================================
 * STUFF MOVED IN FROM TASKS.C
 *=============================================================*/


/***************************************************************************   */
/* TIMER FUNCTIONS                                                             */
/***************************************************************************   */
extern PTIMER ebs_timers;
/* Process that handles clock ticks                                            */
/* called once per second                                                      */
void ebs_timeout(void)
{
PTIMER t;

    if (!ebs_timers)
        return;         /* No active timers, all done  */

    /* loop thru active list of timers                 */
    /* NOTE: all in list should have state = TIMER_RUN */
    for (t = ebs_timers; t != (PTIMER)0; t = t->next)
    {
        t->expiration--;
        if (t->expiration <= 0)
        {
#if (DEBUG_TIMER)
            DEBUG_ERROR("ebs_timeout: timer expired: stop timer", 
                DINT1, t, 0);
#endif
            ebs_stop_timer(t);
            t->state = TIMER_EXPIRE;
            if (t->func)
            {
                (*t->func)(t->arg);
            }
        }
    }
}

/***********************************************************************  */
/* Start a timer                                                          */
void ebs_start_timer(PTIMER t)
{
    DEBUG_LOG("ebs_start_timer entered: state, RUN = ", LEVEL_3, 
        EBS_INT2, t->state, TIMER_RUN);
    DEBUG_LOG("ebs_start_timer entered: duration, func = ", 
        LEVEL_3, DINT2, t->duration, t->func);
    if (!t)
        return;

    if (t->state == TIMER_RUN)
        ebs_stop_timer(t);
    if (t->duration == 0)
        return;     /* A duration value of 0 disables the timer */

    t->expiration = t->duration;
    t->state = TIMER_RUN;

    /* Put at beginning of timer list   */
    t->next = ebs_timers;
    ebs_timers = t;     
#if (DEBUG_TIMER)
    DEBUG_ERROR("ebs_start_timer: timer started, duration =", DINT2, t, t->duration);
#endif
    DEBUG_LOG("ebs_start_timer: timer started", LEVEL_3, NOVAR, 0, 0);
}

/***********************************************************************  */
/* Stop a timer                                                           */
void ebs_stop_timer(PTIMER timer)
{
PTIMER t;
PTIMER tprev = (PTIMER)0;

#if (DEBUG_TIMER)
    DEBUG_ERROR("ebs_stop_timer: timer stopped", DINT1, timer, 0);
#endif
    if (!timer || timer->state != TIMER_RUN)
    {
        DEBUG_ERROR("ebs_stop_timer: cannot stop timer, state, t = ", 
            DINT2, (timer) ? timer->state : 0, timer);
        return;
    }

    /* Verify that timer is really on list   */
    for (t = ebs_timers; t != (PTIMER)0; tprev = t,t = t->next)
    {
        if (t == timer)
            break;
    }

    if (!t)
    {
        DEBUG_ERROR("ebs_stop_timer: timer not on list = ", DINT1, t, 0);
        return;     /* Should probably panic here */
    }

    /* Delete from active timer list   */
    if (tprev)   /* if not first in list */
        tprev->next = t->next;
    else         /* if first on list */
        ebs_timers = t->next;   
    
    t->next = 0;
    t->state = TIMER_STOP;
}

/***********************************************************************  */
void ebs_set_timer(PTIMER t, int interval)
{
    if (!t)
        return;

    if(interval != 0)
        t->duration = interval;
    else
        t->duration = 0;
}



/* ********************************************************************   */
void handleTimerEvent(void)
{
    static dword  timer_sec = 0;
    static dword  timer_to = 0;
    BOOLEAN do_to_proc;

#if (DEBUG_TIME_TASK)
    time_task_loop++;
#endif

    timer_sec  += timer_freq;
    timer_to   += timer_freq;

#if (DEBUG_TIMER)
    DEBUG_LOG("TIMEOUT after sleep, curr time, timer_freq- ", LEVEL_3, DINT2, 
        ks_get_ticks(), timer_freq);
    DEBUG_LOG("TIMEOUT after sleep, timer_to, timer_sec- ", LEVEL_3, DINT2, 
        timer_to, timer_sec);
#endif

#if (INCLUDE_ED)
    ring_overflow_recovery2();
#endif
#if (INCLUDE_NE2000)
    ne2000_ring_overflow_recovery2();
#endif

#if (defined(PEGRTIP))
    if (hand_timer_to_peg)
        PegPulseTimer();
#endif              

    do_to_proc = FALSE;
    if (timer_to > CFG_TMO_PROC)
    {
        do_to_proc = TRUE;
        timer_to = 0;
    }

#if (INCLUDE_TCP)        
    /* perform timeout and delayed ack processing as many times   */
    /* as it asks                                                 */
    while (tc_tcp_timeout(do_to_proc, 
                          (BOOLEAN)(timer_sec >= 1000)))
        ;
#endif

    /* do 1 second processing   */
    if (timer_sec >= 1000)
    {
#if (INCLUDE_ARP)
        /* Call the arp timer callback   */
        tc_arp_timeout(1);        /* pass 1 sec to arp timeout */
#endif      /* INCLUDE_ARP */

#if (INCLUDE_ROUTING_TABLE && INCLUDE_RT_TTL)
        /* routing table maintanence   */
        rt_timer();      
#endif

#if (INCLUDE_DNS && INCLUDE_DNS_CACHE)
        /* DNS cache maintanence   */
        dns_timer();
#endif

#if (INCLUDE_FRAG)
        /* fragment table maintanence   */
        ipf_timer();
#endif

        ebs_timeout();

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        igmp_timer();
#endif

#if (INCLUDE_RIP && !defined(RIP_LISTEN_ONLY))
        _rip_timer();
#endif

#if (!USE_DB_L0)  
        /* callback to application to print any error messages   */
        /* which occurred during an interrupt service routine    */
        aos_wr_interrupt_string();
#endif
        /* check if any xmits have timed out   */
        xmit_done_timer();


#if (defined(INCLUDE_ERTFS) && defined(USE_FLOPPY))
        /* Allow the floppy driver to shut off the motor if it needs to   */
        fl_motor_off();
#endif

        timer_sec = 0;
    }
}


/* Handler for modem connection lost event - in uart.c */
extern void handleHdiEvModemConnectionLost(void);

/* Handlers for RS232 events - in uart.c */
extern void handleHdiEvTxComplete(void *payload);
extern void handleIpEvRs232RxData(void *payload);

#ifdef INCLUDE_HDICABLEMODEM
/* Handlers for HDI Cable Modem Events - in cablemdm.c */
extern void handleHdiEvCmConnectionEstablished(HDI_PL_CM_CONNECTION_ESTABLISHED *pl);
extern void handleHdiEvCmDataSent(HDI_PL_CM_DATA_SENT *pl);
extern void handleHdiEvCmPacketReceived(HDI_PL_CM_PACKET_RECEIVED *pl);
#endif /* INCLUDE_HDICABLEMODEM */



/****************************************************************************
 *
 *  Function Name : ipTask
 *  Description   : This is the task for receiving events from the HDI driver.
 *                  It is started by the Core and performs
 *                  the initialisation of the RTIP system.
 *
 *  Input Params  : none 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void ipTask(void *pdata)
{
  ULONG rtcTimerTicks;
  ULONG timerId = 0;
  UBYTE err;
  OSMsg *msg;
  ULONG event;
  void *payload;
  
  ARGSUSED_PVOID(pdata);
  
  /* initialise the IP stack */
  xn_rtip_init();

  ipIfaceInit();  /* initialise ipIface module */
  
  /* synchronise all tasks */
  OSSemPend(task_sync_sem, OS_WAIT_FOREVER, &err);
  /* post to next task */
  OSSemPost(task_sync_sem);

  /* If timer_freq is not set, set it */
  if (!timer_freq)
  {
    timer_freq = CFG_TIMER_FREQ; /* millisecs */
  }
  
  /* Calculate number of 20ms RTC Timer ticks we require between events (round up) */
  rtcTimerTicks = (timer_freq + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS;
                   
  /* Set RTC Timer to give timer event (sadly, only single-shot is available) */
  if(OK != TimerSetTimerEx(&timerId, rtcTimerTicks, IP_EV_QUEUE, IP_TASK, OSGetTaskID(), IP_EV_TIMER))
  {
    CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ipTask", "TimerSetTimerEx Failed"));
  }

  for (;;)
  {
    /* wait to extract an event from our queue */
    /* wait indefinitely if required */
    msg = OSQPend(IP_EV_QUEUE, OS_WAIT_FOREVER, &err);

    event = msg->msg_ev;
    payload = msg->msg_pl;

    switch (event)
    {
    /* IP internal events */
    case IP_EV_INTERPRET:
      tc_ip_interpret(((IP_PL_INTERPRET *)(payload))->pi, 
                      ((IP_PL_INTERPRET *)(payload))->dcu);
      break;
    case IP_EV_XMIT_DONE:
      tc_ip_interpret(((IP_PL_XMIT_DONE *)(payload))->pi, 
                      NULL);
      break;
    case IP_EV_TIMER:
      handleTimerEvent();
      /* Set RTC Timer to give next timer event (sadly, only single-shot is available) */
      if(OK != TimerSetTimerEx(&timerId, rtcTimerTicks, IP_EV_QUEUE, IP_TASK, OSGetTaskID(), IP_EV_TIMER))
      {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ipTask", "TimerSetTimerEx Failed"));
      }
      break;
          
    /* UART and Internal PSTN Modem Events */
    case HDI_EV_RS232_TX_COMPLETE:  /* forwarded here from Low Speed Task */
    case HDI_EV_MODEM_TX_COMPLETE:
      handleHdiEvTxComplete(payload);
      break;
    case IP_EV_RS232_RX_DATA:       /* forwarded here from uartRxDataTransferred */
    case CORE_EV_RX_DATA_AVAILABLE: /* forwarded here from COREModemRxDataTransferred */
      handleIpEvRs232RxData(payload);
      break;
    case HDI_EV_MODEM_CONNECTION_LOST:
      handleHdiEvModemConnectionLost();
      break;
          
#ifdef INCLUDE_HDICABLEMODEM
    /* Cable Modem Events */
    case HDI_EV_CM_CONNECTION_ESTABLISHED:
      handleHdiEvCmConnectionEstablished(payload);
      break;
    case HDI_EV_CM_DATA_SENT:
      handleHdiEvCmDataSent(payload);
      break;
    case HDI_EV_CM_PACKET_RECEIVED:
      handleHdiEvCmPacketReceived(payload);
      break;
#endif /* INCLUDE_HDICABLEMODEM */
    default:
      break;
    }

    /* free the buffer */
    OSFreeMsgBuffer(msg);
  }
}


/****************************************************************************
 *
 *  Function Name : configureSnmp
 *  Description   : Called by the snmpAgentTask at startup to configure the
 *                  SNMP Agent prior to starting the SNMP daemon.
 *                  Implemented as a separate function so that the data
 *                  structures used don't have to exist for the entire lifetime
 *                  of the Agent.
 *
 *  Input Params  : none
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : return status from xn_snmp_config()
 *    
 ******************************************************************************/
static int configureSnmp()
{
  struct snmp_config_info snmpInfo;

  /* Description of the node.  Should include name and version of hardware,
     OS and networking software */
  tc_strcpy(snmpInfo.snmp_version, "NDS ST20_DCU STB, RTIP 2.5");

  /* contact person for this node with information on how to contact
     this person */
  tc_strcpy(snmpInfo.snmp_contact, "I.Walker, NDS Ltd");

  /* physical location of this node   */
  tc_strcpy(snmpInfo.snmp_location, "Unknown");

  /* name of this node - fully qualified domain name   */
  tc_strcpy(snmpInfo.snmp_sysname, "Unknown");

  /* number of community names in community_get   */
  snmpInfo.num_community_get = 2; /* must be <= CFG_SNMP_MAX_COMM_GET */

  /* expected community name in input SNMP GET or GETN messages   */
  tc_strcpy(snmpInfo.community_get[0], "public");
  tc_strcpy(snmpInfo.community_get[1], "private");

  /* number of comminity names in community_set   */
  snmpInfo.num_community_set = 1; /* must be <= CFG_SNMP_MAX_COMM_SET */

  /* expected community name in input SNMP SET   */
  tc_strcpy(snmpInfo.community_set[0], "private");

  /* community name set in output SNMP trap messages   */
  tc_strcpy(snmpInfo.community_out_trap, "public");

  /* system services - 1 bit is set as follows for each service provided:
       0x40 - applications (e.g., FTP etc)
       0x08 - end-to-end (e.g., IP hosts)
       0x04 - internet (e.g., IP gateways) - NI
       0x02 - datalink/subnetwork (e.g., bridges) - NI
       0x01 - physical (e.g., repeaters) - NI */
  snmpInfo.snmp_services = 0x48;

  /* vendors authoritative id; usually allocated within the enterprise    */
  /* subtree, i.e. within {1.3.6.1.4.1} = {0x2b, 0x6, 0x1, 0x4, 0x1}      */
  {
    struct oid ndsNode = {{ENTERPRISE_OID}, ENTERPRISE_OID_SIZ};

    OIDCPY(snmpInfo.snmp_sys_objid, ndsNode);
  }

  /* number of managers in trap_manager   */
  snmpInfo.num_trap_managers = 1; /* must be <= CFG_MAX_TRAP_MGRS */

  /* authorized snmp managers to send trap information to   */
  {
    byte managersIp[IP_ALEN] = {172,20,224,70};
    
    tc_mv4(snmpInfo.trap_manager[0], managersIp, IP_ALEN);
  }
 
  return xn_snmp_config((PSNMPCONFIG)&snmpInfo);
}


/****************************************************************************
 *
 *  Function Name : snmpAgentTask
 *  Description   : This is a wrapper for the SNMP daemon
 *
 *  Input Params  : none
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void snmpAgentTask(void *pdata)
{
  UBYTE err;
  IP_IF_INFO ipIfInfo;
  IFACE_INFO pi_info;
  
  ARGSUSED_PVOID(pdata);
  
  /* synchronise all tasks */
  OSSemPend(task_sync_sem, OS_WAIT_FOREVER, &err);
  /* post to next task */
  OSSemPost(task_sync_sem);

  for (;;)
  {
    /* Sleep here until an interface is available */
    while (ipIfaceInfo(&ipIfInfo) != OK || 
           ipIfInfo.operStatus != IP_IF_UP ||
           xn_interface_info(ipIfInfo.ifNum, (PIFACE_INFO)&pi_info))
    {
      ks_sleep(ks_ticks_p_sec());
    }
    
    if (configureSnmp())
    {
      DEBUG_ERROR("xn_snmp_config failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
    }
    else if (xn_snmp_daemon(0, 0) != 0) /* let it allocate its own buffer */
    {
      DEBUG_ERROR("xn_snmp_daemon failed ", STR1, xn_geterror_string(xn_getlasterror()), 0);
    }
    else
    {
      DEBUG_ERROR("xn_snmp_daemon finished", NOVAR, 0, 0);
    }
  }
}

#endif /* _UCOS */




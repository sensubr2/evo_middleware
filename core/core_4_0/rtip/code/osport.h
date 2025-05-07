/*                                                                        */
/* osport.h                                                               */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright Peter Van Oudenaren , 1993,1994,1995                       */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*                                                                        */
/*    Module description:                                                 */
/*        This file contains macros which must be tailored to the         */
/*        target kernel and cpu.                                          */
/*                                                                        */
/*   Date                    Supported Kernel     #define to enable       */
/* March 1995                SMX Real mode large  SMXNET                  */
/* March 1995                Nucleus PLUS         PLUS                    */
/* March 1995                Polled version       POLLOS                  */
/*                                                                        */
/*                                                                        */

#ifndef __OS_PORT__
#define __OS_PORT__ 1


/* ********************************************************************   */
/* INFINITE DECLARATION FOR SIGNALS AND SEMAPHORES                        */
/* ********************************************************************   */
/*
** INF   - Value passed to SIGNAL_GET to indicate an infinite time
** 
*/
#define RTIP_INF     0xffff          /* infinite wait count */


/* NDS implementation  */
#if (defined(_UCOS))
	#define ks_ticks_p_sec()     (100)
	#define ks_msec_p_tick()     (10)
	#define OS_MINIMUM_WAIT      1
	#define OS_WAIT_FOREVER      0
#endif


/* ********************************************************************   */
/* SIGNALS                                                                */
/* ********************************************************************   */
/*
** Definitions:
** KS_RTIPSIG - An object used to signal the occurrence of events. 
**              The signal must have an initial value of 0 (no event). 
**              The set event operator should must increment the 
**              event count when called. The request event operator
**              SIGNAL_GET() must decrement the signal count before it returns.
**              If a signal is already pending SIGNAL_GET() must decrement
**              the count immediately and return, otherwise it must block
**              until time expires or the event signal is signaled.
**              Most kernels will support KS_RTIPSIG with a counting semaphore
**              initialized to zero. Simpler kernels will use an event
**              queue. 
**
** Implementation:
** KS_RTIPSIG              - Use define to declare the type for a signal
**                         - This type is used to declare signal
**                         - in os_port.c. The handles are initialized in
**                         - the os specific function os_resource_init()
**                         - in os_port.c. Note: these "handles" are only
**                         - accessed through macros in this file giving
**                         - maximum flexibility.  
**                         - KS_RTIPSIG ifsig[][];
**                         - KS_RTIPSIG portsig[][];
**                         -   These handles are passed as arguments to the
**                         -   macros:
**                         -    KS_SIGNAL_BIND(X)
**                         -    KS_SIGNAL_SET(SIGNAL)
**                         -    KS_SIGNAL_GET(SIGNAL,T)
**
** KS_SIGNAL_GET(SIGNAL,T) - This macro blocks on a signal until it is set
**                         - by KS_SIGNAL_SET(), cleared by KS_SIGNAL_CLEAR()
**                         - or Time T in system ticks expires. If T is the
**                         - special value (RTIP_INF) the timeout value is
**                         - infinite. KS_SIGNAL_GET() must evaluate to true (1)
**                         - if the signal was set or false (0) if time 
**                         - expired or KS_SIGNAL_CLEAR was called.
** KS_SIGNAL_CLEAR(SIGNAL) - Clear the signal. If anyone is already blocked
**                         - on the signal wake them up.
** KS_SIGNAL_BIND(X)       - This MACRO is guaranteed to be invoked before
**                         - KS_SIGNAL_GET() is called. For kernels where signals
**                         - must be sent to a task the porting layer 
**                         - must bind the signal to the current task. Most
**                         - full service kernels don't require this 
**                         - capability but many smaller home grown kernel
**                         - do.
** KS_SIGNAL_SET(SIGNAL)   - Send to a signal causing KS_SIGNAL_GET to wake up
*/

#if (defined(ECOS))
	#define NEWSEMMETHOD 1
#endif

#if (defined(NEWSEMMETHOD))
	#define KS_RTIPSIG              int
	#define KS_SIGNAL_BUILD(X)      (X) = ks_kernel_sigalloc(); if ((X)==-1) return(FALSE);
	#define KS_SIGNAL_CLEAR(SIGNAL) ks_kernel_sigclear(SIGNAL)
	#define KS_SIGNAL_BIND(X)
	#define KS_SIGNAL_SET(SIGNAL)   ks_kernel_sigset(SIGNAL,FALSE)
	#define KS_SIGNAL_GET(SIGNAL,T) ks_kernel_sigtest(SIGNAL, (word) T)
#endif

/* NDS implementation  */
#if (defined(_UCOS))
	#define KS_RTIPSIG              OS_EVENT *
	#define KS_SIGNAL_BUILD(X)      (X) = OSSemCreate(0);
	#define KS_SIGNAL_CLEAR(SIGNAL) ks_signal_clear(SIGNAL)
	#define KS_SIGNAL_BIND(X)
	#define KS_SIGNAL_SET(SIGNAL)   OSSemPost(SIGNAL)
	#define KS_SIGNAL_GET(SIGNAL,T) ks_signal_get(SIGNAL, T)
#endif

/* ********************************************************************   */
/* SEMAPHORES                                                             */
/* ********************************************************************   */
/*
** Definitions:
** KS_RTIPSEM- An object used to claim exclusive access to a resource.
**             The semaphore must have an initial value of "AVAILABLE"
**             so the first claim succeeds. Subsequent claims succeed
**             after it has been released. If a semaphore is not available
**             claims will suspend until the semaphore is released. The
**             order in which the semaphore is given to claimants is 
**             first in first out.
**             Most kernels support KS_RTIPSEM with a binary semaphore 
**             initialized to one, a resource semaphore or a mutex
**             semaphore.
** Implementation:
** KS_RTIPSEM              - Use define to declare the type for a semaphore
**                         - This type is used to declare semaphore handles
**                         - in os_port.c. The handles are initialized in
**                         - the os specific function os_resource_init()
**                         - in os_port.c. Note: these "handles" are only
**                         - accessed through macros in this file giving
**                         - maximum flexibility.  
**                         - see the example implementations in os_port.h
**                         -   KS_RTIPSEM ifsem[];
**                         -   KS_RTIPSEM criticalsem;
**                         -   KS_RTIPSEM tablesem;
**                         -   KS_RTIPSEM memfilesem;
**                         -   KS_RTIPSEM tcpsem;
**                         -   KS_RTIPSEM udpsem;
**                         -   These handles are passed as arguments to the
**                         -   macros:
**                         -  KS_SEMAPHORE_GET(SEM)
**                         -  KS_SEMAPHORE_GIVE(SEM)
**
** Semaphore macros:
** KS_SEMAPHORE_GET(SEM)   - Claim a semaphore. This macro claims
**                         - exclusive access to a semaphore, blocking 
**                         - until the semaphore is available. It is never 
**                         - called from interrupts service, and semaphore
**                         - claims are never nested.. It is invoked
**                         - with one of the above semaphore handles 
**                           described above (tablesem,tcpesm etc). The 
**
** KS_SEMAPHORE_GIVE(SEM)  - Release a semaphore. This macro releases 
**                         - a semaphore that was claimed by KS_SEMAPHORE_GET()
*/
#if (defined(NEWSEMMETHOD))

	#define KS_RTIPSEM              int
	#define KS_SEMAPHORE_BUILD(X)   (X) = ks_kernel_semalloc(); if (!(X)==-1) return(FALSE);
	#define KS_SEMAPHORE_GET(SEM)   ks_kernel_semtest(SEM)
	#define KS_SEMAPHORE_GIVE(SEM)  ks_kernel_semgive(SEM)
#endif
/* NDS implementation  */
#if (defined(_UCOS))
	#define KS_RTIPSEM					OS_EVENT *
	#define KS_SEMAPHORE_BUILD(X)		(X) = OSSemCreate(1);
	#define KS_SEMAPHORE_GET(SEM)	    ks_semaphore_get(SEM)
	#define KS_SEMAPHORE_GIVE(SEM)		OSSemPost(SEM)
#endif

/* ********************************************************************   */
/* TASK CREATION                                                          */
/*                                                                        */
/* STACK SIZES and PRIORITIES                                             */
/*                                                                        */
/* Note: These constants are only needed by the porting layer             */
/* osport.c and in the data declaration section rtipdata.c                */
/* we should have an osport data file so we can keep osport.h             */
/* out of the rest of the code.                                           */
/* ********************************************************************   */
/*                                                                        */
/*                                                                        */
/* Define the following items for the RTOS                                */
/*                                                                        */

/* KS_TASK_HANDLE   -   Kernel specific type of a task handle                */
/* KS_DECLARE_STACK -   If 1 then we must provide stack space if zero        */
/*                      the kernel allocates internally                      */
/* KS_PSTACK        -   If we provide stack then this is a pointer to the    */
/*                      the stack (eq: char far *.. or unsigned int *)       */
/* KS_STACK_TYPE    -   If we provide stack then this is the type which      */
/*                      we create an array of to make stacks                 */
/*                       (eq: char far .. or unsigned int)                   */
/* SIZESTACK_NORMAL -   The size stack required for most tasks. 2048 on most */
/*                      16 bit cpus. 4096 on most 32 bitters                 */
/* SIZESTACK_BIG    -   The size stack used for stack intensive application  */
/*                      layers like web server and nfs server. 4096 on most  */
/*                      16 bit cpus. 8192 on most 32 bitters                 */
/*      Note: We use a simple 3 priority scheme. Some kernels do not support */
/*      running multiple tasks at the same priority. For those kerenels      */
/*      a little bit of hand tuning will need to be done in                  */
/*      ks_kernel_spawn_task. (osport.c)                                     */
/* PRIOTASK_NORMAL  -   Priority of normal tasks                             */
/* PRIOTASK_HI      -   Priority value for the IP dispatch task              */
/* PRIOTASK_HIGHEST -   Priority value for the interrupt dispatch task       */



#if (defined(ECOS))
	#define KS_TASK_HANDLE      cyg_handle_t
	#define KS_PSTACK           void *
	#define KS_STACK_TYPE       dword 
	#define KS_DECLARE_STACK    1
	#define SIZESTACK_NORMAL    1536 /* dwords for smaller stacks */
	#define SIZESTACK_BIG       2048 /* dwords for larger stacks  */
	#define PRIOTASK_NORMAL     20   /* Priority value for normal tasks */
	#define PRIOTASK_HI         19   /* Priority value for higher pri tasks */
	#define PRIOTASK_HIGHEST    18   /* Priority value for highest pri tasks */

#elif (defined(_UCOS ))				/* Ucos kernel */
	/* Since all tasks are started up by the Core, we have minimal/dummy info here */
  #define NO_OF_TASKS		     (64)	/* no of tasks in OS (same as OS_MAX_TASKS) */
	#define KS_DECLARE_STACK    0	  /* Tasks are started by Core, not here */

#else
	#error - You must specify type and constants for your kernel in osport.h
#endif


/* in rtipdata.c */
extern int task_errno[NO_OF_TASKS]; /* current errno value for each uC/OS task */


/* ENTER/EXIT API and TASKS                                             */
/* ******************************************************************** */
#if (defined(ECOS) || defined(_UCOS))
	#define KS_API_ENTER()

#endif


#if (defined(INCLUDE_ERTFS))
	/* ********************************************************************   */
	/* ERTFS: INTERRUPT SIGNALS                                               */
	/* ********************************************************************   */
	/* Build RTFS Interrupt signals if the file system is included            */
	#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
		void ks_invoke_ide_interrupt(int controller_no);
	#endif
	#if (defined(USE_FLOPPY))
		void ks_invoke_floppy_interrupt(int controller_no);
	#endif
#endif      /* INCLUDE_ERTFS */

#if (defined(NEWSEMMETHOD))
	BOOLEAN ks_kernel_semalloc_init(void);
	int ks_kernel_semalloc(void);
	void ks_kernel_semfree(int semnum);
	BOOLEAN ks_kernel_semtest(int semnum);
	void ks_kernel_semgive(int semnum);
	BOOLEAN ks_kernel_sigalloc_init(void);
	int ks_kernel_sigalloc(void);
	void ks_kernel_sigfree(int signum);
	BOOLEAN ks_kernel_sigtest(int signum, word timeout);
	BOOLEAN ks_kernel_sigclear(int signum);
	void ks_kernel_sigset(int signum, BOOLEAN from_isr);
#endif

/* ********************************************************************   */
/* MISC FUNCTION DECLARATIONS                                             */
/* ********************************************************************   */

#if (defined(_UCOS))
	/* Added functions in osport.c */
	void ks_signal_clear(OS_EVENT *pEvent);
	BOOLEAN ks_signal_get(OS_EVENT *pEvent, USHORT rtipTimeout);
	BOOLEAN ks_semaphore_get(OS_EVENT *pEvent);
#endif

#endif      /* end of __OS_PORT__ */














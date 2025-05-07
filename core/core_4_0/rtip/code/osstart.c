/*
* OSSTART.C
*
*
* Copyright (c) 1993, 1994, 1995 Etc Bin Systems
*               All Rights Reserved.
*
* Author: Peter Van Oudenaren
*
***********************************************************************/

/* 
This file contains operating specific code required to run the RTIP sample
applications and regression test. The specific services required include
an entry point for the application when the os starts, a routine to 
start up the application tasks, a routine to start a background console
task an exit routine if required and a console character get routine.
There is also code to support the RTIP demo program, this code is optional
and more elaborate, it shouldn't be ported under normal circumstances.
As of this writing there are three environments supported, Nucleus PLUS
SMX and out own POLLOS version. The code was purposely kept small to allow
easy porting to new environments. Please study the existing ports and 
add your own.

The following macros and routines need to be implemented:

    The main program calls application_init() which is common
    to all of our applications. This routine performs application
    specific initialization.  It then starts the application.  In order
    to start the application, it spawns the task main_task which calls
    app_entry.  The function app_entry resides in each application.
    When porting to a new kernel, the name of the kernels main program 
    needs to be declared at the start of this routine.  The main program 
    also contains any kernels specific processing which needs to be done.

    aos_exit    - This routine is called when an application exits. Most
    workstation hosted environments have a routine to exit back to the
    host operating system. If you have such a routine call it.  If not,
    exit will loop forever.

    The following routines are implemented in terminal.c 
    tm_putc                 - Print a character to the console
    tm_getch                - This macro waits for a key to be pressed on the
                              console. It is only needed if one of the 
                              interactive programs is being built, otherwise it 
                              may be stubbed.

    In deeply embedded system these routines can be stubbed out by changing
    SUPPORTS_CONSOLE_IN and SUPPORTS_CONSOLE_OUT (see terminal.h).
    They also can be implemented through shared memory with a debugger,
    rs232 or ICE.
    
    The output functions are useful for viewing the progress of the 
    regression test and the FTP TELNET and TFT servers. The Input 
    routines make it possible to run the TFP and FTP client demo modules
    on the target system.


    The flow of the initial code is as follows:

                     [main program]
                       /       \\
          application_init()  main_task()
                                   |
                               app_entry()         
                                   
                                   

            NOTE: | is a direct call and || is spawning a task

            NOTE: application_init() and app_entry() are supplied by the
                  the application
*/

#include "rtip.h"
#include "demo.h"
#include "xnconf.h"
/* #include "pcvid.h" */

/* ********************************************************************   */
/* KERNEL SPECIFIC INCLUDES AND FUNCTION DECLARARTIONS                    */
/* ********************************************************************   */
#ifdef _UCOS
#include <debug.h>
#endif
/* ********************************************************************   */
/* KERNEL SPECIFIC MISC STUFF                                             */
/* ********************************************************************   */
/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */
/* ********************************************************************   */
void application_init(void);

/* ********************************************************************   */
/* EXTERNAL DATA DECLARATIONS                                             */
/* ********************************************************************   */
extern word say_port;
extern BOOLEAN print_debug_log;

/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */
/* ********************************************************************   */
void main_task(void);

/* ********************************************************************   */
/* main program (i.e. entry point for all the applications)               */
/* ********************************************************************   */
#ifndef _UCOS

#if defined(ECOS)
cyg_user_start(void)
#endif
{
    /* Call kernel specific initialization routines   */
	ks_kernel_init();

    /* **************************************   */
    /* call the application to initialize       */
    application_init();

#if (!defined(TCDEMO))
    /* start the application tasks, i.e. main_task which calls app_entry    */
    /* (TCREG, NFSDEMO, and CLISRV)                                         */
    /* spawn the main program   */
    if (!os_spawn_task(TASKCLASS_MAIN_APPTASK,main_task, 0,0,0,0))
    {
        DEBUG_ERROR("os_spawn_task failed", NOVAR, 0, 0);
    }
#endif
    
    /* Start the kernel scheduler if need be. Some kernels will
       block forever here */
    ks_kernel_run();
}

#endif /* not _UCOS */

/* task spawned by main program; it does any os specific stuff then   */
/* calls app_entry (the application)                                  */
#if (!defined(TCDEMO))
void  app_entry(void);

void main_task(void)
{ 
#if defined(INCLUDE_TERMMAN)
struct terminal_context termctx;

    tc_memset(&termctx,0,sizeof(termctx));

    /* Open the console.   */
    tmx_init_term(&termctx, &pcvid_terminal, 0);
    set_cur_terminal_context(&termctx);
#endif

#ifdef _UCOS
	application_init();
#endif

    app_entry();        /* start the application */
}
#endif

/* ********************************************************************   */
/* EXIT                                                                   */
/* ********************************************************************   */
void aos_exit(void)
{
#if (defined(INCLUDE_RTIP))
    xn_rtip_exit();
#endif

#if (defined(CMXNET))   
    cmx_end();

#elif defined(KS_SUPPORTS_DOS_CALLS)
    exit(0);

#else               /* no exit is provided; loop forever */
    OS_EXIT_CRITICAL()   /* Allow interrupt-driven remote debuggers in */
#ifdef _UCOS
	debugbreak();
#endif
    for (;;)
        ;
#endif
}



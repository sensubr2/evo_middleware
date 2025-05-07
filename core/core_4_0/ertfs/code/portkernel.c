//
// portkernel.c
//
//   EBS - ERTFS
//
//   Copyright EBS Inc , 1993,1994,1995
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//    Module description:
//        This file contains subroutines that are kernel specific.
//        See also portkernel.h
//

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>

/*added for systime calc*/
/*General includes */
#include "type.h"

/*API includes */
#include "apitype.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "rtc.h"



// ********************************************************************
// ENABLE/DISABLE INTERRUPTS
// ********************************************************************
/* enable interrupts inside an interrupt service routine */
void ks_enable(void)        /*__fn__*/
{
#if (defined(__BORLANDC__) || defined(_MSC_VER) )
__asm sti
#elif (CMXD860)
#define ENABLE8XX()   __asm (" mtspr   80, 0 ");  /* EIE reg (505 & 800 core specific) writing anything to this reg sets EE & RI            */
    ENABLE8XX() // defined in eth860.h
#elif (MC68K)
#if (SDS)
   asm( "   AndI   #~0700h,SR" );
#elif (MRI)
   asm( "   AndI   #$f8ff,SR" );
#else
#error: Implement ks_enable for your compiler in portkernel.c
#endif
#elif (__PSOS__)
#error Must implement ks_enable for PSOS in PORTKERNEL.C
#elif (NOSTRIP)
#error Must implement ks_enable in PORTKERNEL.C
#endif
}

void ks_disable(void)
{
#if (defined(__BORLANDC__) || defined(_MSC_VER) )
    __asm cli
#elif (CMXD860)
#define DISABLE8XX()  __asm (" mtspr   81, 0 ");  /* EID reg (505 & 800 core specific) writing anything to this reg clears EE & sets RI            */
    DISABLE8XX()    // defined in eth860.h
#elif (MC68K)
#if (SDS)
   asm("   OrI    #0700h,SR");
#elif (MRI)
   asm("   OrI    #0700h,SR");
#else
#error Must implement ks_disable
#endif
#elif (__PSOS__)
#error Must implement ks_disable for PSOS in PORTKERNEL.C
#elif (NOSTRIP)
#error Implement ks_disable for your CPU in PORTKERNEL.C
#endif
}

/* Declare semaphores */
#if (defined(PLUS))
NU_SEMAPHORE fs_drivesem[NDRIVES];
NU_SEMAPHORE fs_iosem[NDRIVES];
NU_SEMAPHORE fs_critsem;
#elif (defined(RTPX))
MUTEX fs_drivesem[NDRIVES];
MUTEX fs_iosem[NDRIVES];
MUTEX fs_critsem;
#elif (defined(CMX))
byte fs_drivesem[NDRIVES];
byte fs_iosem[NDRIVES];
byte fs_critsem;
#elif (defined(UCOS))
OS_EVENT *fs_drivesem[NDRIVES];
OS_EVENT *fs_iosem[NDRIVES];
OS_EVENT *fs_critsem;

#elif (defined(POLLOS))
/* POLLOS DOESN'T NEED SEMAPHORES */

#elif (defined(__PSOS__))
ULONG fs_drivesem[NDRIVES];
ULONG fs_iosem[NDRIVES];
ULONG fs_critsem;

#elif (NOSTRIP)
#error Please declare semaphores for your kernel
#endif

/* Declare signals */
#if (defined(PLUS))
NU_SEMAPHORE floppy_signal;
NU_SEMAPHORE ide_signal[2];
#elif (defined(RTPX))
SEMAPHORE floppy_signal;
SEMAPHORE ide_signal[2];
#elif (defined(CMX))
byte floppy_signal;
byte ide_signal[2];
#elif (defined(UCOS))
OS_EVENT *floppy_signal;
OS_EVENT *ide_signal[2];
#elif (defined(POLLOS))
/* POLLOS USES Simple counters for signals */
int floppy_signal;
int ide_signal[2];
#elif (defined(RTPX))
ULONG floppy_signal;
ULONG ide_signal[2];
#elif (NOSTRIP)
#error Please declare counting semaphores for your kernel
#endif

#if (USE_FLOPPY)

#if (defined(PLUS))
/* Define a timer task that polls and shuts off the floppy motor */
void fl_motor_off(void);
#define TIMER_STACK_SIZE 1024
char timer_stack[TIMER_STACK_SIZE];
NU_TASK timer_task;
void KS_FAR tc_timer(dword arg)
{
    while (1)
    {
        ks_sleep(ks_ticks_p_sec());
    // Allow the floppy driver to shut off the motor if it needs to
        fl_motor_off();
    }
}
#elif (defined(RTPX)||NOSTRIP)
/* Define a timer task that polls and shuts off the floppy motor */
void fl_motor_off(void);
2define TIMER_STACK_SIZE 1024
char timer_stack[TIMER_STACK_SIZE];
TASK timer_task;
void KS_FAR tc_timer(dword arg)
{
    while (1)
    {
        ks_sleep(ks_ticks_p_sec());
    // Allow the floppy driver to shut off the motor if it needs to
        fl_motor_off();
    }
}
#elif (defined(CMX))
/* Define a timer task that polls and shuts off the floppy motor */
void fl_motor_off(void);
#define TIMER_STACK_SIZE 1024
byte timer_stack[TIMER_STACK_SIZE];
byte timer_task;
void tc_timer(void)
{
    while (1)
    {
        ks_sleep(ks_ticks_p_sec());
    // Allow the floppy driver to shut off the motor if it needs to
        fl_motor_off();
    }
}
#elif (defined(UCOS))
/* Define a timer task that polls and shuts off the floppy motor */
void fl_motor_off(void);
#define TIMER_STACK_SIZE 1024
#define UCOS_TIMER_PRIO 10
char timer_stack[TIMER_STACK_SIZE];

void tc_timer(void *p)
{
    while (1)
    {
        ks_sleep(ks_ticks_p_sec());
    // Allow the floppy driver to shut off the motor if it needs to
        fl_motor_off();
    }
}

#elif (defined(__PSOS__))
/* Define a timer task that polls and shuts off the floppy motor */
void fl_motor_off(void);
#define TIMER_STACK_SIZE 1024
#define UCOS_TIMER_PRIO 10
char timer_stack[TIMER_STACK_SIZE];

void tc_timer(void)
{
    while (1)
    {
        ks_sleep(ks_ticks_p_sec());
    // Allow the floppy driver to shut off the motor if it needs to
        fl_motor_off();
    }
}


#elif (defined(POLLOS))
#else
#error - define a background task that calls fl_motor_off every second
#endif

#endif

/* Resource initialization routine. This is a non-reentrant routine that is
   called by _pc_memory_init() which is in turn called by the check mem
   macros at the entry to the API calls.
   This routine creates the signals and semaphores required by the
   file system and starts a timer task running to control the floppy
   motor
*/
#if (defined(CMX))
static byte cmx_sig_to_alloc  = C_MAX_SEMAPHORES;
static byte cmx_rsrc_to_alloc = C_MAX_RESOURCES;
#endif

void init_user_table(void);

BOOLEAN ks_resource_init(void)   /*__fn__*/
{
int i;


    // Build RTFS Semaphores if the file system is included;
    // one per drive for accessing the fat and finodes
    // one per drive to keep IO single threaded.
    // NOTE: Since two logical drives can share the same
    // interface at run time we calculate which semaphore to
    // wait on when before we access the controller.

#if (defined(PLUS))
    for (i = 0; i < NDRIVES; i++)
    {
        if (NU_Create_Semaphore(&fs_drivesem[i], "DRVSEM", 1, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
        if (NU_Create_Semaphore(&fs_iosem[i], "IOSEM", 1, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
    }
    // Semaphores for exclusive access to the buffer pool and other
    // critical regions..
    if (NU_Create_Semaphore(&fs_critsem, "CRTSEM", 1, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
#elif (defined(RTPX))
    for (i = 0; i < NDRIVES; i++)
    {
        fs_drivesem[i]=px_mutex_alloc();
        if (!fs_drivesem[i])
            return(FALSE);
        fs_iosem[i]=px_mutex_alloc();
        if (!fs_iosem[i])
            return(FALSE);

    }
    // Semaphores for exclusive access to the buffer pool and other
    // critical regions..
    fs_critsem=px_mutex_alloc();
    if (!fs_critsem)
        return(FALSE);

#elif (defined(CMX))
    for (i = 0; i < NDRIVES; i++)
    {
        fs_drivesem[i]=  --cmx_rsrc_to_alloc;
        if (!fs_drivesem[i])
            return(FALSE);
        fs_iosem[i]= --cmx_rsrc_to_alloc;
        if (!fs_iosem[i])
            return(FALSE);
    }
    // Semaphores for exclusive access to the buffer pool and other
    // critical regions..
    fs_critsem= --cmx_rsrc_to_alloc;
    if (!fs_critsem)
        return(FALSE);
#elif (defined(UCOS))
    for (i = 0; i < NDRIVES; i++)
    {
        fs_drivesem[i]=OSSemCreate(1);
        if (!fs_drivesem[i])
            return(FALSE);
        fs_iosem[i]=OSSemCreate(1);
        if (!fs_iosem[i])
            return(FALSE);

    }
    // Semaphores for exclusive access to the buffer pool and other
    // critical regions..
    fs_critsem=OSSemCreate(1);
    if (!fs_critsem)
        return(FALSE);

#elif (defined(__PSOS__))
    for (i = 0; i < NDRIVES; i++)
    {
        if (sm_create("HACK", 1,SM_GLOBAL|SM_PRIOR, &fs_drivesem[i] ) != 0)
            return(FALSE);
        if (sm_create("HACK", 1,SM_GLOBAL|SM_PRIOR, &fs_iosem[i] ) != 0)
            return(FALSE);
    }
    // Semaphores for exclusive access to the buffer pool and other
    // critical regions..
        if (sm_create("HACK", 1,SM_GLOBAL|SM_PRIOR, &fs_icritsem) != 0)
            return(FALSE);
#elif (defined(POLLOS))
/* POLLOS DOESN'T NEED SEMAPHORES */
#else
#error Please initialize semaphores for your kernel
#endif

    // Build RTFS Interrupt signals if the file system is included
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
#if (defined(PLUS))
    if (NU_Create_Semaphore(&ide_signal[0], "IDESIG", 0, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
    if (NU_Create_Semaphore(&ide_signal[1], "IDESIG", 0, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
#elif (defined(RTPX))
    ide_signal[0] = px_semaphore_alloc(0);
    if (!ide_signal[0])
        return(FALSE);
    ide_signal[1] = px_semaphore_alloc(0);
    if (!ide_signal[1])
        return(FALSE);
#elif (defined(CMX))
#define CHKSIG(X) (!X  || (K_Semaphore_Create(X,0) != K_OK))
    ide_signal[0] = --cmx_sig_to_alloc;
    if (!CHKSIG(ide_signal[0]))
        return(FALSE);
    ide_signal[1] = --cmx_sig_to_alloc;
    if (!CHKSIG(ide_signal[1]))
        return(FALSE);
#elif (defined(UCOS))
    ide_signal[0] = OSSemCreate(0);
    if (!ide_signal[0])
        return(FALSE);
    ide_signal[1] = OSSemCreate(0);
    if (!ide_signal[1])
        return(FALSE);
#elif (defined(__PSOS__))
#define KS_SIGNAL_BUILD(X)      if (sm_create("HAC2", 0,SM_GLOBAL|SM_PRIOR, &(X) ) != 0) return(FALSE);
    KS_SIGNAL_BUILD(ide_signal[0])
    KS_SIGNAL_BUILD(ide_signal[1])
#elif (defined(POLLOS))
/* POLLOS USES Simple counters for signals */
    ide_signal[0] = 0;
    ide_signal[1] = 0;
#else
#error Please initialize ide counting semaphores for your kernel
#endif
#endif

#if (USE_FLOPPY)
#if (defined(PLUS))
    if (NU_Create_Semaphore(&floppy_signal, "FLPSIG", 0, NU_FIFO) != NU_SUCCESS)
            return(FALSE);
#elif (defined(RTPX))
    floppy_signal = px_semaphore_alloc(0);
    if (!floppy_signal)
        return(FALSE);
#elif (defined(CMX))
    floppy_signal = --cmx_sig_to_alloc;
    if (!CHKSIG(floppy_signal))
        return(FALSE);
#elif (defined(UCOS))
    floppy_signal = OSSemCreate(0);
    if (!floppy_signal)
        return(FALSE);
#elif (defined(__PSOS__))
    KS_SIGNAL_BUILD(floppy_signal)
#elif (defined(POLLOS))
/* POLLOS USES Simple counters for signals */
    floppy_signal = 0;
#else
#error Please initialize floppy counting semaphore for your kernel
#endif
#endif

#if (USE_FLOPPY)
#if (defined(PLUS))
    // start the timer task
    if (NU_Create_Task(&timer_task,
                       "TIMER",
                       tc_timer,
                       0, 0,                    /* argc, argv */
                       timer_stack,             /* stack */
                       TIMER_STACK_SIZE,        /* stack size */
                       (OPTION)10,              /* priority */
                       (OPTION)0,  /* time slice */
                       (OPTION)NU_PREEMPT, (OPTION)NU_START) != NU_SUCCESS)
        return(FALSE);   // failure
#elif (defined(RTPX))
    // start the timer task
    timer_task =
                px_task_create("TIMER", tc_timer,
                                      10,
                                      TRUE, TIMER_STACK_SIZE,
                                      timer_stack);
    if (!timer_task)
        return(FALSE);   // failure
#elif (defined(CMX))
    if (!K_Task_Create_Stack((byte)10, &timer_task, tc_timer,
                (word32 *)(&timer_stack[TIMER_STACK_SIZE-4])) != K_OK)
                    return(FALSE);   // failure
    if (K_Task_Start(timer_task) != K_OK)
            return(FALSE);


#elif (defined(UCOS))
    if (OSTaskCreate(tc_timer, (void *) 0,
            &timer_stack[TIMER_STACK_SIZE-2],
            UCOS_TIMER_PRIO) != OS_NO_ERR)
    {
        tm_printf("Spawn of timer task failed. change priority ?\n");
        return(FALSE);
    }

#elif (defined(__PSOS__))
#error - Spawn timer task for PSOS here
#elif (defined(POLLOS))
// Need to make the system timer shuts off the floppy motor
#else
#error - define a background task that calls fl_motor_off every second
#endif
#endif

    /* Initialize a user table */
    init_user_table();

    return(TRUE);
}

/* Claim and release semaphores. These are called by macros defied in
   portkernel.h
*/

void ks_claim_logdrive(int driveno)
{
#if (defined(PLUS))
    NU_Obtain_Semaphore(&fs_drivesem[driveno],NU_SUSPEND);
#elif (defined(RTPX))
    px_mutex_wait(fs_drivesem[driveno], RTPX_INF);
#elif (defined(CMX))
    K_I_Resource_Common(fs_drivesem[driveno],0,0);
#elif (defined(UCOS))
byte err;
    OSSemPend(fs_drivesem[driveno], 0, &err);
#elif (defined(__PSOS__))
    sm_p(fs_drivesem[driveno],SM_WAIT, 0);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}

void ks_release_logdrive(int driveno)
{
#if (defined(PLUS))
    NU_Release_Semaphore(&fs_drivesem[driveno]);
#elif (defined(RTPX))
    px_mutex_set(fs_drivesem[driveno]);
#elif (defined(CMX))
    K_Resource_Release(fs_drivesem[driveno]);
#elif (defined(UCOS))
    OSSemPost(fs_drivesem[driveno]);
#elif (defined(__PSOS__))
    sm_v(fs_drivesem[driveno]);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}

void ks_claim_fscritical(void)
{
#if (defined(PLUS))
    NU_Obtain_Semaphore(&fs_critsem,NU_SUSPEND);
#elif (defined(RTPX))
    px_mutex_wait(fs_critsem, RTPX_INF);
#elif (defined(CMX))
    K_I_Resource_Common(fs_critsem,0,0);
#elif (defined(UCOS))
byte err;
    OSSemPend(fs_critsem, 0, &err);
#elif (defined(__PSOS__))
    sm_p(fs_critsem,SM_WAIT, 0);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}
void ks_release_fscritical(void)
{
#if (defined(PLUS))
    NU_Release_Semaphore(&fs_critsem);
#elif (defined(RTPX))
    px_mutex_set(fs_critsem);
#elif (defined(CMX))
    K_Resource_Release(fs_critsem);
#elif (defined(UCOS))
    OSSemPost(fs_critsem);
#elif (defined(__PSOS__))
    sm_v(fs_critsem);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}

void ks_claim_drive_io(int driveno)
{
#if (defined(PLUS))
    NU_Obtain_Semaphore(&fs_iosem[driveno],NU_SUSPEND);
#elif (defined(RTPX))
    px_mutex_wait(fs_iosem[driveno], RTPX_INF);
#elif (defined(CMX))
    K_I_Resource_Common(fs_iosem[driveno],0,0);
#elif (defined(UCOS))
byte err;
    OSSemPend(fs_iosem[driveno], 0, &err);
#elif (defined(__PSOS__))
    sm_p(fs_iosem[driveno],SM_WAIT, 0);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}
void ks_release_drive_io(int driveno)
{
#if (defined(PLUS))
    NU_Release_Semaphore(&fs_iosem[driveno]);
#elif (defined(RTPX))
    px_mutex_set(fs_iosem[driveno]);
#elif (defined(CMX))
    K_Resource_Release(fs_iosem[driveno]);
#elif (defined(UCOS))
    OSSemPost(fs_iosem[driveno]);
#elif (defined(__PSOS__))
    sm_v(fs_iosem[driveno]);
#elif (defined(POLLOS))
/* POLLOS does not need semaphores */
#else
#error Implement semaphore claim and release for your kernel
#endif
}


#if (defined(POLLOS))
// Poolos signal test
// ********************************************************************
// Test for a signal
BOOLEAN pollos_test(int *psig, word timeout)             /* __fn__*/
{
dword last_time, end_time, curr_time;
    if (timeout)
    {
        last_time = end_time = 0;       // keep compiler happy
        curr_time = ks_get_ticks();
        end_time = curr_time + (dword) timeout;
        // Check for a wrap
        if (end_time < curr_time)
            end_time = (dword) 0xffffffffL;
        last_time = curr_time;
        do
        {
            // See if we timed out
            curr_time = ks_get_ticks();
            if (curr_time > end_time)
                break;
            // if wrap or clearing of clock then start count over
            if (curr_time < last_time)
                end_time = curr_time + (dword) timeout;
            last_time = curr_time;
        } while (*psig == 0);
    }
    if (*psig)
    {
        *psig -= 1;
        return(TRUE);
    }
    else
    {
       return(FALSE);
    }
}
#endif


#if (defined(__PSOS__))
#define KS_SIGNAL_CLEAR(SIGNAL) while( sm_p(SIGNAL,SM_NOWAIT,0) ==0 )
#define KS_SIGNAL_SET(SIGNAL)   sm_v(SIGNAL)
#define KS_SIGNAL_GET(SIGNAL,T) (sm_p(SIGNAL, (T==0 ? SM_NOWAIT :  SM_WAIT),  (T==RTIP_INF ? 0 :  T ) )==0)
#endif

#if (USE_FLOPPY)
/* clear set and test routines for the floppy signal */
void ks_clear_floppy_signal(void)
{
#if (defined(PLUS))
    while(NU_Obtain_Semaphore(&floppy_signal, 0) == NU_SUCCESS)
            ;
#elif (defined(RTPX))
    px_semaphore_clear(floppy_signal);

#elif (defined(CMX))
    while (K_Semaphore_Get(floppy_signal)==K_OK);

#elif (defined(UCOS))
    while(ks_test_floppy_signal(0))
        ;
#elif (defined(__PSOS__))
    KS_SIGNAL_CLEAR(floppy_signal);
#elif (defined(POLLOS))
    floppy_signal = 0;
#else
#error Implement counting semaphore clear for your kernel
#endif
}
void ks_set_floppy_signal(void)
{
#if (defined(PLUS))
    NU_Release_Semaphore(&floppy_signal);
#elif (defined(RTPX))
    px_semaphore_set(floppy_signal);
#elif (defined(CMX))
    K_Intrp_Semaphore_Post(floppy_signal);
#elif (defined(UCOS))
    OSSemPost(floppy_signal);
#elif (defined(__PSOS__))
    KS_SIGNAL_SET(floppy_signal);
#elif (defined(POLLOS))
    floppy_signal += 1;
#else
#error Implement counting semaphore increment for your kernel
#endif
}

BOOLEAN ks_test_floppy_signal(word ticks)
{
#if (defined(PLUS))
    return(NU_Obtain_Semaphore(&floppy_signal, ticks) == NU_SUCCESS);
#elif (defined(RTPX))
    return(px_semaphore_wait(floppy_signal, ticks));
#elif (defined(CMX))
    return(K_Semaphore_Wait(floppy_signal, ticks)==K_OK);
#elif (defined(UCOS))
{
byte err;
        if (ticks == 0)
        {
            /* For zero timeout - first check the internal counter
               and fall through into the blocking routine if we know
               that it won't block */
            if (!floppy_signal->OSEventCnt)
                return(FALSE);
        }
        OSSemPend(floppy_signal, ticks, &err);
        return(err == OS_NO_ERR);
}
#elif (defined(__PSOS__))
        return(KS_SIGNAL_GET(floppy_signal, ticks));
#elif (defined(POLLOS))
    return(pollos_test(&floppy_signal, ticks));
#else
#error Implement counting semaphore test for your kernel
#endif

}
#endif

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
/* clear set and test routines for the ide signal */
void ks_clear_ide_signal(int controller)
{
#if (defined(PLUS))
    while(NU_Obtain_Semaphore(&ide_signal[controller], 0) == NU_SUCCESS)
        ;
#elif (defined(RTPX))
    px_semaphore_clear(ide_signal[controller]);

#elif (defined(CMX))
    while (K_Semaphore_Get(ide_signal[controller])==K_OK);

#elif (defined(UCOS))
    while(ks_test_ide_signal(controller, 0))
        ;
#elif (defined(__PSOS__))
    KS_SIGNAL_CLEAR(ide_signal[controller]);
#elif (defined(POLLOS))
    ide_signal[controller] = 0;
#else
#error Implement counting semaphore clear for your kernel
#endif
}

void ks_set_ide_signal(int controller)
{
#if (defined(PLUS))
    NU_Release_Semaphore(&ide_signal[controller]);
#elif (defined(RTPX))
    px_semaphore_set(ide_signal[controller]);
#elif (defined(CMX))
    K_Intrp_Semaphore_Post(ide_signal[controller]);
#elif (defined(UCOS))
    OSSemPost(ide_signal[controller]);
#elif (defined(__PSOS__))
    KS_SIGNAL_SET(ide_signal[controller]);
#elif (defined(POLLOS))
    ide_signal[controller] += 1;
#else
#error Implement counting semaphore increment for your kernel
#endif
}

BOOLEAN ks_test_ide_signal(int controller, word timeout)
{
#if (defined(PLUS))
    return(NU_Obtain_Semaphore(&ide_signal[controller], timeout) == NU_SUCCESS);
#elif (defined(RTPX))
    return(px_semaphore_wait(ide_signal[controller], timeout));
#elif (defined(CMX))
    return(K_Semaphore_Wait(ide_signal[controller], timeout)==K_OK);
#elif (defined(UCOS))
{
byte err;
        if (timeout == 0)
        {
            /* For zero timeout - first check the internal counter
               and fall through into the blocking routine if we know
               that it won't block */
            if (!ide_signal[controller]->OSEventCnt)
                return(FALSE);
        }
        OSSemPend(ide_signal[controller], timeout, &err);
        return(err == OS_NO_ERR);
}
#elif (defined(__PSOS__))
        return(KS_SIGNAL_GET(ide_signal[controller], timeout));
#elif (defined(POLLOS))
    return(pollos_test(&ide_signal[controller], timeout));
#else
#error Implement counting semaphore test for your kernel
#endif
}
#endif


/* Timer management functions */
// ********************************************************************
// ks_get_ticks() - get period since system startup
//
//   Returns number of ticks since system startup
//

#if (defined(CMX))
extern word32 cmx_tick_count;   /* total number of CMX system ticks accumulated */
#endif
#if (MC68K)
// MARKMARK - This is phoney need a real clock ISR
dword timer_tick;
#endif


dword ks_get_ticks(void)
{
#if (defined(PLUS))
    return(NU_Retrieve_Clock());
#elif (defined(RTPX))
  return((dword)px_get_ticks());
#elif (defined(CMX))
    return(cmx_tick_count);
#elif (defined(UCOS))
     return(OSTimeGet());
#elif (defined(__PSOS__))
#error - Need get ticks function for PSOS
#elif (defined(POLLOS))
#if (IS_386_PM)
// warning Phoney implementation of gettick to compile library in unspecified 386 environment
static dword tick = 0;
    tick += 1;
#elif(MC68K)
// Return MARKMARK - This is phoney need a real clock ISR
dword tick = timer_tick++;
#else
dword tick;
    _bios_timeofday(_TIME_GETCLOCK, (long *)&tick);
#endif
    return((dword)tick);
#else
#error - implement ks_get_ticks for your kernel
#endif

}

// ********************************************************************
// ks_ticks_p_sec(void) - ticks per second
//
//   Returns number of ticks per second
//
word ks_ticks_p_sec(void)
{
#if (CMXD860)
    return(50); //set by decrementer exception in initppc.c
#elif(MC68K)
// MARKMARK - This is phoney need a real clock ISR
    return(50);
#elif (defined(__PSOS__))
#error - Need ks_ticks_p_sec function for PSOS
#else
    return(18);
#endif
}

// ks_msec_p_tick() - milliseconds per tick
//
//   Returns number of milliseconds per tick
//
word ks_msec_p_tick(void)       /*__fn__*/
{
#if (CMXD860)
    return(20); //set by decrementer exception in initppc.c
#elif(MC68K)
// MARKMARK - This is phoney need a real clock ISR
    return(20);
#elif (defined(__PSOS__))
#error - Need ks_msec_p_tick function for PSOS
#else
    return(55);
#endif
}

// ********************************************************************
// ks_sleep() - sleep number of ticks
//
//   Seeps number of ticks specified.  If ticks is 0, task yields.
//
//   Returns nothing
//
void ks_sleep(word no_ticks)
{
#if (defined(PLUS))
    NU_Sleep(no_ticks);
#elif (defined(RTPX))
    px_sleep(no_ticks);
#elif (defined(CMX))
    K_Task_Wait((word16) no_ticks);
#elif (defined(UCOS))
    OSTimeDly(no_ticks);
#elif (defined(__PSOS__))
    tm_wkafter(no_ticks);
#elif (defined(POLLOS))
int dummy = 0;
    /* test a signal that will never be set */
    pollos_test(&dummy, no_ticks);
#else
#error define ks_sleep for your kernel
#endif

}

SYSTEM_USER user_table[NUM_USERS];

void init_user_table(void)
{
    tc_memset((PFBYTE)user_table, 0, sizeof(user_table));
}


PSYSTEM_USER get_system_user(void)
{
int i;
#if (defined(PLUS))
NU_TASK *t;
    t = NU_Current_Task_Pointer();
#elif (defined(RTPX))
    TASK t;
    t = px_current_task();
#elif (defined(CMX))
    byte t = K_OS_Task_Slot_Get();
#elif (defined(UCOS))
byte t;
    t = OSGetTaskID();
#elif (defined(__PSOS__))
KS_TASK_HANDLE t;
    t_ident( (char*)0, 0, &t);
#elif (defined(POLLOS))
int t;
    t = 0;
#else
#error - Get current task id for you kernel and match against user table
#endif
    for (i = 0; i < NUM_USERS; i++)
    {
        if (t == user_table[i].task_handle)
            return(&user_table[i]);
    }
    /* Didn't find one.. so assign one from between 1 and n */
    for (i = 1; i < NUM_USERS; i++)
    {
        if (!user_table[i].task_handle)
        {
return_it:
            tc_memset((PFBYTE)&user_table[i], 0, sizeof(user_table[i]));
            user_table[i].task_handle = t;
            return(&user_table[i]);
        }
    }
    /* We are out of user structures so use element 0 */
    i = 0;
    goto return_it;
}

void  pc_free_user(void)                            /*__fn__*/
{
int i;
PSYSTEM_USER s;
    s = get_system_user();
    if (s)
    {
        for (i = 0; i < NDRIVES; i++)
        {
            if (s->lcwd[i])
            {
                pc_freeobj((DROBJ *) s->lcwd[i]);
                s->lcwd[i] = 0;
            }
        }
        tc_memset((PFBYTE)s, 0, sizeof(*s));
    }
}

/* pc_free_all_users() - Run down the user list releasing drive resources
 *
 * This routine is called by RTFS when it closes a drive.
 * The routine must release the current directory object for that drive
 * for each user. If a user does not have a CWD for the drive it should
 * not call pc_freeobj.
 *
 * In the reference port we cycle through our array of user structures
 * to provide the enumeration. Other implementations are equally valid.
 */

void  pc_free_all_users(int driveno)                            /*__fn__*/
{
int i;
    for (i = 0; i < NUM_USERS; i++)
    {
        if (user_table[i].task_handle && user_table[i].lcwd[driveno])
        {
            pc_freeobj((DROBJ *)user_table[i].lcwd[driveno]);
            user_table[i].lcwd[driveno] = 0;
        }
    }
}


// int set_errno() - set errno for the calling task
//
//    Saves errno for the calling task in array based on callers taskid.
//
//    Returns -1
//
int set_errno(int error)    /*__fn__*/
{
    get_system_user()->rtfs_errno = error;
    return(-1);
}


// ********************************************************************
// int get_errno() - get errno for the calling task
//
//    Returns errno for the calling task in array based on callers taskid.
//
int get_errno(void)    /*__fn__*/
{
    return(get_system_user()->rtfs_errno);
}

/* Miscelaneous functions */

void pc_report_error(int error_number)          /*__fn__*/
{
    tm_printf_2("Error %d\n", error_number);
}


void ks_restore_vectors();

#if (defined(UCOS))
extern UWORD            OldSP;
extern UWORD            OldBP;
extern void interrupt (*OldTickISR)(void);
#endif

void aos_exit(void)
{
// Only include interrupt code if we need it
#if (USE_FLOPPY || (USE_IDE_INTERRUPTS && (USE_TRUE_IDE || USE_PCMCIA_ATA)) || (USE_PCMCIA_INTERRUPTS && USE_PCMCIA_ATA) )
    tm_printf("Exitting and restoring interrupt vectors\n");
    ks_restore_vectors();
#endif
#if (defined(PLUS))
    DOS_Exit(0);
#elif (defined(RTPX))
    os_exit();
#elif (defined(CMXRM))
    cmx_end();
#elif (defined(CMXD860))
    for(;;);
#elif (defined(UCOS))
#if 0
   setvect(0x08, OldTickISR);
//   _BP = OldBP;                                   /* Restore old SP and BP                    */
//   _SP = OldSP;
   exit(0);
#endif
#elif (__PSOS__)
    while(1);
#elif (POLLOS)
  exit(0);
#else               // no exit is provided; loop forever
#error implement aos_exit
#endif
}

/*
*****************************************************************************
    PC_GETSYSDATE - Get the current system time and date (USER SUPPLIED)


Summary

    #include <pcdisk.h>

    DATESTR *pc_getsysdate(pd)
        DATESTR *pd;    put result here


 Description
    When the system needs to date stamp a file it will call this routine
    to get the current time and date. YOU must modify the shipped routine
    to support your hardware's time and date routines. If you don't modify
    this routine the file date on all files will be the same.

    The source for this routine is in file pc_udate.c and is self explanatory.

    NOTE: Be sure to retain the property of returning its argument. The
            package depends on it.

 Returns
    The argument it was passed. A structure containing date and time info.

Example:
    #include <pcdisk.h>

    DATESTR crdate;

    Load the inode copy name,ext,attr,cluster, size,datetime
    pc_init_inode( pobj->finode, filename, fileext,
                    attr, cluster, 0L ,pc_getsysdate(&crdate) );

*****************************************************************************
*/
#if (RTFS_WRITE)

#if (DOS)
#include <time.h>
#endif

/* get date and time from the host system */
DATESTR *pc_getsysdate(DATESTR *pd)                                 /*__fn__*/
{

#if 0
    word  year;     /* relative to 1980 */
    word  month;    /* 1 - 12 */
    word  day;      /* 1 - 31 */
    word  hour;
    word  minute;
    word  sec;      /* Note: seconds are 2 second/per. ie 3 == 6 seconds */
#endif

	NDS_TIME nds_time;
	STATUS ret;
	USHORT year;
	UBYTE month;
	UBYTE day;
	ULONG hour;
	ULONG min;
	ULONG sec;

#if (1)
#if 0
 /* This code will work if yoiu have ANSI time functions. otherwise get
    rid of it and look below where the time is wired to 3/28/8.
    You may modify that code to work in your environment. */
    struct tm *timeptr;
    time_t timer;

    time(&timer);
    timeptr = localtime(&timer);

    hour    =   (word) timeptr->tm_hour;
    minute  =   (word) timeptr->tm_min;
    sec =   (word) (timeptr->tm_sec/2);
    /* Date comes back relative to 1900 (eg 93). The pc wants it relative to
        1980. so subtract 80 */
    year  = (word) (timeptr->tm_year-80);
    month = (word) (timeptr->tm_mon+1);
    day   = (word) timeptr->tm_mday;
#endif

	ret = GetLocalNdsCurrentTime(&nds_time);

	MjdToYMD(nds_time.mjd,&year,&month,&day);
	year -= 80; /*MJD comes relative to 1900. ERTFS wants it relative to 1980? so subtract 80*/
	month += 1; /* because MjdToYMD returns month from 0.*/

	sec  =  (nds_time.mutc % 60);
    min  =  ((nds_time.mutc % 3600) / 60);
    hour =  (nds_time.mutc / 3600);


#else
    /* This code is useless but very generic */
    /* Hardwire for now */
    /* 7:37:28 PM */
    hour = 19;
    minute = 37;
    sec = 14;
    /* 3-28-88 */
    year = 8;       /* relative to 1980 */
    month = 3;      /* 1 - 12 */
    day = 28;       /* 1 - 31 */

#endif
    pd->time = (word) ( (hour << 11) | (min << 5) | sec);
    pd->date = (word) ( (year << 9) | (month << 5) | day);

    return (pd);
}

#endif  // RTFS_WRITE


#if (USE_FLOPPY)
// ********************************************************************

/*
* Name:
*    os_floppy_type()                Return the hardware drive number
*
* Summary:
*    byte os_floppy_type(word driveno)
*
* Inputs:
*   None
*
* Returns:
*   DT_NONE No drive
*   DT_360  360 K 5.25" drive
*   DT_12   1.2 M 5.25" drive
*   DT_720  720 K 3.50" drive
*   DT_144  1.44M 3.50" drive
*   DT_288  2.88M 3.50" drive
*
*   Nothing
*
* Description:
*   Returns the drive type at driveno.
*
*
* Porting considerations:
*   On the PC AT the drive types are stored in CMOS RAM. We return these
*   values. On a non AT platforms you need to find an alternate method.
*/

/* AT specific code. */
static byte read_cmos(word address)                  /* __fn__ */
{
    OUTBYTE(0x70,(word) (address | 0x80));
    return((byte)INBYTE(0x71));
}

byte os_floppy_type(int driveno)                             /*__fn__*/
{
byte utemp;
    /* Read the CMOS */
    utemp = read_cmos(0x90);
    if (driveno)
        return((byte)(utemp&0x0f));
    else
        return((byte) (utemp >> 4));
}

#endif      // USE_FLOPPY

int phys_to_virtual(PFBYTE * virt, unsigned long phys)
{
#if (FLAT_ADDRESSING)
    *virt = (PFBYTE) phys;
#else
    /* Straight real mode versions */
    /* Take the address of a pointer, (virt) and a physical address
       (0xd0000) and map in 64 k  */
    /* Real mode version */
    phys = phys << 12;      /* C0000 ==> C000 0000 */
    *virt = (PFBYTE) phys;
#endif
    return(1);
}

#if (SDS && MC68360)
/* SDS C IO functions to support the SDS io library's printf getc etc */
//#define SMC1TERM  1 - Do this
//#define SMC2TERM  0
//#define SMC1UART  0
//#define SMC2UART  0

void *const stderr = 0; /* Bogus file handles so it will link */
void *const stdin  = 0;
void *const stdout = 0;
int is_open = 0;
void    smc_term_open(void);    /* init data structures before using */
int     smc_term_send( void *buf, int length ); /* transmit a buffer if UART is available */
char    smc_term_getc(void); /* receive a character if one is available */

int fgetc(FILE *device)
{
char c;
    if (!is_open++)
        smc_term_open();   /* in ETH360.c */
    c = 0;
    do
    {
        c = smc_term_getc();
    } while (!c);
    return((int) c);
}

int gets(char *p)
{
char c;
    *p = 0;
    for (;;)
    {
        c = (char) fgetc(0);
        *p = 0;
        fputc((int) c, 0); // echo
        if (c == '\r' || c == '\n')
            return(1);
        *p++ = c;
    }
}


int fputc(int c, FILE *device)
{
int i;
char ch;
    ch = (char) c;
    if (!is_open++)
        smc_term_open();   /* in ETH360.c */
    if (c == '\n')
        fputc((int) '\r', 0);

    for (i = 0; i < 10000; i++)
        if (smc_term_send( &ch, 1) != -1)
            break; /* transmit a buffer if UART is available */
    return(c);
}

#endif



#if (CMXD860)

/*  Implementation module : chario.c

    Copyright 1998 Diab Data AB, Sweden

    Description :
    Dummy routines for character IO to be replaced by user.
    __inchar() returns a raw character 0-255.
        -1 if end-of file.
        -2 if no character available.
    __outchar(c) outputs a raw character 0-255.
    __inedit() returns an edited character:
        It waits until a character is available.
        It returns EOF (-1) after carrige return to force
        read() to return.
        It converts '\r' to '\n'.
        It outputs character read through __outedit(c)
    __outedit(c) outputs an edited character 0-255.
        It converts NL (10) to CR-LF (13-10)

*/
int is_open = 0;
int __inchar()
{
char c;
    if (!is_open++)
        smc_term_open();   /* in ETH860.c */
    c = smc_term_getc();   /* receive a character if one is available */
    if (!c)
        return(-2);
    return((int) c);
}

int __outchar(int c, int last)
{
int i;
char ch;

    if (!is_open++)
        smc_term_open();   /* in ETH860.c */
    ch = (char) c;
    for (i = 0; i < 10000; i++)
        if (smc_term_send( &ch, 1) == 0)
            break; /* transmit a buffer if UART is available */
}

/* Read a character from port. Echoes the character.        */
/* Waits until character is available               */
/* CR (13) is converted to NL (10)              */
/* Returns EOF after each CR to interupt read           */

int __inedit()
{
    int c;
    static int last_was_cr;

    if (!is_open++)
        smc_term_open();   /* in ETH860.c */
    /* give EOF to force 'read' to return after <CR>    */
    if (last_was_cr) {
        last_was_cr = 0;
        return -1;
    }

    /* read character from port, return character (0-255)   */
    /* return -1 when end of file reached */

    while((c = __inchar()) == -2) ;

    /* if <CR> return '\n' + give end of file next time */
    if (c == '\r' || c == '\n') {
        c = '\n';
        last_was_cr = 1;
    }

    /* echo character to out port   */
#ifndef DONT_ECHO
    if (c >= 0) __outedit(c, 1);
#endif

    return c;
}


/* Write a character to a port. Converts NL to CR-LF    */

int __outedit(int c, int last)
{
    /* write character to port  */

    /* special handling of \n: echo CR-LF   */
    if (c == '\n') __outchar('\r',0);

    /* write actual character */
    __outchar(c,last);
#ifdef DS90_TEST
    {
        char cc = c;
        os_write(1,&cc,1);
    }
#endif

    return 0;
}

#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/

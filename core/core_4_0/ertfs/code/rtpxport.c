//
// RTPXPORT.C  - RTPX Porting file
//
//   EBS - RTIP
//
//   Copyright Peter Van Oudenaren , 1993
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//  Module description:
//      This module consists of the RTPX Porting functions.
//

#ifdef FAT_SUPPORT

#if (defined(ERTFS_SA))
#include "mwpcdisk.h"
#include "rtpx.h"
#define DOS_REAL_MODE 1
#include <dos.h>
#define INTERRUPT interrupt
#define KS_INTFN_DECLARE(x) void interrupt KS_FAR x(void)
#define KS_INTFN_POINTER(x) void (interrupt KS_FAR *x)(void)
typedef void (interrupt far *OS_ISR_POINTER)(void);
typedef OS_ISR_POINTER OS_ISR_SAVE;
#else
#include "ebs.h"
#include "rtpx.h"
#include "osint.h"
#endif

#if (NET186 && INCLUDE_PROFILING)
extern dword tick_every_10000_tenth_micros;
#endif

#if (SH1)
#include "iosh7030.h"
#endif
#if (defined(MC68360))
#include "68360.h"
#endif

#if (!LL386)
void exit(int status);
#endif

#if (DOS_REAL_MODE)
OS_ISR_SAVE old_timer;
#endif

void TaskInterrupt(void);
void ClockISR(void);

#define TIMER_IRQ       0

/* TaskInterrupt takes care of everything.  The only system-specific
   stuff that might need to be done here is to do something to the
   clock to tell it to keep firing or keep it operating properly. */
#if (__WATCOMC__ && LL386)
void clock_isr(int n)                           /* __fn__ */
#else
KS_INTFN_DECLARE(clock_isr)                     /* __fn__ */
#endif
{
#if (SH1)
    static int counter=0;
    px_isr_enter();
    ITU_TSR0 &= 0xFE;   // clear flag
    if(counter++==10)
    {
        counter=0;
        TaskInterrupt();
    }
    px_isr_exit();
#elif (defined(MC68K))  // tbdtbdtbdtbd
    px_isr_enter();
#if (defined(MC68360) && MRI)
    TER4 = 0xFFFF;  //clears timer 4 events
    CISR =CI_TIMER4;    //clear current timer4 interrupts
#endif
    TaskInterrupt();
    px_isr_exit();
#elif (RTPXMSP0 || defined(RTPXBCP0) || defined(RTPXWCP0))
    /* PC SPECIFIC Send and end of interrupt to the PIC */
    px_isr_enter();
    TaskInterrupt();
    OUTBYTE(0x20,0x20);
    px_isr_exit();
#elif (NET186)
    static int count=0;
#if (INCLUDE_PROFILING)
    tick_every_10000_tenth_micros += 10000;
#endif

    px_isr_enter();
#if (NET186)
    ks_enable();     BUGBUG
#endif
    if(++count>=50/*10*/)
    {
        TaskInterrupt();
        count=0;
    }

    ks_clear_isr(8); // ack the interrupt
    px_isr_exit();
#else
   TaskInterrupt();
#endif
}


int os_timer_init(void)
{
#if (SH1)
    sh1_hook_interrupt(80,clock_isr); // hooks the timer interrupt
    #define DELAY 12500
    ITU_TCNT0 = 0x0000;           /*Clear up counter before start*/
    ITU_GRA0 = DELAY ;          /*Get first count value - const.*/
    ITU_TCR0 = 0x23;                /*TCNT cleared by GRA using internal/8 */
    ITU_TIOR0 = 0;              /*GRA used but with no inputs/output pins*/
    ITU_TSR0 = 0;               /*Make sure all status flags cleared*/
    ITU_TIER0 |= 0X01;          /*Enable Interrupt from GRA compare match*/
    // tbd - choose a priority for ints...  using 7 for now
    INTC_IPRC = 0x0000 ;        /*Set ITU priority to 7*/
    INTC_IPRC |= 0x0070 ;
    ITU_TSTR |= 0X01;           /*Start the counter*/
    return (20);

#elif (RTPXMSP0 || defined(RTPXBCP0) || defined(RTPXWCP0))
    old_timer = (void (INTERRUPT KS_FAR *)(void))_dos_getvect((unsigned)0x08u);
    _dos_setvect(0x08, clock_isr);
    return(18);

#elif (RTPXMSRT || defined(RTPXBCRT) || defined(RTPXWCRT))
    RTSetIntVector(0x40, (RTIntHandler) ClockISR);
    return(18);

#elif (LL386)
    ks_hook_interrupt(TIMER_IRQ, (PFVOID) 0, (RTIPINTFN_POINTER)clock_isr, (RTIPINTFN_POINTER) 0, 0);
    return(18);

#elif (RTPXMSLL || defined(RTPXBCLL) || defined(DJGPP))
#error: port os_timer_init to your system

#elif (defined(MC68360) && SDS)
   ks_hook_interrupt(25, (PFVOID) 0, (RTIPINTFN_POINTER)clock_isr, (RTIPINTFN_POINTER) 0, 0);
   /* timer calculations for Atlas board:
      see 68360 manual page 6-11: with 24.576MHz crystal,
      with prescale:
      PIT period = PITR count/24576000/128/512/4
      PITR register = 0x0100 + PITR count
      without prescale:
      PIT period = PITR count/24576000/128/1/4
      PITR register = PITR count

      we're using prescale, so 3 counts = .032 seconds, about 31 ticks/sec */
   PITR = 0x0103;
   return(31);
#elif (defined(MC68360) && MRI)
/* Use timer 4 with a 20 millisec period.
   For Alas with a 24.576 MHz clock we need 491520 clocks per .020 sec so:
    ATLAS: use prescale=120 (0x78), count=4096 (0x1000)
   For Greenspring with a 32.000 MHz clock we need 640000 clocks per .020 sec so:
    ATLAS: use prescale=100 (0x64), count=640 (0x280)
   Timer 4 interrupt vector (lower 5 bits) = 7. With VBA0-VBA2 = 011 set by CICR,
    vector = 0x67.
*/
//   CICR = 0x939F40;  /* should be done elsewhere !!! */
   CICR = 0x939F60;  /* should be done elsewhere !!! */
   SDCR = 0x0740;   /*  */
   ks_hook_interrupt(0x67, (PFVOID) 0, (RTIPINTFN_POINTER)clock_isr, (RTIPINTFN_POINTER) 0, 0);

    TCN4 = 0x0000;  //init timer count to 0
#if (ATLAS)
   TMR4 = 0x781A;       //prescale = 0x78, int ena, reset at ref, sys clock
   TRR4 = 0x1000;       //reference counter
#elif (GREENSPRING)
   TMR4 = 0x641A;       //prescale = 0x64, int ena, reset at ref, sys clock
   TRR4 = 0x0280;       //reference counter
#else
    #error Please implement timer in rtpxport.C
#endif
    TER4 = 0xFFFF;  //clears events
    CIPR &=~CI_TIMER4;  //clear pending interrupts
    CISR =CI_TIMER4;    //clear current interrupts
    CIMR |= CI_TIMER4;  //enable timer 4 interrupts
    TGCR |= 0x1000; //enable counter
   return(50);

#elif (NET186)
    // Now hook the interrupt
    rtip_setvect(TMR2_VEC, clock_isr);

    // Enable the timer INT
    net186_outport(TMR2_CON, 0xE001);

    // set the count
//  net186_outport(TMR2_CMPA, 50000u);
    net186_outport(TMR2_CMPA, 10000u);

    return (20);
#else
#error Implement os_timer_init() - init the clock and hook isr
#endif
}

void os_exit(void)
{
    ks_enable();
#if (SH1)
     asm("trapa #0");  // forces hard reset
#elif (RTPXMSP0 || defined(RTPXBCP0) || defined(RTPXWCP0))
#if (RTPX_INTERRUPT)
{
    int n;
    for (n=0;n<KS_NUM_INTS;n++)
        px_restore_vect(n);
}
#else
    _dos_setvect(0x08, old_timer);
#endif /* RTPX_INTERRUPT */
    exit(0);
#elif (RTPXMSRT || defined(RTPXBCRT) || RTPXMSLL || defined(RTPXBCLL))
#if (!RTPX_INTERRUPT)
    ks_restore_interrupts();
#endif
    exit(0);
#elif (defined(MC68K))
// !!!    exit(0);
    for(;;);
#elif (defined(DJGPP))
    exit(0);
#elif (LL386 || NET186)
    ks_enable();
    for(;;);
#else
#error Implement os_exit for RTPX
#endif
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/

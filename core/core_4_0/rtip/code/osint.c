/* OSINT.C - Porting Layer - Interrupt functions                        */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */

#include "rtip.h"
#include "os.h"

/* ********************************************************************        */
/* INTERRUPTS:                                                                 */
/*   The routine ks_hook_interrupt() is called to hook an interrupt.           */
/*   The interrupt service routine is saved in rtip_isr_strategy[irq]          */
/*   and either the routine rtip_a_isr_x (if KS_USE_ASM_INTERRUPTS is 0)       */
/*   or rtip_c_isr_x (if KS_USE_ASM_INTERRUPTS is 1) is hooked to the          */
/*   interrupt.  The routine rtip_a/c_isr_x will call ks_dispatch_int().       */
/*   ks_dispatch_int() contains any platform specific code and it calls        */
/*   rtip_isr_strategy[irq]().                                                 */
/*                                                                             */
/*      SUMMARY:                                                               */
/*      --------                                                               */
/*   rtip_a/c_isr_x()      (which routine a/c depends upon USE_ASM_INTERRUPTS) */
/*          |                                                                  */
/*   ks_dispatch_int()     (contains platform specific code)                   */
/*          |                                                                  */
/*   rtip_isr_strategy[irq]     (passed to ks_hook_interrupt)                  */
/* ********************************************************************        */

#if (EBSMC860EXCLUDEOSINT)
BOOLEAN ks_hook_interrupt(int irq, PFVOID piface, RTIPINTFN_POINTER c_strategy, RTIPINTFN_POINTER c_interrupt, int c_arg)
{
#if (INCLUDE_TASK_ISRS)
BUG - Feature not implemented for this port yet
#endif
  volatile int dummy = 1;
}
void ks_restore_interrupts(void)
{
  volatile int dummy = 1;
}

#elif (ECOS)

/* The HAL layer provides for hooking interrupts which are then   */
/* called with the vector number as the first argument. We use    */
/* this to look up the RTIP handler and call it                   */
extern RTIPINTFN_POINTER rtip_isr_strategy[KS_NUM_INTS];
extern int KS_FAR rtip_args[KS_NUM_INTS];
cyg_handle_t    cyg_isr_handles[KS_NUM_INTS];
cyg_interrupt   cyg_isr_control_blocks[KS_NUM_INTS];


void cyg_dsr_dequeue(void);

/* The dsr (kernel level isr handler) calls cyg_dsr_dequeu() to
   deque all interrupt level requests and signal the appropriate
   signal. See osport for the dsr queing routines */ 
void cyg_dsr(cyg_vector_t irq, cyg_ucount32 count, cyg_addrword_t pdata)
{
     cyg_dsr_dequeue();
}

#if (defined(TX39))

/* These are needed temporarilly by the TX39 port to peek and poke
   the inerrupt registers direectly. This must be removed when a new 
   release is available */

dword peekreg(dword *addr)
{
dword w;
    w = *addr;
/*  printf("Reg %X == %X\n", addr, w);   */
    return(w);
}
void pokereg(dword *addr,dword w)
{
    *addr = w;
}
#endif

/* This is the ISR routine. It calls the physical isr routine and then 
   forces the DSR to be called.
*/

void delay()
{
}
cyg_uint32 cyg_isr(cyg_vector_t irq, cyg_addrword_t pdata)
{ 
dword w;
int i;
#if (defined(TX39))
dword w2;
#endif
    if (irq < KS_NUM_INTS && rtip_isr_strategy[irq])
        /* call routine which was passed to ks_hook_interrupts()   */
        rtip_isr_strategy[irq](rtip_args[irq]);
#if (defined(TX39))
    /* Manually clear external interrupt 3                                       */
    /* Remove this when we get a release with a fix to cyg_interrupt_acknowledhe */
    w = peekreg((dword *) 0xffffe000);
/*  w |= 0x00400000;   */
    w2 = irq;
    w2 <<= 21;
    w |= w2;
    pokereg((dword *) 0xffffe000, w);
#else
    cyg_interrupt_acknowledge(irq);
#endif
    return(CYG_ISR_CALL_DSR);
/*  return(CYG_ISR_HANDLED);   */
}

BOOLEAN ks_hook_interrupt(int irq, PFVOID piface, RTIPINTFN_POINTER c_strategy, RTIPINTFN_POINTER c_interrupt, int c_arg)
{
#if (INCLUDE_TASK_ISRS)
BUG - Feature not implemented for this port yet
#endif

dword w;
  rtip_args[irq] = c_arg;
  rtip_isr_strategy[irq] = c_strategy;
/*  cyg_interrupt_configure(irq, 1, 1);   */
  cyg_interrupt_create( irq,
                        0,
                        0,
                        cyg_isr,
                        cyg_dsr,
                        &cyg_isr_handles[irq],
                        &cyg_isr_control_blocks[irq]);
  cyg_interrupt_attach(cyg_isr_handles[irq]);
#if (!defined(TX39) && !defined(CYGMA860) )
    /* In ecos1.2 this didn't work for TX39   */
    cyg_interrupt_unmask(irq);
#endif
#if (defined(CYGMA860))
    cyg_hal_interrupt_unmask(irq);
#endif

#if (defined(TX39))
    /* Set all interrupts to rising edge    */
    w = peekreg((dword *) 0xffffe000); /* set to rising edge triggered */
    w |= 0x0000ffff;
    pokereg((dword *) 0xffffe000, w); /* set to edge triggered */
#if (1)
/* Test this later                      */
    /* Now set the interrupt to level 7 */
{
    dword mask;
    dword regval;
    int reg;
    int shift;
    /* There are four long words each handling 4 interrupts.     */
    /* This calulates which register (0 to 3) and multiplies by  */
    /* 4 to get the rgister                                      */
    reg = (irq/4) * 4;
    /* Now the mask. Interrupt levels are stored in the low nibble    */
    /* of each byte in the register. irq%4 gets which byte then       */
    /* right shift by 8 to put the mask in place                      */
    mask = 7;
    mask = mask << ((irq%4)*8);
    regval = peekreg((dword *) (0xffffc010+reg)); 
    regval |= mask;
    pokereg((dword *) (0xffffc010+reg), regval); /* enable irq 2 */

}
#else
    pokereg((dword *) 0xffffc010, 0x00070000); /* enable irq 2 */
#endif
#endif
    return(TRUE);
}

void ks_restore_interrupts(void)
{
  volatile int dummy = 1;
}

#else
/* ********************************************************************   */

/* EXTERNAL DATA                                                         */
/* When interrupt N (n = 0-KS_NUM_INTS-1) comes through we will call the */
/* routine rtip_isr_strategy[N](rtip_args[N]);                           */
extern RTIPINTFN_POINTER rtip_isr_strategy[KS_NUM_INTS];
extern int KS_FAR rtip_args[KS_NUM_INTS];
#if (INCLUDE_TASK_ISRS)
extern PIFACE KS_FAR rtip_irq_iface[KS_NUM_INTS];
extern RTIPINTFN_POINTER rtip_isr_interrupt[KS_NUM_INTS];
#endif
extern int KS_FAR in_irq;


/* ********************************************************************   */
/* REGISTER DEFINITIONS                                                   */
/* ********************************************************************   */
/* install the interrupt vector                                           */
/****** Interrupt Controller Registers *****                              */
#define MR8259A     0x21        /* interrupt controller 1 */
#define IR8259A     0x20
#define MR8259B     0xA1        /* interrupt controller 2 */
#define IR8259B     0xA0

/****** 8259 REGISTER DEFINITIONS *****  */
#define EOI     0x20        /* end of interrupt */
#define RIRR    0x0a        /* read interrupt request register */

/* ********************************************************************   */
/* GETVECT, SETVECT                                                       */
/* ********************************************************************   */
#if (RTKERNELRISC)
RTKIRQDescriptor oldint[KS_NUM_INTS];

#else
KS_INTFN_POINTER(oldint[KS_NUM_INTS]);
#endif

#if (defined(MC68K))
/* Dispatch the interrupt      */
void interrupt_switcher(void)
{
#if (MRI)
   asm(  "  OrI      #0700h,SR",
         "  Move.L   D0,-(A7)",
         "  AndI.L   #00000000h,D0",
         "  Move.W   10(A7),D0",
         "  MoveM.L  A0-A6/D1-D7,-(A7)",
         "  LsR.W    #2,D0",
         "  Move.L   D0,-(A7)",
         "  Bsr.W    _ks_dispatch_interrupt",
         "  AddQ.L   #4,A7",
         "  MoveM.L  (A7)+,A0-A6/D1-D7",
         "  Move.L   (A7)+,D0",
         "  RTE" );
#else
#error: Please implement the above code for your compiler
#endif
}
#endif

/* ********************************************************************   */
/* DISPATCH INTERRUPTS                                                    */
/* ********************************************************************   */
/* Dispatch the interrupt                                                 */
void ks_dispatch_interrupt(int irq)
{
    in_irq++;   /* track that we are in interrupt service routine */

#if (INCLUDE_TASK_ISRS)
    if (rtip_irq_iface[irq])                      /* Signal this iface */
    {
       if (rtip_isr_interrupt[irq])                   /* If it exists then call */
          rtip_isr_interrupt[irq](rtip_args[irq]);    /* special driver  */
                                                  /* interrupt entry code   */

        ks_invoke_interrupt(rtip_irq_iface[irq]); /* the iface interrupt  */
                                                  /* Task will call       */
                                                  /* the strategy routine */
    }
    else
#endif
    {
       if (rtip_isr_strategy[irq])
          rtip_isr_strategy[irq](rtip_args[irq]);
    }
    /* Disable interrupts so we IRET with interrupts disabled.. This
       allows the stack swap to occur */
    ks_disable();

    ks_clear_isr(irq);
    in_irq--;   /* track that we are left interrupt service routine */
}


#if (!defined(MC68K))
KS_INTFN_DECLARE(rtip_c_isr_0)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(0);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_1)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(1);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_2)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(2);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_3)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(3);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_4)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(4);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_5)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(5);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_6)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(6);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_7)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(7);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_8)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(8);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_9)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(9);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_10)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(10);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_11)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(11);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_12)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(12);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_13)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(13);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_14)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(14);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}
KS_INTFN_DECLARE(rtip_c_isr_15)
{
    #include "msprolog.h"       /* Prolog for microsoft PM comiler */
    KS_ENTER_ISR();
    ks_dispatch_interrupt(15);
    KS_EXIT_ISR();
    #include "msepilog.h"       /* Epilog for microsoft PM comiler */
}

#if (KS_NUM_INTS>16)
KS_INTFN_DECLARE(rtip_c_isr_16)
{
    KS_ENTER_ISR();
    ks_dispatch_interrupt(16);
    KS_EXIT_ISR();
}                 
#endif

#if (KS_NUM_INTS>17)
KS_INTFN_DECLARE(rtip_c_isr_17)
{
    KS_ENTER_ISR();
    ks_dispatch_interrupt(17);
    KS_EXIT_ISR();
}                 
#endif

#if (KS_NUM_INTS>18)
KS_INTFN_DECLARE(rtip_c_isr_18)
{
    KS_ENTER_ISR();
    ks_dispatch_interrupt(18);
    KS_EXIT_ISR();
}                 
#endif

#if (KS_NUM_INTS>19)
KS_INTFN_DECLARE(rtip_c_isr_19)
{
    KS_ENTER_ISR();
    ks_dispatch_interrupt(19);
    KS_EXIT_ISR();
}                 
#endif

#if (KS_NUM_INTS>20)
KS_INTFN_DECLARE(rtip_c_isr_20)
{
    KS_ENTER_ISR();
    ks_dispatch_interrupt(20);
    KS_EXIT_ISR();
}                 
#endif

#if (KS_NUM_INTS > 21)
#error Too many interrupts. Make more interrupt stubs.
#endif

/* ********************************************************************   */
/* intfn_array (pointers to top level interrupt service routines)         */
/* ********************************************************************   */
#if (KS_USE_ASM_INTERRUPTS)
RTIP_CDECL(void rtip_a_isr_0(void);)
RTIP_CDECL(void rtip_a_isr_1(void);)
RTIP_CDECL(void rtip_a_isr_2(void);)
RTIP_CDECL(void rtip_a_isr_3(void);)
RTIP_CDECL(void rtip_a_isr_4(void);)
RTIP_CDECL(void rtip_a_isr_5(void);)
RTIP_CDECL(void rtip_a_isr_6(void);)
RTIP_CDECL(void rtip_a_isr_7(void);)
RTIP_CDECL(void rtip_a_isr_8(void);)
RTIP_CDECL(void rtip_a_isr_9(void);)
RTIP_CDECL(void rtip_a_isr_10(void);)
RTIP_CDECL(void rtip_a_isr_11(void);)
RTIP_CDECL(void rtip_a_isr_12(void);)
RTIP_CDECL(void rtip_a_isr_13(void);)
RTIP_CDECL(void rtip_a_isr_14(void);)
RTIP_CDECL(void rtip_a_isr_15(void);)

KS_INTFN_POINTER (intfn_array[KS_NUM_INTS]) =
{ 
    rtip_a_isr_0, rtip_a_isr_1, rtip_a_isr_2, rtip_a_isr_3,
    rtip_a_isr_4, rtip_a_isr_5, rtip_a_isr_6, rtip_a_isr_7,
#if (KS_NUM_INTS>8)
    rtip_a_isr_8, rtip_a_isr_9,
    rtip_a_isr_10, rtip_a_isr_11, rtip_a_isr_12, rtip_a_isr_13,
    rtip_a_isr_14, rtip_a_isr_15
#endif
    };
#if (KS_NUM_INTS>16)
#error Make more asm interrupt routines, or increase number of hooks in arry
#endif
#else
/* Initialize an array of these functions   */
KS_INTFN_POINTER(intfn_array[KS_NUM_INTS]) =
{ 
    rtip_c_isr_0,rtip_c_isr_1,rtip_c_isr_2,rtip_c_isr_3,
    rtip_c_isr_4,rtip_c_isr_5,rtip_c_isr_6,rtip_c_isr_7,
    rtip_c_isr_8,rtip_c_isr_9,rtip_c_isr_10,rtip_c_isr_11,
    rtip_c_isr_12,rtip_c_isr_13,rtip_c_isr_14,rtip_c_isr_15
#if (KS_NUM_INTS>16)
    ,rtip_c_isr_16
#endif
#if (KS_NUM_INTS>17)
    ,rtip_c_isr_17
#endif
#if (KS_NUM_INTS>18)
    ,rtip_c_isr_18
#endif
#if (KS_NUM_INTS>19)
    ,rtip_c_isr_19
#endif
#if (KS_NUM_INTS>20)
    ,rtip_c_isr_20
#endif
#if (KS_NUM_INTS>21)
#error Make more initializers to intfn_array[] (osint.c).
#endif
    };
#endif
#endif      /* !MC68K */

/* ********************************************************************    */
/* HOOK/RESTORE INTERRUPT                                                  */
/* ********************************************************************    */
/* ks_hook_interrupt() - hook interrupt                                    */
/*                                                                         */
/*   This is called by device drivers to install their interrupt service   */
/*   routines in the interrupt vector table and enable the inerrupts. The  */
/*   routine takes the hardware interrupt number and the address of the    */
/*   interrupt handler. In the PC based reference port the handler is      */
/*   installed in the interrupt table and the irq is enabled through the   */
/*   8259.                                                                 */
/*                                                                         */
/*   Returns nothing                                                       */
/*                                                                         */
BOOLEAN ks_hook_interrupt(int irq, PFVOID piface, RTIPINTFN_POINTER c_strategy, RTIPINTFN_POINTER c_interrupt, int c_arg)
{
#if (!RTKERNELRISC )
int vector_no;
#endif
#if (!defined(MC68K))
KS_INTFN_POINTER(isr_func);
#endif

#if (!INCLUDE_TASK_ISRS)
    ARGSUSED_PVOID(piface);
    ARGSUSED_PVOID(c_interrupt);
#endif

    if (irq > (KS_NUM_INTS-1))
        return(FALSE);             

    ks_disable();

    /* Save the function to call and the argument; this will be used
       by ks_dispatch_interrupt */
#if (INCLUDE_TASK_ISRS)
    /* If an interface is provided then we will wake up the interrupt    */
    /* dispatch task assigned to this task                               */
    rtip_irq_iface[irq] = piface;   /* Signal this iface if non null */
    if (piface)
    {
        ((PIFACE)piface)->irq_no = irq; /* The interupt task passes this  */
                                        /* to the Interrupt service routine   */
        ks_invoke_interrupt(piface);    /* Wake up the interrupt task to start  */

    }
    rtip_isr_interrupt[irq] = c_interrupt;  /* This is usually null unless  */
                                        /* the driver has to do special    */
                                        /* processing to assure interrupts */
                                        /* won't be rearmed                */
#endif
    rtip_isr_strategy[irq] = c_strategy;
    rtip_args[irq] = c_arg;

#if (!defined(MC68K))
    isr_func = intfn_array[irq];
#endif

#if (!defined(MC68K)   && !RTKERNELRISC )
    /* map the interrupt number to a position in the int table   */
    if ( irq > 7)
        vector_no = 0x70 + ( irq - 8);
    else
        vector_no =  irq + 8;
#endif
#if (defined(MC68K))
    /* get (and save) the current interrupt vector   */
    oldint[irq] = rtip_getvect (irq);
    /* Install the vector. This assumes one adapter for now       */
    rtip_setvect (irq, interrupt_switcher);

#elif (RTKERNELRISC)
    RTKSaveIRQHandlerFar(irq,&oldint[irq]);
    RTKSetIRQHandler(irq, (IRQHandler) isr_func);
    RTKSetIRQStack(irq, 1024);
#endif 

    ks_enable();

#if (!defined(MC68K))
    /* mask on the interrupt 8259. pc specific   */
    ks_mask_isr_on(irq);
    /* clear any stray interrupts   */
    ks_clear_isr(irq);
#endif

    return(TRUE);
}

/* ********************************************************************   */
/* ks_restore_interrupt() - restore interrupt vector                      */
/*                                                                        */
/*   Restores routines in the interrupt vector table to their origional   */
/*   values before ks_hook_interrupt was called.                          */
/*   This routine is called before program is exited.                     */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */
void ks_restore_interrupts(void)
{  
#if (!RTKERNELRISC )
int irq;
#endif
#if (!RTKERNELRISC)
int vector_no;
#endif
KS_INTFN_POINTER(isr_func);

#if (RTKERNELRISC || LL386 || defined(DJGPP))
    /* RTKERNEL 32 automatically restores all modified ISR's on exit   */
    return;
#else

    for (irq = 0; irq < KS_NUM_INTS; irq++)
    {
        if (oldint[irq])
        {
            /* map the interrupt number to a position in the int table   */
#            if (defined(MC68K))
                isr_func = oldint[irq];
                rtip_setvect (irq, isr_func);
#            else
                if ( irq > 7)
                    vector_no = 0x70 + ( irq - 8);
                else
                    vector_no =  irq + 8;
#            endif

#            if (RTKERNELRISC)
                RTKRestoreIRQHandlerFar(irq, &oldint[irq]);
#           endif
        }
    }
#endif  
}


#if (!defined(MC68K))
/* ********************************************************************   */
/* TURN ON/OFF INTERRUPT                                                  */
/* ********************************************************************   */
/* turn on the interrupt thru 8259 interrupt controller                   */
void ks_mask_isr_on(int irq)
{
    if ( irq > 7)      /* if using second int controller */
    {
        /* Mask in the slave   */
       OUTBYTE(MR8259B, INBYTE(MR8259B) & ~(1 << ( irq - 8)));
       /* Enable IRQ 2 on the master  */
       OUTBYTE (MR8259A, INBYTE(MR8259A) & ~(1 << 2));
    }
    else
    {
       OUTBYTE (MR8259A, INBYTE(MR8259A) & ~(1 << irq));
    }
}

/* turn off the interrupt thru 8259 interrupt controller   */
void ks_mask_isr_off(int irq)
{
    if ( irq > 7)      /* if using second int controller */
    {
       OUTBYTE(MR8259B, INBYTE(MR8259B) | (1 << ( irq - 8)));
    }
    else
    {
       OUTBYTE (MR8259A, INBYTE(MR8259A) | (1 << irq));
    }
}

/* clear any stray interupts or acknowledge to interrupt controller   */
void ks_clear_isr(int irq)
{
    if ( irq > 7)
        OUTBYTE (IR8259B, EOI);
    OUTBYTE (IR8259A, EOI);
}
#endif  /* !MC68K && !defined(SEGMC16) */
#endif  /* EBSMC860EXCLUDEOSINT, NORTEL, TM1 etc */


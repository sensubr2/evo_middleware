/*                                                                      */
/* OSENV.C - OS PORTING functions                                       */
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
/*      to the different compilers and hardware platforms               */


#include "osenv.h"
#include "ostype.h"
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"
#include "ebs.h"
#include "rtip.h"


/* ********************************************************************   */
/* MEASURE INTERRUPT LATENCY (test code only - no need to port)           */
/* ********************************************************************   */
/* test code to pulse a pin on LPT1, COM1, and/or COM2                    */
/* when interrupts are enabled or disabled; this should be set            */
/* to 0 during normal operation                                           */
#define TEST_INT_LATENCY 0      /* turn on to test interrupt latency; */
                                /* High C/C++ users may have problems if 1   */

#if (TEST_INT_LATENCY)
#define SIGNAL_COM1 0           /* set if want to strobe pin 1 of COM1 */
#define SIGNAL_COM2 0           /* set if want to strobe pin 1 of COM1 */
#define SIGNAL_LPT1 1           /* set if want to strobe pin 1 of LPT1 */

/* Set these according to your hardware settings   */
#define COM1_IO_BASE 0x3f8
#define COM2_IO_BASE 0x2f8
#define LPT1_IO_BASE 0x3bc

#define MASK_INT_FLAG 0x0200

#define DO_LATENCY_SIGNAL() pulse_latency_signal() 

void pulse_latency_signal(void) 
{
#if (SIGNAL_COM1)
    OUTBYTE(COM1_IO_BASE+4, 0x03); 
    OUTBYTE(COM1_IO_BASE+4, 0x00);
#endif 
#if (SIGNAL_COM2)
    OUTBYTE(COM2_IO_BASE+4, 0x03); 
    OUTBYTE(COM2_IO_BASE+4, 0x00);
#endif 
#if (SIGNAL_LPT1)
    OUTBYTE(LPT1_IO_BASE+2, 0x0d); 
    OUTBYTE(LPT1_IO_BASE+2, 0x0c);
#endif 
}
#endif      /* TEST_INT_LATENCY */

#if INCLUDE_DRIVER_IO
  /* ********************************************************************   */
  /* ASSEMBLY I/O                                                           */
  /* ********************************************************************   */
  #define ASSEMBLY_IO 0       /* do C versions of device driver I/O  */
                              /* DO NOT CHANGE   */
#endif                          

/* ********************************************************************   */
/* LONG WORD ALIGN                                                        */
/* ********************************************************************   */
/* NOTE: POWERPC: LONG_2_WARRAY and WARRAY_2_LONG are implemented as macros 
         in osenv.h */ 

#if (LONG_W_ALLIGN)
/* Move two shorts into a long. Shorts are not long aligned   */
#ifndef WARRAY_2_LONG
unsigned long WARRAY_2_LONG(unsigned short  *x)
{
unsigned long l;
    tc_movebytes((unsigned char *)&l, (PFBYTE)x, 4);
    return(l);
}
#endif

/* Move a long into two shorts. Shorts are not long aligned   */
void LONG_2_WARRAY(unsigned short  *to, unsigned long val)
{
    tc_movebytes((PFBYTE)to, (unsigned char *)&val, 4);
}

#else
    #error Please implement LONG_2_WARRAY and WARRAY_2_LONG in OSENV.C
#endif


#if (defined(TX39))

/* TX39 - This routine writes a byte to IO space and then flushes to force   */
/* the byte out on the bus                                                   */
#define __wbflush()   \
  asm volatile(       \
    "nop\n"           \
    "sync\n"          \
    "nop\n"           \
    "1: bc0f 1b\n"    \
    "nop\n"           \
  )

void tx39_outbyte(volatile unsigned char *to, byte v)
{
    (*(volatile unsigned char *) (to)) = v;
    __wbflush();
}

#endif

#if INCLUDE_DRIVER_IO
/* Seger defines di as a C macro which interferes with the inline asm   */
/* ********************************************************************   */
/* I/O ROUTINES                                                           */
/* ********************************************************************   */
/* tbd: rep move simulated in 'C'                                         */
void insw(IOADDRESS ioaddr, PFWORD dst, int n)
{
#if (!ASSEMBLY_IO)
    while (n--)
        *dst++ = (word)INWORD(ioaddr);
#endif

}

void insb(IOADDRESS ioaddr, PFBYTE dst, int n)
{
#if (!ASSEMBLY_IO)
    while (n--)
        *dst++ = INBYTE(ioaddr);
#else
static word near s,o,_n, _i;
__asm {
pushf
cli
}
    _n = (word)n;
    _i = ioaddr;

    s = (word)_FP_SEG(dst);
    o = (word)_FP_OFF(dst);

__asm {
    pop ax              /* get flags back into ax */
    push    es
    push    di
    push    cx
    push    dx
    mov     dx, ds:_i
    mov     es, ds:s
    mov     di, ds:o
    mov     cx, ds:_n
    push ax             /* put flags back */
    popf
    cld
    rep     insb
    pop     dx
    pop     cx
    pop     di
    pop     es

}
#endif

}

void outsw(IOADDRESS ioaddr, PFWORD src, int n)
{
#if (!ASSEMBLY_IO)
    while (n--)
        OUTWORD(ioaddr, *src++);
#endif
}

void outsb(IOADDRESS ioaddr, PFBYTE src, int n)
{
#if (!ASSEMBLY_IO)
    while (n--)
        OUTBYTE(ioaddr, *src++);
#else
static word near s,o,_n,_i;
__asm {
pushf
cli
}
_n = (word)n;
_i = ioaddr;

s = (word)_FP_SEG(src);
o = (word)_FP_OFF(src)  ;
__asm {
    pop ax              /* get flags back into ax */
    push    es
    push    cx
    push    dx
    push    ds
    push    si
    mov     dx, ds:_i
    mov     cx, ds:_n
    mov     si, ds:o
    mov     ds, ds:s
    push ax             /* put flags back */
    popf
    cld
    rep     outsb
    pop     si
    pop     ds
    pop     dx
    pop     cx
    pop     es
}
#endif
}

/* ********************************************************************   */
/* SLOW DOWN I/O (used for fast machines, i.e. a Pentium)                 */
/* ********************************************************************   */
void io_delay(void)     /*__fn__*/
{
#if (defined(AT_MOTHERBOARD))
    /* read the NMI Status Register - this delays ~1 usec;   */
    /* PC specific                                           */
    INBYTE(0x61);
#endif
}
#endif /* INCLUDE_DRIVER_IO */

/* ********************************************************************   */
/* MEMORY ADDRESS CONVERSION ROUTINES                                     */
/* ********************************************************************   */
/* ********************************************************************   */
/* ***********************                                                */
/*  !!!!!!!!!!!!!!!!!!!! N    O    T   E    !!!!!!!!!!!!!!!!!!!!!!!!!!    */
/* *** These routines are only needed to support shared memory support    */
/* *** use by some of the drivers                                         */

#if (INCLUDE_ED || USE_PCVID_OUTPUT || INCLUDE_LANCE || INCLUDE_RTLANCE || INCLUDE_PCMCIA || defined(INCLUDE_ERTFS))

/* Take the address of a pointer, (virt) and a physical address 
   (0xd0000) and map in 64 k  */
int phys_to_virtual(PFBYTE * virt, unsigned long phys)
{
#if (defined(ECOS))
    *virt = (PFBYTE) phys;

#elif (EBSMC860MEM)
    *virt = (PFBYTE) phys;

#else
#error Implement phys_to_virtual
#endif

    return(1);
}

unsigned long kvtop(PFBYTE p)
{
dword l;
dword l2;

#if (EBSMC860MEM)
    l = (dword) p;

#elif (ECOS)
    l = (dword) p;

#else

#error Implement kvtophys

#endif
    return(l);
}
#endif   /* INCLUDE_ED or INCLUDE_LANCE or INCLUDE_PCMCIA */

#if (DOS_REAL_MODE)
/****** Interrupt Controller Registers *****  */
#define MR8259A     0x21    /* interrupt controller 1 */
#define IR8259A     0x20
#define MR8259B     0xA1    /* interrupt controller 2 */
#define IR8259B     0xA0

/****** 8259 REGISTER DEFINITIONS *****  */
#define EOI     0x20        /* end of interrupt */
#define RIRR    0x0a        /* read interrupt request register */

int os_irqtov(int irq)
{
    if ( irq > 7) {
        return (0x70 + (irq - 8));
    }
    return (irq + 8);
}

void os_setvect(int vector_no, OS_ISR_POINTER isr_func)
{
    _dos_setvect(vector_no, isr_func);
}

void os_savevect(int vector_no, OS_ISR_SAVE *vect)
{
    *vect = (OS_ISR_SAVE)_dos_getvect(vector_no);
}

void os_restorevect(int vector_no, OS_ISR_SAVE *vect)
{
    _dos_setvect(vector_no, *vect);
}

void os_mask_isr_on(int irq)
{
    if ( irq > 7) {
    OUTBYTE (MR8259B, INBYTE(MR8259B) & ~(1 << ( irq - 8)));
        return;
    } 
    OUTBYTE (MR8259A, INBYTE(MR8259A) & ~(1 << irq));
}

void os_mask_isr_off(int irq)
{
    if ( irq > 7) {
        OUTBYTE (MR8259B, INBYTE(MR8259B) | (1 << ( irq - 8)));
        return;
    }
    OUTBYTE (MR8259A, INBYTE(MR8259A) | (1 << irq));
}

void os_clear_isr(int irq)
{
    if ( irq > 7) {
        OUTBYTE (IR8259B, EOI);
    }
    OUTBYTE (IR8259A, EOI);
}

#elif (!defined(_UCOS))

int  os_irqtov(int irq) {return(irq);}
void os_setvect(int vector_no, OS_ISR_POINTER isr_func) 
{
    ARGSUSED_INT(vector_no);
    ARGSUSED_PVOID(isr_func);
}
void os_savevect(int vector_no, OS_ISR_SAVE *vect) 
{
    ARGSUSED_INT(vector_no);
    ARGSUSED_PVOID(vect);
}
void os_restorevect(int vector_no, OS_ISR_SAVE *vect) 
{
    ARGSUSED_INT(vector_no);
    ARGSUSED_PVOID(vect);
}
void os_mask_isr_on(int irq) {ARGSUSED_INT(irq);}
void os_mask_isr_off(int irq) {ARGSUSED_INT(irq);}
void os_clear_isr(int irq) {ARGSUSED_INT(irq);}
#endif


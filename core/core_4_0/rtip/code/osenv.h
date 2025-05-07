/*                                                                        */
/* osenv.h                                                                */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright EBSnet Inc , 1993,1994,1995                                */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*                                                                        */
/*    Module description:                                                 */
/*        This file contains macros which must be tailored to the         */
/*        compiler and hardware                                           */
/*
** Required cpu specific and compiler specific macros are implemented in 
** xnet\osenv.h
** 
**
**                         PROCESSOR CONFIGURATION                       **
** const      - How to define constants; usually const but provides
**                    ability to turn constant declarations off
**                    (see rtipcons.c)
** KS_LITTLE_ENDIAN - Now obsolete: endian-ness is resolved automatically
** tc_memset       - If these three macros are defined they override the
**                   definitions of them in tools.c and inlines.h. They
**                   effect performance considerably andneed to be
**                   optimized. We call compiler supplied string functions
**                   assuming those are optimal.
** tc_movebytes
** tc_comparen
** LONG_W_ALLIGN   - Set to 1 if longs must be aligned on 4 byte boundaries.
**                   This is required on many risc processors such as MIPS
**                   and powerPC. 
** Note:  If LONG_W_ALLIGN is 1 two macros WARRAY_2_LONG and 
** LONG_2_WARRAY are needed. Sample implementations are supplied
** but shoud be optimized.
** WARRAY_2_LONG   - This macro takes the address of two shorts  (non long 
**                   alligned) and converts them to a long (in native bytes
**                   order).
** LONG_WARRAY     - This macro takes a long and moves it to a non long alligned
**                   array of words (in native byte order)
** INLINE_SUPPORT  - Set this to one if your compiler supports inlining, other
**                   wise set it to zero. The default is 1.
** INLINE          - If INLINE_SUPPORT is 1 you must set this to your
**                   compiler's inline modifiers. The default is __inline.
**           - This macro specifies how to declare far memory
**                   for Intel platforms
** USE_MEM_MAPPED_IO - This macro defines whether platform uses memory
**                   mapped I/O
*
**                         PROCESSOR CONFIGURATION                       **
** OUTBYTE         - Output a byte
** OUTWORD         - Output a word
** INBYTE          - Input a byte
** INWORD          - Input a word
**
*/

#ifndef __OS_ENV__
#define __OS_ENV__ 1

/*********************************************************************/
/* names of our port ...NDS Implementation                           */
/*********************************************************************/
#if (defined(_ICC))
  #define TP3ST20			      /* using TP3 processor and ST20 compiler */
#endif
#define _UCOS			                            /* using uC/OS kernel  */
/*********************************************************************/

#ifdef _UCOS
	#define INCLUDE_DRIVER_IO  0   /* omit Driver i/o macros/functions */
#else
	#define INCLUDE_DRIVER_IO  1   /* omit Driver i/o macros/functions */
#endif


/* include for memset, memcpy, fmemset, fmemcpy etc   */
/* *******************************************************************   */
/* constant definition                                                   */
/* *******************************************************************   */
#define const const


/* *******************************************************************   */
/* *******************************************************************   */
/* OS SPECIFIC DEFINITIONS                                               */
/* *******************************************************************   */
/* *******************************************************************   */

#if (defined(MC68K))
/* ********************************************************************   */
/* MC68K - Motorola 68K                                                   */
/* ********************************************************************   */
#define LONG_W_ALLIGN       0    /* If 1 longs must be on 4 byte boundaries */
#define SHORT_W_ALLIGN      0    /* If 1 shorts must be on 2 byte boundaries */

#define INLINE_SUPPORT      0    /* If 1 compiler supports inline */
#define INLINE
#define USE_MEM_MAPPED_IO   1   /* Use memory mapped IO */
#define _cdecl                  /* no cdecl */

#elif (defined(ECOS))
/* ********************************************************************   */
/*  Cygnus GNU with ECC                                                   */
/* ********************************************************************   */
#define _cdecl

/* =============PROCESSOR CONFIGURATION  ===============   */

#if (defined(MN10300))
#define LONG_W_ALLIGN       1    /* longs must be on 4 byte boundaries */
#define SHORT_W_ALLIGN      1    /* If 1 shorts must be on 2 byte boundaries */
#define USE_MEM_MAPPED_IO   1   /* Use memory mapped IO */
#elif (defined(SPARCLITE))
#define LONG_W_ALLIGN       1    /* longs must be on 4 byte boundaries */
#define SHORT_W_ALLIGN      1    /* If 1 shorts must be on 2 byte boundaries */
#define USE_MEM_MAPPED_IO   1   /* Use memory mapped IO */
#elif (defined(ECOS_POWERPC))
#define LONG_W_ALLIGN       1    /* longs must be on 4 byte boundaries */
#define SHORT_W_ALLIGN      1    /* If 1 shorts must be on 2 byte boundaries */
#define USE_MEM_MAPPED_IO   1   /* Use memory mapped IO */
#elif (defined(TX39))
#define LONG_W_ALLIGN       1    /* longs must be on 4 byte boundaries */
#define SHORT_W_ALLIGN      1    /* If 1 shorts must be on 2 byte boundaries */
#define USE_MEM_MAPPED_IO   1   /* Use memory mapped IO */

#if (JMRTX3904)
/* Settings for the Toshiba JMR3904 eval board   */

/* Note: The Toshiba has virtual memory. The following memory mapped regions
   are defined in virtual space. The physical addresses are in the 
   adjacent comment field */
#define JMRTX3904_ISA_IO_BASE                   0xB1000000 /* 0x11000000 */
#define JMRTX3904_ISA_MEM_BASE                  0xB0000000 /* 0x10000000 */
#define JMRTX3904_ISA_CONTROLLER_BASE           0xB2000000 /* 0x12000000 */
/* Offsets in the ISA IO space   */
#define JMRTX3904_ETHER_ADDRESS                 0xB1000280
#define JMRTX3904_UART_ADDRESS                  0xB10003F8
#define JMRTX3904_PCMCIA_ADDRESS                0xB10003E0
#define JMRTX3904_SMC91C9X_ADDRESS              0xB1000300  /* An SMC Card in the PCMCIA Slot */
#define JMRTX3904_ISA_ATA_PRIMARY_IO_ADDRESS    0xB1000170

#define ISA_BUS_CLOCK *(volatile unsigned char *) 0xb2100000
#define JMRTX3904_ISA_INDEXREG                  0xB1000398
#define JMRTX3904_ISA_DATAREG                   0xB1000399


/* IRQ vector numbers. These are the IRQ's as they are presented to the 
   JMRTX3904. The ISA bus interrupt numbers are in the adjacent comment field */

#define JMRTX3904_IRQ_UART              5   /* IRQ4 */
#define JMRTX3904_IRQ_ETHER             2   /* IRQ9 */
#define JMRTX3904_IRQ_PCMCIA            4   /* IRQ5 */
#define JMRTX3904_ISA_ATA_PRIMARY_IRQ   4 /* PCMCIA ISA interrupt */

#endif /* JMRTX3904 */

#else
#error -- Please define long_w_allign and mem mapped IO
#endif
#define INLINE_SUPPORT      0    /* gnu does not support inline */
#define INLINE  inline           /* compiler specific inline modifier */



/* NOTE: the gnu library versions of memset, memcpy and memcmp aren't 
   reliable so we use our own (i.e. tc_memset, tc_movebytes and tc_comparen -
   NOTE: this is done by not defining tc_memset, tc_movebyte and tc_comparen */

#elif (defined(TP3ST20))
#define LONG_W_ALLIGN       1    /* If 1 longs must be on 4 byte boundaries */
#define INLINE_SUPPORT      1    /* If 1 compiler supports inline */
#define INLINE				__inline
#define USE_MEM_MAPPED_IO   0   /* don't use memory mapped IO */

#else	
#error: Please define processor environment

#endif  /* end of ifs */

/* ********************************************************************   */


/* *******************************************************************   */
/* ********************************************************************  */
/* FAR MEMORY and MEMORY MOVE definitions                                */
/* *******************************************************************   */
/* ********************************************************************  */
#if (defined(MC68K) || defined(DJGPP) || defined(SEG_IAR))
#define far
#define tc_memset(A,B,C)    memset((A), (B), (C))
#define tc_movebytes(A,B,C) memcpy((A), (B), (C))
#define tc_comparen(A,B,C)  (memcmp((A), (B), (C))==0)

#elif (defined(ECOS))
#define tc_memset(A,B,C)    memset((A), (B), (C))
#define tc_movebytes(A,B,C) memcpy((A), (B), (C))
#define tc_comparen(A,B,C)  (memcmp((A), (B), (C))==0)

#elif (defined(TP3ST20))
#define tc_memset(A,B,C)    memset((A), (B), (size_t)(C))
#define tc_movebytes(A,B,C) memcpy((A), (B), (size_t)(C))
#define tc_comparen(A,B,C)  (memcmp((A), (B), (size_t)(C))==0)
#else
#error Define memory addressing environment here.
#endif

/* *******************************************************************   */
/* ********************************************************************  */
/* LONG WORD ALLIGNED                                                    */
/* *******************************************************************   */
/* ********************************************************************  */
#if (LONG_W_ALLIGN)
/* Move and compare 4 bytes   */
#define tc_mv4(A,B,C)  tc_movebytes((A), (B), 4)
#define tc_cmp4(A,B,C) (tc_comparen((A), (B), 4))
unsigned long WARRAY_2_LONG(unsigned short  *X);
void  LONG_2_WARRAY(unsigned short  *TO,unsigned long FR);

#else   /* Not long w alligned */

#define tc_mv4(A,B,C)        (*((PFDWORD)(A))  =  *((PFDWORD)(B)))
#define tc_cmp4(A,B,C)       (*((PFDWORD)(A)) ==  *((PFDWORD)(B)))
#define WARRAY_2_LONG(X)     *((unsigned long  *)X)
#define LONG_2_WARRAY(TO,FR) *((unsigned long  *)TO) = FR

#endif      /* LONG_W_ALLIGN else */

#if INCLUDE_DRIVER_IO
/* *******************************************************************   */
/* ********************************************************************  */
/* MEMORY MAPPED I/O                                                     */
/* *******************************************************************   */
/* ********************************************************************  */
#ifndef USE_MEM_MAPPED_IO
#error: Please define USE_MEM_MAPPED_IO
#endif

#if (USE_MEM_MAPPED_IO)
typedef volatile unsigned char * IOADDRESS; /* Memory mapped IO */
#else
typedef unsigned short IOADDRESS;   /* IO mapped IO */
#endif

#endif /* INCLUDE_DRIVER_IO */

/* *******************************************************************   */
/* ********************************************************************  */
/* USE ASCII LIBRARY FOR STRING FUNCTIONS                                */
/* *******************************************************************   */
/* ********************************************************************  */
#define KS_USE_ASCII_LIB 1

/* *******************************************************************   */
/* ********************************************************************  */
/* ARGSUSED (keep compiler happy macros)                                 */
/* *******************************************************************   */
/* ********************************************************************  */

/* the ARGSUSED_PVOID and ARGSUSED_INT macros are used throughout        */
/* the code where parameters are passed which are never used             */
/* (many times due to turning off pieces of code via INCLUDE_xxx);       */
/* to keep the compiler from compaining about an unreferenced parameter; */
#define ARGSUSED_NOTHING 1      /* ARGSUSED_ macros go away */
#define ARGSUSED_ASSIGN  2      /* ARGSUSED_ macros do assignments */
#define ARGSUSED_FUNC    3      /* ARGSUSED_ macros call function */

#define KS_ARGSUSED ARGSUSED_FUNC	/* was set to ARGSUSED_ASSIGN */    /* you may want to modify this */

/* DO NOT CHANGE: change ARGSUSED instead   */
#if (KS_ARGSUSED == ARGSUSED_NOTHING)
#define ARGSUSED_PVOID(p)   
#define ARGSUSED_INT(i)     
#elif (KS_ARGSUSED == ARGSUSED_ASSIGN)
#define ARGSUSED_PVOID(x)  x=x;
#define ARGSUSED_INT(x)    x=x;
#elif (KS_ARGSUSED == ARGSUSED_FUNC)
#define ARGSUSED_PVOID(x)  argsused_pvoid((PFVOID)x);
#define ARGSUSED_INT(x)    argsused_int((int)x);
#else
#error: KS_ARGUSED must be defined in osenv.h
#endif

#if INCLUDE_DRIVER_IO
/* *******************************************************************   */
/* ********************************************************************  */
/* I/O MACROS                                                            */
/* *******************************************************************   */
/* ********************************************************************  */
/* Rep in and rep out routines. The code is in osenv.c, only needed
   by device drivers. */
void insw(IOADDRESS ioaddr, unsigned short  * dst, int n);
void insb(IOADDRESS ioaddr, unsigned char  * dst, int n);
void outsw(IOADDRESS ioaddr, unsigned short  * src, int n);
void outsb(IOADDRESS ioaddr, unsigned char  * src, int n);

#if (USE_MEM_MAPPED_IO)
#if (defined(TX39))
/* TX39 mips requires a flush after we write a byte   */
void tx39_outbyte(volatile unsigned char *to, unsigned char v);
#define OUTBYTE(ADD, VAL) tx39_outbyte((ADD),(VAL))
#else
#define OUTBYTE(ADD, VAL) (*(volatile unsigned char *) (ADD)) = (unsigned char)(VAL)
#endif
#define OUTWORD(ADD, VAL) (*(volatile unsigned short *)(ADD)) = (unsigned short)(VAL)
#define INBYTE(ADD)       (*(volatile unsigned char *) (ADD))
#define INWORD(ADD)       (*(volatile unsigned short *)(ADD))

#else
#define OUTBYTE(ADD, VAL) _outp((unsigned short) (ADD), (int) (VAL) )
#define OUTWORD(ADD, VAL) _outpw((unsigned short) (ADD), (unsigned) (VAL) )
#define INBYTE(ADD)       (unsigned char)(_inp((unsigned short)(ADD))) 
#define INWORD(ADD)       (unsigned short)(_inpw((unsigned short)(ADD)))
#endif

#endif /* INCLUDE_DRIVER_IO */


#define DOS_REAL_MODE 0

#if (DOS_REAL_MODE)
typedef void (interrupt far *OS_ISR_POINTER)(void);
typedef OS_ISR_POINTER OS_ISR_SAVE;

#else
typedef void ( *OS_ISR_POINTER)(void);
typedef OS_ISR_POINTER OS_ISR_SAVE;

#endif 

#if (DOS_REAL_MODE)    
int  os_irqtov(int irq);
void os_setvect(int vector_no, OS_ISR_POINTER isr_func);
void os_savevect(int vector_no, OS_ISR_SAVE *vect);
void os_restorevect(int vector_no, OS_ISR_SAVE *vect);
#elif (!defined(_UCOS))
void os_mask_isr_on(int irq);
void os_mask_isr_off(int irq);
void os_clear_isr(int irq);
#endif 

#endif  /* __OS_ENV__ */



                             

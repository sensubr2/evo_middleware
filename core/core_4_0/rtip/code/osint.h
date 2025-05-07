/*                                                                        */
/* osint.h                                                                */
/*                                                                        */
/*   EBS - RTIP                                                           */
/*                                                                        */
/*   Copyright ebsnet Inc., 1993,1994,1995,1996                           */
/*   All rights reserved.                                                 */
/*   This code may not be redistributed in source or linkable object form */
/*   without the consent of its author.                                   */
/*                                                                        */
/*                                                                        */
/*    Module description:                                                 */
/*         This file contains macros and defines related to interrupts    */
/*         It must be modified to support the kernel/cpu/compiler         */
/*   Date                    Supported Kernel     #define to enable       */
/*                                                                        */
/*                                                                        */

/* Porting issues for this file:
**
** INTERRUPT       - Set this equal to your compilers interrupt modifier. If
**                   there is no special interrupt modifier leave it blank
**                   (eg: #define INTERRUPT)
**
** Interrupt service prolog & epilogue routines macros:
**
** KS_INTFN_DECLARE(x)     - Interrupt function declaration. where X is the
**                         - function.
** KS_INTFN_POINTER(x)     - Pointer to interrupt function.
** 
** KS_ISRSV_DECLARE(x)
**
** KS_ISRSV_POINTER(x)      - Pointer to structure or type used to save an
**                                old ISR when a user ISR is hooked
**
** KS_USE_ASM_INTERRUPTS   - If 1 then all interrupts are in 'C' and vectors
**                           are hooked follwoing the conventions in interrupt.c
**
**
** Interrupt service prolog & epilogue routines macros:
** KS_ENTER_ISR()          - Interrupt service routine prolog. Most kernels
**                         - must be told when an interrupt service routine
**                         - is entered, this macro is invoked to do so.
** KS_EXIT_ISR()           - Interrupt service routine epilog. Most kernels
**                         - must be told when an interrupt service routine
**                         - is left, this macro is invoked to do so.
** 
**
**/

/* NDS implementation does not require interrupt support */
#if (defined(_UCOS) || defined(EBSMC860EXCLUDEOSINT))
/* Define things just to get it to compile   */
#define INTERRUPT     /* Function interrupt modifier */
#define KS_INTFN_DECLARE(x) void x(void)
#define KS_INTFN_POINTER(x) void (*x)(void)
#define KS_ISRSV_DECLARE(x)
#define KS_ISRSV_POINTER(x)

#define KS_USE_ASM_INTERRUPTS 0


#define KS_ENTER_ISR()      /* No ISR ENTER/EXIT pair needed */
#define KS_EXIT_ISR()

#define INCLUDE_TASK_ISRS 0

/* Note: The rest of this file is excluded.   */


#else


/* ********************************************************************   */
/* INTERRUPT                                                              */
/* ********************************************************************   */
#if (defined(MC68K))
/* =============PROCESSOR CONFIGURATION  ===============   */
#if (defined(MC68K))
#define INTERRUPT           /* Function interrupt modifier */
#else
#define INTERRUPT interrupt  /* Function interrupt modifier */
#endif

#elif (defined(GNU))
#define INTERRUPT

#elif (defined(ECOS))
#define INTERRUPT

#else
    #error: Please define compiler INTERRUPT Modifier here (OSINT.H).
#endif  /* ifdef _MSC_VER  or borland */

/* Highest interrupt number to be hooked + 1 (since starts with 0)   */
#if (defined(MC68K))
#define KS_NUM_INTS 256     /* 0-255 may be hooked */

#elif (defined(AT_MOTHERBOARD))
#define KS_NUM_INTS 16      /* 0-15 may be hooked */

#elif (defined(ECOS))
#if (ECOS_POWERPC)
#define KS_NUM_INTS 58
#else
#define KS_NUM_INTS 16      /* Not sure */
#endif

#else
#error Please define KS_NUM_INTS for your system.
#endif

/* ********************************************************************   */
/* INTERRUPT DECLARATION                                                  */
/* ********************************************************************   */
#if (ECOS)
#define KS_INTFN_DECLARE(x)   void x(void)
#define KS_INTFN_POINTER(x)   void *x
#define KS_ISRSV_DECLARE(x)
#define KS_ISRSV_POINTER(x)
#define KS_USE_ASM_INTERRUPTS 0
#define INCLUDE_TASK_ISRS 0
#define KS_ENTER_ISR()
#define KS_EXIT_ISR()

#else
#error Please define interrupt system here (i.e. KS_INTFN_DECLARE, KS_INTFN_POINTER,
#error        KS_ISRSV_DECLARE, KS_USE_ASM_INTERRUPTS, KS_ENTER_ISR and KS_EXIT_ISR)
#endif

#endif /* (!EBSMC860EXCLUDEOSINT) */

/*********************************************************************
	Project:		XTV
	Module:			XTVFS
	File:       portkern.h
	Last changed by $Author: Dkharito $
	$Modtime: 4/30/03 7:37p $
	$Revision: 2 $
	$History: portkern.h $
 * 
 * *****************  Version 2  *****************
 * User: Dkharito     Date: 5/05/03    Time: 8:42p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/include
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 4/28/03    Time: 8:36p
 * Created in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/include
 * needed for pvr1
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 9/25/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/INC
 * Task id
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 6/22/01    Time: 1:03p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/INC
 * NDS-XTV - MSky855 : Disc conflict - Green Screen
 * problem: FAT spoiling
 * fix:
 * #define OS_CLAIM_DRIVE_IO(X)    ks_claim_drive_io(0);
 * #define OS_RELEASE_DRIVE_IO(X)  ks_release_drive_io(0);
**********************************************************************/ 
//
// portkern.h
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
//        This file contains macros and prototypes that are kernel specific.  
//        See also portkern.c
//  

#if (defined(PLUS))
#include <nucleus.h>
#define KS_TASK_HANDLE      NU_TASK *
#elif (defined(POLLOS) || defined(NO_TASK_VAR))
#define KS_TASK_HANDLE      int
#else
#define KS_TASK_HANDLE      unsigned long
#endif


#define IS_386_PM 0
// ********************************************************************
/* BORLAND, MICROSOFT, WATCOM, and HIGHC                                  */
// ********************************************************************

/* Simplify test of if we're using microsoft 8.0 + in protected mode */
#define IS_MS_PM   0
#ifdef _MSC_VER
#undef IS_MS_PM
#define IS_MS_PM   ( (_MSC_VER >= 800) && (_M_IX86 >= 300) )
#endif

/* Simplify test of if we're using Borland + in protected mode */
#define IS_BCC_PM 0
#if (defined(__BORLANDC__))
#ifdef __WIN32__
#undef IS_BCC_PM
#define IS_BCC_PM 1
#endif
#endif

/* Simplify test of if we're using Watcom in protected mode */
#define IS_WC_PM 0
#if (defined(__WATCOMC__))
#ifdef __386__
#undef IS_WC_PM
#define IS_WC_PM 1
#endif
#endif


#if (IS_MS_PM || IS_BCC_PM | IS_WC_PM)
#undef IS_386_PM
#define IS_386_PM 1
#endif

#if (defined(__BORLANDC__) || defined(_MSC_VER) || defined(__WATCOMC__))
#include <dos.h>
#if (!IS_386_PM)
#include <bios.h>
#endif
#include <conio.h>
#endif


// constant definition
// *******************************************************************
#define KS_CONSTANT const

/* =============PROCESSOR CONFIGURATION  =============== */
#define KS_LITTLE_ENDIAN  0      /* 1 is an intel byte order 0 is motorolla */
 #define KS_FAR  /*               Use this if there is no far data */
/* #define KS_FAR far */
/* #define FLAT_ADDRESSING  1     Use this if non segmented architecture */
#define FLAT_ADDRESSING 1

#if (IS_386_PM)
#undef KS_FAR
#undef FLAT_ADDRESSING
#define KS_FAR
#define FLAT_ADDRESSING 1
#endif

// ********************************************************************
// TYPES
// ********************************************************************
/*
**             ** Typedefs that wont need changing          ** 
** byte            - Unsigned char
** word            - Unsigned short
** dword           - Unsigned long
** BOOLEAN         - int
*/

#define TRUE  1                 // Don't change
#define FALSE 0                 // Don't change
/*
typedef unsigned char byte;     // Don't change
typedef unsigned short word;    // Don't change
typedef unsigned long dword;    // Don't change
*/
#if (!defined(UCOS))
typedef int  BOOLEAN;           // Don't change
#endif


// *******************************************************************
// ********************************************************************
// DERIVED TYPES 
// *******************************************************************
// ********************************************************************

/* Derived types. These are derived from the values above and
   should not be changed */
typedef unsigned char  KS_FAR *				PFBYTE;
typedef int   KS_FAR *						PFINT;
typedef unsigned short  KS_FAR *			PFWORD;
typedef long  KS_FAR *						PFLONG;
typedef unsigned long KS_FAR *				PFDWORD;
typedef char  KS_FAR *						PFCHAR;
typedef void  KS_FAR *						PFVOID;
typedef KS_CONSTANT char  KS_FAR *			PFCCHAR;
typedef KS_CONSTANT unsigned char  KS_FAR * PFCBYTE;

#if (defined(RTPX))
#include <rtpx.h>
#define KS_TASK_HANDLE      TASK
#endif

#if (defined(UCOS))
#include    "ix86l.h"
#include    "os_cfg.h"
#include    "\software\ucos\source\ucos.h"
#define KS_TASK_HANDLE      byte
#endif





BOOLEAN ks_resource_init(void);

#if (!defined(POLLOS))
/* POLLED MODE DOESN'T NEED SEMAPHORES */
void ks_claim_logdrive(int driveno);
void ks_release_logdrive(int driveno);
void ks_claim_fscritical(void);
void ks_release_fscritical(void);
void ks_claim_drive_io(int driveno);
void ks_release_drive_io(int driveno);
#endif

void ks_clear_floppy_signal(void);
void ks_set_floppy_signal(void);
BOOLEAN ks_test_floppy_signal(unsigned short ticks);
void ks_clear_ide_signal(int controller);
void ks_set_ide_signal(int controller);
BOOLEAN ks_test_ide_signal(int controller, unsigned short timeout);
unsigned long ks_get_ticks(void);
unsigned short ks_ticks_p_sec(void);
unsigned short ks_msec_p_tick();
void ks_sleep(unsigned short no_ticks);
int phys_to_virtual(PFBYTE * virt, unsigned long phys);

#if (defined(POLLOS))
/* POLLED MODE DOESN'T NEED SEMAPHORES */
#define OS_FS_ENTER()
#define OS_FS_EXIT()
#define OS_CLAIM_LOGDRIVE(X)
#define OS_RELEASE_LOGDRIVE(X)
#define OS_CLAIM_FSCRITICAL()
#define OS_RELEASE_FSCRITICAL()
#define OS_CLAIM_DRIVE_IO(X)
#define OS_RELEASE_DRIVE_IO(X)
#else
#define OS_FS_ENTER()
#define OS_FS_EXIT()
/* #define OS_CLAIM_LOGDRIVE(X)    ks_claim_logdrive(X); */
#define OS_CLAIM_LOGDRIVE(X)    ks_claim_logdrive(0);	/* only one disk */
/*#define OS_RELEASE_LOGDRIVE(X)  ks_release_logdrive(X); */
#define OS_RELEASE_LOGDRIVE(X)  ks_release_logdrive(0);
#define OS_CLAIM_FSCRITICAL()   ks_claim_fscritical();
#define OS_RELEASE_FSCRITICAL() ks_release_fscritical();
#define OS_CLAIM_DRIVE_IO(X)    ks_claim_drive_io(0);
#define OS_RELEASE_DRIVE_IO(X)  ks_release_drive_io(0);
/*
#define OS_CLAIM_DRIVE_IO(X)    ks_claim_drive_io(X);
#define OS_RELEASE_DRIVE_IO(X)  ks_release_drive_io(X);
*/
#endif

/* Defined in portkern.c */
void ks_enable(void);
void ks_disable(void);


void aos_exit(void);



/*********************************************************************
	Project:		XTV
	Module:			XTVFS
	File:       portkern.h
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	$History: portkern.h $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:56p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:19p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/Inc
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 11/28/01   Time: 7:02p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 11/26/01   Time: 9:52a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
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
#ifndef PORTKERN_H
#define PORTKERN_H

#define KS_TASK_HANDLE      unsigned long

// constant definition
// *******************************************************************
#define KS_CONSTANT const

/* =============PROCESSOR CONFIGURATION  =============== */
#define KS_LITTLE_ENDIAN  0      /* 1 is an intel byte order 0 is motorolla */
#define KS_FAR  
#define FLAT_ADDRESSING 1

// ********************************************************************
// TYPES
// ********************************************************************
/*
**             ** Typedefs that wont need changing          ** 
** byte            - Unsigned char
** word            - Unsigned short
** dword           - Unsigned long
** int         - int
*/

#define TRUE  1                 // Don't change
#define FALSE 0                 // Don't change
/*
typedef unsigned char byte;     // Don't change
typedef unsigned short word;    // Don't change
typedef unsigned long dword;    // Don't change
*/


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

int ks_resource_init(void);

#if (!defined(POLLOS))
/* POLLED MODE DOESN'T NEED SEMAPHORES */
void ks_claim_logdrive(int driveno);
void ks_release_logdrive(int driveno);
void ks_claim_fscritical(void);
void ks_release_fscritical(void);
void ks_claim_drive_io(int driveno);
void ks_release_drive_io(int driveno);
#endif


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


#endif	/* PORTKERN_H */






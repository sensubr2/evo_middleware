/*********************************************************************
	Project:		XTV
	Module:			XTVFS
	File:       xtvfsport.h (previous name: portkern.h)
	Last changed by $Author: Szak $
	$Modtime: 11/24/03 16:29 $
	$Revision: 20 $

**********************************************************************/
/**/
/* xtvfsport.h*/
/**/
/*   EBS - ERTFS*/
/**/
/*   Copyright EBS Inc , 1993,1994,1995*/
/*   All rights reserved.*/
/*   This code may not be redistributed in source or linkable object form*/
/*   without the consent of its author.*/
/**/
/**/
/*    Module description:*/
/*        This file contains macros and prototypes that are kernel specific.*/
/*        See also portkern.c*/
/**/
#ifndef PORTKERN_H
#define PORTKERN_H

#define KS_TASK_HANDLE      unsigned long
#define BAD_TASK_HANDLE		(KS_TASK_HANDLE)(-1)
/* constant definition*/
/* ********************************************************************/
#define KS_CONSTANT const


/* *********************************************************************/
/* TYPES*/
/* *********************************************************************/
#ifndef TRUE
#define TRUE  1                 /* Don't change*/
#define FALSE 0                 /* Don't change*/
#endif


/* ********************************************************************/
/* *********************************************************************/
/* DERIVED TYPES*/
/* ********************************************************************/
/* *********************************************************************/

/* Derived types. These are derived from the values above and
   should not be changed */
typedef unsigned char   *             PFBYTE;
typedef int    *                      PFINT;
typedef unsigned short   *            PFWORD;
typedef long   *                      PFLONG;
typedef unsigned long  *              PFDWORD;
typedef char   *                      PFCHAR;
typedef void   *                      PFVOID;
typedef KS_CONSTANT char   *          PFCCHAR;
typedef KS_CONSTANT unsigned char   * PFCBYTE;

int ks_resource_init(void);
/*Managing the fat access*/
void ks_claim_loglpart(int lpart_index);
void ks_release_loglpart(int lpart_index);
/*Managing critical area access*/
void ks_claim_fscritical(void);
void ks_release_fscritical(void);
/*Managing physical disk access*/
void ks_claim_drive_io(int diskno);
void ks_release_drive_io(int diskno);
int ks_claim_drive_io_lazy(int diskno);

#define OS_FS_ENTER()
#define OS_FS_EXIT()

#define OS_CLAIM_LOG_LPART(X)    ks_claim_loglpart(X); 
#define OS_RELEASE_LOG_LPART(X)  ks_release_loglpart(X);
#define OS_CLAIM_FSCRITICAL()   ks_claim_fscritical();
#define OS_RELEASE_FSCRITICAL() ks_release_fscritical();
#define OS_CLAIM_DRIVE_IO(X)    ks_claim_drive_io(X);
#define OS_RELEASE_DRIVE_IO(X)  ks_release_drive_io(X);


#endif	/* PORTKERN_H */







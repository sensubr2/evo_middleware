/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsadvtests.h
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*  Changed             : 15/06/05 by Yoram Sabban
*
*  Description         : Building blocks for file system testing purposes.
*                        This h file is splited from the "fstests.h" file, in order to
*                        match the splitting of the "fstests.c" file to 3 parts.
*                        The origin file is taken from the version 3.10d in VSS.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 2 $$Author: Ysabban $$Date: 8/29/05 5:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc/fsadvtests.h $Author: SWaksman
*$Date: 8/29/05 5:34p $Modtime:
*$Revision: 2 $Workfile:
*$History: fsadvtests.h $ 	File history, VSS format
 * 
 * *****************  Version 2  *****************
 * User: Ysabban      Date: 8/29/05    Time: 5:34p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 1  *****************
 * User: Ysabban      Date: 6/21/05    Time: 10:06a
 * Created in $/XTV/XTVHarmonizer/HarmG4/Target/HARMONIZER/inc
 * Addition of the Harmonizer G4 to the VSS.
 * 
 * *****************  Version  *****************
 * User: SWaksman       Date: 30/07/01    Time: 2:16p
 * Updated in $/XTV
 * Added new file header style

*******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */
#include "xtvfsapi.h"

/********************************************************************\
\ DEFINITIONS
\********************************************************************/
typedef short            file_Type;

#define DATA			0x0001
#define MPEG			0x0002
#define LOOPING			0x0004

/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*Section A - Function For Testing Procedures :*/

/*========================================================================*/
XTVFSSTATUS FSTests_MulCreRenaRem(file_Type type, int step);
/*
\Description : #13 . Handle multiple file creation, renaming and removing.
                     data file or mpeg file, step 1-4
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GetDirStruct(char *path,int withdots,char sub);
/*
\Description : #14 . Get directory structure as tree
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_FillDisk(long howmanytimes, int size_to_fill);
/*
\Description : #15 . Rewriting disk many times (howmanytimes) by a requested size (size_to_fill).
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_CreateFiles(long numberoffiles,file_Type type,int close);
/*
\Description : #18 . Create overloaded amount of files, for error 
                     respond checking
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_InvalidHandle(char actiontype,int invalid_handle);
/*
\Description : #19 . Invalid handle treating.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_MultipleThreads(int step);
/*
\Description : #23 . Multiple file managing.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_AllocationTest(char *filename,int numofallocations,XI64* sizeofblock,long *allocated);
/*
\Description : #28 . Allocate space for mpeg recording and check the 
                     allocation by comparing.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_MPEGStreamWrite(char *filename,unsigned long user_blocksize,int sleeptime,int numofwritings,char *whichBuffer);
/*
\Description : #29 . Simulate MPEG stream writing.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,XI64* offset,unsigned long user_blocksize,char *whichBuffer);
/*
\Description : #30 . Check the simulating of the MPEG stream recording by 
                     simulating of playing it.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XTVFSSTATUS FSTests_FillDisk_by_percent(int percent_to_fill);
/*
\Description : #63 . Rewriting disk by percentage of percent_to_fill
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/* power state functions */
#ifdef HARM_POWER_STATE_SUPPORT

/*========================================================================*/
XTVFSSTATUS FSTests_PowerStateScriptParser(
				char			*script,
				char			*driveName,		/* "a" */
				long			delayed_millisecs		/* in milliseconds between each operation. */
				); 
/*
\Description : #205 . Runs a user script of set & get power states.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

#endif /* HARM_POWER_STATE_SUPPORT */


/* Section B - Internal service functions */

/*---------------------------------------------------------------------------*/
long StreamWriting(char *buffer,XULONG lba,long size);
/*
  \Function StreamWriting
  \Description: Stub stream writing function
  \Parameters: 
	_in_	buffer	- The buffer to be written on disk.
	_in_	lba		- The Logical Block Address on disk.
	_in_	size	- The size in bytes.
  \Returns: Long.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
long StreamReading(char *buffer,XULONG lba,long size);
/*
  \Function StreamReading
  \Description: Stub stream reading function
  \Parameters:
	_out_	buffer	- The buffer to be written on disk.
	_in_	lba		- The Logical Block Address on disk.
	_in_	size	- The size in bytes.
  \Returns: Long.
\*---------------------------------------------------------------------------*/



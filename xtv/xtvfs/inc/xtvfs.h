/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			xtvfs.h
  Author:		Semion Zak, Ofer Ben-Eliyahu

  Description:  xtvfs internal header.

  ===========================================================================
  VSS file:    $Workfile: xtvfs.h $    $Revision: 36 $
  VSS last change:    $Author: Obeneliy $    $Date: 25/01/04 10:20 $    $Modtime: 25/01/04 10:20 $
  
\*****************************************************************************/

#ifndef H_XTVFS
#define H_XTVFS

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdarg.h>

/* project include files */
#include "xtvfsapi.h"
#include "xtvfs_common.h"
#include "xtvfs_config.h"
#include "xdat.h"
#include "xsector.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* I am not ready to get rid of this stuff yet SZ */
/*#ifdef XTVFS_DEFINE_BYTE*/
typedef unsigned char   byte;
typedef unsigned short  word;
#ifdef ENABLE_LP64_SUPPORT
typedef unsigned int   dword;
#else
typedef unsigned long   dword;
#endif

/*#endif*/
#define INVALID_HANDLE_INT  (-1)
#define INVALID_HANDLE      ((unsigned long) INVALID_HANDLE_INT)
#define INVALID_LBA         ((LBA) INVALID_HANDLE_INT)
#define INVALID_CLUSTER     (INVALID_HANDLE)

#ifndef	CRITICAL_TIME
#define CRITICAL_TIME 1000          /* 1 sec */
#endif	/*CRITICAL_TIME*/

#ifndef IO_TIME_TH
#define IO_TIME_TH    500 /* mSec */ /* I/O time T/H. If I/O takes more than this time, and error msg is printed to the log */
#endif

#ifndef _NT1X_ 
#define _NT1X_        0
#endif

/* Macros to convert 3 or 6 digits number to string */
/* take upper triada of 6 decimals*/
#define UP3(a)				(a / 1000)
/* take lower triada of 6 decimals */
#define LOW3(a)				(a % 1000)
/* divide triada on digits */
#define NUM_TO_STR_3(a)			(char)('0' + (a / 100)), (char)('0' + ((a % 100) / 10)), (char)('0' + (a % 10)),
/* divide 6 decimals on digits */
#define NUM_TO_STR_6(a)			NUM_TO_STR_3(UP3(a)) NUM_TO_STR_3(LOW3(a))
#define ASSERT_ERROR(condition) XDEBUG_ASSERT(condition); XERR_GO(condition)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#if (_NT1X_ == 100)
unsigned long _cdecl DbgPrint(const char* Format, ... );
#define XDBG_Printf DbgPrint
#else
void XDBG_Printf( const char *format, ...);
#endif


XTVFSSTATUS XTVFS_Report_XDAT(	XDAT_TEST test,	XDAT_LOG_LEVEL level,	char *format,	...);
/*!<
  \Description: Use this routine to print XDAT resluts.
  \Parameters:
	\- test : in,  test number for XDAT engine
	\- level : in,  level number for XDAT engine
	\- format,...   : in, formatted string.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetMaxBlocksToRemove (xtvfsFile handle, XULONG *pMaxSectorOffset);
/*!<
  \Description: 
  \Parameters:
	\- filename : in, stream filename
	\- handle	: in, handle to the pfile
	\- pMaxSectorOffset : out, size of sectors to chop after BOF, if needed this 
				  parameter is being overwrite by the least offset_block - pfile->fptr_range
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
int isXtvfsWriteProtectEnable(void);
/*!<
  \Description: enable/disable write protect mode
  \Parameters:
      \- enable		 : in,  new state
  \Returns: 1 if write protected
\*===========================================================================*/

/*===========================================================================*/

void XtvFsUnInit(void);
/*!<
  \Description: Set XTVFS initialized indication to not initialized.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/ 
void XtvFsSemUnInit(void);
/*!<
  \Description: Set XTVFS semaphores initialized indication to not initialized.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/ 
void Reinit(void);
/*!<
  \Description: Re-Init the XTVFS.
  \Parameters: 
  \Returns: None.
\*===========================================================================*/ 
int XtvFsInitialised(void);
/*!<
  \Description: Returns the indication whether the XTVFS has initialized or not.
  \Parameters:  None.
  \Returns: 0 if not initialized, other if initialized.
\*===========================================================================*/ 
int pc_valid_sfn(char *filename);
/*!<
  \Description: Validated the specified filename is a valid short file name
  \Parameters:  
	\- File name.
  \Returns: 0 if not valid, other if valid.
\*===========================================================================*/ 
unsigned long XtvCurrentTime(void);
/*!<
  \Description: Returns the current time.
  \Parameters:  None.
  \Returns: Current time (in msec).
\*===========================================================================*/ 
XTVFSSTATUS GetSizeWithoutLoc(xtvfsFile handle, XI64* size);
/*!<
  \Description: Gets the size of the specified file (stream or data), without locking the XTVFS.
  \Parameters:  
	\- handle : in,  Handle to the file.
	\- size   : out, Size of the file (in Bytes).
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/ 
XTVFSSTATUS StreamAllocate(int handle, XI64* requestedOffset, XULONG* pallocationStart,
								XSECTOR* plbaStart, XULONG* numAlocatedSectors);
/*!<
   \Description:  Allocate clusters to a stream file according to offset. 
 The allocation is not necessarily contiguous and may be composed of number of chunks.
 In this case, this function allocates only the first chunk and should be called again to complete the allocation.
 
   \Parameters: 
	   \- handle		 : in : the file handle
	   \- requestedOffset		 : in : write offset in bytes. Must be bigger than or equal to Total Written Bytes
								(see xtvfsapi.h for definition).
	   \- pallocationStart: out :sector offset of the last contiguous allocation.
			 Explanation: This function may allocate a collection of non contiguous areas. This output
			 parameter is used by the caller for caching purposes. It indicates the beginning of the last chunk.
	   \- plbaStart			 : out : LBA of the allocation start
	   \- pnumAlocatedSectors: out : number of Alocated Sectors of the current contiguous allocation.
	   Like pallocationStart, this parameter is also required for caching purposes.
   \Returns: XTVFSSTATUS
\*===========================================================================*/ 
XTVFSSTATUS CalculateAllocationSize(XI64* offset, XULONG maxOffsetInSectors, 
					XULONG sectorsInMinAllocation, XI64* numbytes, XULONG *poffsetInSectors);

/*!<
  \Description: Calculates required allocation Size for write operation at 'offset'
  This function should only be called when the offset is beyond EOF.
  The returned numbytes will always be a in whole allocation units according to sectorsInMinAllocation.
  \Parameters: 
      \- offset					: in : write offset, bytes
      \- maxOffsetInSectors	: in : Max Offset of the file for write in sectors
      \- sectorsInMinAllocation : in : count of sectors In Minimal Allocation
      \- numbytes				: out: Count of bytes necessary to allocate for write.
      \- poffsetInSectors		: out: write offset in sectors
  \Returns: XTVFSSTATUS
\*===========================================================================*/ 
XTVFSSTATUS ReadWithoutLoc(xtvfsFile handle,char *buffer,int numbytes, int* pbytesRead);
/*!<
  \Description: Reads numbytes number of bytes from the specified file and save the read data
                in a memory buffer.
  \Parameters:  
      \- handle     : in , File handle. 
      \- buffer     : out, Pointer to buffer in memory to read to.
	  \- numbytes   : in,  Number of bytes to read. 
	  \- pbytesRead : out, Number of read bytes.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/ 
XTVFSSTATUS WriteWithoutLoc(xtvfsFile handle, char *buffer, int numbytes_to_write, int numbytes_for_fsize, int* pbytesWritten);
/*!<
  \Description: Writes numbytes number of bytes from the specified memory buffer to a specified
                 file. The real content to write is numbytes_for_fsize but actually numbytes_to_write will be written.
                 This is useful for writing aligned numbytes but changing fsize according the real content.
  \Parameters:  
      \- handle     : in , File handle. 
      \- buffer     : in,  Pointer to buffer in memory to write from. should contain at least numbytes_to_write.
	  \- numbytes_to_write   : in,  Number of bytes to write.
	  \- numbytes_for_fsize   : in,  Number of bytes with the real content. This will influence fptr and also
	  	  	  	  	  	  	  	  	  FSize (if writing in the end of the file). should be <= numbytes_to_write.	  							.
	  \- pbytesRead : out, Number of written bytes.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
int XtvHDPowerReady(int driveno);

int timePassed (unsigned long refTime, unsigned long duration, unsigned long *passedTime);
/*!<
  \Description: Checks if duration amount of time has passed from the refference time.
  \Parameters:  
	\- refTime    : in,  Refference time.
	\- duration   : in,  The time duration that should pass.
	\- passedTime : out, The actual passed time.
  \Returns: 1 if time has passed, 0 if not.
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
void XtvfsEventNotify(char* PpartPath, XTVFS_EVENT event);
/*!<
  \Description: Notify all registered observers about the event
  \Parameters: 
      \- PpartPath : in, the ppart name of the event
      \- event     : in, the event flag
  \Returns: None
\*---------------------------------------------------------------------------*/

void XtvfsSetState(int ppartno,XTVFS_STATE state);
/*===========================================================================*/
void XTVFS_ObserverUnRegisterAll(void);
/*!<
  \Description: Unregister all Observers of XTVFS. They stops receiving XTVFS events notifications.
\*===========================================================================*/

/* ask XTVFS to stop call callback on every power state change */
void XTVFS_DetachAllPowerObservers(void);

/*---------------------------------------------------------------------------*/
void XBIT_FreeBitMap(void);
/*!<
  \Description: free XBIT bitmap resources 
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
XTVFSSTATUS BindAndMountInternalDisk(int performMount) ;
/*!<
  \Description: Binds And Mounts the internal disk. 
  \Parameters:  performMount,   FALSE -  does not perform mount
								TRUE  - Performs Mount 
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsGetPpartno(char *device_name, int * ppartno);
/*!<
  \Description: Retrievs the ppartno by the device name. 
  \Parameters:
	  \- device_name	:in, the name of the device
      \- ppartno		:out, physical partition number. 

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsGetDeviceName(int ppartno, unsigned int buffer_size,  char * device_name);
/*!<
  \Description: Retrievs the device name by the ppartno. 
  \Parameters:
      \- ppartno		:in, physical partition number. 
	  \- buffer size	:in, the size of the buffer that conatins the result.
	  \- device_name	:out, the name of the device

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSECTOR Divide64BitBy32(XSECTOR dividend  , XULONG divisor);
/*!<
  \Description: Divide a 64bit variable by a 32bit variable
  \Parameters:
        \- dividend         :dividend of the division
        \- divisor           :divisor of the division

  \Returns: the result of the division
                 if the dividend is bigger than MAX_DIVIDEND_64BIT  ( 2^44 ) returns 0
\*---------------------------------------------------------------------------*/


#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
void ResetDiskAccessCounter(int diskno);
/*!<
  \Description: Resets disk access counter. Should be called from any place the disk is accessed.
  \Parameters:  
		\- diskno : in, Drive number.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/

#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

#endif            /* H_XTVFS */















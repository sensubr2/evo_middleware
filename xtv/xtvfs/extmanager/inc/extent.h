/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			extent.h
  Author:		Semion Zak, Ofer Ben-Eliyahu

  Description:  Extent Interface for Stream file.

  ===========================================================================
  VSS file:    $Workfile: extent.h $    $Revision: 26 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 17:44 $    $Modtime: 7/29/04 14:00 $
  
\*****************************************************************************/

#ifndef H_EXTENT
#define H_EXTENT

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xsector.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define WRONG_HANDLE		((unsigned long)(-1))


typedef enum FileOpenFlag{                          /* Extent file open modes */
	WFOF_RegularWrite	= 0,               		/* Write which is not Truncate and not Append */
	WFOF_Truncate		= 1,                    /* Truncate (write) */
	WFOF_Append			= 2,                    /* Append   (write) */
	WFOF_Looping		= 4,                    /* Looping  (write) */
	WFOF_ReadOnly   	= 8                     /* Read Only(read)  */
} FILE_OPEN_FLAG;

/* For old extent version compatible (used by XTVFS_File.c) */
#define WriteFileOpenFlag  FileOpenFlag

#define WrongExtFileMemHandle(ExtFileMemHandle) \
		((ExtFileMemHandle < MIN_EXT_FILE_MEM_HANDLE) || (ExtFileMemHandle > MAX_EXT_FILE_MEM_HANDLE))


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void             ExtentInit(void);							
/*!<
  \Description: Extent subsystem initialization.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
XTVFSSTATUS     ExtSemInit(void);
/*!<
  \Description: Extent Semahpores initialization.
                Currently extent has only one semaphore, which defined in ExtIoOut.
				This function was used to define and init 2 internal semaphores (semaphore on
				extent files pool and semaphore on extent windows pool).
				This is not used in the present version of Extent.
				This function is empty, and remains for backward compatability with old versions
				of extent manager.
  \Parameters:  None.
  \Returns: XTVFS_SUCCEED (always).
\*===========================================================================*/
void            ExtInOutStart(void);
/*!<
  \Description: Extent In/Out Semahpores initialization.
                Create the In/Out semaphore, and init environment variables.
                
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
void            ExtentFinish(void);
/*!<
  \Description: Indicates Extent subsystem has finished its work. 
				Actually it allows the extent subsystem to be reinitialized (after format, for example)                
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
XTVFSSTATUS     ExtentFileOpen(char* StrFileName, FILE_OPEN_FLAG openFlag, 
								int *phandle, int context);
/* For old extent version compatible (used by XTVFS_File.c) */
#define         ExtentWriteFileOpen(A,B,C,D) ExtentFileOpen(A,B,C,D)
#define         ExtentReadFileOpen(A,C,D)    ExtentFileOpen(A,WFOF_ReadOnly,C,D)
/*!<
  \Description: Opens Extent file for recording (writing) and for playback (reading).
  \Parameters:
    \- fileName : in,  Stream file name.
	\- openFlag : in,  Extent file mode (Regular-Write, Read-Only, Append, Truncate, Looping)
	\- phandle  : out, Extent file handle (Extent file memory handle).
	\- context  : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS     ExtClose(xtvfsFile fileHandle);
/*!<
  \Description: Validates that the specified file is a stream and closes extent file
                 (opened for writing or for reading, using ExtentFileClose).
  \Parameters:
    \- fileHandle : in,  Stream file handle
	\- hard_close : in,  TRUE iff the file that the extent file is attached to is zombie.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS     ExtentFileClose(int ExtFileMemHandle);
/*!<
  \Description: Closes Extent file (opened for writing or for reading).
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS     ExtentFileDelete(char* fileName, int context);
/*!<
  \Description: Deletes the specified extent file. 
  \Parameters:
    \- fileName : in, Stream file name 
	\- context  : in, Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
void            ExtentFileRename(char* sourceFileName, char* destinationFileName); 
                                                                 /* Not Implemented */
/*!<
  \Description: Renames the specified extent file. 
  \Parameters:
    \- sourceFileName      : in, Source Stream file name 
	\- destinationFileName : in, Destination Stream file name
  \Returns: None.
\*===========================================================================*/
XTVFSSTATUS     ExtentAdd(unsigned int ExtFileMemHandle, unsigned long lbaOffset, XSECTOR	lbaStart,
					  unsigned long	size, int context);
/*!<
  \Description: Adds extent element to table in process of writing. If it adjacent to current existing
                extent expands the current, othervise adds new element. 
	            Only append is done (asserted, that extent is added to end of file, so parameter 
				lbaOffset is not used).
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool (returned by ExtentFileOpen))
	\- lbaOffset        : in, Offset in file of start of extent element (in sectors)
	\- lbaStart         : in, LBA on disk of start of extent element.
	\- size             : in, Size of new extent element (in sectors)
	\- context          : in, Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
unsigned long   ExtentSetSize(int extentHandle, unsigned long	size);
/*!<
  \Description: Sets the real absolute size of the stream file in the extent file. 
				Should be called by user in the end of stream file writing.
                XTVFS initiate setting real file size in extent when closing last write handle of stream file 
                and at first open of a stream file(in case the file wasn't closed properly .
				We assume that the difference is not big !!!!! (up to 2 stream clusters).
				!!! The size is absolute, i.e before any cut or divide actions !!!
  \Parameters:
    \- extentHandle : in, Extent file handle (index to the Extent files pool)
	\- size         : in, New (absolute) stream file size (in sectors)
  \Returns: Disk space used by the file (in sectors).
\*===========================================================================*/
XTVFSSTATUS     GetSizeFromExtentFile(char* name,XI64* size, int context);
/*!<
  \Description: Gets the Stream file size from the extent file (the original absolute size before
                any cut or divide actions)..
                Identifies the extent file by the Stream file name. 
  \Parameters:
    \- name    : in,  Stream file name.
	\- size    : out, The absolute Stream file size (in bytes)
	\- context : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
XTVFSSTATUS     ExtentGet(int ExtFileMemHandle, unsigned long lbaOffset, unsigned long*	psize,
			  int* pcurrentExtent, XSECTOR *plba, XSECTOR *pNextLba, int context);
/*!<
  \Description: Finds LBA and size of contiguous block corresponding to given file offset
  \Parameters:
    \- ExtFileMemHandle : in, Extent file memory handle (index to the Extent files pool)
    \- lbaOffset        : in,  Offset in file (in sectors) to search for.
	\- psize            : out, Size of contiguous block
	\- pcurrentExtent   : out, The nearest extent element number (in the current table) that its 
	                            offset is smaller or equal to the specified offset.
	\- plba             : out, LBA address of the specified offset.
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS     SetExtHandle(xtvfsFile fileHandle,  int extHandle);
/*!<
  \Description: Write the specified extent file memory handle to the Stream file PC_FILE
  \Parameters:
    \- fileHandle : in, Stream file handle
	\- extHandle  : in, Extent file handle (index to the extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS     GetExtHandle(xtvfsFile fileHandle, int * pextantHandle);
/*!<
  \Description: Get the extent file memory handle from the Stream file PC_FILE
  \Parameters:
    \- fileHandle : in,  Stream file handle
	\- extHandle  : out, Extent file handle (index to the extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS	    GetExtFileHandle(xtvfsFile fileHandle,  xtvfsFile *pextentHandle);
/*!<
  \Description: Get extent file handle (handle to disk) .
  \Parameters:
    \- fileHandle : in,  Stream file handle
	\- extHandle  : out, Extent disk file handle 
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XULONG          ExtentGetMinOffset(int ExtFileMemHandle);
/*!<
  \Description: Get minimum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file minimum offset (in sectors).
\*===========================================================================*/
XULONG          ExtentGetMaxOffset(int ExtFileMemHandle);
/*!<
  \Description: Get maximum offset to a stream file.
                (0 if stream file was not cut or divide, other if was cut or divide)
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
  \Returns: Stream file maximum offset (in sectors).
\*===========================================================================*/
int             ExtentActive(unsigned long cluster_no);
/*!<
  \Description: Indicates whether the specified lba is equal to the last extent in one of all the
                 extent windows in the extent windows pool (meaning the given lba is right next
				 to the current Stream EOF (assuming the window is the last window of the file,
				 so the last extent is the EOF Extent).
  \Parameters:
    \- lba : in, lba address on disk.
  \Returns: 1 if yes, 0 if not.
\*===========================================================================*/
XTVFSSTATUS     CalculateExtentCutHead(int ExtFileMemHandle, unsigned long size, 
								   unsigned long* sizeCut, int context);
/*!<
  \Description: Calculate the Cut point from the beginning of a stream file. 
  \Parameters:
    \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool).
	\- size             : in,  Absolute size to cut (starting from start of recording), in sectors.
	\- pnewStartLba     : out, LBA (address on disk) of the Stream file beginning after the cut
	\- sizeCut          : out, Relative size to cut (starting from the current beginning of the Stream file)
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
XSECTOR ExtentFileDevide(int ExtFileMemHandle, unsigned long size, char* fileName, int context);
/*!<
  \Description: Divides the extent file, copies beginning to new file.
                Also calculates the lba address of the last cluster of the divided part in 
				the stream file.
  \Parameters:
    \- ExtFileMemHandler : in,  Extent file memory handle (index to extent files pool).
	\- size              : in,  Relative size to be divided (in sectors) (starting from current beginning of the file)
	\- fileName          : in,  New Stream file name
	\- context           : in,  Context handle
  \Return the lba of last Stream block of the new extent file
\*===========================================================================*/

XTVFSSTATUS GetFileSizeByExtHandle(int ExtFileMemHandle,unsigned long *extent_file_size);
/*!<
  \Description: Get the real size of the stream file(Not absolute) corresponding to given extent memory handle.
  \Parameters:  
  \- ExtFileMemHandle :  in , handle of extent memory handle.
  \- extent_file_size :  out, real size according to extent(not absolute).
  \Returns: XTVFS_SUCCEED, or other if failed. 
\*===========================================================================*/
XTVFSSTATUS GetPpartNumberFromFileHandle(int handle,int *ppartno);
/*!<
  \Description: Returns the physical partition number from file handle.
   \Parameters:  
  \- handle  : in,  file handle.
  \- ppartno : out, physical partition number
  \Returns: XTVFS_SUCCEED, or XTVFS_ERROR if failed.
\*============================================================================*/
XTVFSSTATUS ExtentSetLastCluster(int extHandle, XULONG clno);
/*!<
\Description: Sets the last cluster of a file in the extent file. The cluster number
				must be of a cluster which was already allocated to the file.
\Parameters:  
	\- handle  : in,  file handle.
	\- ppartno : in,  The cluster number to set as the last cluster of the file.
\Returns: XTVFS_SUCCEED on success, XTVFS_ERROR if cluster clno is not in the current table
\pre:  The last extent table is current
\*============================================================================*/

XTVFSSTATUS ExtentSetMinOffsetForEmptyFile(int extHandle, const XI64 *xminOffsetBytes);
	/*!<
	\Description: Sets the minimum offset of a file in the extent file. 
				The file should be empty and has only one opened instance.
	\Parameters:  
		\- pstreaFile  : in,   Stream pfile.
		\- extHandle  : in,  extetnt file handle.
		\- minOffsetBytes : in,  The minimum offset to set, in bytes.
	\Returns: XTVFS_SUCCEED on success, XTVFS_ERROR if the file is not empty
	\pre:  The function acquire extetn semphore
	\*============================================================================*/


#endif  /* H_EXTENT */






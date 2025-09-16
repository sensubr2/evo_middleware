/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  	  @mainpage XTV File System API

      @image html NDSLogo.gif

  @section Document Information & Copyright

        Document title: XTV: XTV File System API   @n
        Document number: XTV-API-042 (Legacy no. XT-T042)     @n
        Issue: 10  @n
        Release date: March 2009 @n 
        Owner: Yigal Reiss  @n
        Author: Mordechai Brown   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2009. All rights reserved. @n@n

        @b This file and the information contained in it is confidential and the property of NDS Limited.
        The technologies herein may be the subject of patents pending and granted or other similar protection.
        This document must not be used for commercial purposes other than your own internal discussions, nor copied,
         disclosed, reproduced, stored in a retrieval stem, or transmitted in any form or by any means (electronic,
         mechanical, photocopying, recording, or otherwise), or otherwise used, whether in whole or in part except
         in accordance with the prior written agreement of NDS Limited.
        NDS Limited reserves the right to request the return of this document at any time and any copies thereto.
        NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

  @section Introduction
        This document describes the API provided by the XTV File System (XTVFS) 
		in a digital set-top box (STB) that supports XTV. The file system consists 
		of components that give the XTV STB the capability to manipulate video and 
		data files and directories, along with other file operations. 
		The XTVFS is a library of functions that support efficient audio, video, 
		and data exchange in the STB.

  @section References
  XT-T647	XTVFS Health Test Check @n
  XT-T064	XTV File System Low Level Interface

  @section Terms Terms and Definitions

    The following terms are used in this document.@n

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Term</b></TD>
      <TD ALIGN = "left"> <b>Definition</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DFS </TD>
      <TD ALIGN = "left"> Data file system </TD>
    </TR>
      <TR>
	  <TD ALIGN = "left"> direct I/O</TD>
	  <TD ALIGN = "left"> Mode of operation that performs the I/O directly to the media and not through caching buffers. 
	  Relevant mostly for Linux and uses the O_DIRECT flags in that case.</TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> FS </TD>
      <TD ALIGN = "left"> File system </TD>
    </TR>
    <TR>
	  <TD ALIGN = "left"> HD </TD>
	  <TD ALIGN = "left"> Hard disk </TD>
    </TR>
	<TR>
      <TD ALIGN = "left"> IO or I/O </TD>
      <TD ALIGN = "left"> Input/output </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> LBA </TD>
      <TD ALIGN = "left"> Logical block addressing </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> MBR </TD>
      <TD ALIGN = "left"> >>> TBD <<< </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> VFS </TD>
      <TD ALIGN = "left"> Video File System </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTV </TD>
      <TD ALIGN = "left"> eXtended TV </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTVFS </TD>
      <TD ALIGN = "left"> XTV File System </TD>
    </TR>
*/

/* End of Main Page */

/** @defgroup Introduction Introduction to the Interface */

/** @defgroup size_issues Size Related Issues */

/** @defgroup Return_Status_Defs Return Status Definitions */

/**	@defgroup File_Functions File Functions */

/** @defgroup Directory_Functions Directory Functions*/

/** @defgroup BIND_AND_MOUNT Bind and Mount Operations */

/** @defgroup General_File_System_Functions General File System Functions */

/**	@defgroup Power_State_Control Power State Control Functions */

/** @defgroup HD_HEALTH_TESTS HD Health Check Functions */


/** @addtogroup Introduction
@section Intro Preface
The XTV File System (XTVFS) supports standard file system operations as well as 
operations specifically designated for PVR functionality.
The XTVFS supports regular data files (see @ref DFS) as well as stream files 
(see @ref VFS). 
The different file types support different operations and behave differently in 
certain cases, as detailed in this document. The XTVFS API provides file, directory, and file system functionality. 
It also supports functions related to disk management and tests that are not related to file system operations.


@section DFS Data File System (DFS)
A file is created as a data file if it is not created in XFS_MODE_VFS mode and the file name does not have the suffix ".STR".
The DFS is based on the FAT-32 file system (although is not fully compliant). 
XTVFS provides functions such as Open, Create, Close, Read, Write (Get Position, Set Position, and Seek), 
Create Directory, Change Directory, and Remove Directory on data files.
The DFS works by managing a list of data blocks (clusters), determining which are free and which are chained together to create a file. 
The DFS also manages the directory data structure, which contains file attributes and the directory hierarchy.

@section VFS Video File System (VFS)
When a file is created, it is created as a stream file if it is opened in mode XFS_MODE_VFS 
and the file name has the suffix ".STR".
The VFS works in the same manner as the DFS with some important distinctions:
- The VFS manages disk allocation units (clusters) called V-blocks that are much larger than data allocation units.
- The VFS implements a mechanism for providing faster random access than is provided in the DFS.
- The VFS provides the means to delete parts of a stream file (whether from the beginning, middle, or end of the file), yet
maintaining the offset from the beginning of the file unchanged as a result of such an operation.


@section streaming_methods Streaming Methods

This section is relevant for stream files only.

XTVFS provides the play and record drivers with two methods for streaming data into and from a stream file.
It is not possible to use both methods alternately to record the same stream. 
However, it is possible to use different methods for different streams.

@note "Play and record drivers" in this context refer to any component responsible for the 
low level record and playback operations. Media Streamer is included in this definition. 

@subsection standard_api_method Streaming Method - Standard API
When using this method, the driver uses standard read and write operations to the file.
XTVFS must perform the read and write operations in an efficient manner. 
This includes performing direct I/O.
In order to perform efficiently, the following requirements are imposed on the 
record and play drivers when writing to a stream file (through XTVFS_Write) or 
when reading from a stream file (using XTVFS_Read):
-# The address of the memory buffer passed to the XTVFS in the read or write 
function must be a multiple of a sector.
-# The position in the file upon writing or reading, as well as the number of bytes to 
read or write must be a multiple of the sector size.

@note It may be assumed that the sector size is 512 bytes.


@subsection allocation_method Streaming Method - Allocation and Retrieving Blocks

During recording, the record driver requests XTVFS to allocate contiguous space on the disk.
XTVFS provides the logical address (LBA) for this contiguous block. The driver is responsible for writing 
the content of the recording to this address on the disk.
Once an allocation has been made, the area allocated is considered as part of the file. 
Since XTVFS is not involved in the write process, it does not know which part of the area was written into.
It is therefore the responsibility of the driver to notify XTVFS about the exact file size when record 
operation is completed, using the function XTVFS_SetSize. @n

During playback, the driver may play a specific position by calling XTVFS_GetContiguousAllocatedBlocks 
with the right offset.


@section file_manipulation Manipulation of Stream Files

- XTVFS supports creating holes at the beginning, middle, or the end of a stream file by calling XTVFS_FreeRange.
Creating a hole frees the clusters (V-blocks) not in use, while keeping the original offsets within the file. 
Thus, seeking into a specified offset will point to the same content regardless of holes created in the file. @n
- XTVFS supports truncating the end of a stream file.
Truncating a file frees the unused clusters like creating a hole, but it also changes the last offset of the file. @n
Creating a hole and truncating a file are independent operations. @n  
- XTVFS also supports creating a hole at the beginning of a file (XTVFS_CutFromHead), which can be considered as a special case of creating a hole.
- In addition, XTVFS supports dividing a single file into two distinct files (XTVFS_FileDivide). 
This can be considered as performing a cut from head operation and storing the cut area in another file. The offsets to the new files remain the same as for the original file.

See @ref size_issues for more information.

@section File_handles File Handles
In order to provide maximum possible robustness, it is highly recommended to use a different file handle for every action performed on a stream file,
e.g., a handle for read, a handle for write, and a different handle for file manipulations.

@section Conventions Conventions for Functions
All functions return #XTVFSSTATUS values. 
When the function succeeds, the #XTVFSSTATUS value equals XTVFS_SUCCEED. 
In case of error, it indicates the reason for the error.

@note The only exceptions to this rule are XTVFS_Read and XTVFS_Write, which are deprecated. 
Instead, XTVFS_ReadEx and XTVFS_WriteEx should be used, as they do return status.

If a function returns an error state, all of its output parameters are invalid.

@section Power_Management Power Management
The XTVFS API provides functionality that is not related to the file system, but rather to the disk itself.
Power management is one of the areas where such functionality is provided.
To conserve energy, the HD can be set to different power states using the XTVFS_SetPowerState function. 
Disk input/output (I/O) operations are prohibited in some of these states.
When this occurs, the XTVFS functions that use these disk I/O operations will return the error state XTVFS_E_POWER. 

The XTVFS_GetPowerState function is used to query the power state. 
The XTVFS_PowerReady function checks whether I/O operations are allowed in a specific power state. 

When the power state control component is registered with the XTVFS callback function, 
it will be called whenever an HD power state change occurs.

@section HD_HEALTH HD Health Tests
This API supports disk health tests. 
The list of tests supported by this API is described in a separate document (XTV-T-647).

It is planned to promote the use of ATA directly in order to implement health tests and to deprecate the functions related to health tests. 
This requires the implementation of ATA pass-through functions by the HD drivers (defined in XTV-T-064).

@section XI64 Presentation of 64-bit Addresses (XI64)
The XTVFS API uses the  64-bit XI64 data type to present the addresses and sizes of files.
This enables the API to support a large range of addresses and large files (beyond 4 GB).

*/

/*! @addtogroup size_issues
@section Background Background
XTVFS supports data files and stream files. 

Every data file has two attributes: its size (number of bytes written) and its allocated size 
which is the number of bytes allocated to the file. These values are different because file 
allocation is done by units of fixed size (clusters).
Consequently, the allocated size is the size rounded up to cluster size.@n

Stream files have some more complex requirements and behavior:
-	The allocation is done in units of two clusters and not one.
-	Ranges from the file may be invalidated and freed or be copied to another 
file, while still keeping the original offset in which content was recorded intact.@n

In addition, XTVFS supports two file streaming methods (see @ref streaming_methods). 
The streaming method may also affect the size attributes.

@section Operations Operation Types
XTVFS supports three types of operations that affect the content of a file:
-	Write to a file - this operation may be done to the end of the file, thus 
expanding its range. @n
-	Free range - This is an operation performed on a stream file.
According to context, "free range" may also be interpreted as the range that was freed (see #XTVFS_FreeRange). @n
-	Truncate - see below.

@section original_offset Original Offset

The notion of original offset is fundamental to understanding issues related to stream file size. @n

Due to PVR-specific system requirements, XTVFS is required to maintain the original offset 
from the start of recording, even after portions of this file are freed by a Free Range operation. @n

-	Reading a byte from a specified offset will always return the content originally written to that offset,
even if ranges lower than that offset were freed by Free Range operations. @n
-	Similarly, requesting allocated blocks through #XTVFS_GetContiguousAllocatedBlocks will always return
the same bytes even if ranges lower than this offset were freed by Free Range operations. @n
-	Other functions, such as #XTVFS_Seek, #XTVFS_SetSize, #XTVFS_CutFromHead, #XTVFS_FreeRange, 
and some others are also based on the original offset, as stated in their individual descriptions.  @n

@subsection primary_size_attributes Primary Size Attributes

The following file attributes contain all of the size-related information of a file. 
Other attributes may be derived from these attributes:

1. <b>Total Written Bytes</b> represents the number of bytes ever written to 
the file and that can be referenced by read operations.
Initially the value of this attribute is zero. 
Writing bytes to the end of a file increase the value of this attribute by the amount of the bytes written.
Allocating blocks through #XTVFS_GetFreeContiguousBlocks increases the value of this attribute by the 
size of the blocks allocated.
Free Range operations do not affect the value of this attribute.
The value of this attribute can be decreased as result of one of the following (nearly identical) operations:@n
	a. #XTVFS_SetSize@n
	b. #XTVFS_Truncate@n
	c. #XTVFS_SetMaxOffset@n

2. <b>'Deleted Clusters'</b> represents the number of clusters that were freed as a result of 
an #XTVFS_FreeRange operation or as result of #XTVFS_CutFromHead or #XTVFS_FileDivide operations. @n

3. <b>'Min Offset'</b> is the offset of the first byte of the first cluster allocated to the file. 
Note that this value is other than 0 if there is a free range at the beginning of the file. @n

@subsection derived_size_attributes Derived Size Attributes

The following attributes can be derived from the primary attributes by simple arithmetic.
These attributes are used in the API and hence are defined here.

-# <b>'File Size'</b> is the 'Total Written Bytes' less the size of 'Deleted Clusters'. @n
-# <b>'Allocated Size'</b> is the 'File Size' in blocks (i.e., divided by sector size - 512) rounded up to whole clusters.@n 
-# <b>'Total Safe Bytes'</b> is the 'Total Written Bytes' less the size of two clusters. @n

@note The last value is relevant for stream files only and when the recording was done using the 'allocation method' 
(see @ref allocation_method).
When using this method, there is a period of time between allocating blocks through 
#XTVFS_GetFreeContiguousBlocks and  setting the final size of the file using #XTVFS_SetSize, 
where the end of the file (indicated by Total Written Bytes) may contain an area that was never written into.
In the case of a power cut during that period, XTVFS does not know what is the actual size that 
contains valid data. The 'Total Safe Bytes' indicates the number of bytes that were actually written into. 
This is done under the assumption that new blocks are requested only after the record driver has 
completed writing into the previous allocation. @n

@subsection file_position File Position

File Position is an attribute of a file handle (as opposed to the file itself). 
The File Position determines the location from which or into which read and write operations are performed. 
The File Position is relative to the original offset (see @ref original_offset).

*/

/*! @addtogroup Power_State_Control

The HD may be in one of several power state modes, as defined by the value of the XTV_POWER_STATE type in the table below.

<TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
<TR>
<TD ALIGN = "left"> <b>Type</b></TD>
<TD ALIGN = "left"> <b>Value</b></TD>
<TD ALIGN = "left"> <b>Description</b></TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_TRANSITION </TD>
<TD ALIGN = "left"> 0 </TD>
<TD ALIGN = "left"> The HD is in the process of transition from one state to another. Any XTVFS call that involves an HD IO operation will fail. </TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_ON </TD>
<TD ALIGN = "left"> 0x01 </TD>
<TD ALIGN = "left"> Any XTVFS call that involves an HD IO operation will behave normally. </TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_OFF </TD>
<TD ALIGN = "left"> 0x02 </TD>
<TD ALIGN = "left"> The HD is powered off. Any XTVFS call that involves an HD IO operation will fail. </TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_IDLE  </TD>
<TD ALIGN = "left"> 0x08 </TD>
<TD ALIGN = "left"> Intermediate state, differentiated by response or power-up time.
Result of XTVFS call including disk I/O operations is determined by #XTVFS_PowerReady function.  </TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_STAND_BY </TD>
<TD ALIGN = "left"> 0x10 </TD>
<TD ALIGN = "left"> Intermediate state, differentiated by response or power-up time.
Result of XTVFS call including disk I/O operations is determined by #XTVFS_PowerReady function.  </TD>
</TR>
<TR>
<TD ALIGN = "left"> E_XTV_POWER_STATE_SLEEP </TD>
<TD ALIGN = "left"> 0x04 </TD>
<TD ALIGN = "left"> Intermediate state, differentiated by response or power-up time.
Result of XTVFS call including disk I/O operations is determined by #XTVFS_PowerReady function.  </TD>
</TR>
</TABLE>

Some intermediate power states may not be supported by XTVFS. 
Using #XTVFS_GetAvailablePowerStates, the application can check which power states are supported by a particular XTVFS. 
The capability of performing IO operations in the various states is defined in the #XTVFS_PowerReady function.

The HD power state can be changed using the #XTVFS_SetPowerState function. 

If the power management component assigns a power state observer function using the #XTVFS_AttachPowerObserver call, 
XTVFS will call the function once the power state transition has finished.
*/



#ifndef H_XTVFSAPI
#define H_XTVFSAPI

#ifdef __cplusplus
extern "C" {
#endif

/**********************************************\
INCLUDE FILES
\**********************************************/
#include "xtvtypes.h"
#include "powerstate.h"
#include "xsector.h"

/**********************************************\
DEFINITIONS
\**********************************************/


/** @addtogroup General_File_System_Functions */
/** @{ */

/*! @brief FS check operation mode */
typedef enum xfs_check_mode
{
	XFS_CHECK_MODE_CHECK = 0,	/*!< @brief   Check only (no recovery) */
	XFS_CHECK_MODE_FIX = 1		/*!< @brief   Check and try to recover */
} XFS_CHECK_MODE ;

/*! @brief FS partition check result */
typedef enum xfs_check_result
{
	XFS_CHECK_OK		= 0,	/*!< @brief   Partition can be mounted */
	XFS_CHECK_FATAL		= 1,	/*!< @brief   Partition cannot be mounted and cannot recover */
	XFS_CHECK_FAILED	= 2		/*!< @brief   Partition could not be mounted, but there is a chance to recover (need to run with #XFS_CHECK_MODE_FIX) */
} XFS_CHECK_RESULT ;


/*! @brief State of a partition 

  The following diagram describes the states and transitions related to a partition.
  The grayed states are internal and are not exposed in this API. 
  @image html partition_state.JPG
 */

typedef enum xtvfs_partition_state{
	PARTITION_STATE_UNDEF = 0,				/*!< @brief   Undefined (not a state; meant to identify an uninitialized 	value) */
	PARTITION_STATE_BOUND,					/*!< @brief   Partition is bound but was not mounted */
	PARTITION_STATE_MOUNTED,				/*!< @brief   Partition is mounted */
	PARTITION_STATE_MOUNT_FAILED,           /*!< @brief   Mount operation on the partition has failed */
	PARTITION_STATE_MOUNT_TIMED_OUT,        /*!< @brief   Mount operation on the partition has timed out */
	PARTITION_STATE_FORMAT_FAILED,          /*!< @brief   Format operation on the partition has failed */
	PARTITION_STATE_LAST
} XTVFS_PARTITION_STATE;


/*!  @brief Information about volume (partition) capacity and utilization. 
The term 'disk' is misleading, but is kept for compatibility. */
typedef struct
{
	XI64 diskfreespace; 
	/*!< @brief  Volume free space in bytes */

	XI64 disktotalspace;
	/*!< @brief  Volume total space (bytes) */
}XTVFSSpaceInfo;


/** @} */
/* end of General_File_System_Functions group */

/** @addtogroup File_Functions*/
/* @{ */

/*! @brief Reference mode for seek operations */
typedef enum xfs_seek_mode
{
	XFS_SEEK_MODE_SET = 0,  				/*!< @brief  Offset from the beginning of the file; 
												for a stream file, this is the original offset (see @ref original_offset) */
	XFS_SEEK_MODE_CUR = 1,  				/*!< @brief  Offset from the current file position */
	XFS_SEEK_MODE_END = 2,					/*!< @brief  Offset from the end of the file */
	XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC = 3/*!< @brief  Offset from the beginning of the file; 
												The offset is after EOF but no allocation will be done upon write*/
} XFS_SEEK_MODE;

/*! @brief Write Verify mode 
In Write Verify mode, each write operation is followed by a subsequent read of the 
same blocks to verify that the content was written properly. 
If the content was not written properly, an error will be reported. */
typedef enum xfs_write_verify_mode 
{
	XFS_WRITE_VERIFY_MODE_OFF = 0, /*!< @brief   Disable WriteVerify */
	XFS_WRITE_VERIFY_MODE_ON = 1   /*!< @brief   Enable WriteVerify (if the FS driver supports it) */
} XFS_WRITE_VERIFY_MODE;


/*! @brief _UNUSED_ Needed for compilation and compatibility  */
typedef void (*XTVFSDMACB)(int *numblocks);

/*! @brief Date and Time representation */
typedef struct datestr {

		short date;		/*!< @brief Year, Month and Day packed into 16 bits in the following manner: 
									(year - 1980) << 9) | (month << 5) | day
									Bits 1-5 contain day in the month.
									Bits 6-9 contain month.
									Bits 10-16 contain year from 1980.
									*/

        short time;			/*!< @brief Hours, Minutes, Seconds packed into 16 bits in the following manner: 
									( (hour << 11) | (minute << 5) | (sec / 2))									
									Bits 1-5 contain number of seconds divided by 2
									Bits 6-1 contain number of minutes.
									Bits 12-16 contain the hour.
									*/
        } DATESTR;



typedef int             xtvfsFile;        /*!< @brief  File handle */

/*! @defgroup File_Status File Status */
/** @{ */

typedef int             Nboolean;         /*!< @brief Boolean type */

/* @note octal representation is more natural for these values, but offends MISRA. 
Hence values are defined in Hexadecimal representation and comment adds the octal representation. */

/*!  @brief Information about the status of a file */
typedef struct _XTVFSFileStatus          
{
	int deprecated_st_ppart; /*@brief not supported */

	int deprecated_st_ino; /*@brief not supported */
#ifdef ENABLE_LP64_SUPPORT	
	int deprecated_st_mode;			  
#else
	long deprecated_st_mode;              
#endif
	/*!< Status modes. One of XFS_S_IFDIR, XFS_S_IFREG, XFS_S_IWRITE and XFS_S_IREAD */

    int deprecated_st_nlink; /*@brief not supported */

    int deprecated_st_rppart; /*@brief not supported */

	XI64   st_size;
	/*!<   Total Written Bytes as defined in @ref primary_size_attributes */
    
    DATESTR  deprecated_st_atime; /*@brief not supported */

	DATESTR  st_x_mtime;
	/*!< Last modification. Modification includes 
		- Creation of a file.
		- Write performed to the file.
		- Truncate, set size and set max offset of the file.
		- Cut and Divide operations on a file.
		- Garbage collection operations (calling XTVFS_FreeRange)
	*/

	DATESTR  deprecated_st_ctime; /*@brief not supported */

	long    st_blksize;
	/*!< cluster size. @see XTVFS_GetFreeContiguousBlocks */

    unsigned long    st_blocks;
	/*!<   Allocated Size (in blocks) as defined in @ref derived_size_attributes */

    char   private_fattribute; /*@brief for internal use. Should not be used by clients. */

} XTVFSFileStatus;

/** @} */
/* end of File_Status group */

typedef XSECTOR         LBA;

/*! @defgroup File_Open_Modes File Open Modes */
/** @{ */
typedef long            xtvfsMode;        /*!< @brief  Mode flags for open file */


#define XFS_MODE_READ       0x00000001      /*!< @brief  Set read only permissions to the file upon creation. */

#define XFS_MODE_WRITE      0x00000002      /*!< @brief  Set read/write permissions to the file upon creation. */

#define XFS_MODE_CREATE     0x00000004      /*!< @brief  Create the file if it does not exist.*/

#define XFS_MODE_APPEND     0x00000008      /*!< @brief  Open the file for appending; 
										          all subsequent write operations shall write to the end of the file. 
												  This is true even after a seek operation. */

#define XFS_MODE_WR_ONLY    0x00000010      /*!< @brief  Open the file for write only. */

#define XFS_MODE_RD_ONLY    0x00000020      /*!< @brief  Open the file for read only. */

#define XFS_MODE_EXCLUSIVE  0x00000040      /*!< @brief  Open the file exclusively. */

#define XFS_MODE_RDWR       0x00000080      /*!< @brief  Allow read and write access to this file. */

#define XFS_MODE_JOURNAL    0x00000100      /*!< @brief  Not supported (flag ignored) */

#define XFS_MODE_VFS        0x00000200      /*!< @brief  Create the file as a stream file. Ignored if #XFS_MODE_CREATE is not set.*/

#define XFS_MODE_DFS        0x00000400      /*!< @brief  Create the file as a data file. Ignored if #XFS_MODE_CREATE is not set. */

#define XFS_MODE_LOOPING    0x00000800      /*!< @brief Not supported. */

#define XFS_MODE_TRUNCATE   0x00001000      /*!< @brief  Erase the contents of the file upon open. */

#define XFS_MODE_NOERRCOR   0x00002000      /*!< @brief Not supported. */

/** @} */
/* end of File_Open_Modes group */

/*! @addtogroup File_Open_Modes
	The modes described in this section determine the outcome of the 'open' operation. 
	The semantics of each mode are defined next to the mode itself. 
	However, some general clarifications are required regarding the combined usage of the flags. 

	@par \b The following modes are only effective when a new file is created (i.e., when XFS_MODE_CREATE was used and the file did not exist before the call to XTVFS_Open): 

	- #XFS_MODE_READ
	- #XFS_MODE_WRITE
	- #XFS_MODE_VFS
	- #XFS_MODE_DFS
	
	When #XFS_MODE_CREATE is not set, these flags are ignored.

	@par \b The following modes are mutually exclusive:

	- #XFS_MODE_READ and #XFS_MODE_WRITE —  
	when neither of them is defined upon creation, permission is set to write as the default.

	- #XFS_MODE_DFS and #XFS_MODE_VFS — 
	there is no default; rather, the mode is implied (upon creation only) by the file name extension: 
	'STR' implies VFS, otherwise DFS is implied.

	- #XFS_MODE_WR_ONLY, #XFS_MODE_RD_ONLY, and #XFS_MODE_RDWR — 
	when none of these is defined, the file is created with read and write permissions as the default.

	@par \b The following modes are only applicable for stream files:
	- #XFS_MODE_LOOPING
	- #XFS_MODE_NOERRCOR

*/

/* @} */
/** @} */
/* end of File_Functions group */

/** @addtogroup Directory_Functions */
/* @{ */

#define FILENAMESIZE    200			/*!< @brief For compilation only. Long file name not supported. */
#define EMAXPATH        200			/*!< @brief  Maximum path length. */

 /** @brief  XTV File System Status object
	@note	Filenames consist of names and extensions. The name part can have a maximum of 8 characters. 
			The extension can have a maximum of 3 characters (i.e., compliant with the DOS8.3 standard).*/
typedef struct _xtvfsStatusObject {		
        char    fname[9];					/*!< @brief  Null terminated file name */
        char    fext[4];					/*!< @brief  Null terminated file extension */
        char    lfname[FILENAMESIZE];       /*!< @brief  Not Supported */
        char    filename[15];				/*!< @brief  Null terminated file.ext */
        XUCHAR    fattribute;				/*!< @brief  Private. Client should not rely on the value of this field */
        XUSHORT    ftime;					/*!< @brief  Time of last modification in DATESTR representation (see @ref DATESTR) */
        XUSHORT    fdate;					/*!< @brief  Date of last modification in DATESTR representation (see @ref DATESTR) */
        XI64	fsize;						/*!< @brief  File Size as defined in @ref derived_size_attributes */
        int     private_context;					/*!< @brief  Private. Client should not rely on the value of this field */
        char    private_pname[9];					/*!< @brief  Private. Client should not rely on the value of this field */
        char    private_pext[4];					/*!< @brief  Private. Client should not rely on the value of this field */
        char    path[EMAXPATH];				/*!< @brief  Private. Client should not rely on the value of this field */
        void   *private_pobj;						/*!< @brief  Private. Client should not rely on the value of this field */
        void   *private_pmom;						/*!< @brief  Private. Client should not rely on the value of this field */
        } xtvfsStatusObject;


#define XTVFS_MATCH_DIR     0x00000001      /*!< @brief Select directory entries */

#define XTVFS_MATCH_FILES   0x00000004      /*!< @brief Select file entries      */
#define XTVFS_MATCH_DOT     0x00000008      /*!< @brief Select the entry ".". #XTVFS_MATCH_DIR must be true also. */
#define XTVFS_MATCH_DOTDOT  0x00000010      /*!< @brief Select the entry "..". #XTVFS_MATCH_DIR must be true also.*/

/** @brief A callback to enumerate files in directory following a call to XTVFS_Enumerate
	@param[in] path Path to the file enumerated
	@param[in] pstat Information on the file (see #xtvfsStatusObject)
    	@return 0 to indicate that enumeration should proceed
	@return Non-zero to indicate stopping the enumeration
*/
typedef int (*XTVENUMCB)(
				char*				path,
				xtvfsStatusObject*	pstat
				);

/* @} */
/* end of Directory_Functions */


/** @addtogroup Return_Status_Defs */
/** @{ */
 
#define XTVFS_MODULE_NUMBER (1)
/** @brief Macro for defining error values. Should not be used by clients. */
#define XTVFS_ERR(num)		(num ? ((num == -1) ? XTVFS_ERROR : ((int) X_ERR_CREATE(XTVFS_MODULE_NUMBER, num, txt))) : XTVFS_SUCCEED)

/** @brief Possible #XTVFSSTATUS values and their meanings */
typedef enum xtvfsstatus
{
	XTVFS_SUCCEED		=   0x00,						/*!< @brief   Operation succeeded */
	XTVFS_ERROR			=   X_ERROR,					/*!< @brief   Operation failed */
	XTVFS_E_NOENT		=   XTVFS_ERR(2),				/*!< @brief   File not found or path to file not found */
	XTVFS_E_NO_MEM		=   XTVFS_ERR(3),				/*!< @brief   Out of static memory */
	XTVFS_E_HANDLE		=   XTVFS_ERR(9),				/*!< @brief   Invalid file handle */
	XTVFS_E_ACCESS		=   XTVFS_ERR(13),				/*!< @brief   Attempted to open a 'read only' file for write or a special directory */
	XTVFS_E_EXIST		=   XTVFS_ERR(17),				/*!< @brief   File or directory creation was requested, but it already exists */
	XTVFS_E_INVAL		=	XTVFS_ERR(22),				/*!< @brief   Attempted seek to negative file pointer or append to video file not on cluster boundary. */
	XTVFS_E_MFILE		=	XTVFS_ERR(24),				/*!< @brief   No file descriptors available (too many files open) */
	XTVFS_E_NOSPC		=   XTVFS_ERR(28),				/*!< @brief   Write failed. Presumably because of no space */
	XTVFS_E_SHARE		=   XTVFS_ERR(30),				/*!< @brief   Sharing error. File already open exclusively, or attempting to exclusively open a file that is already open */
	XTVFS_E_DEVICE		=	XTVFS_ERR(31),				/*!< @brief   Wrong drive or no valid disk present */
	XTVFS_E_BADDIR		=	XTVFS_ERR(32),				/*!< @brief   Directory structure corrupt */
	XTVFS_E_ARGUMENT	=	XTVFS_ERR(33),				/*!< @brief   Wrong function parameters */
	XTVFS_E_HARDWARE	=	XTVFS_ERR(34),				/*!< @brief   Hardware error */
	XTVFS_E_PARTITION	=	XTVFS_ERR(35),				/*!< @brief   Partition table error */
	XTVFS_DATA_LOST 	=	XTVFS_ERR(36),				/*!< @brief   Possible data lost */
	XTVFS_FORMATED		=	XTVFS_ERR(37),				/*!< @brief   The only way to mount the partition was to reformat it */
	XTVFS_E_INIT		=	XTVFS_ERR(38),				/*!< @brief   XTVFS_Init was not called; disk was not initialized */
	XTVFS_E_EOF	    	=	XTVFS_ERR(39),		    	/*!< @brief   End of file was reached */
	XTVFS_E_BOF	    	=	XTVFS_ERR(40),		    	/*!< @brief   Beginning of file was reached */
	XTVFS_E_POWER    	=	XTVFS_ERR(41),		    	/*!< @brief   Disk I/O operations are prohibited in the current power state */
	XTVFS_E_ZOMBIE      =   XTVFS_ERR(43),			/*!< @brief Handle became invalid because media is no longer accessible. Client must release handle */
	XTVFS_W_NO_OP		=	X_WARN_CREATE(XTVFS_MODULE_NUMBER, 1, txt),		/* Nothing todo */
	XTVFS_W_NOTIFY    	=	X_WARN_CREATE(XTVFS_MODULE_NUMBER, 2, txt)   	/* Notify for test purpose */
} XTVFSSTATUS;


/** @brief Macro for querying whether a value returned is an error. May be used by clients. */
#define XTVFS_IS_ERR(s)		(X_IS_ERR(s) ||	(s == X_ERROR) )

/** @} */
/* end of Return_Status_Defs group */


/* end of Invalid_Ppart_Info_Bag_Handle_Defs group */


/**********************************************\
FUNCTIONS PROTOTYPES
\**********************************************/

/** @addtogroup File_Functions*/
/* @{ */

#define		XTVFS_Open	XFS_Open

/**   @brief Opens a file according to a specified mode.
      @param[in] filename The name of the recorded file to open. 
	  The filename can have up to 8 characters, and may be followed by a '.', 
	  followed by up to 3 more characters (i.e., compliant with the DOS 8.3 standard). 
	  The filename is not case-sensitive.
	  The filename extension also implies the mode. 
		- File name with extension 'STR' implies #XFS_MODE_VFS. 
		- File name with extension other than 'STR' implies #XFS_MODE_DFS.
	  However, the extension DOES NOT OVERRIDE the flag provided in 'mode'. 
	  So if a '*.STR' file is opened with flag #XFS_MODE_DFS, then #XFS_MODE_VFS will also be implied. 
	  But since #XFS_MODE_VFS and #XFS_MODE_DFS are mutually exclusive, this will be considered an error.
	  @param[in] mode Designates the Open modes, which define the capabilities of the file being opened. See @ref File_Open_Modes.
      @param pfilesize Not used
      @param[out] handle The file identifier of the opened file, to be used by subsequent operations (e.g., #XTVFS_Read, #XTVFS_Write, #XTVFS_Seek, etc.)
      @return #XTVFS_SUCCEED upon success
	  @return #XTVFS_E_ARGUMENT in case of bad arguments, e.g. opening a file in mode #XFS_MODE_VFS where the filename suffix is not ".STR".
	  @return Other #XTVFSSTATUS values as appropriate
*/
XTVFSSTATUS XFS_Open(					
				char*			filename,
				xtvfsMode		mode,
				XI64*			pfilesize,
				xtvfsFile*		handle
				);

/**  @brief Changes the Write Verify mode (if the file system driver supports it)
      @param[in] handle The file handle
      @param[in] mode The new Write Verify mode
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_SetWriteVerifyMode(
				xtvfsFile	handle,
				XFS_WRITE_VERIFY_MODE mode
				);

/**  @brief Gets the Write Verify mode
      @param[in] handle The file handle
      @param[out] mode The Write Verify mode
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetWriteVerifyMode(
				xtvfsFile	handle,
				XFS_WRITE_VERIFY_MODE *mode
				);

/**  @brief Reads a designated number of bytes from a file and returns the number of bytes read. 
      @param[in] handle The file handle
      @param[out] buffer Memory buffer for obtaining the data from the file. For stream files, the buffer address must be aligned to 512.
      @param[in] numbytes The total number of bytes to read from file. For stream files, this number must be an integer multiple of 512.
      @param[out] pbytesRead The actual number of bytes read.
      @return #XTVFSSTATUS
      */
XTVFSSTATUS XTVFS_ReadEx(
				xtvfsFile	handle,
				char*		buffer,
				int			numbytes,
				int*		pbytesRead
				);

/**  @brief Writes a designated number of bytes to file 
      @param[in] handle The file handle
      @param[in] buffer Memory buffer containing the data to be written into the file. 
		For stream files, the buffer address must be aligned to 512.
      @param[in] numBytes The total number of bytes to be written in the file. 
		For stream files, this number must be an integer multiple of 512.
      @param[out] pbytesWritten The actual number of bytes written.
      @return #XTVFSSTATUS
      */
XTVFSSTATUS XTVFS_WriteEx(
				xtvfsFile	handle,
				char*		buffer,
				int			numBytes,
				int*		pbytesWritten
				);

/**  @brief Changes the file position associated with the given handle.
      @param[in] handle The file handle
      @param[in] offset Byte accurate position requested.
	  For stream files this will be relative to original offset (see @ref original_offset).
	  For stream files it must also be an integer multiple of 512.
      @param[in] origin The origin from which to search for the offset (see #XFS_SEEK_MODE)
      @param[out] newOffset Pointer to the new address that was reached. 
      @return #XTVFSSTATUS
	  @return #XTVFS_E_EOF for data file if the offset requested is beyond the EOF. 
	  	  	  	  	  	   In this case the offset will be set to the end of file. 
	  	  	  	   	  	   For stream file, XTVFS_SUCCEED is returned also when offset is beyond EOF. 
	  	  	  	  	  	   write after EOF will succeed, but read after EOF will fail.
*/
XTVFSSTATUS XTVFS_Seek(
				xtvfsFile		handle,
				XI64*			offset,
				XFS_SEEK_MODE	origin,
				XI64*			newOffset
				);



/** @brief Sets 'Total Written Bytes'.

	@param[in] handle The file identifier  
	@param[in] maxOffset new 'Total Written Bytes' see @ref primary_size_attributes.
	@note maxOffset must not be in the middle of a 'Free Range' (see @ref Operations).
	XTVFS will not detect this and the result may be a corruption of the file or another file.
	maxOffset may point exactly to the beginning of a 'Free Range'.
	@return #XTVFS_SUCCEED if the operation is successful 
	@return Other values in case of error (bad handle or illegal offset)
*/
XTVFSSTATUS XTVFS_SetMaxOffset (
				xtvfsFile	handle,
				const XI64*	maxOffset
				);

/** @brief Gets 'Total Written Bytes'
	@param[in] handle The file identifier  
	@param[out] maxOffset Received 'Total Written Bytes' see @ref primary_size_attributes
	@return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetMaxOffset(
				xtvfsFile	handle,
				XI64*		maxOffset
				);


/**   @brief Identical to XTVFS_SetMaxOffset.
      @param[in] handle See #XTVFS_SetMaxOffset
      @param[in] psize See #XTVFS_SetMaxOffset 
      @return See #XTVFS_SetMaxOffset
*/
XTVFSSTATUS XTVFS_SetSize(
				xtvfsFile	handle,
				XI64*		psize
				);


/**  @brief Returns the 'File Size' as defined in @ref derived_size_attributes
	 @note XTVFS_GetSize does not return the value set by XTVFS_SetSize. 
	 The name is misleading, so be sure to read the definitions carefully.
      @param[in] handle The file identifier  
      @param[out] psize File size, in bytes
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetSize(
				xtvfsFile	handle,
				XI64*		psize);



/**  @brief Identical to #XTVFS_SetMaxOffset, except that it works with file name instead of handle.
      @param[in] filename The name of the file
      @param[out] size See #XTVFS_SetMaxOffset 
      @return See #XTVFS_SetMaxOffset
	  @return #XTVFS_ERROR if file name does not exist
*/
XTVFSSTATUS XTVFS_Truncate(
				char*		filename,
				XI64*       size);

/** @brief Invalidates areas within the file. This operation is only supported for stream files.@n

	The caller provides two ranges, herein referred to as 'current range' and 'total range'.@n
	The current range defines the range to free. It is required that this range or any part of it 
	was not freed before.@n
	The 'Total Range' defines the total contiguous area that should be free after the operation is done, 
	and which contains the current range and free ranges adjacent to the current range on both sides. @n

	It is the responsibility of the client to make sure not to free the same range twice. 
	XTVFS shall not detect an error in this case, and a malfunction may result.

	As an exception to this rule, XTVFS will detect an error in the case where the total range 
	is identical to the total range that was already freed in that area. This is required in order 
	to support certain cases of power failure.

	Examples:@n
	-# Current range: [offset=100, size=200] ; total range: [offset=100, size=200]. In this example
	the new range to free is not adjacent to any previously released range.@n
	-# Current range: [offset=100, size=200] ; total range: [offset=100, size=500]. In this example
	the new area to free is adjacent to a higher range already freed ([offset=300, size=300]).@n
	-# Current range: [offset=100, size=200] ; total range: [offset=0, size=300]. In this example
	the new area to free is adjacent to a lower range already freed ([offset=0, size=100]).@n
	-# Current range: [offset=100, size=200] ; total range: [offset=0, size=500]. In this example
	the new area to free is adjacent to both a lower range already freed ([offset=0, size=100])
	and to a higher range already freed ([offset=300, size=200]).@n

	Where the total range starts at zero, the 'Min Offset' of the file (@ref primary_size_attributes)
	shall be set to the byte right after the total range. This will be the case in examples 3 and 4. @n

	The Free Range operation may be performed from the beginning, middle or end of the file. 

	From the client perspective, invalidation can be done to the accuracy of a single byte. @n

	@param[in] handle The file handle
	@param[in] curOffset Beginning of current range
	@param[in] curNumbytes Size of current range
	@param[in] totalOffset Beginning of total range
	@param[in] totalNumbytes Size of total range
	@return #XTVFSSTATUS

	@post It becomes illegal to access the invalidated areas. Accessing invalidated areas will not 
	be detected by XTVFS and the operation may misleadingly succeed with the result of 
	corrupted data (and in the case of a write, it may corrupt other files). @n

	XTVFS will free clusters contained completely within the free areas. Such clusters are considered 'Deleted Clusters'
	(see @ref primary_size_attributes).@n

*/
XTVFSSTATUS XTVFS_FreeRange(
				xtvfsFile	handle,
				const XI64*	curOffset,
				const XI64*	curNumbytes,
				const XI64*	totalOffset,
				const XI64*	totalNumbytes);


/**  @brief Chops the beginning of a file.
	  The chopped area must be a multiple of whole clusters. 
	  The clusters will be freed, resulting in changes of 'Deleted Clusters' and 'Min Offset' 
	  (@ref primary_size_attributes)
	  Cutting a data file can be done only when there is a single open instance of the file.
      This function may only be performed on files opened in #XFS_MODE_LOOPING mode.
      @param[in] handle The file identifier  
      @param[in] size The number of sectors to erase from absolute beginning of the recording 
	  (including sectors previously chopped).
      @return #XTVFS_SUCCEED if it is successful
	  @return #XTVFS_E_ARGUMENT if the size is not a multiple of whole clusters
	  @return #XTVFS_E_ARGUMENT if the size is beyond the end of the file
	  @return #XTVFS_E_ARGUMENT if the size is less than the 'Minimal Offset'
	  @return #XTVFS_ERROR if the file was not opened in mode XFS_MODE_LOOPING
	  @return #XTVFS_E_ARGUMENT if the area being chopped is used by other handles
	  "Used" in this context means either:
		a. The file offset of a file points to that area.
		b. The last request for free or allocated blocks returned blocks overlapping the chopped area.

	  @post After calling this function, all subsequent calls to #XTVFS_GetContiguousAllocatedBlocks 
	  must be performed with the offset greater or equal to the size. 
	  If a call to #XTVFS_GetContiguousAllocatedBlocks is made with an offset less than the size, 
	  the following error will be returned: #XTVFS_E_BOF (the beginning of file was reached). 

*/
XTVFSSTATUS XTVFS_CutFromHead(				/* Remove beginning of the file */
				xtvfsFile	handle,			/* in, The file handle */
				XULONG		size			/* in, number of sectors to remove */
				);

/**  @brief Cuts the file from the beginning of the file and saves this content to the new file.
	  This function may only be performed on files opened in #XFS_MODE_LOOPING mode.
      @param[in] handle The file identifier  
      @param[in] size The number of sectors to move from the beginning of the old file to the new one. The size is relative to the beginning of the file, and not the recording start.
      @param[in] newFileName Name of the new file, into which the beginning of the old file should be written
      
	  @return #XTVFS_SUCCEED if it is successful
	  @return #XTVFS_E_ARGUMENT if the size is not a multiple of whole clusters
	  @return #XTVFS_E_ARGUMENT if the size is beyond the end of the file
	  @return #XTVFS_E_ARGUMENT if the size is less than the 'Minimal Offset'
	  @return #XTVFS_ERROR if the file was not opened in mode #XFS_MODE_LOOPING
	  @return #XTVFS_E_ARGUMENT if the area being chopped is used by other handles. 
	  "Used" in this context means either:
		a. The file offset of a file points to that area.
		b. The last request for free or allocated blocks returned blocks overlapping the chopped area.
*/
XTVFSSTATUS XTVFS_FileDivide(
				xtvfsFile		handle,
				XULONG			size,
				char*			newFileName
				);

/**  @brief Closes a file 
      @param[in] handle The file identifier  
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Close(
				xtvfsFile	handle
				);

/** @brief Requests to flush data of a file cached in the RAM to the disk 
        @param[in] handle The file identifier. If this equals (-1), all cached data in all partitions will be flushed.  
        @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Flush(					
				xtvfsFile	handle
				);


/**  @brief Provides the 'Min Offset' of a stream file (see @ref primary_size_attributes)
      @param[in] handle The file identifier  
      @param[out] pnumbytes 'Min Offset' in bytes
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetMinOffset(
			    xtvfsFile	handle,
				XI64*		pnumbytes
				);



/**  @brief Allocates contiguous blocks for a file
      @param[in] handle The file identifier  
      @param[in, out] pnumbytes 
			IN - The number of bytes required for the free contiguous blocks @n
			OUT - The number of bytes allocated @n
			The requested size should be an even number of clusters (see st_blksize field of #XTVFSFileStatus).
			This limitation also holds when appending an existing recording. In such a case, the caller 
			must request the entire size mentioned, but will only receive the completion to a multiple of this value.
			Multiples of the value itself (as opposed to twice the value) would also work, but are detrimental to 
			the allocation mechanism. Therefore it is not allowed, but is supported for backwards compatibility.
      @param[out] lba Logical block addressing (LBA) allocated.
      @param pdmacompletecb Not Used
      @return #XTVFSSTATUS

	  @see size_issues
*/
XTVFSSTATUS XTVFS_GetFreeContiguousBlocks (
				xtvfsFile		handle,
				XI64*			pnumbytes,
				LBA*			lba,
				XTVFSDMACB		pdmacompletecb
				);

/**  @brief Provides the LBA of the contiguous region of a file
      @param[in] handle The file identifier  
      @param[in] offset Number of bytes from the original beginning of the file (before any free range or cut operations).
	  This value should be a multiple of a sector (512 bytes). However, if it is not, it is rounded down to a multiple of a sector.
      @param[in,out] pnumbytes  
	  IN - number of bytes required @n
	  OUT - number of bytes acquired 
      @param[out] lba Logical block address (LBA) of the requested contiguous region of the file.
      @param pdmacompletecb Not Used. 
		@note For backwards compatibility, in any case of error, lba will be set to 0xFFFFFFFF. 
	  This is not a commitment of this API and new clients should only refer to the return value.
     @return #XTVFS_SUCCEED upon success
	 @return #XTVFS_E_EOF if the offset is bigger than or equal to the Total Written Bytes 
	 (see @ref primary_size_attributes for definition).
	 @return #XTVFS_E_BOF if the offset is less than the 'Min Offset' (see @ref primary_size_attributes for definition).
	 @return Other #XTVFSSTATUS values as appropriate
*/
XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks(
				xtvfsFile		handle,
				XI64*			offset,
				XI64*			pnumbytes,
				LBA*			lba,
				XTVFSDMACB		pdmacompletecb
				);

/**  @brief Deletes a file. 
      @param[in] fileName The name of the file to delete  
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Delete(
				char*		fileName
				);

/**  @brief Renames a file. 
     @param[in] oldFileName The current name of the file to be renamed  
     @param[in] newFileName The new name for the file 
     @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Rename(
				char*		oldFileName,
				char*		newFileName
				);


/**  @brief Retrieves a file's attributes.
      @param[in] filename Name of file 
      @param[out] info see #XTVFSFileStatus
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_stat(
				char*			filename,
				XTVFSFileStatus* info
				);

/**  @brief Returns the safe offset of a stream file (for recovery after power cut).
			This value is the recommended size for Total Written Bytes. 			
			If the outcome is less or equal to the Min Offset of the file,
			the function shall return #XTVFS_E_BOF.
      @param[in] filename Pointer to the name of the stream file
      @param[out] safeOffset The recommended Safe offset that is calculated as the 
	  Total Written Bytes less two clusters. The value is returned in bytes.
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetSafeOffset(
				char*		filename,
				XI64*		safeOffset);

/* @} */   
/* End of File_Functions group */


/** @addtogroup Directory_Functions */
/* @{ */

 
 /**  @brief Creates a directory
      @param[in] path The path of the new directory
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_MkDir(
				char*		path
				);

/**  @brief Removes a directory.
      @param[in] path The path of the directory to be removed
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_RmDir(
				char*		path
				);


#define XTVFS_IsDir  XFS_IsDir

/**  @brief Tests whether a path is a directory
      @param[in] path The path to be tested
      @param[out] b_dir TRUE if it is a directory; otherwise FALSE
      @return #XTVFS_SUCCEED if path exists (whether or not it is a directory)
	  @return #XTVFS_E_NOENT if path does not exist
*/
XTVFSSTATUS XFS_IsDir(
				char*		path,
				Nboolean*	b_dir
				);



/**   @brief Starts a directory enumeration and returns the first entry in a directory.
	  After calling #XTVFS_GFirst, resources must be freed by calling #XTVFS_GDone
      @param[out] statobj A structure describing the directory entry information; also used as an iterator object used by #XTVFS_GNext.
	  @param[in] pattern A pattern which contains both a path specifier and a search pattern, 
		e.g.: "A:\BIN\UU*.*" or "*.*"
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GFirst(
				xtvfsStatusObject*	statobj,		
				char*				pattern			
				);					


/**  @brief Continues with the directory search initiated by XTVFS_Gfirst
      @param[in, out] statobj 
	  IN - previous entry; 
	  OUT - next entry
      @return #XTVFS_SUCCEED upon success
      @return Other value for failure, including the case where last entry was reached.
	  @see XTVFS_GFirst, XTVFS_GDone
*/
XTVFSSTATUS XTVFS_GNext(
				xtvfsStatusObject*	statobj
				);

/**   @brief Frees XTVFS_Gnext and XTVFS_GFirst resources
      @param[in] statobj Entry received through #XTVFS_GFirst or #XTVFS_GNext.
      @return #XTVFSSTATUS
	  @see XTVFS_GFirst, XTVFS_GNext
*/
XTVFSSTATUS XTVFS_GDone(							
				xtvfsStatusObject*	statobj
				);


/** @brief Lists all directory entries that match specified rules and allows a callback routine to process each entry. 
	This routine traverses a subdirectory tree. 
	It tests each directory entry to determine if it matches the user-supplied selection criteria. 
	If it does match the criteria, a user-supplied callback function is called. 
	It is prohibited to call any XTVFS function from the *pxtvenumcb. 
      @param[in] root_search The root of the search, for example "A:\" or "A:\USR"
      @param[in] match_flags Criteria indicating which files or directories to enumerate. 
	  The following flags may be bitwise ORed:
	  #XTVFS_MATCH_DIR, #XTVFS_MATCH_FILES, #XTVFS_MATCH_DOT, #XTVFS_MATCH_DOTDOT
      @param[in]  match_pattern Standard wildcard pattern for matching.

		"*" and "*.*" are identical and will match any file name.
		"*.[pat]" will match any file with extension [pat]. E.g. "*.STR" will match stream1.str.
		"[pat].*" will match any file with prefix [pat]. E.g. "data.*" will match data.txt and data.fil.
		"?" matches against any character. E.g. "data?.*" will match against data1.str and datax.txt.
		
      @param[in]  maxdepth Maximum depth of the traversal. Set to 1 to scan only one level. Set to 99 to scan at all levels.
      @param[in]  pxtvenumcb The user callback function (see #XTVENUMCB)
	@return #XTVFS_SUCCEED upon successful enumeration
	@return #XTVFS_ERROR if the enumeration stops due to a non-zero return value from pxtvenumcb
	@return Other error values in case of failure
*/
XTVFSSTATUS XTVFS_Enumerate(						
				char*				root_search,	
				int					match_flags,	
				char*				match_pattern,
				int					maxdepth,		
				XTVENUMCB			pxtvenumcb
				);

/**  @brief Returns the size of a directory (all the files in the directory)
      @param[in] DirectoryPath Directory path
      @param[out] DirSize Size of directory in bytes
      @return #XTVFS_SUCCEED if OK
	  @return Other if error 
*/
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath, XI64 *DirSize);


/**  @brief Returns the size of a directory (all the files in the directory, including subdirectories)
      @param[in] DirectoryPath Directory path - limited to 197 characters (EMAXPATH - 3).
      @param[out] DirSize Size of directory in bytes
      @return #XTVFS_SUCCEED if OK
      @return XTVFS_E_ARGUMENT if DirectoryPath is too long
	  @return Other if error 
*/
XTVFSSTATUS XTVFS_GetDirSizeRecursive(char *DirectoryPath, XI64 *DirSize);


/* @} */   
/* End of Directory_Functions group */

				
/** @addtogroup General_File_System_Functions */
/* @{ */

/**  @brief Initializes XTVFS and binds and mounts the internal disk.
		This function is called when turning on the set-top box, before calling any other XTVFS function.
		This function can be called several times. It will initialize the file system only on the first call.
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Init(void);

/**  @brief Initializes XTVFS.
	  This function defers from XTVFS_Init in that it does not bind and mount the internal disk.
	  This function can be called several times. It will initialize the file system only on the first call.
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_InitOnly(void);


/**  @brief Undoes all initializations performed in XTVFS_Init.
			Brings XTVFS to the same state as it was before #XTVFS_Init was called.
			An exception to this may be in platforms that don't support task termination, 
			where the XTVFS task will continue to live.
			Flushes data to internal disk, if required. 
			 
      @return #XTVFSSTATUS

	@pre All files should be closed and all partitions should be unmounted and unbound.
	XTVFS shall unmount and unbind partitions and close files if necessary but will issue warnings.

	@post Current limitation is that the STB must be rebooted after shutdown, in order to re-init XTVFS properly.
*/
XTVFSSTATUS XTVFS_ShutDown(void);

/**  @brief Retrieves the duration of the last mount of a partition in milliseconds.
	  The mount may be explicit (triggered by #XTVFS_Mount) or 
	  implicit (in case of internal disk, started from #XTVFS_Init).
      @param[in] pPartPath Partition Name
	  @param[out] duration The time it took for the partition to mount

      @return #XTVFS_SUCCEED if the partition is mounted
	  @return #XTVFS_ERROR if the partition is mounted or unknown
*/
XTVFSSTATUS XTVFS_GetMountDuration(char *pPartPath, XULONG *duration);

/**  @brief Retrieves the amount of free space in the stream part of this partition
	@param[in] pPartPath Partition name
	@param[out] diskInfo Free space information
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_DiskFreeSpace(
				char*			pPartPath,
				XTVFSSpaceInfo*	diskInfo
				);
/**  @brief Retrieves the amount of free space in the data part of this partition. added in MSCQ1076385.
	@param[in] pPartPath Partition name
	@param[out] diskInfo Free space information
	@param[out] pAadditionalConstSizeMB const data in MB 
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_DiskDataFreeSpace(
				char*			pPartPath,
				XTVFSSpaceInfo* diskInfo, /* total + free */
				unsigned long * pAadditionalConstSizeMB
				);

/**  @brief Retrieves the cluster size associated with a particular file
	@param[in] handle Handle of file
	@param[out] pClusterSize Cluster size in bytes
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetFileClusterSize(
				     xtvfsFile handle,
				     XULONG*   pClusterSize
				     );


/**  @brief Retrieves buffer alignment required to ensure that operations will be done using DMA, 
	 and the sector size of the internal disk. 
	 
	 @param[out] pReqAlign 	 
	 Returns the bit mask of required alignment (bit mask = required alignment - 1).
	 Example: For a required alignment of 512 bytes, the mask will be 0x1ff (511).  @n
	 Checking the alignment:  @n
	 If (mask & buffer_address) != 0x0000000, then the buffer is not aligned properly. @n
	 In order to align an address (works only for powers of 2): a_buff = ((XULONG)buff + mask) & ~mask. @n
	 For 8-alignment of a buffer, the mask will be 0x0007.
	 
	 @param[out] pSectorSize The sector size in bytes
     
	 @return #XTVFSSTATUS

*/
XTVFSSTATUS XTVFS_RequiredAlignment(
			XULONG*    pReqAlign,
			XULONG*    pSectorSize
				    );

/**  @brief Requests exclusive access to the internal disk for a third party 
(e.g., record and play drivers or an additional file system on the same hard drive)
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_ClaimDiskAccess(void);

/**  @brief Releases exclusive access to the internal disk
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_ReleaseDiskAccess(void);

/**  @brief Formats a given disk according to its size as a single partitioned disk. 
	 @param[in] pPartPath The name of the disk partition to format.   {SIZENULL SIZECONST(3)}
     @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_Format(
				char *pPartPath
				);

/**  @brief Formats a given disk according the given parameters in the parameters bag.

		@param[in] pPartPath The name of the disk partition to format.   {SIZENULL SIZECONST(3)}
		@param[in] handle Object with additional information set by the caller {HANDLE}
		@return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_FormatEx(
						 char *pPartPath, 
						 int handle);

/**  @brief Mark a partition as visible/invisible.

		@param[in] pPartPath The name of the disk partition.for example: "A:"
		@param[in] visible 'XFALSE' to make XTVFS invisible for PC without loosing the recordings on existing HDD.
					'XTRUE' to make an invisible partition as visible.
		@return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_SetPartitionVisibility( char *pPartPath, XBOOL visible);


/** @brief Callback called when a format on the internal disk completes either successfully or not.

      @param[in] formatStatus status of the format process as returned by the XTVFS_Format. 

      @return XTVFS_SUCCEED means format succeeded. 
		Any other value indicates that the format failed (which leaves the disk in bad format).
*/
typedef void (*XtvfsInternalDiskFormatNotificationCb)(XTVFSSTATUS formatStatus);


/** @brief Requests notification on format done on the internal disk. An internal disk is identified by having the drive letter “A:”.
		This function can be called only once, and the registration cannot be removed.
		The function will be called in any case, even if the format operation failed.

      @param[in] cb function to be called at the end of a format operation on the internal disk.

      @return #XTVFS_SUCCEED upon success
                        #XTVFS_ERROR if a function was already registered. 
*/
XTVFSSTATUS XTVFS_RequestInternalDiskFormatNotification(XtvfsInternalDiskFormatNotificationCb cb);


/** @brief Checks the XTVFS metadata on a partition. If the fix option is enabled, XTVFS tries to fix it as possible.
@param[in] pPartPath The drive name.
@param[in] mode How to run (check only or check & fix) See #XFS_CHECK_MODE []
@param[out] result Check result: @n
		XFS_CHECK_OK		= 0,	 XTVFS could be mounted @n
		XFS_CHECK_FATAL	= 1,	 XTVFS is damaged with no possibility to restore @n
		XFS_CHECK_FAILED	= 2,	 XTVFS is damaged, but it is possible to restore
@return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_CheckFileSystem (char *pPartPath, XFS_CHECK_MODE mode, XFS_CHECK_RESULT *result);


/** @brief Gets the state of an XTVFS partition. This function may be called at any time.
	@param[in] pPartPath Pointer to the name of the partition.
	@param[out] pstate Partition states
	@return #XTVFS_SUCCEED if pPartPath was bound
	@return Error value if pPartPath is not a bound partition
*/
XTVFSSTATUS XTVFS_GetPartitionState(						
				char *pPartPath,					
				XTVFS_PARTITION_STATE *pstate
				);

/**  @brief Converts state into state name (for debug purposes)
@param[in] state The state to be translated (see @ref XTVFS_PARTITION_STATE)
@return Name of state
*/
const char * XTVFS_GetPartitionStateName (
				XTVFS_PARTITION_STATE state
				);

/** @brief Retrieve the number of sectors (512 bytes) in a device.  

	@param[in] drive_letter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
	@param[out] p_num_sectors - number of sectors in the device as reported by the drivers

	@return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_GetDeviceSize(char *drive_letter, XSECTOR *p_num_sectors);

/** @brief Get the recommended file offset and size alignment for 
		XTVFS_Read and XTVFS_Write. Using unaligned offset and size may 
		cause performace hit.

	@param[in] pPartPath - pointer to a path name of a file or a folder 
	@param[out] pAlignSize - alignment size. Could be 512 or 4096.

	@return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_GetFormattedDiskAlignSize(char *pPartPath, int *pAlignSize);

/* @} */   
/* End of General_File_System_Functions group */


/* *****************************************************************************/
/* power state functions */
/* *****************************************************************************/  

/** @addtogroup Power_State_Control */
/* @{ */

/** @brief Changes the HD power state
	@note When a power state change has completed, the XTVFS should notify the power management component 
		using the #XTVFS_POWER_STATE_CHANGED_NOTIFY callback function 
		(assuming this function was registered via the #XTVFS_AttachPowerObserver function).
	@param[in] pPartPath Partition name for which to get state. {SIZENULL SIZECONST(4)}
	Note that the operation relates to the entire HD on which the partition resides.
	@param[in] powerState The new HD power state
    @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_SetPowerState(
				char			*pPartPath,
				XTV_POWER_STATE powerState
				);


/**  @brief Queries the power state
	@param[in] pPartPath Name of the partition for which to get state. {SIZENULL SIZECONST(4)}
	Note that the operation relates to the entire HD on which the partition resides.
	@param[out] powerState The current HD power state
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetPowerState(
				char			*pPartPath,
				XTV_POWER_STATE *powerState
				);

/**  @brief Callback function to inform about power state change {ASYNC}
	@param[in] pPartPath Name of the partition for which the state was requested {SIZENULL SIZECONST(4)}.
	Note that the operation relates to the entire HD on which the partition resides.
	@param[in] powerState The new power state
*/
typedef void (*XTVFS_POWER_STATE_CHANGED_NOTIFY)(
				char			*pPartPath,
				XTV_POWER_STATE powerState
				);

/**  @brief Registers a power observer callback function with XTVFS. 
Only one callback function may be attached to XTVFS.
It will be the function used in the latest #XTVFS_AttachPowerObserver call. 
	@param[in] callback Pointer to the callback function to be called upon a change to the HD power state
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_AttachPowerObserver(XTVFS_POWER_STATE_CHANGED_NOTIFY callback);

/**  @brief Inquires which power states XTVFS supports
	@param[in] pPartPath Partition name for which to get state. {SIZENULL SIZECONST(4)}
	@param[out] powerStates The HD power states (bitwise OR of all states (see @ref Power_State_Control).
	Note that the operation relates to the entire HD on which the partition resides.
      @return #XTVFSSTATUS
*/
XTVFSSTATUS XTVFS_GetAvailablePowerStates(
				char			*pPartPath,
				int				*powerStates
				);


/**  @brief Indicates whether I/O operations may be performed during the specified power state. @n
		Almost all XTVFS functions use the disk I/O operations. Those functions will return #XTVFS_E_POWER error code in the power states, for which #XTVFS_PowerReady returns 0.	
       @note Different I/O operations may be allowed for various states when more than one storage device is in use. 
		For example, if both a hard disk and a removable drive are present in the STB, call this function once for 
		each drive to determine its capabilities in a particular power mode state.
	@param[in] pPartPath Partition name for which to get state {SIZENULL SIZECONST(4)}.
	Note that the operation relates to the entire HD on which the partition resides.
	@param[in] powerState The HD power state (see @ref Power_State_Control)
      @return 
	  - 1: I/O operations can be performed
	  - 0: I/O operations cannot be performed
*/
int XTVFS_PowerReady(
				char			*pPartPath,
				XTV_POWER_STATE powerState
				);
/* @} */   
/* End of Power_State_Control group */

/** @addtogroup HD_HEALTH_TESTS */
/* @{ */

/** @brief Callback for asynchronous function #XTVFS_TestExecuteOnDisk. 
	Called upon completion or abortion of test. {ASYNC}
	@param[in] ppart_id Partition for which the test was executed {SIZENULL SIZECONST(4)} @n
	Note: When the test relates to a physical device, the partition will indicate the device.
	@param[in] test_id Test that was performed
	@param[in] outParams Pointer received from XHddLowTestExecuteOnDisk, containing the results.
    @return #XTVFSSTATUS
*/
typedef void (*XTVFS_TestCallback)(
		char* 	ppart_id,
		int		test_id,
		void	*outParams
		);

/**  @brief Executes test
	@param[in] ppart_id Partition name {SIZENULL SIZECONST(4)} @n
	Note: When the test relates to a physical device, the partition will indicate the device.	
	@param[in] test Identifier of the test to run (list defined in XHddTest_TestType)
	@param[in] inParams Pointer to memory containing input parameters for the test
	@param[out] outParams Pointer to memory containing input parameters for the test
	@param[in] callback Callback for reporting the outcome of the test. May be set to NULL.
    @return 
	if callback == 0 or test == XHDDTEST_TESTS_SUPPORTED, function is synchronous @n
	else checks parameters @n
		if something wrong - return XTVFS_ERROR @n
		else function is asynchronous, returns immediately #XTVFS_SUCCEED and calls callback upon test end or abort
	@pre No other tests are currently running on the same partition or device. 
*/
XTVFSSTATUS  XTVFS_TestExecuteOnDisk (
		char				*ppart_id,
		int					test,
		void				*inParams,
		void				*outParams,
		XTVFS_TestCallback	callback
		);

/** @brief Defines the callback that notifies the completion of an asynchronous test abortion. {ASYNC}
	@param[in] ppart_id Partition name {SIZENULL SIZECONST(4)}. @n
	Note: When the test relates to a physical device, the partition will indicate the device.	
	@param[in] test_id Identifies the test. One of the values defined in the XHddTest_TestType enumeration
	@param[in] abortResult Pointer received from #XTVFS_TestAbortAsynch, containing the abort result
								      (i.e., one of the values of XHddTest_AbortResult)
*/
typedef void (*XTVFS_TestAbortCallback)(
		char* 	ppart_id,
		int		test_id,
		int     *abortResult
		);


/** @brief Asynchronously aborts a test being performed currently.
	@param[in] ppart_id Partition name {SIZENULL SIZECONST(4)} @n
	Note: For validation only, since only a single test can be performed.
	@param[in] test_id Identifies the test to abort @n
	Note: For validation only, since only a single test can be performed.
	@param[out] abortResult Abort result (one of XHddTest_AbortResult)
	@param[in] callback Function to be called when abort is finished
    @return #XTVFS_SUCCEED if: @n
		1.	Going to abort the test (i.e., abortResult = XHDDTEST_ABORT_IN_PROCESS). After the abort has finished,
			the callback of the abort will be called, followed by the callback of the test (if required). @n
		2.	If aborting the test takes very little time (less than 10 msec), the abort will be synchronous, @n
			return abortResult = XHDDTEST_ABORTED, and the abort callback will not be called.
			The callback of the test will be called (if required).
	@return #XTVFS_ERROR if unable to abort the test or if no test is running. 
	
	@post If reason is XHDDTEST_ABORTED — no callback expected.
	@post If reason is XHDDTEST_NO_TEST_RUN — no callback for this function is expected, 
	but a callback for the test may be waiting in queue in case of race condition.
	@post If reason is XHDDTEST_NOT_ABORTED — callback for abort will not be called, but callback for the test is still expected.
*/
XTVFSSTATUS XTVFS_TestAbortAsynch(
		char*					ppart_id,
		int						test_id,
		int						*abortResult,
		XTVFS_TestAbortCallback callback
		);

/** @brief Retrieves information on a drive
	@param[in] ppart_id Partition name @n
	Note: When the test relates to a physical device, the partition will indicate the device.	
	@param[in] infoType Type of information to retrieve. Types are listed in XHddTest_InfoType enumeration.
	@param[in] inParams Input parameters, depending on infoType
	@param[out] outParams Output parameters, depending on infoType
    @return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS  XTVFS_TestGetInfo (
		char				*ppart_id,
		int					infoType,
		void				*inParams,
		void				*outParams
		);

/* @} */   
/* End of HD_HEALTH_TESTS group */


/** @addtogroup BIND_AND_MOUNT */
/** @{ 

Binding []
*/

/** @brief Maximum size for disk label name, NOT INCLUDING null terminator. Name is expected to be in the format of 8.3. */
#define XTVFS_MAX_DISK_LABEL_NAME (12) 

#define XTVFS_MAX_DEVICE_NAME	(64)

/** @brief XTVFS invalid ppart info bag handle */
#define INVALID_PPART_INFO_BAG_HANDLE -1 

/** @brief Binds a partition using the data contained by PpartInfoHandle. 
                
	@param[in] device_name Ignored
	@param[in] partition_name The system-level recognized name of the partition, e.g. /dev/sda1 in Linux. {SIZENULL SIZECONST(XTVFS_MAX_DEVICE_NAME)}
	@param[in] drive_letter A string consisting of a letter and a colon (e.g., "A:") to be associated with the partition.
	The association is not persistent between reboots and is valid until a call to XTVFS_Unbind is made. {SIZENULL SIZECONST(3)}
	@param[in] PpartInfoHandle Must be equal to INVALID_PPART_INFO_BAG_HANDLE
				
    @return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_Bind (char *device_name, char *partition_name, char *drive_letter,int PpartInfoHandle);


/** @brief Cancels the association between the letter and a partition, previously created by XTVFS_Bind. 
	@param[in] pPartPath drive letter to unbind {SIZENULL SIZECONST(3)}
    @return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_UnBind(char *pPartPath);

/** @brief Sets a persistant label to the partition
	@param[in] pPartPath Partition {SIZENULL SIZECONST(3)}
	@param[in] label Label to set; the label must not be longer than #XTVFS_MAX_DISK_LABEL_NAME characters {SIZENULL SIZECONST(XTV_DISK_LABEL_LENGTH)}
    @return #XTVFS_SUCCEED if OK
	@return Error values if path is not recognized or label contains more than #XTVFS_MAX_DISK_LABEL_NAME characters (not including the null terminator)
*/
XTVFSSTATUS XTVFS_SetPartitionLabel (char *pPartPath,char *label);

/** @brief Gets the persistant label of the partition
	@param[in] pPartPath Partition {SIZENULL SIZECONST(3)}
	@param[out] label Label to get; buffer must contain at least (#XTVFS_MAX_DISK_LABEL_NAME+1) bytes {SIZENULL SIZECONST(XTV_DISK_LABEL_LENGTH)}
    @return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_GetPartitionLabel(char *pPartPath,char *label);

/** @brief Allocates a parameter bag for setting partition parameters
	@param[in] pPartPath Ignored (to be deprecated when possible) {SIZENULL SIZECONST(3)}
	@param[out] handle Handle to be used for setting information and passing it. 
    @return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_CreatePpartInfoBag(char *pPartPath,int *handle);

/** @brief Deallocates a partition parameter bag
	@param[in] handle Handle to destroy
    @return #XTVFS_SUCCEED if OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_DestroyPpartInfoBag(int handle);

/** @brief Sets the partition directory entry (in the root directory) update scheme and
			enables control over the number of writes into the root directory 
	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_SetPpartInfoDontUpdateModificationTime(int handle); 


/** @brief Sets a 4k layout for the partition. 
 
	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_SetPpartInfoFourKPartitionLayout(int handle);

/** @brief Sets the partition type. 
	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@param[in] partition_type The partition type for the partition.
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_SetPpartInfoPartitionType(int handle, XPARTITON_TYPE xpartition_type);

/** @brief Sets the additional constant size to add to the data partition. In general, the data partition
			size is a relative to the entire partition size. Setting this parameter adds a constant size
			to the data partition.

	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@param[in] additional_const_size constant size to be added to the data partition.
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.

*/
XTVFSSTATUS XTVFS_SetPpartInfoAdditionalConstSize(int handle,unsigned long additional_const_size);

/** @brief Sets the partition label. 
	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@param[in] partition_label The partition label for the partition. the label must not be longer than 
						#XTVFS_MAX_DISK_LABEL_NAME characters {SIZENULL SIZECONST(XTV_DISK_LABEL_LENGTH)}
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_SetPpartInfoPartitionLabel(int handle,char* partition_label);

/** @brief Sets the partition visibility for Windows.
	@param[in] handle Parameter bag handle returned by #XTVFS_CreatePpartInfoBag
	@param[in] 1, if the partition shouldn't be visible for Windows, 0 - otherwise.
	@return #XTVFS_SUCCEED if OK
	@return Other, if error.
*/
XTVFSSTATUS XTVFS_SetPpartInfoInvisible(int handle, int isInvisible);

/** @brief Mounts a partition.
	
	The mount operation will be performed on either the device_name or the partition_name
	passed as parameters in #XTVFS_Bind.
	
	The mount operation will fail immediately and return #XTVFS_ERROR if the 
	partition was not formatted as an XTVFS partition. 

	The mount operation identifies the layout of the formatted partition from persistent data on the partition,
	as was written in the format operation. 

	XTVFS will not attempt to mount the partition as a FAT32 partition.

	@param[in] pPartPath The partition to mount {SIZENULL SIZECONST(3)}
    @return #XTVFS_SUCCEED if OK
	@return Other, if error.
	@post The correct state may be retrieved for the partition (e.g., if it is successful, #PARTITION_STATE_MOUNTED;
	if it fails, #PARTITION_STATE_MOUNT_TIMED_OUT or #PARTITION_STATE_MOUNT_FAILED).
*/
XTVFSSTATUS XTVFS_Mount (char *pPartPath);

/** @brief Unmounts the given partition letter and disables working on this partition
	@param[in] pPartPath The partition to prepare {SIZENULL SIZECONST(3)}
	@param[in] b_DiskExtracted Indicate whether the disk was physically extracted
    @return #XTVFS_SUCCEED If OK
	@return Other, if error
*/
XTVFSSTATUS XTVFS_UnMount (char *pPartPath,int b_DiskExtracted);

/** @brief Tests whether the partition has been mounted or not.
	@param[in] physical partition name e.g.  "A:", "B:",.. . In case pPartPath == NULL refer it as internal disk.
	@param[out] pIsMounted TRUE if it is mounted, otherwise FALSE
    @return #XTVFS_SUCCEED if pPartPath exists.
	@return Other, if error
*/
XTVFSSTATUS XTVFS_IsMounted (char *pPartPath, int* pIsMounted);

/*API's to get the state of the mount: fast(with fs check on umount) or usual (fs check on mount)
*/
void XTVFS_SetFastMount(XBOOL arg);
XBOOL XTVFS_GetFastMount(void);

/* @} */   
/* End of BIND_AND_MOUNT group */

/** @defgroup DEPRECATED Deprecated Functions and Definitions */
/** @{ */

#define XTVFS_64 /*!< @brief Deprecated. Clients already using this define should keep only code under this define. */

/** @deprecated */
typedef enum xtvfs_event_tag
{
	XTVFS_EVENT_MOUNT			= 1,
	XTVFS_EVENT_UMOUNT			= 2
} XTVFS_EVENT;

/** @deprecated */
typedef void (*XTVFS_ObserverNotify)(char* pPartPath, XTVFS_EVENT event);

/** @deprecated */
XTVFSSTATUS XTVFS_ObserverRegister(char* pPartPath, int eventMask, XTVFS_ObserverNotify callback, int* observerHandle);

/** @deprecated */
XTVFSSTATUS XTVFS_ObserverUnRegister(int observerHandle);

/** @deprecated */
typedef unsigned long XTVFS_STATE;

/** The following definitions are for backwards compatibility.
They should not be used. Instead, the PARTITION_STATE structure is to be used. */
#define XTVFS_STATE_UNDEF (PARTITION_STATE_UNDEF)
#define XTVFS_STATE_WORKING (PARTITION_STATE_MOUNTED)
#define XTVFS_STATE_INIT_NOT_INITIALISED (PARTITION_STATE_BOUND)
#define XTVFS_STATE_INIT_FAILED (PARTITION_STATE_MOUNT_FAILED)
#define XTVFS_STATE_INIT_TIMED_OUT (PARTITION_STATE_MOUNT_TIMED_OUT)
#define XTVFS_STATE_FORMAT_FAILED (PARTITION_STATE_FORMAT_FAILED)
#define XTVFS_STATE_FORMAT_IN_PROCESS (PARTITION_STATE_LAST + 1)
#define XTVFS_STATE_SHUTDOWN_IN_PROCESS (PARTITION_STATE_LAST + 2)
#define XTVFS_STATE_INIT_IN_PROCESS (PARTITION_STATE_LAST + 3)
#define XTVFS_STATE_INIT_FATAL (PARTITION_STATE_LAST + 4)
#define XTVFS_STATE_FATAL_ERROR (PARTITION_STATE_LAST + 5)

/**  @brief deprecated
*
*  @param[in] pPartPath {SIZENULL SIZECONST(4)}
*  @param[out] pstate
*
*  @deprecated See XTVFS_GetPartitionState
  */
XTVFSSTATUS XTVFS_GetState(
						   char *pPartPath,
						   XTVFS_STATE *pstate
						   );

/** @deprecated. See XTVFS_GetPartitionName */
const char * XTVFS_GetStateName (
								 XTVFS_STATE state
				);



/** @deprecated. See XTVFS_GetMountDuration */
XULONG XTVFS_GetXtvfsInitDuration (char *pPartPath);

/** @deprecated */
typedef unsigned char   XTVFS_Trans;

/** @deprecated */
#define ILLEGAL_CONTEXT		(-1)

/** @deprecated */
int         XTVFS_Read(
					   xtvfsFile	handle,
					   char*		buffer,
					   int			numbytes
					   );

/** @deprecated */
int         XTVFS_Write(
						xtvfsFile	handle,
						char*		buffer,
						int			numBytes,
						XTVFS_Trans trans_handle
						);


/** @deprecated */
XTVFSSTATUS XTVFS_OpenContext(					
							  int*			context			
							  );

/** @deprecated */
XTVFSSTATUS XTVFS_CloseContext(					
							   int				context		
							   );

/** @deprecated */
XTVFSSTATUS XTVFS_GetContextError(
								  int			context
								  );

/** @deprecated */
XTVFSSTATUS XTVFS_OpenEx(
						 char*		filename,
						 xtvfsMode	mode,
						 XI64*		pfilesize,
						 xtvfsFile*	handle,
						 int			context
						 );

/** @deprecated */
XTVFSSTATUS XTVFS_DeleteEx(
						   char*		fileName,
						   int			context
						   );

/** @deprecated */
XTVFSSTATUS XTVFS_RenameEx(
						   char*		oldFileName,
						   char*		newFileName,
						   int			context
						   );

/** @deprecated */
XTVFSSTATUS XTVFS_StatEx(
						 char*			 filename,
						 XTVFSFileStatus* info,
						 int				 context
						 );

/** @deprecated */
XTVFSSTATUS XTVFS_GetSafeOffsetEx(
								  char*		filename,
								  XI64*		safeOffset,
								  int			context
								  );

/** @deprecated */
XTVFSSTATUS XTVFS_MkDirEx(
						  char*			path,
						  int				context
						  );

/** @deprecated */
XTVFSSTATUS XTVFS_RmDirEx(
						  char*			path,
						  int				context
						  );

/** @deprecated */
XTVFSSTATUS XTVFS_GFirstEx(
						   xtvfsStatusObject*	statobj,
						   char*				pattern,
						   int					context
						   );

/** @deprecated */
XTVFSSTATUS XTVFS_EnumerateEx(
							  char*			root_search,
							  int				match_flags,
							  char*			match_pattern,
							  int				maxdepth,
							  int				context,
							  XTVENUMCB		pxtvenumcb
							  );


/** @deprecated */
XTVFSSTATUS XTVFS_GetLastError(void);

/** @deprecated */
typedef struct
{
	XI64 totalReleasedSpace;
	XI64 hiddenSpace;
}XTVFSHiddenSpaceInfo;

/** @deprecated */
XTVFSSTATUS XTVFS_GetTotalReleasedDiskSpace(
    char*				    drive,
	XTVFSHiddenSpaceInfo *	hiddenSpaceInfo
	);

/** @deprecated */
XTVFSSTATUS XTVFS_setCWD(							
						 char*		path			
						 );

/** @deprecated */
XTVFSSTATUS XTVFS_getCWD(
						 char*		path
						 );

/** @deprecated */
XTVFSSTATUS XTVFS_setContextCWD(
								int				context,
								char*			path
								);

/** @deprecated */
XTVFSSTATUS XTVFS_getContextCWD(
								int				context,
								char*			path
								);


/** @deprecated */
XTVFSSTATUS XTVFS_PpartFreeSpace(				/* Calculates the amount of free disk space of given disk partition */
				char*			pPartPath,			/* in, The name of the disk partition to be checked for free disk space, i.e "A:" */
				XTVFSSpaceInfo*	ppartInfo		/* out, free disk space information */
				);

/** @deprecated */
XTVFSSTATUS XTVFS_GetPpartRequiredAlignment(
	char *ppart,
	XULONG* pReqAlign, 
	XULONG* pSectorSize);


/** @deprecated */
XTVFSSTATUS  XTVFS_TestAbort(
							 char	*ppart_id,
							 int		*result
							 );


/** @deprecated */
XTVFSSTATUS XTVFS_SetPpartInfoSectorSize(int handle,XUSHORT sector_size);

/** @deprecated */
XTVFSSTATUS XTVFS_SetPpartInfoTotalSectors(int handle,XI64 *xtotal_sectors);

/** @} */
/* end of DEPRECATED group */



#ifdef __cplusplus
}
#endif

#endif            /* H_XTVFSAPI */


/* 

  Non-Compatible Changes:

	Removed xtvfsFileSystem structure definition.
	Removed XTVFS_GetFileSystem function declaration.
	Removed XTVFS_GetNumFilesystem function
	Removed XTVFS_setReachedMinNotify
	Removed typedef of XTVMinNotifyCB

	In XTVFSFileStatus the following changes were made:
	
	  st_ppart --> deprecated_st_ppart
	  st_ino --> deprecated_st_ino
	  st_nlink --> deprecated_st_nlink
	  st_rppart --> deprecated_st_rppart
	  st_x_atime --> deprecated_st_atime
	  st_x_ctime --> deprecated_st_ctime
	  fattribute --> deprecated_fattribute	  
	  st_x_mtime: removed #define st_mtime	st_x_mtime (under #ifndef XTVFS_CONFIG_POSIX_IO). Now only st_x_mtime is supported.
	
	  
	XTVFS_INVALID_NUM removed.

	Removed definition of XFS_S_IFDIR, XFS_S_IFREG, XFS_S_IWRITE, XFS_S_IREAD

XTVFS_STATE changed from enum to #defines which map to a new 
enum XTVFS_PARTITION_STATE. XTVFS_STATE_MAX_COUNT was entirely removed.

In xtvfsStatusObject change fields names as follows:
context --> private_context
pname --> private_pname
pext --> private_pext
pext --> private_path
pobj --> private_pobj
pmom --> private_pmom

Removed function XTVFS_GetParClusterSize

Removed XTVFS_ReleaseDiskAccessEx and XTVFS_ClaimDiskAccessEx

Removed XTVFS_CreateTransaction and XTVFSSTATUS XTVFS_CloseTransaction (both not implemented)

Removed support for XTVFS_MATCH_VOL


*/

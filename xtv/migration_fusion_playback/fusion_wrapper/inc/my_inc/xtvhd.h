/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  \*****************************************************************************/

  /*! @mainpage XTV File System Low Level Interface

      @image html NDSLogo.gif

  @section Document Information & Copyright

        Document Title: XTV: XTV File System Low Level Interface   @n
        Document Number: XTV-API-064  (Legacy no. XT-T064)    @n
        Revision: 14 @n
        Release date: 30 April 2009  @n
        Owner: Yigal Reiss  @n
        Writer: Mordechai Brown   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n@n
        ©NDS Limited 2009. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property of NDS Limited.
        The technologies herein may be the subject of patents pending and granted or other similar protection.
        This document must not be used for commercial purposes other than your own internal discussions, nor copied,
         disclosed, reproduced, stored in a retrieval stem, or transmitted in any form or by any means (electronic,
         mechanical, photocopying, recording, or otherwise), or otherwise used, whether in whole or in part except
         in accordance with the prior written agreement of NDS Limited.
        NDS Limited reserves the right to request the return of this document at any time and any copies thereto.
        NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

  @section Introduction
XTV “eXtends” the digital television system by allowing viewers to store incoming events for access at a later date. To enable this functionality, 
the customer’s set-top box (STB) contains a storage disk (HDD). This document describes the interface between the clients of the storage device and HDD Driver in the XTV STB.
This interface is responsible for reading sectors, writing sectors, power management, error handling, 
disk health inquiries, and running S.M.A.R.T. disk tests and ATA commands.
Additional background can be found in document XTV-REQ-1005.

Although designed mainly for XTVFS operation, other components can use this API at times when is not used by XTVFS, 
for example, before XTV is started, in order to perform a built-in self-test or at times of fatal error testing when XTV operation is suspended.
 
 
  @section Scope
This API is intended for vendor engineers who provide the software drivers for the XTV STB, as well as for developers of other components using this API.
Readers of this document are expected to have basic knowledge of HDD operation.


  @section References
   @b XTV-REQ-1005	<i>Hard Disk Drive Handling in PVRs </i> @n
   @b XT-T647			<i>XTVFS Health Check Test Guide </i> @n
   @b INCITS 397-2005 (D1532): <i> AT Attachment with Packet Interface - 7,</i> International Committee for Information Technology Standards, Technical Committee T13 ATA Specification (ver. 7)  www.t13.org @n
   This document describes ATA version 7.  However, if there is a version specific issue in the following sections, it is identified by version number.@n
 
  @section Terms Terms and Definitions

    The following terms are used in this document.@n

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Term</b></TD>
      <TD ALIGN = "left"> <b>Definition</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ATA </TD>
      <TD ALIGN = "left"> Advanced Technology Attachment; a standard interface for connecting storage devices such as hard disks. </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ATA7 </TD>
      <TD ALIGN = "left"> Version 7 of the ATA standard (D1532), where a streaming feature set was added </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> Client </TD>
      <TD ALIGN = "left"> Any software component calling a function described in this document </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> CRC </TD>
      <TD ALIGN = "left"> Cyclic redundancy check - a method for producing checksum data in order to detect errors in transferred data  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DMA </TD>
      <TD ALIGN = "left"> Direct Memory Access </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DST </TD>
      <TD ALIGN = "left"> Disk self-test - part of S.M.A.R.T. feature </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ECC </TD>
      <TD ALIGN = "left"> Error correcting code - a method for producing checksum data in order to detect errors in transferred data  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> HD </TD>
      <TD ALIGN = "left"> Hard disk </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> HDD </TD>
      <TD ALIGN = "left"> Hard disk drive </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ICRC error </TD>
      <TD ALIGN = "left"> Interface CRC error  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> IO or I/O </TD>
      <TD ALIGN = "left"> Input/output </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> IO operation or I/O operation </TD>
      <TD ALIGN = "left"> Any function that involves sending commands to the disk drive  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> LBA </TD>
      <TD ALIGN = "left"> Logical block addressing; a method for addressing the hard disk by a single sector number </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> OS </TD>
      <TD ALIGN = "left">   Operating system </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> Streaming feature set </TD>
      <TD ALIGN = "left">   An optional ATA7 feature that add read and write commands with streaming optimization</TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> S.M.A.R.T. </TD>
      <TD ALIGN = "left"> Self-Monitoring Analysis and Reporting Technology; reports on a variety of hard drive attributes </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTV </TD>
      <TD ALIGN = "left"> NDS's eXtended TV PVR product </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTVFS </TD>
      <TD ALIGN = "left"> XTV File System </TD>
    </TR>
    </table>

	
*/

/* End of Main Page */



/*!

 @defgroup Principles HDD Driver Principles of Operation

 @defgroup Init Initialization and Exiting
   @brief Initialization and Exiting

   @defgroup DiskAccess Disk Access

   @defgroup StreamAccess Streaming Commands Access
   
  @defgroup PowerStateControl Power State Control
   @brief Power State Control

  @defgroup HD_ATA_PASS_THROUGH_COMMAND ATA Pass-through Functions
   @brief  Functions to send ATA pass through command 

  @defgroup ErrHandling Error Handling

 @defgroup HDHealthCheck HDD Health Check

 @defgroup DEPRECATED Deprecated Functions and Definitions 
	The following commands and definitions should not be used in new designs.
	The following rules are applied to Deprecated Functions:
	- The commands and definitions are still part of the code for backward compatibility
	- Any callback function implemented by XTV will remain as is for backward compatibility, but will not have functional purpose in live software
	-  Any function that already had been implemented by HDD driver should stay as it is.

*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup Principles 

	This section describes the basic principles of operation of accessing the HDD in XTV-based systems.

	@section Serial Serialized Operation
	Only one IO operation is allowed at a time. A client should not call the HDD driver more than once at a time. 
	If more than one client needs to use the HDD driver, the following shall apply:
	- Only one client will call initialization and closing functions.
	- Clients should synchronize their operation such that only one call is sent at a time to the HDD driver.
	- If the HDD driver was called twice with an IO operation request, the driver should return the XSTATUS_IN_USE status value for the second call.

	@section Timeout I/O Operations Timeout
	The driver should implement a timeout measurement for all IO operations. The value of the timeout should follow the requirements of the ATA standard (D1532) and document XTV-REQ-1005.
	Currently, the standard specifies a timeout value of 30 seconds for regular IO operations. 
	Special cases (e.g., long DST test, spin up) should have the appropriate timeout as specified in the ATA standard (D1532).

	@section subasync Asynchronous Operations
	Some functions need to support the asynchronous method of calling the HDD driver. The use of this method does not conflict with the serial use of the driver (see @ref Serial). 
	This means that only one operation should be sent to the driver at any given time. It is the responsibility of the client that uses the asynchronous method to prevent a second call to the HDD driver
	while the previous call is still in progress.

	@section UseDma Using DMA
	The HDD driver must use DMA transfer for read and write operations, provided that the client meets the
	buffer alignment specified by the driver in #xtvfsl_drive_info::MemBufAlignment.
	When using DMA, the following should apply:
	- The HDD driver uses supplied data buffers and avoids data copy.
	- The HDD driver performs a single call to the HDD to transfer the data.

	@subsection UseDmaCache DMA usage and cached/non-cached memory
	In systems where cached memory exists, using cached memory for read and write operations can result in data corruption.
	To avoid such problem, one of the following methods should be used:
	- Clients use only non-chached buffers by static or dynamic allocation.
	- If flush/invalidate cache services are available, clients can use such servises to avoid the problem.
	- Flush/invalidate cache services can be used by HDD drivers prior to read/write operations.
	- The hardware provides an automatic means to prevent the problem.

	<B>The method to be used is project-specific. It should be resolved at the project configuration level.</B>
	
	 @section UseInt Using Interrupts
	 The driver must use OS waits for HDD operations. To enable this, the HDD driver should use the interrupt mechanism defined in the ATA standard.
	 Initialization should prepare the driver for this requirement. 
	
	 @section UseLba Using LBA Addressing
	 The driver must use LBA addressing for all read and write functions.
	
	@section subpwr Power Management
	 The status  @c XHddLow_POWER_STATE_NOT_READY will be returned when the HDD is in SLEEP or OFF power modes.

 	@section substream Streaming Feature Set
	The streaming feature set was introduced in version 7 of ATA standard (D1532) and is an optional feature.
	If it exists, it allows the host to specify the maximum time for the HDD to process errors during read and write operations. This reduces the time spent by disk drive on error handling, thus eliminating 
	delay in operation of video playback and recording operations.

	@subsection usestream Using the streaming feature set
	If the HDD supports this feature set, it is recommended that drivers make use of this feature for streaming data.
	The following is applied for streaming operation:
	- If the HDD driver uses streaming commands for streaming data, stream IDs other than 0, 6, and 7 should be used.
	- Stream ID 0 is intended to be general purpose. The HDD driver should be initialized to have a 0.5 second time limit, an allocation unit size of 64 sectors and R/W bit set to READ.
	- Clients using streaming commands (#XHddLowReadStream or #XHddLowWriteStream) can use stream ID 0. 
	If using other stream IDs (6 or 7), it is THE client'S responsibility to initialize stream setting.
	 
	@section suberr Error Reporting
	
	Most functions defined in this document return an XSTATUS value.  
	The following error codes are defined for all software components and can be used by all functions:

	    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Error Code</b></TD>
      <TD ALIGN = "left"> <b>Explanation</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> X_OK </TD>
      <TD ALIGN = "left"> The operation succeeded. For asynchronous mode: The operation has started </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XSTATUS_PARAM_ERROR </TD>
      <TD ALIGN = "left"> Invalid parameter e.g., wrong LBA </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XSTATUS_IN_USE </TD>
      <TD ALIGN = "left"> IO operation in progress </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XSTATUS_NOT_AVAILABLE </TD>
      <TD ALIGN = "left"> Function not implemented, to be used when desired functionality is missing or for stubs </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> X_ERROR </TD>
      <TD ALIGN = "left"> Error occurred, other than described by specific codes </TD>
    </TR>
    </table>
     
	Additional error codes to be used by IO operation functions:

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Error Code</b></TD>
      <TD ALIGN = "left"> <b>Explanation</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_TIMEOUT_ERR </TD>
      <TD ALIGN = "left"> Disk drive has not yet responded; function has timed out </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_ECC_ERR </TD>
      <TD ALIGN = "left"> Read operation ended with an ECC error </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_ICRC_ERR </TD>
      <TD ALIGN = "left"> CRC error on the interface bus between HDD and host, indicated by the ICRC status bit </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_POWER_STATE_NOT_READY </TD>
      <TD ALIGN = "left"> HDD power state is not ready (SLEEP or OFF modes) </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_NO_DISK_ERR </TD>
      <TD ALIGN = "left"> HDD is not connected to the box  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XHDDLOW_DISK_NOT_READY_ERR </TD>
      <TD ALIGN = "left"> HDD is not ready (DRDY not set or other fatal HDD problem) </TD>
    </TR>
    </table>

*/
/* @{ */
/* HddDDriver Principles of Operation */
/* no code here only documentation */
/* @} */
/* end of addto Principles group */

#ifndef _XTVHD_H_
#define _XTVHD_H_

/**********************************************\
INCLUDE FILES
\**********************************************/
#include "powerstate.h"
#include "ata_cmd.h"
#include "xsector.h"

/**********************************************\
DEFINITIONS
\**********************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup DEPRECATED 
*/

/* @{ */

/** @deprecated XHdd low status */
typedef enum xhddlow_status{
	XHddLow_OK						= 0,	/*!< @brief   Disk OK */
	XHddLow_BAD_FORMAT				= 1,	/*!< @brief   N/A */
	XHddLow_NO_CARD					= 2,	/*!< @brief    */
	XHddLow_BAD_CARD				= 3,	/*!< @brief   Fatal disk error (cannot work with the disk) */
	XHddLow_CHANGED_CARD			= 4,	/*!< @brief   N/A */
	XHddLow_CARD_FAILURE			= 5,	/*!< @brief   N/A */
	XHddLow_ID_ERROR				= 6,	/*!< @brief   Requested address cannot be found (e.g., LBA too big, LBA+BC too big) */
	XHddLow_ECC_ERROR				= 7,	/*!< @brief   ECC errors occurred */
	XHddLow_ARGS_ERROR				= 8,	/*!< @brief   Wrong arguments, e.g. wrong command code or wrong parameter */
	XHddLow_BUS_ERROR				= 9,	/*!< @brief   ICRC error, such as due to bad cable or too long cable */
	XHddLow_TIMEOUT					= 10,	/*!< @brief   Timeout has expired, but disk drive has not responded yet */
	XHddLow_POWER_STATE_NOT_READY	= 11,	/*!< @brief   Got I/O commands while disk’s power state is not ready (ATA sleep mode) */
	XHddLow_NOT_IMPLEMENTED			= 12,	/*!< @brief   Function not implemented */
	XHddLow_IN_USE					= 13	/*!< @brief   Previous IO operation is being performed */
} XHddLow_Status;

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup ErrHandling 
*/

/* @{ */

/*! @deprecated XHdd low  error reaction */
typedef enum xtv_hd_error_reaction{
	XHddLow_ABORT    = 1,		/*!< @brief   Cancel the operation that caused the critical error  */
	XHddLow_RETRY    = 2		/*!< @brief   Retry the operation that caused the critical error  */
} XHddLow_ERROR_REACTION;

/*===========================================================================*/
/** @deprecated The error handling function for critical errors. 
	This function is provided by client High in order for the HDD Driver to report disk problems

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] media_status The reason for the error (see #XHddLow_Status values)
     @param [in] sector The address of the sector involved in the input/output error
	
      @return  XHddLow_ERROR_REACTION   Expected values are: 
	@retval XHddLow_ABORT	Cancel the operation that caused the critical error
	@retval XHddLow_RETRY 	Retry the operation that caused the critical error

*/
typedef XHddLow_ERROR_REACTION  (*XHddLow_CRITICAL_ERROR_HANDLER)(int driveno, XHddLow_Status media_status, XSECTOR sector);

/* @} */
/* end of addto ErrHandling group */

/* @} */
/* end of addto DEPRECATED group */


/**********************************************\
FUNCTIONS PROTOTYPES
\**********************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup Init 

This section describes the functions used for initializing the HDD driver, and for allocating and subsequently releasing the resources that it needs to operate. 
In order to start using the HDD driver, the driver should be initialized by the #XHddLowInit function.
If the HDD driver was initialized, then each HDD should be made ready for access by calling #XHddLowOpen. The drive cannot be accessed before that. @n

The following sections describe the expected behavior of the driver after it is initialized. 

*/
/* @{ */
/* LowLevel HD layer initialization */

 
 
#define XHDDLOW_MODULE_NUMBER 60		/*!< @brief   module number in XHDDLOW_ERR macro 	*/
#define XHDDLOW_ERR(num)		(num?(num == 0xFFFFFFFF ? X_ERROR : X_ERR_CREATE(XHDDLOW_MODULE_NUMBER,num,txt)) : X_OK)

#define XHDDLOW_TIMEOUT_ERR			XHDDLOW_ERR(2)		/*!< @brief   Timeout has expired, but disk drive has not responded yet */
#define XHDDLOW_ECC_ERR				XHDDLOW_ERR(3)		/*!< @brief   Read operation ended with a ECC error */
#define XHDDLOW_ICRC_ERR			XHDDLOW_ERR(4)		/*!< @brief   ICRC error, such as due to bad cable or too long cable */
#define XHDDLOW_POWER_STATE_NOT_READY	XHDDLOW_ERR(5)	/*!< @brief   HDD power state is not ready (SLEEP or OFF modes) */
#define XHDDLOW_NO_DISK_ERR			XHDDLOW_ERR(6)		/*!< @brief   HDD is not connected to the box */
#define XHDDLOW_DISK_NOT_READY_ERR	XHDDLOW_ERR(7)		/*!< @brief   HDD is not ready (DRDY not set or other fatal HDD problem) */



/*! @brief XHdd low drive information
*/
typedef struct xtvfsl_drive_info{
	XUSHORT		StructureSize;
	/*!< @brief   Size of this structure, sizeof(XHddLow_DRIVE_INFO).@n
	This parameter is used to synchronize different versions of this API, 
	The caller @b must need to set the size that was allocated for this structure. 
	The HDD driver @b must not write beyond this size to avoid memory corruption. 
	The HDD driver should set this value to indicate to the client which fields were set */
	XUSHORT		SectorSize;			/*!< @brief   Size of sector. The value of 512 is the number found in all drives used today in PVRs. */
	XSECTOR		TotalLba;			/*!< @brief   Size of disk, count of blocks  */
	XUSHORT		NumCylinders;		/*!< @brief   Number of cylinders on the disk */
	XUCHAR		NumHeads;			/*!< @brief   Number of heads on the disk */
	XUCHAR		SecPTrack;			/*!< @brief   Number of sectors per track */
	XUCHAR		MediaDescriptor;	/*!< @brief   The descriptor for the media, according to FAT32 boot sector,  0xF8 for HD */
	XUCHAR		AllocationUnit;		/*!< @brief	  Count of sectors in cluster. Not used for HD */
	XUCHAR		Reserved[2];		/*!< @brief   Reserved[0] is used when ATA passthrough is not supported.
												It is the power of 2 of the physical sector size.
												It's value is 12 for 4k HDD and 9 for 512 HDD 
												Reserved[1] is reserved for future use */
	XULONG      MemBufAlignment;
	/*!< @brief   Recommended address alignment for memory buffers. Meaning that the start address of the buffer is a multiple of MemBufAlginment and
			the size of the buffer is a multiple of MemBufAlignment.@n
			The memory buffer alignment should allow I/O operations to and from this buffer, to use DMA transfer
			and to meet any other driver requirement. @n
			MemBufAlignment should be a number which is a power of 2 and not bigger than 512.			
			*/
} XHddLow_DRIVE_INFO;


/*===========================================================================*/
/** @brief Initializes the HDD Driver and registers the error handling function

     @param [in] errorHandler  A pointer to an @b obsolete error handler function.
	@note  New implementations should not call this function, but rather return error status. Other callbacks (e.g.  #XHDD_LOW_DMA_FINISHED) can be used.
    	
      @return  XSTATUS  Expected  values are: 
	@retval  X_OK	The operation succeeded.
	@retval  X_ERROR 	The operation failed
*/
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler);

/*===========================================================================*/
/** @brief Prepares the HDD Driver to work with the drive
	In addition to preparing the HDD Driver to work with the hard disk drive indicated by the parameter driveno, 
	the #XHddLowOpen function performs the following operations:
	- Fills in the disk characteristics of the XHddLow_DRIVE_INFO structure (see below)
	- Performs needed actions for the driver to work as required ( see @ref Principles).
	- Performs needed actions for the HDD to be ready for use after this call returns.
	

     @param [in] driveno  The number identifying the hard disk drive  
     @param [out] pinfo Pointer to the structure #xtvfsl_drive_info


	@pre  This function cannot be called twice. It should be called after #XHddLowInit or after #XHddLowClose.
	@post After calling this function, all other functions using the same driveno can access the drive.
	
      @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
XSTATUS XHddLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo);

/*===========================================================================*/
/** @brief Releases all resources allocated by the #XHddLowOpen function

     @param [in] driveno  The number identifying the hard disk drive  
	@post Any call to the same driveno for IO operation is illegal.
	@post Driver should be in a state that allows calling #XHddLowOpen to re-start the operation of the HDD specified by driveno.
      @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
XSTATUS XHddLowClose(int driveno);


/* @} */
/* end of Init group */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup DiskAccess

This section describes the disk access functions that execute all input/output operations. 
The size of transferred data is defined as a number of disk sectors (blocks). 
The size of the disk sector is defined by #XHddLowOpen. Currently only the value of 512 is expected.

*/
/* @{ */
/* Disk Access functions */

/*===========================================================================*/
/** @brief Reads raw data from the hard disk drive to RAM

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start reading from  
     @param [in] buffer  Pointer to a buffer that will store the data that is read  
     @param [in] count The number of sectors to read 
	
      @return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS XHddLowRead(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowRead_64(int driveno, XSECTOR lba, void *buffer, XUSHORT count);

/*===========================================================================*/
/** @brief Writes raw data from RAM to the hard disk drive.

     @param [in] driveno  The number identifying the hard disk drive
     @param [in] lba  The disk drive address to start writing to  
     @param [in] buffer  Pointer to the buffer that contains the data to be written  
     @param [in] count The number of sectors to write 

      @return  XSTATUS@n  See expected  values in @ref suberr
*/
XSTATUS XHddLowWrite(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowWrite_64(int driveno, XSECTOR lba, void *buffer, XUSHORT count);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup StreamAccess
The functions defined in this section are to be active if HDD supports the Streaming Commands Set.

*/
/* @{ */
/* Stream Access functions */


/*===========================================================================*/
/** @brief Reads raw data from the hard disk drive to RAM using streaming commands

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start reading from  
     @param [in] buffer  Pointer to a buffer that will store the data that is read  
     @param [in] count  The number of sectors to read 
     @param [in] streamId Specifies the Stream ID (as defined by the ATA standard) to use for this command.  

	 @pre Function should use default time limit (zero).
	 @pre Function should use Read Stream ATA commands as needed to meet the requirements in @ref Principles.
	 @pre It is assumed that the HDD driver had initialized the parameter for Stream ID 0 as specified in @ref Principles.
	 
      @return  XSTATUS Command completion status
	  @retval XSTATUS_NOT_AVAILABLE Stream feature set is not supported
  	  @retval ..... See other expected values in @ref suberr
*/
XSTATUS XHddLowReadStream(int driveno, XSECTOR lba, void *buffer, XUSHORT count,  XULONG streamId);

/*===========================================================================*/
/** @brief Writes raw data from RAM to the hard disk drive using streaming commands.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start writing to  
     @param [in] buffer  Pointer to the buffer that contains the data to be written  
     @param [in] count The number of sectors to write 
     @param [in] streamId Specifies the Stream ID (as defined by the ATA standard) to use for this command.  

	 @pre Function should use the default time limit (zero).
	 @pre Function should use one of the WriteStream ATA commands as needed to meet the requirements in @ref Principles.
	 @pre It is assumed that the HDD driver had initialized the parameter for Stream ID 0 as specified in @ref Principles.
	 
      @return  XSTATUS Command completion status
	  @retval XSTATUS_NOT_AVAILABLE Stream feature set is not supported
  	  @retval ..... See other expected values in @ref suberr
*/
XSTATUS XHddLowWriteStream(int driveno, XSECTOR lba, void *buffer, XUSHORT count, XULONG streamId);
/* @} */
/* end of StreamAccess group */

/*===========================================================================*/
/** @brief Verifies that the required range of blocks can be read successfully from the hard disk drive’s media. If used after write, it means that last write was OK.
	No data will be passed to the host.
	@note The implementation is by issuing the ReadVerify ATA command. 
	
     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start reading from  
     @param [in] count The number of sectors to read 

	@return  XSTATUS@n  See expected  values in @ref suberr
*/
XSTATUS XHddLowReadVerify(int driveno, XSECTOR lba, XUSHORT count);
/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowReadVerify_64(int driveno, XSECTOR lba, XUSHORT count);

/*===========================================================================*/
/** @brief Force HDD to write previously cached data to the media. Requires the use of the ATA Flush Cache command.

     @param [in] driveno  The number identifying the hard disk drive  
	
      @return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS XHddLowFlush(int driveno);


/*===========================================================================*/
/** @brief Reads the serial number of the disk drive.
	Returns the serial number of the drive which was returned by the drive as result of the ATA Identify command.
	
     @param [in] driveno  The number identifying the hard disk drive  
     @param [out] pserialno  Pointer to a buffer (<B>at least 61 bytes long</B>) where the function will write the serial number 
	
      @return  XSTATUS@n  See expected  values in @ref suberr.
*/
XSTATUS XHddLowGetSerialNumber(int driveno, char* pserialno);



/* @} */
/* end of DiskAccess group */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/* power state functions */
/*! @addtogroup PowerStateControl 

The HDD may be in one of several power state modes, as defined by the value of the XTV_POWER_STATE type in the following enum: #xtv_power_state.
The intermediate power states (IDLE, STANDBY, and SLEEP) are differentiated by power consumption amount, IO response time, or power-up time. 
Some intermediate power states may not be supported by the HDD Driver. Using #XHddLowGetAvailablePowerStates, the client can check 
which power states are supported by the driver. The capability of performing IO operations in the various states is defined in the 
#XHddLowPowerReady function. The HDD power state can be changed using the #XHddLowSetPowerState function. 
If the client assigns a power state observer function using the #XHddLowAttachPowerObserver call, the HDD Driver will 
call the function once the power state transition has finished.

*/
/* @{ */

/*===========================================================================*/
/** @brief Informs the client of a change in the power state
This callback function is provided by the caller to enable the HDD Driver to report a power state change. 
It should be registered with HDD Driver using #XHddLowAttachPowerObserver.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] powerState  The current HDD power state  
	
*/
typedef void (*XHDD_LOW_POWER_STATE_CHANGED)(
			int				driveno,
			XTV_POWER_STATE powerState	/* new power state */
					);

/*===========================================================================*/
/** @brief Registers a power observer callback function with the HDD Driver.
The HDD Driver will call the supplied callback function to notify of power change. Multiple clients are supported.

     @param [in] callback  The pointer to the callback function to be called upon a change of the HDD power state  

     @return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback);

/*===========================================================================*/
/** @brief Indicates whether IO operations may be performed during the specified power state.
IO operations are functions that perform media access, such as: #XHddLowRead, #XHddLowWrite.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] powerState  The current HDD power state  

    @return  int Expected values are:
	- 1	IO operations can be performed.
	- 0 	IO operations cannot be performed.
	@note Different IO operations may be allowed for various states when more than one storage device is in use. 
	For example, if both a hard disk and a removable drive are present in the STB, call this function once for each drive 
	to determine its capabilities in a particular power mode state.
*/
int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState); 

/*===========================================================================*/
/** @brief Change the HDD power state.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] powerState  The new HDD power state  
	@note OFF and SLEEP modes are equivalent.
     @return  XSTATUS. @n  See expected values in @ref suberr.

	 @note When a power state change has completed, the HDD Driver should notify registered clients (via the @c XHddLowAttachPowerObserver function)
      using the @c XHDD_LOW_POWER_STATE_CHANGED callback function. 
*/
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState);

/*===========================================================================*/
/** @brief Queries the power state.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [out] powerState  The current HDD power state  

     @return  XSTATUS@n  See expected values in @ref suberr.
	
*/
XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState);

/*===========================================================================*/
/** @brief Inquires which power states the HDD Driver supports.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [out] powerState  The currently supported HDD power state modes (e.g., ORed bit mask of the supported modes; 
	 see #xtv_power_state).

     @return  XSTATUS@n  See expected values in @ref suberr.
	
*/
XSTATUS XHddLowGetAvailablePowerStates(
			int				driveno,
			int				*powerState
			);
/* @} */
/* end of PowerStateControl group */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup HD_ATA_PASS_THROUGH_COMMAND 

This group of functions allows clients to perform low level HDD functions including the ability to send any ATA command to the drive.
Such capability is needed and aimed mainly for testing purpose. 
All this functions follows the principles of operation presented in @ref Principles.
For information about the ATA protocol, see document D1532.

 */
/* @{ */

/*===========================================================================*/
/** @brief This function allows the caller to specify the ATA command to be sent to the disk drive.
	The command can be executed synchronously or asynchronously, depend on the value of pcb.
	If pcb is NULL, then it is synchronous call. Otherwise it is an asynchronous call.
	When using a synchronous call, results are returned in the XHddLow_ATA_Cmd structure. 
	When using an asynchronous call, the results will be returned in XHddLow_ATA_CMD via the callback function.
	The callback should be called only upon command completion (final interrupt) or in case of fatal error, e.g., timeout.
	Please see #XHddLow_ATA_finished_cb_ptr for more details on callback function.
	
	<b>Mode Byte (#XHDDLOW_ATA_CMD::ata_cmd_mode) </b> @n
	The mode byte defines the expected behavior for the ATA command for the driver.
	It is the client's responsibility to send a valid mode. The valid combinations of mode are:
	-# F_ATA_FLAGS_DATA_IN_CMD = Read data from HDD
	-# F_ATA_FLAGS_DATA_IN_CMD + F_ATA_FLAGS_48BIT_CMD = Read data with extended addressing mode
	-# F_ATA_FLAGS_DATA_OUT_CMD = Write data to HDD
	-# F_ATA_FLAGS_DATA_OUT_CMD + F_ATA_FLAGS_48BIT_CMD = Write data with extended addressing mode
	- Same as 1-4 + F_ATA_FLAGS_DMA_CMD = Use DMA transfer for data
	- Same as 1-4 + F_ATA_FLAGS_STREAM_CMD = The op code referring to thestreaming command
	- Same as 1-4 + F_ATA_FLAGS_STREAM_CMD + F_ATA_FLAGS_DMA_CMD = Use DMA transfer for the streaming command
	- none  = No data transfer
	- F_ATA_FLAGS_48BIT_CMD = No data transfer with extended addressing mode, i.e., ReadVerify EXT
	
	@note LBA mode is defined by bit 6 in the head register of the primary ()current register set.
	
	@note It is expected that in PIO mode, HDD driver will support the non documented ReadLong and WriteLong commands.
	These commands transfer one block but use a transfer length which is not a multiple of 512 bytes i.e. 520 bytes. 
	It is expected that data transfer will be continued as required by HDD (as per DRQ). 
	In some cases additional bytes can be up to 1000 bytes (e.g. ST3320820).
	It is the application responsibility to supply appropriate length of buffer.

	@note There is no intention to use the multi-sector I/O using PIO mode (Read/Write Multiple) by the ATAExecCommand, as the number of 
	multiple sectors per IRQ is not supplied to the driver.
	
	@section extaddr Extended Addressing
	When extended addressing mode is specified (mode flags in *pATACmd), the driver is expected to read and write the following register in the extended (previous) register set:
	- #XHDDLOW_ATA_REGS::FeaturesErr
	- #XHDDLOW_ATA_REGS::SectorCount
	- #XHDDLOW_ATA_REGS::Sector
	- #XHDDLOW_ATA_REGS::CylinderLow
	- #XHDDLOW_ATA_REGS::CylinderHigh

    @param [in] driveno  The number identifying the hard disk drive  
    @param [in,out] pATACmd Pointer to the structure containing the register values for the command
    @param [in] pBuf  Pointer to the data buffer that will be used for ATA commands that requires transfer of data 
    @param [in] BufSize   The size of the data buffer. The amount of data to be transferred is implied by the ATA command and its parameters. The length allows the driver to make sure it will not override the buffer size in case of an error.
    @param [out] pResultSize Pointer to variable to actual bytes transferred. pResultSize value should be zero for non-data commands.
    @param [in] pcb Pointer to callback function

	@pre Mode byte contains valid mode, which corresponds to the ATA command code.
	@pre If DMA transfer is specified, buffer address meets the alignment requirement (see #XHddLow_DRIVE_INFO::MemBufAlignment).
	
	@post If asynchronous request ends OK, callback is expected.
	@post If asynchronous request ends with error, callback is not expected.

	
     @return   Status of command execution@n  See expected values in @ref suberr.
	@note ATA error is not an operation failure. In case of ATA error, status should be XHddLow_OK.
	It is for the caller to check the returned values in pATACmd->pATARegs and optionally pATACmd->pATARegsExt. 
	This is different from other XHddLow functions. XHddLowExecATACommand  function is still expected to have an error 
	status on timeouts, protocol errors, HDD not connected etc.
*/
XSTATUS XHddLowExecATACommand(int driveno, 
	XHDDLOW_ATA_CMD *  pATACmd, 
	char * pBuf,
	unsigned int BufSize, 
	unsigned int * pResultSize,
	XHddLow_ATA_finished_cb_ptr pcb);

	
/*===========================================================================*/
/** @brief Send hard reset to driver (via chip set). To be used for testing.

 @param [in] driveno  The number identifying the hard disk drive
 
 @note Due to hardware constrains, some ATA controllers may reset drives other than the drive requested. 
 The caller is responsible for realizing the result of this call.
 It is recommended to use the @c XHddLowHardReset, to ensure that only the requested drive will be reset.

  @return  XSTATUS@n  See expected  values in @ref suberr
*/
XSTATUS XHddLowHardReset(int driveno);

/*===========================================================================*/
/** @brief Send soft reset to driver (via register 3f6).  To be sued for testing.

     @param [in]  driveno  The number identifying the hard disk drive  
      @return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS XHddLowSoftReset(int driveno);

/*===========================================================================*/
/** @brief Return the value of Alt Status ATA registers to the caller

     @param [in] driveno  The number identifying the hard disk drive.  
     @param [out] pAltStat Pointer to variable in which to return ATA Alt Status value
	
      @return  XSTATUS@n  See expected values in @ref suberr.
*/
XSTATUS XHddLowATAReadAltReg(int driveno,
							XUCHAR  *pAltStat);

/* @} */
/* end of HD_ATA_PASS_THROUGH_COMMAND group */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup DEPRECATED Deprecated Functions and Definitions 
*/

/** @{ */

/*===========================================================================*/
/** @brief Reports the maximal number of disks in the STB

     @param [out] drivesCount Pointer to the maximum number of disks in the STB. The actual number may be less than drivesCount.
	
      @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
XSTATUS XHddLowGetMaxDrivesCount(int* drivesCount);

/*===========================================================================*/
/** @deprecated Reports the state of the disk.

     @param [in] driveno  The number identifying the hard disk drive  
	
      @return  XHddLow_Status 
	  The working or error status of the disk (see #xhddlow_status)

*/
XHddLow_Status XHddLowGetStatus(int driveno);
 


/** @deprecated
    @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start erasing data from  
     @param [in] count The number of sectors to erase 
 */
XSTATUS XHddLowErase(int driveno, XSECTOR lba,  XUSHORT count);

/** @deprecated
    @param [in] driveno  The number identifying the hard disk drive  
 */
XSTATUS XHddLowFormat(int driveno);

/*===========================================================================*/
/** @brief Checks if the current media status was changed since the previous time that it was checked.
  The function is intended for use when the system contains removable or external media. 
  In current projects, XHddLowChkMediaChange always returns the value XFALSE.

     @param [in] driveno  The number identifying the hard disk drive  
	
      @return  XBOOL @n  Expected values are:
	@retval XTRUE	The media status was changed.
	@retval XFALSE 	The media status remains the same.

*/
XBOOL XHddLowChkMediaChange(int driveno);


/*===========================================================================*/
/** @deprecated
  Writes raw data from RAM to the hard disk drive and verifies that the data has been written successfully to the media
	@note The typical implementation is by issuing a ReadVerify ATA command after the write command. 
	This forces the hard disk drive to flush the data to the media. The data is then verified by reading. 
	@note Use of this feature to be included based on agreement with the customer, as it causes significant performance penalty.
     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The unique logical block address; the point from which the file system starts writing data  
     @param [in] buffer  Pointer to the buffer that contains the data to be written  
     @param [in] count The number of sectors to write 
	
      @return  XSTATUS.  Expected  values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
	@retval XHddLow_POWER_STATE_NOT_READY The operation failed because the disk was in a non-operational power mode.
*/
XSTATUS XHddLowWriteVerify(int driveno, XSECTOR lba, void *buffer, XUSHORT count);

/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowWriteVerify_64(int driveno, XSECTOR lba, void *buffer, XUSHORT count);

/*===========================================================================*/
/** @deprecated
 Aborts all pending input/output operations
The function @c XHddLowAbort stops all DMA transactions related to the HDD. 
This enables the file system to take over system resources in order to perform the steps necessary for power failure recovery.
 	
      @return  XSTATUS.  Expected  values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
*/
XSTATUS XHddLowAbort(void);


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*!   @defgroup AsyncAccess Asynchronous Access
   @brief Asynchronous access

    

Note the following about the asynchronous functions:
-#	An asynchronous function should validate that there is no apparent reason that it should not succeed, e.g., 
incorrect parameters, disk power state, etc., before returning a status of “success,”  causing the clients to wait for callback.
-#	The driver must issue a callback to notify the client when the DMA action has finished.
-#	These functions allow the caller to control the quality of service, i.e., for each call, the caller can specify to give priority to 
performance by waiving error retries and write verifications. Such a waiver pertains only to the current call.

 @note On pre-ATA7 implementations, the functionality above is relevant to driver functionality only. 
 When ATA7 drives are used, the functionality above should be translated to error handling and timeout used with 
 ATA7 AV streaming commands protocol. For example, if the caller specifies no error checking, 
 then the following read/write command should specify Ignore Error option to the drive.
-#	The HDD client serializes the calls to the HDD Driver, preventing additional calls to the HDD Driver until it receives 
notification that the previous action has finished.
 
*/
/* @{ */

/*! @deprecated XHdd low  DMA status */
typedef enum xdmastatus {
	XDMA_SUCCEED    			= 0x0,	/*!< @brief   DMA succeeded */
	XDMA_ERROR       			= 0x1,	/*!< @brief   DMA failed:  General error */
	XDMA_IO          			= 0x2	/*!< @brief   Disk IO operation failed (hardware problem) */
} XDMASTATUS;

/*===========================================================================*/
/** @deprecated Informs the client that a DMA action has finished successfully or unsuccessfully.
This callback function is provided by the client to enable the HDD Driver to report on a DMA action that has finished. 
A pointer to a callback function will be provided in each call for DMA service, thus no registration is needed. 
  
 @param [in] driveno  The number identifying the hard disk drive  
 @param [in] status  The status of the action. Must be one of the statuses listed in #xdmastatus.  

 @param [in] actualCount  The actual number of sectors that were read or written. 
	
 */
typedef void (*XHDD_LOW_DMA_FINISHED)(int driveno,XDMASTATUS status, XULONG actualCount);

/*===========================================================================*/
/** @deprecated Reads raw data from the hard disk drive to RAM, using DMA channel
   
     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start reading from 
     @param [in] buffer  Pointer to a buffer that will store the data that will be read  
     @param [in] count The number of sectors to read 
     @param [in] callback Callback function to call when the DMA read has finished 
     @param [in] checkErrorFlag Specifies how to handle media errors
	 - If checkErrorFlag = 1: Use the default error handling.
	 - If checkErrorFlag = 0: Fast mode, ATA7 only. Driver should use READ STREAM DMA EXT command (ATA). Timeout should be 0.5 second.

      @return  XSTATUS.  Expected  values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
	@retval XHddLow_POWER_STATE_NOT_READY The operation failed because the disk was in a non-operational power mode.
	
	@post If return value is X_OK, then the client is waiting for the callback function to be called when the operation has been completed. The completion status is #xdmastatus.
*/
XSTATUS XHddLowDmaRead(int driveno, XSECTOR lba, void *buffer, XULONG count, 
		       XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);

/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowDmaRead_64(int driveno, XSECTOR lba, void *buffer, XULONG count, 
		       XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);

			   
/*===========================================================================*/
/** @deprecated Writes raw data from RAM to the hard disk drive, using DMA channel

        @param [in] driveno  The number identifying the hard disk drive  
     @param [in] lba  The disk drive address to start writing to 
     @param [in] buffer  Pointer to the buffer containing the data to be written  
     @param [in] count The number of sectors to write 
     @param [in] callback Callback function to call when the DMA write has finished 
     @param [in] checkErrorFlag Specifies how to handle media errors
	 - If checkErrorFlag = 1: Use the default error handling.
	 - If checkErrorFlag = 0: Fast mode, ATA7 only. Driver should use WRITE STREAM DMA EXT command (ATA). Timeout should be 0.5 second.

     	
      @return  XSTATUS.  Expected  values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
	@retval XHddLow_POWER_STATE_NOT_READY The operation failed because the disk was in a non-operational power mode.

	@post If return value is X_OK, then the client is waiting for the callback function to be called when the operation has been completed. The completion status is #xdmastatus.
*/
XSTATUS XHddLowDmaWrite(int driveno, XSECTOR lba, void *buffer, XULONG count, 
			XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);


/* 3TB ToDo: Add implementation! */
XSTATUS XHddLowDmaWrite_64(int driveno, XSECTOR lba, void *buffer, XULONG count, 
			XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);

/* @} */
/* end of AsyncAcces group */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*!   @addtogroup HDHealthCheck

Modern hard disk drives obtain and keep information about their health (indicating the probability of errors or a crash in the near future).
They are also able to run some tests (S.M.A.R.T. tests). The HD driver should be able to retrieve the disk health information and run the 
S.M.A.R.T. tests. This functionality is described in this chapter. @n@n
The functions described below are for running tests and making queries. 
They are defined with a generic interface that allows additional tests and queries to be added using the same functions. 
The input to these functions and the results are defined as void pointers, which allows test-specific structures to be used. 
The only explicit parameters are the drive number (driveno) and the test or information query ID. 
The test or information query ID defines the actual structure of the input and output parameters. @n@n
The tests themselves are described in the relevant Health Check Test Guide
*/
/* @{ */

/*===========================================================================*/
/** @deprecated The function to be called by @c XHddLowTestExecuteOnDisk upon test end or abort.

     @param [in] driveno  The number identifying the hard disk drive; the same as received by @c XHddLowTestExecuteOnDisk 
     @param [in] test_id  The test that was executed (see enum @c XHddTest_TestType, described in the Health Check Test Guide, 
	 the same as provided to the function @c XHddLowTestExecuteOnDisk  
     @param [out] outParams pointer received from @c XHddLowTestExecuteOnDisk, filled with results

*/typedef void (*XHddLowTestCallback)(
		int		driveno, 
		int		test_id,
		void	*outParams
		);


/*===========================================================================*/
/** @deprecated Executes a test. 
XHddLowTestExecuteOnDisk runs a given test with given input parameters, and returns a result from that test. 
The function may be called synchronously or asynchronously. A callback parameter is defined. @n@n
The callback parameter should be either a function address or a NULL pointer. 
A NULL pointer indicates that the test should be run synchronously; any other value means that the test should be run asynchronously, 
and that the callback will be called when it finishes. @n@n
In the synchronous case, the test will be run and the function will return when it is finished. 
If the return status has the value X_OK, then the test has succeeded, and the result structure will contain the test-specific result. 
If the status is X_ERROR, then the tests did not finish and the result code field in the result structure will give the reason for the failure.@n
If the callback function is defined, the test will run asynchronously. 
A status result of X_ERROR means that the test failed to start and the result structure result code field will contain the reason. 
In this case, the callback will not be made.@n@n
A status value of X_OK indicates that the test has started, and that the callback function will be called. 
The callback receives as parameters the test type and the pointer to the result structure given to this call, and the result fields 
will contain the results of the test.@n

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] test_id  The test to execute (see enum XHddTest_TestType, described in the relevant Health Check Test Guide)  
     @param [in] inParams  Input parameters for the test, depending on the test (see the Health Check Test Guide)  
     @param [in] callback  Function to be called upon test completion or abort  
     @param [out] outParams Output parameters for the test, depending on the test (see the Health Check Test Guide)
	 If run synchronously, then the structure pointed to contains the results. 
	 If run asynchronously, then the results will be passed by the callback, using this pointer.

     @return  XSTATUS.  Expected  values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
	@note Extended error codes may be included in result.
	
*/
XSTATUS XHddLowTestExecuteOnDisk (
		int					driveno, 
		int					test_id,
		void				*inParams,
		void				*outParams,
		XHddLowTestCallback	callback
		);

/*===========================================================================*/
/** @deprecated Aborts a test. 

     @param [in] driveno  The number identifying the hard disk drive  
     @param [out] result Describes the results of the abort action (see enum XHddTest_AbortResult, 
	 described in the relevant Health Check Test Guide XT-T647)

     @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
	@note Extended error codes may be included in result.
	
*/
XSTATUS XHddLowTestAbort(
		int						driveno, 
		int						*result
		);

/*===========================================================================*/
/** @deprecated Aborts a test asynchronously   - Callback function

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] test_id  The test to be aborted (see enum XHddTest_TestType, described in the relevant Health Check Test Guide)  
     @param [in] abortResult Pointer to the reslut of the abort process started by previous XHddLowTestAbortAsynch 
*/
typedef void (*XHddLowTestAbortCallback)(
		int					driveno, 
		int					test_id,
		int 				*abortResult
		);				
		
/*===========================================================================*/
/** @deprecated Aborts a test asynchronously. 

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] test_id  The test to be aborted (see enum XHddTest_TestType, described in the relevant Health Check Test Guide)  
     @param [in] callback  Function to be called upon abort completion  
     @param [out] abortResult Describes the results of the abort action (see enum XHddTest_AbortResult, described in the relevant 
	 Health Check Test Guide). See notes below.
	
     @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
  @note Returns X_OK if one of the following is true:@n
 a.  Going to abort the test (i.e., abortResult = HDDTEST_ABORT_IN_PROCESS). 
After the abort has finished, call the callback of the abort, and then call the callback of the test (if required).@n
b. Aborting the test will take very little time (i.e., less than 10 msec). 
Can abort the test immediately, return abortResult = XHDDTEST_ABORTED (so there is  no need to call the callback of the abort). 
Then call the callback of the test (if required).

  @note Returns X_ERROR if unable to abort the test; returns the reason in abortResult (no call to the callback of the abort); 
  call the callback of the test when it finishes.
*/
XSTATUS XHddLowTestAbortAsynch(
		int					     driveno, 
		int					     test_id,
		int					     *abortResult,
		XHddLowTestAbortCallback callback
		);
/*===========================================================================*/
/** @deprecated Retrieves information from the driver, such as the SMART information that defines the disk’s health.

     @param [in] driveno  The number identifying the hard disk drive  
     @param [in] infoType  The health information to retrieve (see enum XHddTest_InfoType, described in the relevant Health Check Test Guide. 
     @param [in] inParams  Input parameters for the test, depending on the infoType (see the Health Check Test Guide)  
     @param [out] outParams Output parameters for the test, depending on the infoType (see the Health Check Test Guide)
	
     @return  XSTATUS.  Expected values are: 
	@retval X_OK	The operation succeeded.
	@retval X_ERROR 	The operation failed.
  @note Extended error codes may be included in result.
*/
XSTATUS XHddLowTestGetInfo (
		int					driveno, 
		int					infoType,
		void				*inParams,
		void				*outParams
		);

/* @} */
/* end of HDHealthCheck group */
/** @} */
/* end of DEPRECATED group */

/**
	@page CHANGES Changes in this version 

	This version of the API has undergone a major change, due to adoption of Doxygen style.
	Thus only major changes are specified in the list below.
	
	-# Converted all comments to Doxygen style to allow automated documentation generation.
	-# The list of reference documents was updated.
	-# The section "HDD Driver Principles of Operation" was added.
	-# The ATA pass-through command and related structure were added.
	-# Several functions and structures have been declared as deprecated. Those functions and structures should not be used in future implementations.

	Following is the list of functions and structures:
	 - #xtv_hd_error_reaction 
	 - #XHddLow_CRITICAL_ERROR_HANDLER 
	 - #XHddLowTestCallback 
	 - #XHddLowTestAbortCallback 
	 - #XHddLowTestExecuteOnDisk
	 - #XHddLowTestAbort 
	 - #XHddLowTestAbortAsynch 
	 - #XHddLowTestGetInfo 
	 - #XHddLow_Status 
	 - #XHddLowGetStatus 
	 - #XHddLowErase 
	 - #XHddLowFormat 
	 - #XHddLowWriteVerify 
	 - #XHddLowAbort 
	 - #xdmastatus 
	 - #XHDD_LOW_DMA_FINISHED	
	 - #XHddLowDmaRead 
	 - #XHddLowDmaWrite
*/

#endif /* _XTVHD_H_ */

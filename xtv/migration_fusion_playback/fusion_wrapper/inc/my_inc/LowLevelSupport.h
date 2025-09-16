/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  \*****************************************************************************/
#include "xtvfs_test_support.h"
#include "xsector.h"

/*! @mainpage XTV - HDD Low Level Support

      @image html NDSLogo.gif
      @author Danny Shavit
      @version 1.0.0
      @date 03 August 2008

  @section Document Information & Copyright

        Document Title: XTV - HDD Low Level Support   @n
        Document Number: --------     @n
        Issue: 1  @n
        Release date: 31 August 2008  @n
        Owner: Danny Shavit  @n
        Writer: Mordechai Brown   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2008. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property of NDS Limited.
        The technologies herein may be the subject of patents pending and granted or other similar protection.
        This document must not be used for commercial purposes other than your own internal discussions, nor copied,
         disclosed, reproduced, stored in a retrieval stem, or transmitted in any form or by any means (electronic,
         mechanical, photocopying, recording, or otherwise), or otherwise used, whether in whole or in part except
         in accordance with the prior written agreement of NDS Limited.
        NDS Limited reserves the right to request the return of this document at any time and any copies thereto.
        NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

  @section Introduction
XTV - HDD Low Level Support functions

 
  @section Scope
This document is intended for XTV developers who need to use low level services of HDD.  
Such low level support is assumed to be needed for testing and special functionality.
Regulkar services should be served by the XHddLow functions.
Readers of this document are expected to have basic knowledge of HDD operation.


  @section References
    @b XTV-REQ-1005	Hard Disk Drive Handling in PVRs @n
   @b d1532	International Committee for Information Technology Standards, Technical Committee T13 ATA Specification (ver. 7)  http://www.t13.org. @n
   This document describe ATA version 7.  However, if there is a version specific issue in the following sections, it is identified by version number.@n
  @b XT-T064	HDD Driver API @n
 
 @section Terms Terms and Definitions

    The following terms are used in this document.@n

    <TABLE BORDER="3" CELLSPACING="2" CELLPADDING = "2">
    <TR>
      <TD ALIGN = "left"> <b>Term</b></TD>
      <TD ALIGN = "left"> <b>Definition</b></TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ATA </TD>
      <TD ALIGN = "left"> Advanced Technology Attachment </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ATA7 </TD>
      <TD ALIGN = "left"> Version 7 of ATA standard (d1532), where Streaming feature set was added </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> Bad sector </TD>
      <TD ALIGN = "left"> A sector that cuse ECC error when read </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> Client </TD>
      <TD ALIGN = "left"> Any software component calling a function described in this document </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> CRC </TD>
      <TD ALIGN = "left"> Cyclic Rdundency Check - a method to produce checksum data to detect  errors of transffered data  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> DMA </TD>
      <TD ALIGN = "left"> Direct Memory Access </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ECC </TD>
      <TD ALIGN = "left"> Error Correcting Code - a method to produce checksum data to detect and correct errors of transffered data  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> ECC error</TD>
      <TD ALIGN = "left"> An error that occur when the ECC read for a specific data sector is diffrenet from the calculated ECC  </TD>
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
      <TD ALIGN = "left"> Any function that involve sending commands to disk drive  </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> LBA </TD>
      <TD ALIGN = "left"> Logical block addressing </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> Streaming feature set </TD>
      <TD ALIGN = "left">   An optional ATA7 feature that add read and write commands with streaming optimization</TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> S.M.A.R.T. </TD>
      <TD ALIGN = "left"> Self-Monitoring Analysis and Reporting Technology </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTV </TD>
      <TD ALIGN = "left"> eXtended TV </TD>
    </TR>
    <TR>
      <TD ALIGN = "left"> XTVFS </TD>
      <TD ALIGN = "left"> XTV File System </TD>
    </TR>
    </table>

	
*/

/* End of Main Page */



/*!
 @defgroup lowlevel XTV - HDD Low Level Support functions
*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup  lowlevel

The section describes functions that provide access some special HDD functionality, that can be accessed via XT-T064 API
Such low level support is needed for testing and special functionality.

*/
/* @{ */
/* XTV - HDD Low Level Support functions */
#ifndef _H_LOW_LEVEL_SUPPORT
#define _H_LOW_LEVEL_SUPPORT


/*===========================================================================*/
/** @brief This function allows the caller to enable and disable the creation of bad sector.
		The enable mecinsm exist to prevent errounos creation of bad sectors.

	@param [in] enable    the new setting. Zero to disable, other wise enable.
*/
void XHddTools_ECC_Enable(int enable);

/*===========================================================================*/
/** @brief This function allows the caller to create bad sector in a specofic sector.

	@param [in] driveno drive number for which callback is sent  
	@param [in] lba The address of the sector to make bad
	
	@return XSTATUS Completion ststus
*/
XSTATUS  XHddTools_ECC_Create(int driveno, XSECTOR lba);

/*===========================================================================*/
/** @brief This function allows the caller to create bad sectors in a specific disk area.

	@param [in] driveno drive number for which callback is sent  
	@param [in] lba The address of the first sector to make bad
	@param [in] count Number of bad sectors to make
	@param [in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	@return XSTATUS Completion ststus
*/
XSTATUS  XHddTools_ECC_CreateMany(int driveno, XSECTOR lba, unsigned long count, int interval);

/*===========================================================================*/
/** @brief This function allows the caller to create bad sectors in a specific file.

	@param [in] driveno drive number for which callback is sent  
	@param [in] name name of file  
	@param [in] start_offset The relative address (in the file)  of the first sector to make bad
	@param [in] count Number of bad sectors to make
	@param [in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	@return XSTATUS Completion ststus
*/
XSTATUS XHddTools_ECC_CreateInFile(int driveno, char *name, int start_offset, unsigned long count, int interval);

/*===========================================================================*/
/** @brief This function allows the caller to create bad sectors in a specific file.

	@param [in] driveno drive number for which callback is sent  
	@param [in] region type of region . Region  are: DFAT1; DFAT2; VFAT1; VFAT2; ROOTDIR 
			see XTVFS_DISK_REGION_TYPE for types of rigions
	@param [in] start_offset The relative address (in the region)  of the first sector to make bad
	@param [in] count Number of bad sectors to make
	@param [in] interval Sector offset between bad sectors, If 1 then all will be make bad.
	
	@return XSTATUS Completion ststus
*/
XSTATUS  XHddTools_ECC_CreateInRegion(int driveno, XTVFS_DISK_REGION_TYPE regionType, int start_offset, unsigned long count, int interval);

/*===========================================================================*/
/** @brief This function will get Identify information from drive and will print details to the log

	@param [in] driveno drive number for which callback is sent  
	
	@return XSTATUS Completion ststus
*/
XSTATUS XTVFS_Print_Ident(int driveno);

#endif
/* @} */
/* end of lowlevel group */


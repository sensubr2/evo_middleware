/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
   P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: XTVFS Low Level Open/Close wrapper.
 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			XTVFS
 *
 * (C)Copyright 2000 NDS Ltd - All Rights Reserved.
 *
   Last changed by $Author: Szak $
  $Modtime: 10/19/03 15:34 $
  $Revision: 6 $
  $History: XtvHdWrap.h $
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 10/19/03   Time: 15:34
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/XTVFS_Low/inc
 * 
 * *****************  Version 5  *****************
 * User: Obeneliy     Date: 19/10/03   Time: 13:22
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/XTVFS_Low/inc
 * Code Documentation
 * 
 *******************************************************************/
#ifndef H_XTVHDWRAP
#define H_XTVHDWRAP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS XHOpen(
				int diskno                /* in,     Physical disk number */
				/*XHddLow_DRIVE_INFO* pinfo*/   /* in/out, Pointer to Low level disk information */
				                            /* If calling with 0, no low level disk info will returned */
				);
    /*!<
  \Description: Low level Opens a Physical disk. If the disk is not already opened, the routine will
                open the disk. 
				In any case, if (pinfo!=0) we will get back the low level disk information.  
  \Returns: XTVFS_SUCCEED if ok (disk was opened successfully or was already opened), 
            other if error
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS XHClose(
				int diskno                 /* in,     Physical disk number */
				);
    /*!<
  \Description: Low level Closes a Physical disk.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/

#endif            /* H_XTVHDWRAP */

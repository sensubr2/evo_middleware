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
*  File Name           : fsatacmd.h
*  Author              : Yoram Sabban
*  Originated          : 24 / 03 / 2008 
*
*  Description         : Contains the Prototype functions of the FS TAB that handle the 
*                        ATA Raw commands. Such commands are Bad-Sector, General ATA commands,
*						 etc.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 7 $$Author: Ysabban $$Date: 8/29/05 5:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc/fsbastests.h $Author: SWaksman
*$Date: 8/29/05 5:34p $Modtime:
*$Revision: 7 $Workfile:
*$History: fsbastests.h $ 	File history, VSS format
 * 
 * 
 ******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */

/********************************************************************\
\ DEFINITIONS
\********************************************************************/


/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*Section A - Function For Testing Procedures :*/

/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_File(char *filename, XULONG Offset, XULONG Num_of_BS, XULONG Sectors_Interval);
/*
\Description : #64 . Cause Bad Sectors in a File concerning the following params :
		- File name : The filename of File to be damaged.
		- File_Type : 1=Data, 2=MPEG.
		- Offset    : The offset of first sector to damage.
		- Num_of_BS : Total number of BS to cause.
		- Sector_Intarvals : How many sectors to skip from one sector to next one.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_LBA(LBA lba);
/*
\Description : #65 . Cause Bad Sectors in a required LBA number concerning the following param :
		- lba : The LBA number to cause the Bad-Sector.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_Region(int Region_Type, XULONG Offset);

/*
\Description : #66 . Cause Bad Sectors in a Region concerning the following param :
		- Region_Type : The Region to be damaged {DFAT-1, DFAT-2, VFAT-1, VFAT-2, Root-Dir}
		- Offset      : The Sector offset in the Region to be damaged.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

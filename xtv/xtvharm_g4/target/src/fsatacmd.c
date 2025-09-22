/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
* \IMPLEMENTATION DETAILS : This file is created to support the ATA RAW commands
*							that are operating functions in the ATA low level.
*							Part of these commands are created to cause Bad-Sectors
*							in File/LBA/Region.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsatacmd.c
*  Author              : Yoram Sababn
*  Originated          : 25/03/08
*
*  Following is the Harmonizer functions list included in this file :
*	General Bad-Sector functions :
*	------------------------------
*
*					FSTests_Bad_Sector_In_File
*					FSTests_Bad_Sector_In_LBA
*					FSTests_Bad_Sector_In_Region
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 4 $$Author: Ysabban $$Date: 9/05/05 3:03p $
*
* \CHANGE HISTORY
*
******************************************************************************/

/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/

#ifdef SUPPORT_ATA_RAW_COMMAND

/* System include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Project include files */
#include "xtvfsapi.h"
#include "xtvtypes.h"
//#include "fslowtests.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "xtvhd.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: fslowtests.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 26/06/06 3:03p $"

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "fsatacmd.c"

/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;


/*****************************************************************************\
\Variables
\*****************************************************************************/


/*****************************************************************************\
\Private Functions Prototypes
\*****************************************************************************/

extern void XHddTools_ECC_Enable(int enable);
extern XSTATUS  XHddTools_ECC_Create(int driveno, unsigned long lba);
extern XSTATUS XHddTools_ECC_CreateInFile(int driveno, char *name, int start_offset, unsigned long count, int interval);
/* valid strings for region are: DFAT1; DFAT2; VFAT1; VFAT2; ROOTDIR */
extern XSTATUS XHddTools_ECC_CreateInRegion(int driveno, char * region, int start_offset, unsigned long count, int interval);
extern XSTATUS XTVFS_Print_Ident(int driveno);

int first_bad_sector = 1;

/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_File(char *filename, XULONG Offset, XULONG Num_of_BS, XULONG Sectors_Interval)
/*
\Description : #64 . Cause Bad Sectors in a File concerning the following params :
- File name : The filename of File to be damaged.
- Offset    : The offset of first sector to damage.
- Num_of_BS : Total number of BS to cause.
- Sector_Intarvals : How many sectors to skip from one sector to next one.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs_rc = X_OK;
	char result_str[200];

	sprintf(result_str,"*** FSTests_Bad_Sector_In_File (Name=%s, First sector=%ld, Total=%ld, Sectors Interval=%ld) ***",
	filename, Offset, Num_of_BS, Sectors_Interval);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

	// If it is first Bad-Sector, then Enable the Bad-Sector flag.
	if (first_bad_sector)
	{
		XHddTools_ECC_Enable(1);
		first_bad_sector = 0;
	}

	/* Display the details of the Hard-Disk */
	fs_rc = XTVFS_Print_Ident(0);

	// Cause Bad Sectors in the :
	//   - filename  : The file name to cause BS.
	//   - Offset    : The first Offset in the file to cause the BS.
	//   - Num_of_BS : Total of BS to cause.
	//   - Sectors_Interval : Number of sectors to skip from one BS to next one.
	fs_rc = XHddTools_ECC_CreateInFile(0,filename, Offset, Num_of_BS, Sectors_Interval);
	return fs_rc;
}
/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_LBA(LBA lba)
/*
\Description : #65 . Cause Bad Sectors in a required LBA number concerning the following param :
- lba : The LBA number to cause the Bad-Sector.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs_rc = X_OK;
	char result_str[200];

	sprintf(result_str,"*** FSTests_Bad_Sector_In_LBA (LBA=%ld) ***", lba);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

	// If it is first Bad-Sector, then Enable the Bad-Sector flag.
	if (first_bad_sector)
	{
		XHddTools_ECC_Enable(1);
		first_bad_sector = 0;
	}
	/* Display the details of the Hard-Disk */
	fs_rc = XTVFS_Print_Ident(0);

	// Cause the Bad Sector on the required LBA number !!!
    fs_rc = XHddTools_ECC_Create(0, lba);

	return fs_rc;
}

/*========================================================================*/
XSTATUS FSTests_Bad_Sector_In_Region(int Region_Type, XULONG Offset)
/*
\Description : #66 . Cause Bad Sectors in a Region concerning the following param :
- Region_Type : The Region to be damaged {DFAT-1, DFAT-2, VFAT-1, VFAT-2, Root-Dir}
- Offset      : The Sector offset in the Region to be damaged.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs_rc = X_OK;
	char result_str[200];
	char * Region_Name[] = {"DFAT1", "DFAT2", "VFAT1", "VFAT2", "ROOTDIR"};

	sprintf(result_str,"*** FSTests_Bad_Sector_In_Region (Region_Type=%d, Offset=%ld) ***", Region_Type, Offset);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

	// If it is first Bad-Sector, then Enable the Bad-Sector flag.
	if (first_bad_sector)
	{
		XHddTools_ECC_Enable(1);
		first_bad_sector = 0;
	}
	/* Display the details of the Hard-Disk */
	fs_rc = XTVFS_Print_Ident(0);

	if ((Region_Type >= 0) && (Region_Type <= 4))
	{
		sprintf(result_str,"*** (Region_Name = %s) ***", Region_Name[Region_Type]);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);
		fs_rc = XHddTools_ECC_CreateInRegion(0, Region_Name[Region_Type], Offset, 1, 1);
	}
	else
	{
		sprintf(result_str,"*** FSTests_Bad_Sector_In_Region : ERROR !! Region_Type out of border =%d ***", Region_Type);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, result_str);
		return X_ERROR;
	}
	
	return fs_rc;
}

#endif /* SUPPORT_ATA_RAW_COMMAND */

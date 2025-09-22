/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			extent.h
	Author:			Semion Zak

	Description:  extent Interface for stream file.

	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: extent.h $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:56p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:19p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/Inc
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * get avay ST wornings
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/20/01   Time: 3:58p
 * Updated in $/NEW/Modules/xtvfs/Inc
 * Set size for looping files fix
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 12/06/01   Time: 4:29p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 10/16/01   Time: 9:57a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Defensive against "stream only change" bug
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 4/29/01    Time: 6:06p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/common/inc
 * SetSize Fixed, Ertfs functions use in Extentw.c
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 4/15/01    Time: 4:26p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * EXTENTion
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 4/05/01    Time: 10:16a
 * Created in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * 
****************************************************************************/

#define WRONG_HANDLE		((unsigned long)(-1))

enum WriteFileOpenFlag{
	WFOF_Truncate	= 0,
	WFOF_Append		= 1,
	WFOF_Looping
};

void ExtentInit(void);							/* Extent subsystem initialization */
	/* writing */
unsigned int ExtentWriteFileOpen(					/* returns extentHandle */
					char*					fileName, 
					enum WriteFileOpenFlag	b_append_looping		/* 0 for new or truncate, 1 for append, -1 for looping */
					);

void ExtentAdd(								/* Add extent in process of writing */
		unsigned int	extentHandle,		/* returned by ExtentWriteFileOpen */
		unsigned long	lbaOffset,			/* offset in file in sectors */
		unsigned long	lbaStart,			/* LBA on disk */
		unsigned long	size				/* block size */
		);

unsigned long ExtentSetSize(								/* Set file size in process of writing */
		unsigned int	extentHandle,		/* returned by ExtentWriteFileOpen */
		unsigned long	size				/* File size (in sectors  */
		);

void ExtentWriteFileClose(unsigned int table_number);
	/* reading */
unsigned int ExtentReadFileOpen(char* fileName);		/* returns extentHandle */

unsigned long ExtentGet(									/* 	Find LBA and size of contiguous block corresponding to given file ofset */
						unsigned int	extentHandle,		/* returned by ExtentWriteFileOpen */
						unsigned long	lbaOffset,			/* offset in file in sectors */
						unsigned long*	psize				/* out: size of contiguous block */
						);
void ExtentReadFileClose(unsigned int extentHandle);
void ExtentFileDelete(char* fileName);
void ExtentFileRename(char* sourceFileName, char* destinationFileName);

/* utility functions */
void			SetExtHandle(xtvfsFile fileHandle, unsigned int extHandle);
unsigned int	GetExtHandle(xtvfsFile fileHandle);
void			ExtClose(xtvfsFile fileHandle);
unsigned int	GetExtFileHandle(xtvfsFile fileHandle);

/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			AllocateBlocks.h
	Author:			Semion Zak
	Date:			10/10/2000

	Name			XTVFS_AllocateBlocks
	Description:	Block allocation function. 
					Allocate blocks(sectors) for file according to request.
	Parameters:
		handle		File handle
		numbytes	number of bytes to be allocated
		lba			Sector address where to start the allocation
	PreRequisite:  1.Requested lba should be of form:
					lba = minLba + clasterSize * n,
					where n >= 0.
					2.There should be free numbytes bytes, starting from LBA.
	Return			XTVFS_SUCCEED on success
					XTVFS_ERROR   otherwise

    Recomendation:	1. numbytes should be multiple of clasterSize.
					2. To calculate clasterSize and minLba use XTVFS_GetClasterSize and XTVFS_GetMinLba 
						drive is "a:"
	History:

****************************************************************************/


XTVFSSTATUS XTVFS_GetClasterSize( char* drive, long* clasterSize);
XTVFSSTATUS XTVFS_GetMinLba ( xtvfsFile handle, LBA *minLba);
XTVFSSTATUS XTVFS_AllocateBlocks ( xtvfsFile handle, XI64* numbytes, LBA lba);
long		XTVFS_GetMaxLBA(void);


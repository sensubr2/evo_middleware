/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			XtvDiscPc.c
	Author:			Semion Zak
	Date:			05/02/2002

	Description:	Low level HD interface for XTVFS using Win32 API.
					Disc from XTV STB should be the second disc on PC.
					Disc format on PC is prohibited (fool proof).
					User should have admin privileges.
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	$History: XtvDiscPc.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 2  *****************
 * User: Shrosenb     Date: 11/14/04   Time: 5:46p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/PCXtvFs/XTVFS/XtvfsPcLib/src
 * fixes for disk mux support
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:42p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/XtvfsPcLib/src
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 2/17/02    Time: 3:46p
 * Updated in $/NEW/Modules/XTVFS/XtvfsPcLib/src
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 2/17/02    Time: 10:11a
 * Updated in $/NEW/Modules/XTVFS/XtvfsPcLib/src
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 2/11/02    Time: 4:25p
 * Created in $/NEW/Modules/XTVFS/PC_XTVFS
 * transfer data from/to XTV disk
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 2/05/02    Time: 3:53p
 * Updated in $/NEW/Modules/OS_Porting/Win/src

****************************************************************************/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <sys/types.h> 
#include <sys/stat.h> 
#include "windows.h"
#include <winioctl.h>
#include "XtvTypes.h"
#include "XtvHD.h"
#include "xtvfs.h"
//#include <pcdisk.h>

/* 
	CRITICAL ERROR HANDLER function is provided by File system to report disk problems
	if media_status == XHddLow_CARD_FAILURE) call card_failed_handler
	if ((ret_val == CRITICAL_ERROR_ABORT) && (pdr->opencount > 0) call pc_dskfree before return.
*/
#define SECTOR_SIZE 512
#define BUFFER_SIZE	4096
#define BUFFER_COUNT (BUFFER_SIZE / SECTOR_SIZE)


static const char SERIALNO[] = "Serial Number 007";
static XHddLow_CRITICAL_ERROR_HANDLER	s_XtvHdErrorHandler = XNULL;
//static FILE*							s_File = 0;
static  HANDLE							hDevice = INVALID_HANDLE_VALUE;               // handle to the drive to be examined 
static int								s_OpenCount = 0;
static char*							s_Buffer = 0;
static int								s_DriveNumber = 1;

void SetDriveNumber(int driveNumber)
{
    if (driveNumber == 0)
        return;

	s_DriveNumber = driveNumber;
}

XHddLow_CRITICAL_ERROR_HANDLER GetXtvHdErrorHandler()
{
	return s_XtvHdErrorHandler;
}

				/* LowLevel HD layer initialization */
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
{
	s_XtvHdErrorHandler = errorHandler;
	return 3;					/* pronibit formating */
}


XSTATUS XHddLowFlush(int driveno)
{
//	printf("\n XHddLowFlush");
	if(hDevice == INVALID_HANDLE_VALUE)
		return X_ERROR;
	FlushFileBuffers(hDevice);
	return X_OK;					/* on PC it will allways be flashed */
}

void PrintErrorMessage()
{
	LPVOID lpMsgBuf;
	DWORD  error = GetLastError();
	FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL, error, 0, (LPTSTR) &lpMsgBuf,	0, NULL );
	printf("\n error %d %s", error, lpMsgBuf); 
	LocalFree( lpMsgBuf );
}

XSTATUS XHddLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo)
{
	BOOL			bResult;                 // results flag
	DWORD			junk;                   // discard results
	DISK_GEOMETRY	dg;
	char			drive_name[128];

    /* s_DriveNumber must not be zero - zero is the system HDD and not XTVFS */
    if (s_DriveNumber == 0)
        return X_ERROR;

	sprintf(drive_name,"\\\\.\\PhysicalDrive%d", s_DriveNumber);
	if(!s_OpenCount){
		hDevice = CreateFile(drive_name, // drive to open
						   GENERIC_READ | GENERIC_WRITE,
						   FILE_SHARE_READ | FILE_SHARE_WRITE,  // share mode
						   NULL,    // default security attributes
						   OPEN_EXISTING,  // disposition
						   0,       // file attributes
						   NULL);   // don't copy any file's attributes

		if (hDevice == INVALID_HANDLE_VALUE){ // we can't open the drive
			XDBG_Printf("\n XHddLowOpen:CreateFile failed ");
			PrintErrorMessage();
			return X_ERROR;
		}
		s_Buffer = VirtualAlloc( 0, BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE); 
		if (!s_Buffer){ // VirtualAlloc failed
				XDBG_Printf("\n XHddLowOpen:VirtualAlloc failed ");
				PrintErrorMessage();
				return X_ERROR;
		}
	}

	s_OpenCount++;
	if(!pinfo){
		XDBG_Printf("\n XHddLowOpen:pinfo == 0 !!! ");
		return X_ERROR;
	}
	bResult = DeviceIoControl(hDevice,  // device we are querying
							IOCTL_DISK_GET_DRIVE_GEOMETRY,  // operation to perform
							 NULL, 0, // no input buffer, so pass zero
							&dg, sizeof(dg),  // output buffer
							&junk, // discard count of bytes returned
							(LPOVERLAPPED) NULL);  // synchronous I/O

	if (!bResult){ // IOCTL failed
			XDBG_Printf("\n XHddLowOpen:DeviceIoControl failed ");
			PrintErrorMessage();
			return X_ERROR;
	}
	pinfo->TotalLba			= (unsigned long)(dg.TracksPerCylinder * dg.Cylinders.QuadPart * dg.SectorsPerTrack);
	pinfo->NumHeads			= (unsigned char)dg.TracksPerCylinder ;
	pinfo->SecPTrack		= (unsigned char)dg.SectorsPerTrack;
	pinfo->NumCylinders		= (unsigned short)dg.Cylinders.QuadPart;
	pinfo->SectorSize		= (unsigned short)dg.BytesPerSector;
	pinfo->MediaDescriptor	= dg.MediaType;
	pinfo->AllocationUnit	= 1; 


	return X_OK;
}


XSTATUS XHddLowClose(int driveno)
{
	if(s_OpenCount == 1){
		XDBG_Printf("\n File closed");
		CloseHandle(hDevice);
		hDevice = INVALID_HANDLE_VALUE;
	}
	if(s_OpenCount > 0)
		s_OpenCount--;
	return X_OK;
}

				/* IO operations are raw - lba is physical address without partition account */ 
XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
	XULONG size, low;
	int err;
	long high;
	XI64 offset;
	if(hDevice == INVALID_HANDLE_VALUE)
		return X_ERROR;
//	printf("\n XHddLowRead %u %d", lba, count);
	XI64SetLong(&offset, 0, lba);
	XI64ShiftL(&offset, &offset, 9);
	XI64GetLong(&offset, &high, &low);
	size = SetFilePointer(hDevice, low, &high, FILE_BEGIN); 
	if(size != low)
		perror( "\n XHddLowRead :seek error" );
	while(count){
		if(count > BUFFER_COUNT){
			size = BUFFER_SIZE;
			count -= BUFFER_COUNT;
		}
		else{
			size = count * SECTOR_SIZE;
			count = 0;
		}
		err = ReadFile(hDevice, s_Buffer, size, &low, 0);
		memcpy(buffer, s_Buffer, size);
		(char*)buffer += size;
	}


	return X_OK;
}

XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
	XULONG size, low;
	int err;
	long high;
	XI64 offset;
	if(hDevice == INVALID_HANDLE_VALUE)
		return X_ERROR;
//	XDBG_Printf("\n XHddLowWrite %u %d", lba, count);
	XI64SetLong(&offset, 0, lba);
	XI64ShiftL(&offset, &offset, 9);
	XI64GetLong(&offset, &high, &low);
	size = SetFilePointer(hDevice, low, &high, FILE_BEGIN); 
	if(size != low)
		perror( "\n XHddLowWrite :seek error" );
	while(count){
		if(count > BUFFER_COUNT){
			size = BUFFER_SIZE;
			count -= BUFFER_COUNT;
		}
		else{
			size = count * SECTOR_SIZE;
			count = 0;
		}
		memcpy( s_Buffer, buffer, size);
		(char*)buffer += size;
		err = WriteFile(hDevice, s_Buffer, size, &low, 0);
	}
	return X_OK;
}

XSTATUS XHddLowErase(int driveno, XULONG lba,  XUSHORT count)
{
//	if(!s_File)
//	printf("\n XHddLowErase");
		return X_ERROR;
}

XSTATUS XHddLowGetSerialNumber(int driveno, char* pserialno)
{
				/* sizeof(*pserialno) should be more than 61 */
	strcpy(pserialno,SERIALNO);
	return X_OK;
}

XHddLow_Status XHddLowGetStatus(int driveno)
{
	XHddLow_Status	res = XHddLow_OK;
	return res;
}

/* check, if Disk was replaced (currently it is always XFALSE*/
XBOOL64 XHddLowChkMediaChange(driveno)
{
    return(XFALSE);
}



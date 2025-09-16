/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This produces a csv file from an XTVFS file 

  ===========================================================================
  VSS file:    $Workfile: FileDiskToMS.c $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 18/11/2008 17:42 $    
  
  \*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#ifdef _MSC_VER
#include <windows.h>
#endif

/* project include files */

#include "FileDisktoMS.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("FileDisktoMS.c",XFS)
#define P_MIN(a,b) ((a<b) ? a : b)
#define BUFFER_SIZE 32768

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


XTVFSSTATUS ConvertXTVFSFileToMS(char * xtvfsFileName, char * msFileName)
{
	XTVFSSTATUS stat ;
	HANDLE csv_handle ; 
	char buffer[BUFFER_SIZE] ; 
	int bytesRead ;

	XDEBUG_DEFINE_FUNC(ConvertXTVFSFileToMS)
	DWORD bytesWritten = 0 ; 
	XI64 size ; 
	xtvfsFile handle ; 
	unsigned int idx_in_file = 0U; 
	unsigned long file_size_high; 
	unsigned long file_size; 

	stat = XTVFS_Open(xtvfsFileName,XFS_MODE_RDWR, NULL, &handle);
	XERR_GO(XTVFS_SUCCEED == stat); 

	/* get the file size of the profile file */
	stat = XTVFS_GetSize(handle, &size);
	XERR_GO(XTVFS_SUCCEED == stat);
	XI64GetLong(&size, &file_size_high,&file_size);

	csv_handle = CreateFile(msFileName , GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);	/* try to open existing file */				
	while (idx_in_file < file_size) {
		stat = XTVFS_ReadEx(handle, buffer, P_MIN(BUFFER_SIZE, file_size - idx_in_file), &bytesRead);
		XERR_GO(XTVFS_SUCCEED == stat); 
		WriteFile(csv_handle, buffer, bytesRead, &bytesWritten, NULL);
		idx_in_file = idx_in_file + bytesRead ; 
		XERR_GO((DWORD)bytesRead == bytesWritten); 

	}	

	stat = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	CloseHandle(csv_handle);	
	XTVFS_Close(handle);
	return stat ; 
}

XTVFSSTATUS ConvertMSToXTVFSFile(char * msFileName, char * xtvfsFileName)
{
	XTVFSSTATUS		stat;
	HANDLE			csv_handle; 
	char			buffer[BUFFER_SIZE]; 
	int			bytesWritten;
	DWORD			bytesRead;
	DWORD			file_size;
	xtvfsFile		handle; 
	unsigned int	idx_in_file; 
	
	XDEBUG_DEFINE_FUNC(ConvertXTVFSFileToMS)
	bytesRead = 0;
	idx_in_file = 0U;

	/* try to open existing file */	
	csv_handle = CreateFile(msFileName , GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);		

	stat = XTVFS_Open(xtvfsFileName,XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle);
	XERR_GO(XTVFS_SUCCEED == stat); 

	/* get the file size of the profile file */

	file_size = GetFileSize(csv_handle, NULL);

	while (idx_in_file < file_size) 
	{
		ReadFile(csv_handle, buffer, P_MIN(BUFFER_SIZE, file_size - idx_in_file), &bytesRead, NULL);
		stat = XTVFS_WriteEx(handle, buffer, bytesRead, &bytesWritten);
		XERR_GO(XTVFS_SUCCEED == stat); 
		XERR_GO(bytesRead == (DWORD)bytesWritten); 
		idx_in_file = idx_in_file + bytesWritten ; 
	}
	stat = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XTVFS_Close(handle);
	CloseHandle(csv_handle);
	return stat ; 
}




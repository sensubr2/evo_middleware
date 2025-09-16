/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _xtvfsapi_tr_iface_h_
#define _xtvfsapi_tr_iface_h_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xi64api.h"
#include "xtvfsapi.h"
#include "TestResource_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* The structure describes behavior of XTVFS at next device connection. 
Boolean variables define if the operation related to them will succeed or not.
The m_pcDiskLabel variable defines disk label, which will be read from device 
at connection. The m_pcDeviceCfgFileName variable define if a device configuration 
file is exist and its name */
typedef struct _XTVFS_COMMON_INFO
{
	XBOOL m_bBindSucceeds;
	XBOOL m_bMountSucceeds;
	XBOOL m_bUnmountSucceeds;
	XBOOL m_bUnbindSucceeds;
	char m_pcDiskLabel[13];/* if is empty, then does not succeed */
	XBOOL m_bFormatSucceeds;
	char m_pcDeviceCfgFileName[20]; /* if is empty, then does not exist */
}XTVFS_COMMON_INFO;

/* The structure below describes a connected disk information. 
The m_pcLetter variable defines the disk's drive letter. */
typedef struct _XTVFS_DRIVE_INFO
{
	char m_pcLetter[4];
	unsigned long totalReleasedSpace0;
	unsigned long totalReleasedSpace1;
	unsigned long hiddenSpace0;
	unsigned long hiddenSpace1;
	unsigned short m_nSectorSize;
	XI64 m_nTotalSectors;
	char m_pcDeviceName[64];
	char m_pcPartitionName[64];
	char m_pcDiskLabel[13];
	XBOOL m_bMounted;
	int m_flagsPowerStates;
	XTV_POWER_STATE m_ePowerState;
}XTVFS_DRIVE_INFO;

/* The enumeration below represents possible file types used by XTVFS TR interface.
Currently only in memory file storage is implemented and can be set to XTVFS_FILE_INFO. */
typedef enum _XTVFS_FILE_INFO_TYPE
{
	E_XTVFS_FILE_INFO_TYPE_NONE,

	E_XTVFS_FILE_INFO_TYPE_IN_MEMORY,
	E_XTVFS_FILE_INFO_TYPE_ON_DISK,/* not supported*/

	E_XTVFS_FILE_INFO_TYPE_LAST
}XTVFS_FILE_INFO_TYPE;

/* Current file implementation suppose that only one user can open and use the file.
The file is stored in memory (at m_pData location). The file name (without path) 
is stored in m_pcFileName. The m_nFilePointer variable points to a cursor in 
the file at read/write operations */
typedef struct _XTVFS_FILE_INFO
{
	XTVFS_FILE_INFO_TYPE eFileSupportType;
	char m_pcFileName[128];
	int m_nFilePointer;
	char* m_pData;
	int m_nSize;
	int m_hFile;
	xtvfsMode m_Mode;

}XTVFS_FILE_INFO;

/* The structure below stores information used for XTVFS_Bind operation */
typedef struct _XTVFS_PPART_INFO_BAG
{
	int m_hPart;
	char m_pPartPath[4];
	unsigned short m_nSectorSize;
	XI64 m_nTotalSectors;
}XTVFS_PPART_INFO_BAG;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XTVFS_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetPpartInfoBagTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetCommonTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetFileTypeID(void);

/*===========================================================================*/
PUBFUNC void XTVFS_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XTVFS_RES_TestsFree(void);

/*===========================================================================*/
/* The function returns Drive information and position where the drive was 
found in the Drives array. The format of given drvLetter should be "X:", 
where X is drive letter */
PUBFUNC XTVFS_DRIVE_INFO* XTVFS_RES_FindDrive(char* drvLetter, void** ppPos);

/*===========================================================================*/
/* The function returns PPart info bag information and position where the info
was found. */
PUBFUNC XTVFS_PPART_INFO_BAG* XTVFS_RES_FindPpartInfoBag(int handle, void** ppPos);

/*===========================================================================*/
/* The function returns File information and position where the information
was found. The function can receive full path (with folders and drive letter) 
in the file name variable, but current implementation supposes only one file
with the same name can exist and only the file name is extracted from the full 
path to search the file*/
PUBFUNC XTVFS_FILE_INFO* XTVFS_RES_FindFileInfo(char* filename, void** ppPos);

/*===========================================================================*/
/* The function returns File information and position where the information
was found. */
PUBFUNC XTVFS_FILE_INFO* XTVFS_RES_FindFileInfoByHandle(int handle);

#endif /*_xtvfsapi_tr_iface_h_*/
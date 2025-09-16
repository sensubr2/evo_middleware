/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XTVFSAPI_TR_STUBS_H_
#define _XTVFSAPI_TR_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "xtvfsapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetTotalReleasedDiskSpace(char* drive,
	XTVFSHiddenSpaceInfo* hiddenSpaceInfo);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_CreatePpartInfoBag(char *PpartPath, int *handle);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_DestroyPpartInfoBag(int handle);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoSectorSize(int handle, XUSHORT sector_size);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoTotalSectors(int handle, XI64 *xtotal_sectors);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_BindInfoDontUpdateModificationTime(int handle);

/*===========================================================================*/
XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoDontUpdateModificationTime(int handle);

/*===========================================================================*/
XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoPartitionType(int handle, XPARTITON_TYPE partition_type);

/*===========================================================================*/
/* The bind succeeds if m_bBindSucceeds = XTRUE in XTVFS_COMMON_INFO structure 
supplied before test start. Otherwise the function fails. 
In case of succesful copmletion a new XTVFS_DRIVE_INFO structure is stored 
in the test resource with the given parameters*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Bind (char *device_name, char *partition_name, 
										char *drive_letter,int PpartInfoHandle);

/*===========================================================================*/
/* The Mount succeeds if PpartPath drive exists and m_bMountSucceeds = XTRUE in 
XTVFS_COMMON_INFO structure supplied before test start. Otherwise the function fails. */
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Mount (char *PpartPath);

/*===========================================================================*/
/* The UnMount succeeds if PpartPath drive exists and m_bUnmountSucceeds  = XTRUE in 
XTVFS_COMMON_INFO structure supplied before test start. Otherwise the function fails. 
In case of succesful completion the Drive's disk label is set to empty*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_UnMount (char *PpartPath,int b_DiskExtracted);

/*===========================================================================*/
/* The UnBind succeeds if PpartPath drive exists and m_bUnbindSucceeds  = XTRUE in 
XTVFS_COMMON_INFO structure supplied before test start. Otherwise the function fails. 
In case of succesful completion the XTVFS_DRIVE_INFO with the corresponding 
drive letter is removed from Test resource*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_UnBind(char *PpartPath);

/*===========================================================================*/
/* The GetPartitionLabel succeeds if PpartPath drive exists and m_pcDiskLabel in 
XTVFS_COMMON_INFO structure supplied before test start is not empty. 
Otherwise the function fails. */
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetPartitionLabel(char *PpartPath,char *label);

/*===========================================================================*/
/* The SetPartitionLabel succeeds if PpartPath drive exists otherwise the function fails. */
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPartitionLabel (char *PpartPath,char *label);

/*===========================================================================*/
/* Open operation succeeds if the file exists or the file does not exist, 
but XFS_MODE_CREATE is on in the mode flags. The file is considered as exist 
if the XTVFS_FILE_INFO with the same file name stored in m_pcFileName value exists.
If the file is created by the function, then the new XTVFS_FILE_INFO structure is
created in Test Resource and its m_pcFileName is set to the given one (without path). 
The function returns a file handle, which can be used to access the file. */
PUBFUNC XTVFSSTATUS XFS_TR_STUB_Open(char* filename,xtvfsMode mode,
									 XI64* pfilesize,xtvfsFile* handle);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_ReadEx(xtvfsFile	handle,char* buffer,
										 int numbytes, int* pbytesRead);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_WriteEx(xtvfsFile	handle,char* buffer,
								  int numBytes, int* pbytesWritten);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Flush(xtvfsFile handle);

/*===========================================================================*/
/* The function closes the file and invalidates the handle. 
The file cannot be accessed more through the handle */
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Close(xtvfsFile handle);

/*===========================================================================*/
/* The function is implemented only for the files (not for directories). 
It returns X_OK if the file is exist in TestResource. 
Otherwise it returns X_ERROR. b_dir is always returned as XFALSE */
PUBFUNC XTVFSSTATUS XFS_TR_STUB_IsDir(char* path, Nboolean*	b_dir);

/*===========================================================================*/
/* The function removes the XTVFS_FILE_INFO structure with 
the given file name from Test Resource */
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Delete(char* fileName);

/*===========================================================================*/
/* The Format succeeds if PpartPath drive exists and m_bFormatSucceeds = XTRUE in 
XTVFS_COMMON_INFO structure supplied before test start. Otherwise the function fails. 
In case of succesful completion the m_pcDiskLabel and m_pcDeviceCfgFileName variables 
for the drive info are set to empty and configuration file is removed 
from the Test Resource*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Format(char *PpartPath);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_FormatEx(char *pPartPath, int handle);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetState(char *PpartPath, XTVFS_STATE *pstate);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetAvailablePowerStates(char *PpartPath,
														  int *powerStates);

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetPowerState(char *PpartPath,
												XTV_POWER_STATE *powerState);

/*===========================================================================*/
PUBFUNC int XTVFS_TR_STUB_PowerReady(char *PpartPath,
									 XTV_POWER_STATE powerState);

#endif /* _XTVFSAPI_TR_STUBS_H_ */




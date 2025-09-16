/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
/* project include files */
#include "n3t008.h" 
#include "Xdebug_ng.h"
#include "xtvser_common.h"
#include "deviceman.h"
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "ara_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PDM_VERSION "1.0.1.5"
#define PDM_DISABLE_VERSION "1.0.0.1"

#ifdef XTVSER_VERSION_STRING
#undef XTVSER_VERSION_STRING
#define XTVSER_VERSION_STRING(component_str, version_str) ""
#endif

#ifdef XTVSER_CONFIG_PDM_ON
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#if 0
typedef XULONG		XCLIENT_ID;
#endif /* 0 */

XCLIENT_ID rcm_xclient_id;

XDEBUG_DEFINE_VAR(XUTL)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
/*===========================================================================*/
char *XTV_VER_VersionName(void)
{
	char *Kaeshu = "XTV_VER_001";
	return Kaeshu;
}

PUBFUNC void XQUOTA_ReceiveMessage(XMSG* msg)
{

}
                                                          
/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
	*ird_serial_number = 1010101;
	return (0);
}

/*SYSTEM_STATUS  APIRegisterCompXDebug ( char *pSegmentName, UBYTE *SegmentId, bool xcoreDBG,
                           uint32_t dummytag,void *dummyptr1,void *dummyptr2)	
{
	return OK;
}
*/

int GetUserContext(void)
{
	unsigned long t;

	t = X_NDS_OS_Get_Task_Handle();
 	return t;
}

XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName /* \XRPC IN SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH) */, 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   XDEVMAN_USER_HANDLE* phDeviceUser /* \XRPC OUT */)
{
	*phDeviceUser = 1;
	return X_OK;
}

XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerNeeded)
{
	return X_OK;
}

XTVFSSTATUS XTVFS_GetDirSizeRecursive(char *DirectoryPath,XI64 *DirSize)
{
	return X_OK;

}
/*===========================================================================*\
ARA STUBS
\*===========================================================================*/
PUBFUNC XLONG ARAC_Open(XCHAR *filename, xtvfsMode mode,XI64 *pfilesize,XLONG *pfileHandle)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Read(XLONG fd, XCHAR *pbuff, XLONG rlen, XLONG * bytesRead)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Close(XLONG fd)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Write(XLONG fd, XCHAR *pbuff, XLONG len, XLONG * bytesWritten)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_Seek(xtvfsFile handle, XI64* offset, XFS_SEEK_MODE origin, XI64* newoffset)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Flush(XLONG fd)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Rename(XCHAR *filename, XCHAR *newfile)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_Delete(XCHAR *filename)
{
	return X_OK;
}
PUBFUNC XLONG ARAC_GetSize(XLONG fd, XI64 *size)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetStat(XCHAR *filename, XTVFSFileStatus *info)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_IsDir(XCHAR *path, XLONG *b_dir)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetDirSize(XCHAR *DirectoryPath,XI64 *DirSize)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetFirst( xtvfsStatusObject *statobj,XCHAR *pattern)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetNext(xtvfsStatusObject *statobj)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetDone(xtvfsStatusObject *statobj)
{
	return X_OK;
}

PUBFUNC XTVFSSTATUS ARAC_RmDir(XCHAR *path)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_MkDir(XCHAR *path)
{
	return X_OK;
}
PUBFUNC XTVFSSTATUS ARAC_GetCwd(XCHAR *path)
{
	return X_OK;
}
PUBFUNC XLONG AracInit()
{
	return X_OK;
}
PUBFUNC XLONG ArasInit()
{
	return X_OK;
}



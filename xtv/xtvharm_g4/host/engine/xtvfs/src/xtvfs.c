/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       xtvfs.c
  Author:     ALamdan, Semion Zak

  Description:  XTVFS API Implementation.

  Last changed by $Author: Obental $
	$Modtime: 2/10/05 9:48p $
  $Revision: 1 $
  History:    $History: xtvfs.c $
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
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:25p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 159  *****************
 * User: Szak         Date: 2/21/02    Time: 11:42a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Add file size fix for PC <-->STB transfer
 * 
 * *****************  Version 158  *****************
 * User: Szak         Date: 2/11/02    Time: 4:15p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 157  *****************
 * User: Szak         Date: 2/05/02    Time: 11:57a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 156  *****************
 * User: Szak         Date: 1/10/02    Time: 11:47a
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 155  *****************
 * User: Szak         Date: 1/09/02    Time: 10:19a
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 154  *****************
 * User: Szak         Date: 1/08/02    Time: 8:51a
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 153  *****************
 * User: Szak         Date: 1/06/02    Time: 2:34p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 152  *****************
 * User: Szak         Date: 1/02/02    Time: 4:36p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 151  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 150  *****************
 * User: Szak         Date: 12/26/01   Time: 2:01p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 149  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 148  *****************
 * User: Szak         Date: 12/23/01   Time: 9:53a
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 147  *****************
 * User: Szak         Date: 12/20/01   Time: 3:58p
 * Updated in $/NEW/Modules/xtvfs/src
 * Set size for looping files fix
 * 
 * *****************  Version 146  *****************
 * User: Szak         Date: 12/19/01   Time: 5:47p
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 145  *****************
 * User: Szak         Date: 12/19/01   Time: 4:39p
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 144  *****************
 * User: Szak         Date: 12/19/01   Time: 4:17p
 * Updated in $/NEW/Modules/xtvfs/src
 * 
 * *****************  Version 143  *****************
 * User: Szak         Date: 12/19/01   Time: 12:01p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 142  *****************
 * User: Szak         Date: 12/19/01   Time: 8:16a
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 141  *****************
 * User: Szak         Date: 12/18/01   Time: 4:16p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 140  *****************
 * User: Szak         Date: 12/12/01   Time: 9:01a
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 139  *****************
 * User: Szak         Date: 12/10/01   Time: 6:20p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * CutHead 
 * 
 * *****************  Version 138  *****************
 * User: Szak         Date: 12/06/01   Time: 4:37p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 137  *****************
 * User: Szak         Date: 12/06/01   Time: 4:30p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/src
 * 
 * *****************  Version 136  *****************
 * User: Szak         Date: 12/02/01   Time: 4:53p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 135  *****************
 * User: Szak         Date: 11/29/01   Time: 4:54p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 134  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 133  *****************
 * User: Szak         Date: 11/28/01   Time: 3:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 132  *****************
 * User: Szak         Date: 11/28/01   Time: 10:17a
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 131  *****************
 * User: Szak         Date: 11/28/01   Time: 8:28a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 130  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 129  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 127  *****************
 * User: Szak         Date: 11/26/01   Time: 9:52a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 126  *****************
 * User: Szak         Date: 11/22/01   Time: 3:21p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 125  *****************
 * User: Szak         Date: 11/21/01   Time: 2:39p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 124  *****************
 * User: Szak         Date: 11/19/01   Time: 4:50p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 123  *****************
 * User: Szak         Date: 11/15/01   Time: 2:06p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 122  *****************
 * User: Szak         Date: 11/15/01   Time: 2:03p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Append without "holes"
 * 
 * *****************  Version 120  *****************
 * User: Szak         Date: 11/07/01   Time: 12:25p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 119  *****************
 * User: Szak         Date: 10/30/01   Time: 4:40p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Ver.8.04.v
 * 
 * *****************  Version 118  *****************
 * User: Szak         Date: 10/18/01   Time: 4:40p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * platform unifications. requests one more semaphore from porting layer
 * 
 * *****************  Version 117  *****************
 * User: Ninbari      Date: 10/17/01   Time: 3:12p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * St compiler compatibility
 * 
 * *****************  Version 116  *****************
 * User: Ninbari      Date: 10/17/01   Time: 2:58p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * ST compiler compatibility
 * 
 * *****************  Version 115  *****************
 * User: Szak         Date: 10/16/01   Time: 9:58a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Defensive against "stream only change" bug
 * 
 * *****************  Version 114  *****************
 * User: Szak         Date: 10/14/01   Time: 3:25p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * try to fix stream overwrite/append bug
 * 
 * *****************  Version 113  *****************
 * User: Dsalis       Date: 9/30/01    Time: 11:13a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Added Out() call to function XTVFS_setCWD
 * 
 * *****************  Version 111  *****************
 * User: Szak         Date: 9/23/01    Time: 7:19p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Append bug fixed (with a hole )
 * 
 * *****************  Version 110  *****************
 * User: Szak         Date: 9/23/01    Time: 2:02p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * R_fixed
 * 
 * *****************  Version 109  *****************
 * User: Szak         Date: 9/21/01    Time: 3:58p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky1148 : Append bug: Start rec then live pause , stop rec
 * and start again. Live pause has many glitches all the time
 * 
 * *****************  Version 108  *****************
 * User: Szak         Date: 8/09/01    Time: 10:35a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 107  *****************
 * User: Szak         Date: 8/08/01    Time: 2:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * More prints
 * 
 * *****************  Version 106  *****************
 * User: Szak         Date: 8/07/01    Time: 5:18p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Recording after playback start (uppend during playback) 
 * 
 * *****************  Version 105  *****************
 * User: Szak         Date: 8/02/01    Time: 9:39a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 104  *****************
 * User: Szak         Date: 7/24/01    Time: 10:36a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Mass production
 * 
 * *****************  Version 103  *****************
 * User: Snovogro     Date: 22-07-01   Time: 7:09p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Changed version to 2.04.m(1)
 *
 * *****************  Version 102  *****************
 * User: Szak         Date: 7/15/01    Time: 11:14a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Ver.8.04.m
 *
 * *****************  Version 101  *****************
 * User: Szak         Date: 7/12/01    Time: 4:09p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Ver.8.04.L
 *

****************************************************************************/

/*#define ERTFS_SA
#define OS20*/

/*
These are defined in XTVFSAPI.H
#define FILENAMESIZE    256
#define EMAXPATH        260  / * Maximum path length. Change if you like * /
*/
#define MAX_RECORD		0x8000


#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "pcdisk.h"
#include "xtvfs.h"
#include "rtfsapi.h"
#include "XtvHdWrap.h"
#include "extent.h"
#include "tdate.h"


#include <time.h>
#include <stdlib.h> 
#include "XtvFsUtil.h"
#define PATTERN "*.*"
#define ROOT_DIRECTORY "A:"
XTVFSSTATUS XTVFS_DelDir(char *DirectoryPath);
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath,XI64 *DirSize);
XTVFSSTATUS XTVFS_CheckFileSystem(void);
/* OF */

#define VER_VERSION_STR "00.A"
#ifdef USE_PORT_LAYER
#define PORT_LAYER "PL"
#else
#define PORT_LAYER 
#endif
#define BUILD_DATE __DATE__" " __TIME__
static const char *_ver_version_str =
    "@(#)XTVFS: "XTVFS_VERSION_STR" "VER_VERSION_STR" "PORT_LAYER" "BUILD_DATE;
/****************************************************************************/

#define LOG_SECTOR_SIZE	(9)

XI64 Looping_size;                    /* Global variable for looping files. This should be implemented into the INODE structure on the disk */
XI64 file_size_looping;               /* Current virtual pointer for looping position */

XTVFSSTATUS XTVFS_CheckDiskInit(void);
static int s_bInitialized = XFALSE;
static int s_bExclusive = XFALSE;

static PCFD s_LogFile, s_StreamFile;
static LBA  s_LbaStart, s_Size;
static int	s_Sem_init = 0;

XTVFSSTATUS SemInit()
{
	XTVFSSTATUS ret;
	if(s_Sem_init)
		return X_OK;
	InOutStart();
	ret = FsSemInit();
	if(ret)
		return ret;
	ret = ExtSemInit();
	if(ret)
		return ret;
#ifdef USE_OPENTV
	ret = (XTVFSSTATUS)OtvWrapSemInit();
	if(ret)
		return ret;
#endif
	s_Sem_init = 1;
	return 0;
}

static XTVFSSTATUS Init(void)
{
	XTVFSSTATUS ret;
	ret = SemInit();
	if(ret)
		XDBG_Printf("\n  SZ@NDS : Init: SemInit failed 0x%x", ret);
	mem_drives_structures = 0;
	ret = XTVFS_CheckDiskInit();

//    XDBG_On(1);
//	XDBG_Printf("\n  SZ@NDS : Init");
//    dir("a:","*.*");
	if(ret != XTVFS_ERROR){
		s_LogFile = -1;
		s_LbaStart = -1;
		s_Size = 0;
		ExtentInit();
		s_bInitialized = XTRUE;
		return ret;
	}
	return XTVFS_ERROR;
}

int XtvFsInitialised()
{
	return s_bInitialized;
}

void XtvFsUnInit(void)
{
	s_bInitialized = XFALSE;
}


XTVFSSTATUS XTVFS_Init()
{
	if(s_bExclusive)
		return XTVFS_ERROR;
	if(s_bInitialized)
		return XTVFS_SUCCEED;
	return Init();
}

void Reinit()
{
	s_bInitialized = XFALSE;
	s_bExclusive = 0;
	ExtentFinish();
	Init();
}

void ClaimExclusiveInit(void)
{
	s_bExclusive = 1;
	if(!s_bInitialized)
		Init();
}


/* open extent file for stream file */
static XTVFSSTATUS XTVFS_OpenExtent(char *filename, xtvfsMode mode, PCFD handle)
{
	unsigned	ext_handle;
	PC_FILE *	pfile, *pextfile;
	FINODE*		pinode;
	if ( mode & XFS_MODE_RD_ONLY)
	  ext_handle= ExtentReadFileOpen(filename);
	else{
		enum WriteFileOpenFlag flag = WFOF_Truncate;
		if(mode & XFS_MODE_APPEND)
			flag = WFOF_Append;
		if(mode & XFS_MODE_LOOPING)
			flag = WFOF_Looping;
		ext_handle= ExtentWriteFileOpen(filename, flag);
	}
	if(ext_handle == (unsigned int) (-1))
		return(XTVFS_ERROR);
	//	  In();
	SetExtHandle(handle, ext_handle);

	/* additional check */
	ext_handle = GetExtFileHandle(handle);
	pfile = pc_fd2file(handle, 0);
	if(!pfile){
	  XDBG_Printf("\n XFS_Open: wrong handle %d\n", handle);
	  return(XTVFS_ERROR);
	}
	pinode = pfile->pobj->finode;
	pextfile = pc_fd2file(ext_handle, 0);
	if(!pextfile){
	  XDBG_Printf("\n XFS_Open: wrong extent handle %d\n", pextfile);
	  po_close(handle);
	  return(XTVFS_ERROR);
	}
	if(strncmp((char *)pinode->fname,(char *) pextfile->pobj->finode->fname, 8) 
#ifdef CHECK_TIME_DIFF
		|| DateTimeDifferent(pfile->pobj->finode, pextfile->pobj->finode)
#endif
	   ){
		  XDBG_Printf("\n XTVFS_OpenExtent: stream/extent files inconsystancy ");
		  XDBG_Printf(" %s, %s \n ", pinode->fname, pextfile->pobj->finode->fname);
		  XDBG_Printf(" !!!!!!!!!!!! Please send above diagnostics to szak@ndsisrael.com !!!!!!!!!!!");
//		  return(XTVFS_ERROR);
	}
	return XTVFS_SUCCEED;
}

XTVFSSTATUS XFS_Open(char *filename,xtvfsMode mode, XI64* filesize,xtvfsFile *handle)
{
  PCFD    rtfs_tempstatus;
  word    rtfs_flag,rtfs_mode;
  unsigned char attrib = 0;
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XFS_Open try to open file %s \n",filename);
#endif
  if(!s_bInitialized)
		return XTVFS_E_INIT;
//  LogIn(FS_OPEN);
  rtfs_flag = 0;
  rtfs_mode = 0;
  In();
  if ( mode & XFS_MODE_READ) {
    rtfs_mode = PS_IREAD | PO_RDWR;
  }

  if ( mode & XFS_MODE_WRITE) {
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XFS_Open try to open file %s for writing\n",filename);
#endif
    rtfs_mode = PS_IWRITE | PO_RDWR;
  }

  if ( mode & XFS_MODE_CREATE) {
    rtfs_flag |= PO_CREAT;
  }

  if ( mode & XFS_MODE_VFS) {
        attrib = AVFS;
		rtfs_flag |= AVFS;
		if ( !(mode & (XFS_MODE_TRUNCATE | XFS_MODE_RD_ONLY))) {
			mode |= XFS_MODE_APPEND;
	  }
  }

  if ( mode & XFS_MODE_APPEND) {
    rtfs_flag |= PO_APPEND;
  }

  if ( mode & XFS_MODE_WR_ONLY) {
    rtfs_flag |= PO_WRONLY;
  }
/*  SZ
  if ( mode & XFS_MODE_RD_ONLY) {
    return (-1);
  }
*/
  if ( mode & XFS_MODE_EXCLUSIVE) {
    rtfs_flag |= PO_EXCL;
  }

  if ( mode & XFS_MODE_RDWR) {
    rtfs_flag |= PO_RDWR;
  }

  if ( mode & XFS_MODE_TRUNCATE) {
    rtfs_flag |= PO_TRUNC;
  }


  rtfs_tempstatus = po_open(filename,rtfs_flag,rtfs_mode);
  if ( rtfs_tempstatus == -1)
  {
    XDBG_Printf("SZ@NDS XFS_Open faild %s\n",filename);
	Out();
    return(XTVFS_ERROR);
  }
  if ( mode & XFS_MODE_VFS)
  {
	  XTVFSSTATUS stat = 0;
	  int i;
	  for (i = 5; i > 0; i--){
		  stat = XTVFS_OpenExtent(filename, mode, rtfs_tempstatus);
		  if(XTVFS_SUCCEED == stat)
			  break;
/*
		  if(i > 1){
			  In();
			  rtfs_tempstatus = po_open(filename,rtfs_flag,rtfs_mode);
			  if ( rtfs_tempstatus == -1)
			  {
				XDBG_Printf("SZ@NDS XFS_Open faild %s\n",filename);
				return(XTVFS_ERROR);
			  }
		  }
*/
	  }
	  if(i <= 0){
		XTVFSSTATUS stat1;
		XDBG_Printf("SZ@NDS XFS_Open faild %s\n",filename);
		po_close(rtfs_tempstatus);
		stat1 = (XTVFSSTATUS)pc_unlink(filename);
		Out();
		if(stat1)
			XDBG_Printf("SZ@NDS XFS_Open: pc_unlink failed %s\n",filename);
		return stat;
	  }
  }
  else{
	  SetExtHandle(rtfs_tempstatus, 0);
  }

  if (!pc_get_attributes(filename,&attrib))
  {
	  XDBG_Printf("SZ@NDS XFS_Open:pc_get_attributes faild %s\n",filename);
//    return(XTVFS_ERROR);
  }

  if ( mode & XFS_MODE_LOOPING)
    pc_set_attributes(filename, (byte)(attrib | ALOOPING));
  else
    pc_set_attributes(filename, (byte)(attrib & ~ALOOPING));
  *handle = rtfs_tempstatus;
//    LogOut(FS_OPEN);
#ifdef DEBUG
  if (1)// mode & XFS_MODE_WRITE)
  {
	XDBG_Printf("SZ@NDS XFS_Open %s was opened successfully, handle = %d \n",filename, *handle);
  }
#endif

  Out();
  return(XTVFS_SUCCEED);
}

static int          s_opened[2] = {0, 0};
static XHddLow_DRIVE_INFO	s_info[2];
XSTATUS XHOpen(int driveno, XHddLow_DRIVE_INFO* pinfo)
{
	XSTATUS ret;


	if(s_opened[driveno]){
		if(pinfo)
			memcpy(pinfo, &s_info[driveno], pinfo->StructureSize);
		ret = X_OK;
	}
	else {
		if(pinfo){
			ret = XHddLowOpen(driveno, pinfo);
			memcpy(&s_info[driveno], pinfo, sizeof(XHddLow_DRIVE_INFO));  /* possible lose of data, if sizes are different */
		}
		else{
			s_info[driveno].StructureSize = sizeof(XHddLow_DRIVE_INFO);
			ret = XHddLowOpen(driveno, &s_info[driveno]);
		}
		if(s_info[driveno].StructureSize > sizeof(XHddLow_DRIVE_INFO))
			s_info[driveno].StructureSize = sizeof(XHddLow_DRIVE_INFO);
	}
	if(X_OK == ret)
		s_opened[driveno] = 1;              /* We don't close low level. When will close, change = on +=  */
	return ret;
}

XSTATUS XHClose(int driveno)
{
//	XSTATUS res = XHddLowClose(driveno);
	if(!s_bInitialized)
		return XTVFS_E_INIT;

	if(driveno){
		OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
		pc_dskfree(0, TRUE);
		OS_RELEASE_LOGDRIVE(driveno)
	}
	return X_OK;
}

int XTVFS_Read(xtvfsFile handle,char *buffer, int numbytes)
{
	int res, result = 0;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	  LogIn(FS_READ);
	In();
	while(numbytes > MAX_RECORD){
		res = (po_read(handle,(byte*)buffer,MAX_RECORD));
		result += res;
		if(res != MAX_RECORD){
			Out();
			return result;
		}
		numbytes	-= MAX_RECORD;
		buffer		+= MAX_RECORD;
	}
	if(numbytes)
		result += (po_read(handle,(byte*)buffer, (word)numbytes));
//	  LogOut(FS_READ);
#ifdef FULL_DEBUG
    XDBG_Printf("\n ++++SZ@NDS XTVFS_Read: handle = %d, buffer = %s \n",handle, buffer);
#endif
	Out();
	return result;
}

int XTVFS_Write(xtvfsFile handle,char *buffer,int numbytes,XTVFS_Trans trans_handle)
{
	int res, result = 0;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_WRITE);
	In();
	while(numbytes > MAX_RECORD){
		res = (po_write(handle,(byte*)buffer,MAX_RECORD));
		result += res;
		if(res != MAX_RECORD){
			Out();
			return result;
		}
		numbytes	-= MAX_RECORD;
		buffer		+= MAX_RECORD;
	}
	if(numbytes)
		result += (po_write(handle,(byte*)buffer, (word)numbytes));
//	LogOut(FS_WRITE);
	Out();
#ifdef FULL_DEBUG
    XDBG_Printf("\n ++++SZ@NDS XTVFS_Write: handle = %d, buffer = %s \n",handle, buffer);
#endif
	return result;
}



XTVFSSTATUS XTVFS_GetSize(xtvfsFile handle,XI64* size)
{
    PC_FILE *pfile;
    pfile = pc_fd2file(handle, 0);
    {
        set_errno(XTVFS_E_HANDLE);
        return XTVFS_E_HANDLE;
    }
	*size = pfile->pobj->finode->fsize;
	return X_OK;
}

XTVFSSTATUS XTVFS_SetSize(xtvfsFile handle,XI64* size)
{
	int				res;
	XI64			xsize;
	long			high;
	unsigned long	usize;
	unsigned int	extent_handle;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_SETSIZE);
	if(handle < 0){
	    XDBG_Printf(" XTVFS_SetSize wrong handle = %d !!!\n",handle);
	    return XTVFS_E_HANDLE;
	}
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XTVFS_SetSize: handle = %d, size = %s \n",handle, XI64ToChar(size));
#endif
	In();
	XI64ShiftR(&xsize, size, LOG_SECTOR_SIZE);
	XI64GetLong(&xsize,	&high, &usize);
	extent_handle = GetExtHandle(handle);
	if(extent_handle){
		usize = ExtentSetSize(extent_handle, usize);
		if(usize == (XULONG) -1){
			XDBG_Printf("!!!!SZ@NDS XTVFS_SetSize: Stream file increase prohibited !!!!\n");
			Out();
			return (XTVFS_SUCCEED);  /* to make record driver happy, (it is wrong) */
		}
		XI64SetLong(&xsize,	high, usize);
		XI64ShiftL(size, &xsize, LOG_SECTOR_SIZE);
	}
	res = po_chsize(handle, size);
//	LogOut(FS_SETSIZE);
	if(res){
#ifdef DEBUG
		XDBG_Printf("SZ@NDS XTVFS_SetSize: failed, handle = %d, error = 0x%x\n",handle, XTVFS_GetLastError());
#endif
		return  (XTVFS_ERROR);
	}
	Out();
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XTVFS_SetSize: succeded \n");
#endif
	return (XTVFS_SUCCEED);
}

static XTVFSSTATUS XTVFS_SetSizeAttr(xtvfsFile handle, XI64* psize)
{
    PC_FILE *pfile;
    pfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
    /* Make sure we have write privilages   */
    if (!pfile){
		return 1;
	}
	pfile->pobj->finode->fsize = * psize;
	return X_OK;
}


XTVFSSTATUS CheckDataFileSize(char* name)
{
	XTVFSSTATUS stat;
	XI64			size;
	XTVFSFileStatus info;
	xtvfsFile		handle;
	long			high;
	unsigned long	low ;

	stat = XTVFS_stat(name, &info);
	if(stat){
	    XDBG_Printf("CheckDataFileSize (%s): XTVFS_stat failed \n", name);
		return stat;
	}
	size = info.st_size;
	XI64GetLong(&size, &high, &low);
	if(high){
		stat = XFS_Open(name, XFS_MODE_RDWR || XFS_MODE_WRITE , 0,&handle);
		if(stat){
			XDBG_Printf("CheckDataFileSize (%s): XFS_Open failed \n", name);
			return stat;
		}
		XI64SetLong(&size, 0, low);
		stat = XTVFS_SetSizeAttr(handle,&size);
		if(stat){
			XDBG_Printf("CheckDataFileSize (%s): XTVFS_SetSize failed \n", name);
		}
		XTVFS_Close(handle);
	}
	return stat;
}


XTVFSSTATUS CheckStreamFileSize(char* name)
{
	XTVFSSTATUS		stat;
	XI64			size, size_in_extent_file;
	long			high, high1;
	unsigned long	low, low1;
	XTVFSFileStatus info;
	xtvfsFile		handle;
	int				ret;
	char			file_name[80] = "\\";

	stat = XTVFS_stat(name, &info);
	if(stat){
	    XDBG_Printf("CheckStreamFileSize (%s): XTVFS_stat failed \n", name);
		return stat;
	}
	BuildExtFileName(name, file_name);
	stat = CheckDataFileSize(file_name);
	if(stat){
	    XDBG_Printf("CheckStreamFileSize (%s): CheckDataFileSize failed \n", file_name);
		return stat;
	}
	size = info.st_size;
	XI64GetLong(&size, &high, &low);
	if(high){
		ret = GetSizeFromExtentFile(name, &size_in_extent_file);
		if(!ret){
			XDBG_Printf("CheckStreamFileSize (%s): XTVFS_stat failed \n", name);
			return 1;
		}		
		XI64GetLong(&size_in_extent_file, &high1, &low1);
		if(!high1){
			stat = XFS_Open(name, XFS_MODE_RDWR || XFS_MODE_WRITE || XFS_MODE_VFS, 0,&handle);
			XI64SetLong(&size, 0, low);
			stat = XTVFS_SetSizeAttr(handle, &size);
			if(stat){
				XDBG_Printf("CheckDataFileSize (%s): XTVFS_SetSize failed \n", name);
			}
			XTVFS_Close(handle);
		}
	}
	return X_OK;
}


//XTVFSSTATUS Guillotine(xtvfsFile handle, BLOCKT	blockno)
XTVFSSTATUS Guillotine(PC_FILE *pfile, BLOCKT	blockno, XULONG size)
{
	CLUSTERTYPE		clno, cluster, nextcluster;
	DDRIVE *		pdrive;
	int				res;
	XI64			xsize;

	if(!blockno)
		return (XTVFS_SUCCEED);
	pdrive	= pc_drno2dr(1);
	clno	= pc_sec2cluster(pdrive, blockno);
    /* Make sure we have write privilages   */

    cluster = pc_finode_cluster(pdrive, pfile->pobj->finode); /* FAT32 */
	pc_pfinode_cluster(pdrive, pfile->pobj->finode,clno);
	OS_CLAIM_LOGDRIVE(1);
    while (cluster != clno)
    {
        nextcluster = pc_clnext(pdrive , cluster);
        pc_clrelease(pdrive , cluster);
        cluster = nextcluster;
    }
	XI64SetLong(&xsize, 0, size);
	XI64ShiftL(&xsize, &xsize, 9);
	XI64Sub(&pfile->pobj->finode->alloced_size, &pfile->pobj->finode->alloced_size, &xsize);
	XI64Sub(&pfile->pobj->finode->fsize, &pfile->pobj->finode->fsize, &xsize);
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	OS_RELEASE_LOGDRIVE(1);
	res = _po_flush(pfile);
	return (XTVFS_SUCCEED);
}

XTVFSSTATUS CutDataHead(xtvfsFile handle, XULONG size)
{
	CLUSTERTYPE		cluster, nextcluster;
	DDRIVE *		pdrive;
	int				res, n;
    PC_FILE *		pfile;
	XI64			xsize;

    pfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
	pdrive	= pc_drno2dr(0);
	n = size / pdrive->bytespcluster;
	if(size != n * pdrive->bytespcluster)
		return XTVFS_E_ARGUMENT;

    cluster = pc_finode_cluster(pdrive, pfile->pobj->finode); /* FAT32 */
	OS_CLAIM_LOGDRIVE(0);
    while (n--)
    {
        nextcluster = pc_clnext(pdrive , cluster);
        pc_clrelease(pdrive , cluster);
        cluster = nextcluster;
    }
	pc_pfinode_cluster(pdrive, pfile->pobj->finode, cluster);
	XI64SetLong(&xsize, 0, size);
	XI64Sub(&pfile->pobj->finode->alloced_size, &pfile->pobj->finode->alloced_size, &xsize);
	XI64Sub(&pfile->pobj->finode->fsize, &pfile->pobj->finode->fsize, &xsize);
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	OS_RELEASE_LOGDRIVE(0);
	res = _po_flush(pfile);
	return (XTVFS_SUCCEED);
    if (!pfile)
		return (XTVFS_ERROR);
}

XTVFSSTATUS XTVFS_CutFromHead(xtvfsFile handle, XULONG size)
{
	unsigned int	extent_handle;
	BLOCKT			blockno;
    PC_FILE *		pfile;
	XTVFSSTATUS		stat; 

    pfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
    if (!pfile)
		return (XTVFS_ERROR);
	extent_handle = GetExtHandle(handle);
	if(!extent_handle){
		size *= 512;		/* translate from sectors to bytes */
		return CutDataHead(handle, size);
	}
	In();
	blockno = ExtentCutHead(extent_handle, size);
	if(!blockno){
		Out();
		return (XTVFS_SUCCEED);
	}
	stat = Guillotine(pfile, blockno, size);
	Out();
	return stat;
}


XTVFSSTATUS XTVFS_Seek(xtvfsFile handle, XI64* offset,int origin, XI64* newOffset)
{
	int res;
	XI64	off;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_SEEK);
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XTVFS_Seek: handle = %d, offset = %s, origin = %d \n",handle, XI64ToChar(offset), origin);
#endif
	In();
	if(!offset){
		offset = &off;
		XI64SetLong(&off, 0, 0);
	}
	res = po_lseek(handle,offset,origin, newOffset);
//	LogOut(FS_SEEK);
	Out();
	if(!res){
#ifdef DEBUG
		XDBG_Printf("SZ@NDS XTVFS_Seek: failed, handle = %d error = 0x%x\n", handle, XTVFS_GetLastError());
#endif
		return  (XTVFS_ERROR);
	}
#ifdef DEBUG
    XDBG_Printf("SZ@NDS XTVFS_Seek: succeded \n");
#endif
	return (XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_Close(xtvfsFile handle)
{
	int res;
#ifdef DEBUG
    XDBG_Printf("SZ@NDS  XTVFS_Close started, handle = %d \n", handle);
#endif
	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_CLOSE);
	In();
#ifdef LOG_STREAM
	if(s_StreamFile == handle){
		if(s_LogFile != -1){
			po_close(s_LogFile);
			s_LogFile = -1;
			XDBG_Printf("\n XTVFS: Stop Log \n");
		}
	}
#endif /* LOG_STREAM */
	  /* OF 08.02.01 fixed bug */
	ExtClose(handle);
	res = !po_close(handle);
	po_flush(-1);
	Out();
//	LogOut(FS_CLOSE);
	if (res)
	{
#ifdef DEBUG
	    XDBG_Printf("\nSZ@NDS XTVFS_Close %d ended Succesfully \n", handle);
#endif
		return XTVFS_SUCCEED;
	}
	else
	{
#ifdef DEBUG
	    XDBG_Printf(" XTVFS_Close %d Erorr 0x%x\n", handle, XTVFS_GetLastError());
#endif
		return XTVFS_ERROR;
	}
//	return res? (XTVFS_SUCCEED) : (XTVFS_ERROR);
}

XTVFSSTATUS XTVFS_Flush(xtvfsFile handle)
{
	int res;
	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_FLUSH);
	In();
	res = po_flush(handle);
//	LogOut(FS_FLUSH);
	Out();
	return (XTVFSSTATUS)(res? (XTVFS_SUCCEED) : (XTVFS_ERROR));
}

int g_delete = 0;
XTVFSSTATUS XTVFS_Delete(char *fileName)
{
	int res;
	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_DELETE);
	In();
	ExtentFileDelete(fileName);
	res = pc_unlink(fileName);
//	LogOut(FS_DELETE);
	Out();
	if (res){
#ifdef DEBUG
	    XDBG_Printf("\nSZ@NDS XTVFS_Delete %s ended Succesfully \n", fileName);
#endif
		return XTVFS_SUCCEED;
	}
	else{
#ifdef DEBUG
	    XDBG_Printf("\nSZ@NDS XTVFS_Delete %s Erorr = 0x%x \n", fileName, XTVFS_GetLastError());
#endif
		return XTVFS_ERROR;
	}
}

XTVFSSTATUS XTVFS_Rename(char *oldFileName,char *newFileName)
{
	int res;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
	In();
	res = pc_mv(oldFileName,newFileName);
	Out();
	return (XTVFSSTATUS)(res? (XTVFS_SUCCEED) : (XTVFS_ERROR));
}

XTVFSSTATUS XTVFS_stat(char *filename,XTVFSFileStatus *info)
{
  int   tempreturn;
  STAT  pstat;
  XTVFSSTATUS ret;

  if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_STAT);
  In();
  tempreturn=pc_stat(filename,&pstat);
  if ( !tempreturn )
    {
      copybuff(info, &pstat, sizeof(XTVFSFileStatus));
	  ret = XTVFS_SUCCEED;
//	LogOut(FS_STAT);
    }
  else
    {
      pc_memfill(info, sizeof(XTVFSFileStatus),0);
//	LogOut(FS_STAT);
	  ret = XTVFS_ERROR;
    }
	Out();
    return ret;
}

/* return 1 if succeeed, 0 - otherwice */
static int GetForLoopingFile(xtvfsFile handle,XI64* numbytes,LBA *lba,
									 XI64 tempnumbytes)
{
	XI64 end_record;
	XI64Add(&end_record, numbytes, &file_size_looping);
	if ( !XI64GE(&Looping_size,  &end_record))  { /* we have exceeded the maximum size, return to zero! */
		XTVFS_GetContiguousAllocatedBlocks(handle, &file_size_looping,&tempnumbytes,lba,0);
		XI64Set(&file_size_looping, &end_record);
		if ( XI64Equal(numbytes, &tempnumbytes))
			return(XTVFS_SUCCEED);
		else
			return(XTVFS_ERROR);
	}
	XI64Add(&file_size_looping, &file_size_looping, numbytes);
	return(XTVFS_SUCCEED);
}

#ifdef LOG_STREAM
static void WriteLog(XI64* numbytes,LBA *lba,XI64 end_record)
{
	long			high;
	unsigned long	low;
	XI64 offset;
	XI64Sub(&offset, &end_record, numbytes);
	XI64GetLong(&offset, &high, &low);
	XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks offset %x %x\n", high, low);
	po_write(s_LogFile,(byte*)lba, 4);
	XI64ShiftR(&offset, numbytes, 9);
	XI64GetLong(&offset, &high, &low);
	po_write(s_LogFile,(byte*)&low, 4);
	XDBG_Printf(" XTVFS: XTVFS_GetFreeContiguousBlocks lba %d , size %d\n", *lba, low);
}
#endif /*LOG_STREAM*/

static unsigned long lba_old = 0, lba_size_old = 0;
static void AnalizeGetFreeContiguousBlocksResults(XTVFSSTATUS ret, unsigned long lba_size, unsigned long lba)
{
	if(XTVFS_SUCCEED != ret){
		int err = get_errno();
		XDBG_Printf(" !!!!! XTVFS: XTVFS_GetFreeContiguousBlocks FAILED !!!!!\n");
		if( err == PENOSPC){
			XDBG_Printf(" !!!!! XTVFS: No sufficient space on disk !!!!!\n");
			ret = XTVFS_E_NOSPC;
		}
		else{
			XDBG_Printf(" !!!!! XTVFS: error = 0x%x !!!!!\n", err);
			po_flush(-1);
//			XTVFS_CheckFileSystem();
		}
	}
#ifdef DEBUG
	else
		XDBG_Printf(" XTVFS: XTVFS_GetFreeContiguousBlocks return lba %d\n", lba);
#endif
	if(lba < lba_old + lba_size_old){
		XDBG_Printf(" !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
		XDBG_Printf(" !!! SZ@NDS: XTVFS_GetFreeContiguousBlocks: lba_old = %d, lba_size_old = %d lba = %d\n",
			lba_old, lba_size_old, lba);
		XDBG_Printf(" !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
	}
	else 
		XDBG_Printf("  SZ@NDS: XTVFS_GetFreeContiguousBlocks: lba_old = %d, lba_size_old = %d lba = %d\n",
		lba_old, lba_size_old, lba);
	lba_old = lba; 
	lba_size_old = lba_size;
}

static unsigned long CalculateClasterOffset(PC_FILE *pfile, XI64* ptempnumbytes)
{
	signed long		high;
	unsigned long	low, cluster_offset;
	;

	XI64Set(ptempnumbytes, &pfile->pobj->finode->alloced_size);
	XI64Sub(ptempnumbytes, ptempnumbytes, &pfile->pobj->finode->fsize);
	XI64GetLong(ptempnumbytes, &high, &low);
	cluster_offset = (pfile->pobj->pdrive->bytespcluster - low); 
	if(cluster_offset > pfile->pobj->pdrive->bytespcluster)
		XDBG_Printf("SZ@NDS!!! XTVFS: GetContiguousAllocatedBlocks: cluster_offset = %d !!! \n", cluster_offset);
	cluster_offset /= pfile->pobj->pdrive->bytspsector;

#ifdef DEBUG
	XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks: Not on cluster boundary: \n");
	XDBG_Printf("  cluster_offset = %d\n",  cluster_offset);
	XDBG_Printf(" alloced_size = %s \n", XI64ToChar(&pfile->pobj->finode->alloced_size));
	XDBG_Printf(" fsize = %s \n", XI64ToChar(&pfile->pobj->finode->fsize));
#endif
	return cluster_offset;
}

XTVFSSTATUS XTVFS_GetFreeContiguousBlocks ( xtvfsFile handle,XI64* numbytes,LBA *lba,XTVFSDMACB pdmacompletecb)
{
	PC_FILE *pfile;
	unsigned int clustersize;
	XI64 tempnumbytes, end_record;
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	unsigned long lba_offset, lba_size = 0, cluster_offset = 0;
	signed long high;
//	unsigned long  time = NDS_OS_Get_Time_In_Ticks ();
#ifdef DEBUG
	XDBG_Printf("XTVFS: XTVFS_GetFreeContiguousBlocks handle = %d start\n ", handle);
#endif
//	LogIn(FS_GETFREECONTI);
	if(!s_bInitialized)
		return XTVFS_E_INIT;

	In();
	XI64Set(&tempnumbytes, numbytes);
	pfile = pc_fd2file(handle, 0);
	if(!pfile)
		ret = XTVFS_ERROR;
	else{
		clustersize = pfile->pobj->pdrive->bytespcluster;

		po_lseek(handle,0,PSEEK_END, &end_record);
		XI64ShiftR(&end_record, &end_record, LOG_SECTOR_SIZE);
		XI64GetLong(&end_record, &high, &lba_offset);
		if ( !(((pfile->pobj->finode->fattribute) & ALOOPING) && 
			GetForLoopingFile(handle, numbytes, lba, tempnumbytes)))
		{
			signed long high;
			unsigned long low;
			XI64GetLong(numbytes, &high, &low);
			if((high == 0) &&(low < clustersize)){
				XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks: little numbytes = %x %x: !!!\n", high, low);
				ret =(XTVFS_ERROR);
			} else	if(!XI64Equal(&pfile->pobj->finode->fsize, &pfile->pobj->finode->alloced_size)){
				cluster_offset = CalculateClasterOffset(pfile, &tempnumbytes);
				XI64Set(numbytes, &tempnumbytes);
			}  
			if((XTVFS_SUCCEED == ret) && !po_extend_file(handle,numbytes,0,PC_FIRST_FIT,FALSE, &tempnumbytes)){
				XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks: po_extend_file failed,handle = %d: !!!\n", handle);
				ret =(XTVFS_ERROR);
			}
			if(XTVFS_SUCCEED == ret){
				unsigned int	ext_handle;
				ext_handle = GetExtHandle(handle);
				*lba = pc_cl2sector(pfile->pobj->pdrive,pfile->fptr_cluster) + pfile->pobj->pdrive->partition_base; /*FAT32*/
				*lba += cluster_offset;
#ifdef DEBUG
				XDBG_Printf(" SZ@NDS:XTVFS: GetContiguousAllocatedBlocks: fptr_cluster %d: lba = %u\n", pfile->fptr_cluster, *lba);
#endif 
				ret = (XTVFSSTATUS)!po_lseek(handle,numbytes,PSEEK_CUR, &end_record);
				if(XTVFS_SUCCEED == ret){
					XI64Set(numbytes, &tempnumbytes);
					XI64ShiftR(&tempnumbytes, &tempnumbytes, LOG_SECTOR_SIZE);
					XI64GetLong(&tempnumbytes, &high, &lba_size);
					ExtentAdd(ext_handle, lba_offset, *lba, lba_size);
					#ifdef LOG_STREAM
					if(s_LogFile != -1)
						WriteLog(numbytes, lba, end_record);
					#endif /* LOG_STREAM */
				}
			}
		}
	}
	Out();
	if(XTVFS_SUCCEED != ret)
		*lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
#ifdef DEBUG
	AnalizeGetFreeContiguousBlocksResults(ret, lba_size, *lba);
#endif 
//	LogOut(FS_GETFREECONTI);
//	time = NDS_OS_Get_Time_In_Ticks () - time;
//	XDBG_Printf(" XTVFS: XTVFS_GetFreeContiguousBlocks took %d ticks\n", time);
	return(ret);
}

#if 0

/* Claster granularity */
static XTVFSSTATUS GetContiguousAllocatedBlocks (
		xtvfsFile	handle,
		XI64*		offset,
		XI64*		pnumbytes,
		LBA *		lba,
		XTVFSDMACB	pdmacompletecb)
{
  signed long	high;
  XULONG		clustersize,requiredclusters;
  unsigned long tempcount,nextclust,lbaOffset, size;
  PC_FILE *		pfile;
  XTVFSSTATUS	ret = XTVFS_SUCCEED;
  XI64          xrequiredclusters, xend, xseek, xoffset, possible_size;
  XI64			xrequired_sectors;
  int			res = XTRUE,IsEof = XFALSE;
//  clustersize = pc_cluster_size("A:");

  if(!s_bInitialized)
		return XTVFS_E_INIT;
  pfile = pc_fd2file(handle, 0);
  if(!pfile)
	  return XTVFS_ERROR;
  if(!offset){
	  XI64SetLong(&xoffset, 0L, 0L);
	  offset = &xoffset;
  }
  clustersize = pfile->pobj->pdrive->bytespcluster;
	/*  requiredclusters = (*numbytes + clustersize -1) / clustersize; */
  XI64SetLong(&xrequiredclusters, 0, clustersize - 1);
  XI64Add(&xrequiredclusters, &xrequiredclusters, pnumbytes);
  XI64Div(&xrequiredclusters, &xrequiredclusters,  &pfile->pobj->pdrive->xbytespcluster);
  XI64GetLong(&xrequiredclusters, &high, &requiredclusters);
  assert(!high);

  XI64Add(&xend, offset, pnumbytes);
 if ( (pfile->pobj->finode->fattribute) & ALOOPING) {
	if ( !XI64GE(&Looping_size, &xend )){   /* we have exceeded the maximum size, return to zero! */
	  XI64 new_offset;
	  XI64Set(&new_offset, offset);
	  while(XI64GE(&new_offset, &Looping_size))
		  XI64Sub(&new_offset, &new_offset, &Looping_size);
      res = XTVFS_Seek(handle, &new_offset, PSEEK_SET, &xseek);
	}
    else
      res = XTVFS_Seek(handle,offset ,PSEEK_SET, &xseek);
  }
 else{
    res = XTVFS_Seek(handle,offset,PSEEK_SET, &xseek);
/* End of file - calaculate the exact amount of bytes left to read */
    if ( !XI64GE( &pfile->pobj->finode->fsize, &xend))   /* we have exceeded the maximum size, return error! */
	{
		XI64Sub(pnumbytes, &pfile->pobj->finode->fsize, offset);
		XI64Add(&xend, offset, pnumbytes);
		set_errno(XTVFS_E_EOF);
		IsEof = XTRUE;
	}
 }

  if ( res ) {
    ret = (XTVFS_ERROR);
  }

  if( XTVFS_SUCCEED	== ret){
	  tempcount = pc_get_chain(pfile->pobj->pdrive,pfile->fptr_cluster,&nextclust,requiredclusters);
//	  	  tempcount *= clustersize;
	  XI64SetLong(&xrequiredclusters, 0L, tempcount);
      XI64Mul(&xrequiredclusters, &xrequiredclusters, &pfile->pobj->pdrive->bytespcluster);

	  if(!XI64GE(&xrequiredclusters, pnumbytes))
		  XI64Set(pnumbytes, &xrequiredclusters);
	  *lba = pc_cl2sector(pfile->pobj->pdrive,pfile->fptr_cluster) + pfile->pobj->pdrive->partition_base; /*FAT32*/
	  /**lba = pfile->fptr_cluster;*/
	  if ( *lba == 0) {
		/* MMAC_DEBUG_Print(MMAC_DEBUG_MSG,"LBA equal ZERO!!!!!!!\n");   */
	  }
  }
  if(XTVFS_SUCCEED != ret)
	  *lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
  if (IsEof)
	  ret = XTVFS_ERROR;
  /* we already reached the end of file and nothing left to read so put null in the lba */
  if ((IsEof) && (XI64Equal0(pnumbytes)))
 	  *lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */

  return ret;
}
#endif //0

XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks (
		xtvfsFile	handle,
		XI64*		offset,
		XI64*		pnumbytes,
		LBA *		lba,
		XTVFSDMACB	pdmacompletecb
		)
{
	long			high;
	unsigned long	low;
	PC_FILE *		pfile;
	XTVFSSTATUS		ret;
    XI64            xend, xoffset, possible_size;
	unsigned long	lbaOffset, size;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
	if(!offset)
		return XTVFS_ERROR;
	/* preventive EOF check */
	set_errno(0);
	  pfile = pc_fd2file(handle, 0);
	  if(!pfile){
//		LogOut(FS_GETCONTIGUOU);
		return XTVFS_ERROR;
	  }
	XI64Add(&xend, offset, pnumbytes);
#if 0
    if ( !XI64GE( &pfile->pobj->finode->fsize, &xend))   /* we have exceeded the maximum size, return error! */
	{
 	  *lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
		XDBG_Printf(" SZ@NDS XTVFS_GetContiguousAllocatedBlocks: EOF warning\n");
		set_errno(XTVFS_E_EOF);
		if ( XI64GE(offset, &pfile->pobj->finode->fsize )){   /* we have exceeded the maximum size, return error! */
			*lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
			XI64SetLong(pnumbytes, 0, 0);
			return XTVFS_ERROR;
		}
	}
#endif //0
//	LogIn(FS_GETCONTIGUOU);
	In();
#ifdef DEBUG

	XI64GetLong(offset, &high, &low);
//	  XI64GetLong(pnumbytes, &high, &low1);
//	  XDBG_Printf(" offset [%x] pnumbytes [%x]\n",low1,low);
//	  XI64GetLong(offset, &high, &low);
	  XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks offset %x %x\n", high, low);
#endif
  XI64ShiftR(&xoffset, offset, LOG_SECTOR_SIZE);
  XI64GetLong(&xoffset,	&high, &lbaOffset);
  XI64ShiftR(&possible_size, pnumbytes, LOG_SECTOR_SIZE);
  XI64GetLong(&possible_size, &high, &size);
  *lba = ExtentGet(							/* 	Find LBA and size of contiguous block corresponding to given file ofset */
				GetExtHandle(handle),		/* returned by ExtentWriteFileOpen */
				lbaOffset,					/* offset in file in sectors */
				&size						/* out: size of contiguous block */
				);
  XI64SetLong(&possible_size, 0, size);
  XI64ShiftL(&possible_size, &possible_size, LOG_SECTOR_SIZE);
  if(XI64GE(pnumbytes, &possible_size)){
	  XI64Set(pnumbytes, &possible_size);
  }

  ret = XTVFS_GetLastError();
#ifdef DEBUG
  XDBG_Printf(" SZ@NDS XTVFS_GetContiguousAllocatedBlocks: lba = %u, size = %u\n",*lba, size);
  XDBG_Printf(" GetContiguousAllocatedBlocks: ret = 0x%x, lba = 0x%x\n", ret, *lba);
#endif
  Out();
//	  return ret;

  if(*lba){
	  if(ret)
			return XTVFS_ERROR;
	  else
			return XTVFS_SUCCEED;
  }
  else{
		*lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
		return XTVFS_ERROR;
	}
}


XTVFSSTATUS XTVFS_MkDir(char *path)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_MkDir directory : %s s_bInitialized failed !!!\n",path);
#endif
		return XTVFS_E_INIT;
	}
	In();
	if(XHOpen(0, 0) != X_OK){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_MkDir directory : %s XHOpen failed !!!\n",path);
#endif
		return XTVFS_ERROR;
	}
	if ( !pc_mkdir(path)){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_MkDir directory : %s pc_mkdir failed !!!\n",path);
#endif
		ret = (XTVFS_ERROR);
	}
	XHClose(0);
	Out();
#ifdef DEBUG
	if(ret == XTVFS_SUCCEED)
	    XDBG_Printf(" SZ@NDS XTVFS_MkDir directory : %s Succeed\n",path);
#endif
	return ret;
}

XTVFSSTATUS XTVFS_RmDir(char *path)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_RmDir directory : %s s_bInitialized failed !!!\n",path);
#endif
		return XTVFS_E_INIT;
	}
	In();
	if(XHOpen(0, 0) != X_OK){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_RmDir directory : %s XHOpen failed !!!\n",path);
#endif
		return XTVFS_ERROR;
	}
	if ( !pc_deltree(path)){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_RmDir directory : %s pc_deltree failed !!!\n",path);
#endif
		ret = (XTVFS_ERROR);
	}
	XHClose(0);
	Out();
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_RmDir directory : %s Succeed\n",path);
#endif
	return ret;
}

XTVFSSTATUS XFS_IsDir(char *path,boolean *b_dir)
{
	XTVFSSTATUS ret;
	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XFS_IsDir directory : %s s_bInitialized failed !!!\n",path);
#endif
		return XTVFS_E_INIT;
	}
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
		*b_dir = pc_isdir(path);
		XHClose(0);
	}
	Out();
	return (ret);
}

XTVFSSTATUS XTVFS_setCWD(char *path)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_setCWD directory : %s s_bInitialized failed !!!\n",path);
#endif
		return XTVFS_E_INIT;
	}
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
		if ( !pc_set_cwd(path)){
#ifdef DEBUG
		   XDBG_Printf(" SZ@NDS XTVFS_setCWD directory : %s pc_set_cwd failed !!!\n",path);
#endif
		   ret = (XTVFS_ERROR);
		}
	}
	XHClose(0);
	Out();
#ifdef DEBUG
	if (ret == XTVFS_SUCCEED)
		   XDBG_Printf(" SZ@NDS XTVFS_setCWD directory : %s Succeed \n",path);
#endif
	return ret;
}

XTVFSSTATUS XTVFS_GFirst( xtvfsStatusObject *statobj,char *pattern)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_GFirst : %s s_bInitialized failed !!!\n",pattern);
#endif	
		return XTVFS_E_INIT;
	}
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
		if ( !pc_gfirst((DSTAT*)statobj,pattern)){
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS XTVFS_GFirst pattern : %s pc_gfirst failed !!!\n",pattern);
#endif
			ret = (XTVFS_ERROR);
		}
		XHClose(0);
	}
	Out();
#ifdef FULL_DEBUG
	if (ret == XTVFS_SUCCEED)
		   XDBG_Printf(" SZ@NDS XTVFS_GFirst pattern : %s Succeed \n",pattern);
#endif
	return ret;
}

XTVFSSTATUS XTVFS_GNext(xtvfsStatusObject *statobj)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_GNext s_bInitialized failed !!!\n");
#endif
		return XTVFS_E_INIT;
	}
	In();
	if ( !pc_gnext((DSTAT*)statobj)){
#ifdef FULL_DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_GNext pc_gnext failed \n");
#endif
		ret = (XTVFS_ERROR);
	}
	Out();
#ifdef FULL_DEBUG
	if (ret == XTVFS_SUCCEED)
		   XDBG_Printf(" SZ@NDS XTVFS_GNext Succeed \n");
#endif
	return ret;
}

XTVFSSTATUS XTVFS_GDone(xtvfsStatusObject *statobj)
{

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_GDone s_bInitialized failed !!!\n");
#endif
		return XTVFS_E_INIT;
	}
	In();
	pc_gdone((DSTAT*)statobj);
	XHClose(0);
	Out();
#ifdef FULL_DEBUG
    XDBG_Printf(" SZ@NDS XTVFS_GDone Succeed \n");
#endif
	return(XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_Enumerate(char *root_search,int match_flags,char *match_pattern,int maxdepth,XTVENUMCB pxtvenumcb)
{
	char  from_path_buffer[EMAXPATH],from_pattern_buffer[EMAXPATH],spath_buffer[EMAXPATH],dpath_buffer[EMAXPATH];
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_Enumerate root :%s s_bInitialized failed !!!\n",root_search);
#endif
		return XTVFS_E_INIT;
	}
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
		ret = XTVFS_ERR(pc_enumerate(from_path_buffer,from_pattern_buffer,spath_buffer,dpath_buffer,
			root_search,(word)match_flags, match_pattern,maxdepth,(PENUMCALLBACK)pxtvenumcb));
		XHClose(0);
	}
	Out();
#ifdef DEBUG
	if (ret == XTVFS_SUCCEED)
		   XDBG_Printf(" SZ@NDS XTVFS_Enumerate root :%s Succeed \n",root_search);
#endif
	return ret;
}

XTVFSSTATUS XTVFS_getCWD(char *path)
{
	int driveno;
	DROBJ *pobj;
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized){
#ifdef DEBUG
	    XDBG_Printf(" SZ@NDS XTVFS_getCWD s_bInitialized failed !!!\n");
#endif
		return XTVFS_E_INIT;
	}
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
		driveno = get_system_user()->dfltdrv;
		pobj = (DROBJ *)get_system_user()->lcwd[driveno];
		strcpy(path, "\\");
		if ( (pobj && pobj->finode->fname[0]) ){                         /* Default directory - ROOT */
			char *pblank = strchr(pobj->finode->fname, ' ');
			int size = 8;
			if(pblank){
				 size = pblank - pobj->finode->fname;
				 if(size > 8)
					 size = 8;
			}
			strncat(path, pobj->finode->fname, size);
			pblank = strchr(pobj->finode->fext, ' ');
			if(!pblank)
				size = 3;
			else
				 size = pblank - pobj->finode->fext;
			if(size){
				strcat(path, ".");			
				 if(size > 3)
					 size = 3;
				strncat(path, pobj->finode->fext, size);
			}
			strcat(path, "\\");			
//			sprintf(path,"%c:\\%s.%s",65+driveno,pobj->finode->fname,pobj->finode->fext);
		}
		XHClose(0);
	}
	Out();
#ifdef DEBUG
	if (ret == XTVFS_SUCCEED)
		   XDBG_Printf(" SZ@NDS XTVFS_getCWD directory :%s Succeed \n",path);
#endif
	return ret;
}

XTVFSSTATUS XTVFS_GetNumFilesystem(int *num)
{
	if(!s_bInitialized)
		return XTVFS_E_INIT;

	*num = 1;
	return(XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_GetFileSystem(int index,xtvfsFileSystem *fs)
{
	if(!s_bInitialized)
		return XTVFS_E_INIT;

	return(XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_setReachedMinNotify(XI64* minDiskSpace, XTVMinNotifyCB pXTVMinNotify)
{
	if(!s_bInitialized)
		return XTVFS_E_INIT;
	return(XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_ClaimDiskAccess(void)
{
   int   drive_no;
  char  drive[EMAXPATH]={'A'};

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_CLAIMDISKACC);
	drive_no = (int) (pc_byte2upper(*drive) - 'A');
	OS_CLAIM_DRIVE_IO(drive_no);
	return(XTVFS_SUCCEED);
}

XTVFSSTATUS XTVFS_ReleaseDiskAccess(void)
{
	int   drive_no;
	char  drive[EMAXPATH]={'A'};

	if(!s_bInitialized)
		return XTVFS_E_INIT;
	drive_no = (int) (pc_byte2upper(*drive) - 'A');
	OS_RELEASE_DRIVE_IO(drive_no);
//	LogOut(FS_CLAIMDISKACC);
	return(XTVFS_SUCCEED);
}


XTVFSSTATUS XTVFS_GetLastError()
{
	if(!s_bInitialized)
		return XTVFS_E_INIT;

	return XTVFS_ERR(get_system_user()->rtfs_errno);
}


XTVFSSTATUS XTVFS_DiskFreeSpace(char* drive, XTVFSSpaceInfo *diskInfo )
{
  int   fd = 0;
//  char  drive[EMAXPATH];
  dword freeBlocks, totalBlocks;
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	if(!s_bInitialized)
		return XTVFS_E_INIT;
//	LogIn(FS_DISKFREESPAC);
	In();
	ret = XHOpen(0, 0);
	if( ret == X_OK){
//  sprintf( drive, "%c:", 65);
		fd=pc_free(drive,&totalBlocks,&freeBlocks);
		XHClose(0);
		if(freeBlocks > totalBlocks){
			XDBG_Printf("\nSZ@NDS XTVFS_DiskFreeSpace: freeBlocks = %u > totalBlocks = %u \n", freeBlocks, totalBlocks);
		}
		if (fd){
			XI64SetLong(&diskInfo->diskfreespace,
				( (freeBlocks & 0xFF800000 )  >> 23 ),
				( (freeBlocks & 0x007FFFFF )  << 9 ));
			XI64SetLong(&diskInfo->disktotalspace,
				( (totalBlocks & 0xFF800000 )  >> 23 ),
				( (totalBlocks & 0x007FFFFF )  << 9 ));
	//	LogOut(FS_DISKFREESPAC);
		}
	}
	Out();
	return ret;
}
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath,XI64 *DirSize)
{
	XTVFSSTATUS			stat,ret;
	char				buffer[80];
	xtvfsStatusObject	status_obj;

	ret=XTVFS_SUCCEED ;
#ifdef DEBUG
//	XDBG_Printf("\nSZ@NDS XTVFS_GetDirSize    Directory - %s \n",DirectoryPath);
#endif
	XI64SetLong(DirSize,0,0);

	strcpy(buffer,"\\");
	strcat(buffer,DirectoryPath);
	strcat(buffer,"\\*");

	stat = XTVFS_GFirst(&status_obj,buffer);
	if (stat){
  	    ret= XTVFS_ERROR;
	    XDBG_Printf("SZ@NDS XTVFS_GFirst faild %s\n",buffer);
	}
	while (XTVFS_SUCCEED == stat){
		XI64Add(DirSize,DirSize,&status_obj.fsize);
		stat = XTVFS_GNext(&status_obj);
	}
	stat = XTVFS_GDone(&status_obj);
	if (stat)
	{
		XDBG_Printf("SZ@NDS XTVFS_GDone faild \n");
	}
	return (ret);
}


XTVFSSTATUS XTVFS_DelDir(char *DirectoryPath)
{
	return XTVFS_RmDir(DirectoryPath);
}

XTVFSSTATUS XTVFS_CheckFileSystem()
{
	XTVFSSTATUS			ret = 0;

#ifdef DEBUG_PRINTF
	XtvFsUnInit();
	ret = XtvfsScanPartition(0, 0, 0);
	if(XTVFS_ERROR != ret)
	{
		XDBG_Printf(" \n  Scan: OK\n"); 
		ret = XTVFS_SUCCEED;
	}
#endif
	return ret;
}


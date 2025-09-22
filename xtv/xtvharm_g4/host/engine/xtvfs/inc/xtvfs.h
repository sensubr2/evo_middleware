/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			XTVFS
 *
 * (C)Copyright 2000 NDS Ltd - All Rights Reserved.
 *
 * Created by Avidan Lamdan, February 2000
 *
 * Version     |           comments           |  Date      |  Author
 * 1.0         | First release, will be fixed | 21/02/2000 |  AL
 *             | soon.                        |            |
  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: xtvfs.h $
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
 * *****************  Version 17  *****************
 * User: Szak         Date: 2/21/02    Time: 11:44a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * Transfer functions added
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 2/05/02    Time: 11:56a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * get avay ST wornings
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 11/28/01   Time: 7:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Inc
 * 
 * *****************  Version 13  *****************
 * User: Szak         Date: 11/28/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * 
 * *****************  Version 11  *****************
 * User: Dsalis       Date: 11/06/01   Time: 9:19a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Added declarations for functions XDBG_On and
 * XDBG_gets which were previously missing.
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 6/29/01    Time: 10:38a
 * Updated in $/XTV/XTV_0_5/Experiment/xtvfs/common/inc
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/24/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Less wornings
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 6/18/01    Time: 4:56p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Less wornings
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/11/00   Time: 1:56p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Get rid of Byte
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Clean up non existing errors
 *******************************************************************/
#ifndef H_XTVFS
#define H_XTVFS

#include "XTVFSAPI.h"

/* I am not ready to get rid of this stuff yet SZ */
//#ifdef XTVFS_DEFINE_BYTE
typedef unsigned char   byte;
typedef unsigned short  word;
typedef unsigned long   dword;
//#endif

/* Added by SZ to make it compile for NEC */
#ifndef _WINDOWS_
typedef int             boolean;
#endif
#define AVFS     '\x40'                   /* Video file support - available only for NDS */
#define ALOOPING '\x80'                   /* Video file support - available only for NDS */

int XDBG_Printf( char *format, ...);
void XDBG_On(int);            
char* XDBG_gets(char* X);   
int SetClean(void);
void InOutStart(void);
void In(void);
void Out(void);
void Reinit(void);
void ExtentFinish(void);
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath, XI64 *DirSize);
int XtvFsInitialised(void);
void BuildExtFileName(char* fileName, char* extFileName);
int GetSizeFromExtentFile(char* name,XI64* size);
XTVFSSTATUS CheckStreamFileSize(char* name);
XTVFSSTATUS CheckDataFileSize(char* name);

#endif            /* H_XTVFS */















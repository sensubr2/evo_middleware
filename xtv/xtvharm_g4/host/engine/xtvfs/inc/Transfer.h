/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XtvfsPcLib
	File:			Transfer.h
	Author:			Semion Zak

	Description:  Interface for XTV STB <--> PC disc transfer.

	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: Transfer.h $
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
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 9/30/03    Time: 1:06p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/XtvFsPcLib/XTVFS/XtvfsPcLib/inc
 * Add API to set the endian.(implementation in extentw.c)
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:41p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/XtvfsPcLib/inc
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 2/17/02    Time: 3:46p
 * Updated in $/NEW/Modules/XTVFS/XtvfsPcLib/inc
************************************************************************/


// Progress Bar Messages index
#define RESET_PROGRESS_BAR  201
#define UPDATE_PROGRESS_BAR 202
#define CLOSE_PROGRESS_BAR	203



/* call before XTVFS_Init, if XTVFS disc drive number more then 1: */
void SetDriveNumber(int driveNumber);

/* Don't forget to call XTVFS_Init before the next functions !!! */

/*SWaksman 2/21/02*/
typedef void XTVFSPC_CLBK_FUNC(unsigned long func_id,void *data,unsigned long length);
void SetXtvFsPcCallBackFunction(XTVFSPC_CLBK_FUNC *callBackFunc);
/*SWaksman 2/21/02*/

/*SWaksman 4/3/2003 static variable and set API which defines whether to swap endians in 
ExtentTableRead & ExtentTableWrite. 
Implementation in extentw.c, prototype in transfer.h*/
void setSSwapEndianValue(int _sSwapEndian);
int  getSSwapEndianValue();
/*SWaksman 4/3/2003*/

int CopyStream2PC(char* name);
int CopyStream2STB(char* name);
int CopyData2PC(char* name);
int CopyData2STB(char* name);
// int CopyDir2Pc(char* name);
// int CopyDir2Stb(char* name);





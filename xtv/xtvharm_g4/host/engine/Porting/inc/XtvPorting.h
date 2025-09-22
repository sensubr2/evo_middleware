/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			XTVFS
 *
 * (C)Copyright 2001 NDS Ltd - All Rights Reserved.
 *
 * Created by Semion Zak
 *
  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: XtvPorting.h $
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
 * User: Swaksman     Date: 9/09/02    Time: 2:48p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/Inc
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 1/14/02    Time: 10:23a
 * Updated in $/NEW/Modules/Inc
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 11/28/01   Time: 6:25p
 * Created in $/XTV/XTV_2_0/Modules/Inc
 ********************************************************************/ 
#include "Porting.h"

/****************  PORTING FUNCTIONS FOR XTV  ****************/


/**************************************************
 *   NDS_OS_Get_Task_Handle
 **************************************************
 * Returns the task id of the current process
 * or 0 if the operating system does not support 
 * task ID determination
 * 
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long NDS_OS_Get_Task_Handle (void);

/**************************************************
 *   NDS_OS_Print10
 **************************************************
 * Prints to the debug console using up to 10 arguments
 **************************************************
 * Parameters  format - format of what to be printed
 *             parm   - list of arguments 
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if function was successful
 *  NDS_OS_STATUS_FAIL  - if function was not successful
 */
typedef void* V10[10];
int NDS_OS_Print10(char* format, V10 parm);


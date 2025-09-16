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
  Last changed by $Author: Obeneliy $
  $Modtime: 15/04/04 16:04 $
  $Revision: 16 $
  $History: XtvPorting.h $
 * 
 * *****************  Version 16  *****************
 * User: Obeneliy     Date: 15/04/04   Time: 16:04
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 15  *****************
 * User: Obeneliy     Date: 15/04/04   Time: 15:16
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 14  *****************
 * User: Obeneliy     Date: 15/04/04   Time: 15:07
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 13  *****************
 * User: Obeneliy     Date: 15/04/04   Time: 15:00
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/XTVFS/Inc
 * Move to X porting
 * 
 * *****************  Version 12  *****************
 * User: Sarmon       Date: 10/02/03   Time: 12:08p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase4/XTVSer/INC
 * 
 * *****************  Version 7  *****************
 * User: Admin        Date: 1/22/03    Time: 8:20p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/INC
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 11/27/02   Time: 16:27
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/INC
 * Priority staff
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 1/14/02    Time: 10:23a
 * Updated in $/NEW/Modules/Inc
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 11/28/01   Time: 6:25p
 * Created in $/XTV/XTV_2_0/Modules/Inc
 ********************************************************************/ 
#include "xporting.h"

/****************  PORTING FUNCTIONS FOR XTV  ****************/
#define ORIGINAL_PRIORITY (-1)


/**************************************************
 *   NDS_OS_Print10
 **************************************************
 * Prints to the debug console using up to 10 arguments
 * (Also used by the Metadata !!!!! 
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
int XTV_OS_PriorityGet(unsigned long task);
void PrioritySet(unsigned long task, int priority);
int XTV_OS_PriorityHigher(int priority1, int priority2);/* priority1 higher then priority2 */





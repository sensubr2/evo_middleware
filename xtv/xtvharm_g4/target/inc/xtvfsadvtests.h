/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : xtvfsadvtests.h
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*  Changed             : 15/06/05 by Yoram Sabban
*
*  Description         : Building blocks for file system testing purposes.
*                        This h file is splited from the "fstests.h" file, in order to
*                        match the splitting of the "fstests.c" file to 3 parts.
*                        The origin file is taken from the version 3.10d in VSS.
*                  
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Ysabban $$Date: 6/21/05 10:06a $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/HARMONIZER/inc/xtvfsadvtests.h $Author: SWaksman
*$Date: 6/21/05 10:06a $Modtime:
*$Revision: 1 $Workfile:
*$History: xtvfsadvtests.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Ysabban      Date: 6/21/05    Time: 10:06a
 * Created in $/XTV/XTVHarmonizer/HarmG4/Target/HARMONIZER/inc
 * Addition of the Harmonizer G4 to the VSS.
 * 
 ******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */
#include "xtvfsapi.h"


/********************************************************************\
\ DEFINITIONS
\********************************************************************/

#define DATA			0x0001


/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*Section A - Function For Testing Procedures :*/



/*========================================================================*/
XTVFSSTATUS FSTests_CutMultiTask(char *action, int mode1, long sizeToCut, int mode2);
/*
\Description : #42 . Cut multi task
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/




#ifdef PHASE_3_1

/*========================================================================*/
XTVFSSTATUS FSTests_Phase3_1(int testNumber);
/*
\Description : #43. Phase 3.1 - hard coded tests
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
void FSTests_Set_Preorder_size(unsigned long size);
/*
\Description : #44. Phase 3.1 - Set_Preorder_size
\Returns : None.
\*========================================================================*/


/*========================================================================*/
void FSTests_Get_Preorder_size(void);
/*
\Description : #45. Phase 3.1 - Get_Preorder_size
\Returns : None.
\*========================================================================*/


/*========================================================================*/
void FSTests_GetMaxOpenedStreams(void);
/*
\Description : #46. Phase 3.1 - GetMaxOpenedStreams
\Returns : None.
\*========================================================================*/


/*========================================================================*/
void FSTests_CompareExtFileWithFAT(char* filename);
/*
\Description : #47. Phase 3.1 - CompareExtFileWithFAT
\Returns : None.
\*========================================================================*/


/*========================================================================*/
void FSTests_CheckFreeSpaceListVsFAT(void);
/*
\Description : #48. Phase 3.1 - CheckFreeSpaceListVsFAT
\Returns : None.
\*========================================================================*/

#endif /* PHASE_3_1 */


/*Section B - Functions For Analyzing The Tests Results :

// 5 . Checks that there are not invalid files.
// test5(compare tool)
// 8 . Checks that the content of file is as expected.
// test101
// 9 . Checks the file that has been read.
// test102
//10 . Checks if the size of file is as expected.
//11 . Checks the last change date.
// test200
//13 . Checks a file definition.*/

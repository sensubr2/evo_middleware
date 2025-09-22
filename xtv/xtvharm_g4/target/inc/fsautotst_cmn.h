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
*  File Name           : fsautotst_cmn.h
*  Author              : Yoram Sabban
*  Originated          : 29/12/05 
*
*  Description         : This h file contains COMMON definitions for the automatic 
*                        File-System tests procedure that are used by both, the GUI
*						 and the IRD.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Ysabban $$Date: 9/05/05 3:05p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************

********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */

/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/


/********************************************************************\
\ DEFINITIONS
\********************************************************************/

/* The File-System test codes contains all the test codes as they appear in
   the ATP documents. i.e test_200 is the correspoding test #200 in the ATP 
   for the File-System.                                                      */

typedef enum
{
 test_200  = 200,		/* test #200 */
 test_201  = 201,		/* test #201 */
 test_212  = 212,		/* test #212 */
 test_300  = 300,		/* test #300 */
 test_301  = 301,		/* test #301 */
 test_302  = 302,		/* test #302 */
 test_305  = 305,		/* test #305 */
 test_600  = 600,		/* test #600 */
 test_601  = 601,		/* test #601 */
 test_602  = 602,		/* test #602 */
 test_603  = 603,		/* test #603 */
 test_604  = 604,		/* test #604 */
 test_605  = 605,		/* test #605 */
 test_606  = 606,		/* test #606 */
 test_700  = 700,		/* test #700 */
 test_701  = 701,		/* test #701 */
 test_702  = 702,		/* test #702 */
 test_703  = 703,		/* test #703 */
 test_999  = 999		/* test #999 - A fictitious test that sign the End-Of-Table. */
} FS_TEST_NUM;
/* =====================================================================================*/

/* Special definitions for the Automatic FS tests. */
#define HARM_FS_ALL_SIGN_VALUE		0xABCD
#define HARM_FS_END_OF_TESTS		0xFFFF



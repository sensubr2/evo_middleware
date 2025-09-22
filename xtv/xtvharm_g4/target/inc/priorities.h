/*****************************************************************************
*  Copyright (c) 2002  : NDS - News Digital Systems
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
*  File Name           : Priorities.h
*  Author              : Shlomi Waksman
*  Originated          : 10/13/02
*  
*  Description         : 
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1 $$Author: SWaksman $$Date: 10/13/02 12:38:33 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: /XTVHarmonizer/ $ $Author: SWaksman $
*$Date: 10/13/02 12:38:33 PM $ $Modtime: $
*$Revision: 1 $ $ Workfile: $
*$History:  $ 	File history, VSS format
*/

#include "xtvtypes.h"
#include "xporting.h"

/******************** GLOBAL FUNCTIONS ****************************************/

#if defined(UCOS)  /* ucos doesn't allow having two tasks with the same priority */

#define XTVHARMONIZER_PRIORITY_0	X_NDS_OS_PRIORITY_70 /* (96)  Receive				*/
#define XTVHARMONIZER_PRIORITY_1	X_NDS_OS_PRIORITY_71 /* (97)  Send					*/
#define XTVHARMONIZER_PRIORITY_2	X_NDS_OS_PRIORITY_72 /* (98)  Message parser		*/
#define XTVHARMONIZER_PRIORITY_3	X_NDS_OS_PRIORITY_77 /* (99)  RASP Stop				*/
#define XTVHARMONIZER_PRIORITY_4	X_NDS_OS_PRIORITY_79 /* (100) File transfer			*/
#define XTVHARMONIZER_PRIORITY_5	X_NDS_OS_PRIORITY_73 /* (101) Task 1, PRA ^RaspAuto */
#define XTVHARMONIZER_PRIORITY_6	X_NDS_OS_PRIORITY_74 /* (102) Task 2				*/
#define XTVHARMONIZER_PRIORITY_7	X_NDS_OS_PRIORITY_75 /* (103) Task 3				*/
#define XTVHARMONIZER_PRIORITY_8	X_NDS_OS_PRIORITY_80 /* (104) Main Record Task		*/
#define XTVHARMONIZER_PRIORITY_9	X_NDS_OS_PRIORITY_81 /* (105) Second Record Task	*/
#define XTVHARMONIZER_PRIORITY_10	X_NDS_OS_PRIORITY_82 /* (106) Play task				*/
#define XTVHARMONIZER_PRIORITY_11	X_NDS_OS_PRIORITY_83 /* (107) Cut task				*/
#define XTVHARMONIZER_PRIORITY_12   X_NDS_OS_PRIORITY_84 /* (108) TEMP_TASK //FLM task              */
#elif defined(WIN32)

#define XTVHARMONIZER_PRIORITY_0	0 /* Receive					*/
#define XTVHARMONIZER_PRIORITY_1	1 /* Send						*/
#define XTVHARMONIZER_PRIORITY_2	2 /* Message parser				*/
#define XTVHARMONIZER_PRIORITY_3	3 /* RASP Stop					*/
#define XTVHARMONIZER_PRIORITY_4	4 /* File transfer				*/
#define XTVHARMONIZER_PRIORITY_5	5 /* Task 1	, PRA ^ RaspAuto	*/
#define XTVHARMONIZER_PRIORITY_6	6 /* Task 2						*/
#define XTVHARMONIZER_PRIORITY_7	7 /* Task 3						*/
#define XTVHARMONIZER_PRIORITY_8	8 /* Main Record Task			*/
#define XTVHARMONIZER_PRIORITY_9	9 /* Second Record Task			*/
#define XTVHARMONIZER_PRIORITY_10	10 /* Play task					*/
#define XTVHARMONIZER_PRIORITY_11	11 /* Cut task					*/
#define XTVHARMONIZER_PRIORITY_12   12 /* FLM task                  */
#else

#define XTVHARMONIZER_PRIORITY_0	X_NDS_OS_PRIORITY_70 /* Receive						*/
#define XTVHARMONIZER_PRIORITY_1	X_NDS_OS_PRIORITY_70 /* Send						*/
#define XTVHARMONIZER_PRIORITY_2	X_NDS_OS_PRIORITY_70 /* Message parser				*/
#define XTVHARMONIZER_PRIORITY_3	X_NDS_OS_PRIORITY_70 /* RASP Stop					*/
#define XTVHARMONIZER_PRIORITY_4	X_NDS_OS_PRIORITY_70 /* File transfer				*/
#define XTVHARMONIZER_PRIORITY_5	X_NDS_OS_PRIORITY_70 /* Task 1, PRA ^ RaspAuto		*/
#define XTVHARMONIZER_PRIORITY_6	X_NDS_OS_PRIORITY_70 /* Task 2						*/
#define XTVHARMONIZER_PRIORITY_7	X_NDS_OS_PRIORITY_70 /* Task 3						*/
#define XTVHARMONIZER_PRIORITY_8	X_NDS_OS_PRIORITY_70 /* Main Record Task			*/
#define XTVHARMONIZER_PRIORITY_9	X_NDS_OS_PRIORITY_70 /* Second Record Task			*/
#define XTVHARMONIZER_PRIORITY_10	X_NDS_OS_PRIORITY_70 /* Play task					*/
#define XTVHARMONIZER_PRIORITY_11	X_NDS_OS_PRIORITY_70 /* Cut task					*/
#define XTVHARMONIZER_PRIORITY_12	X_NDS_OS_PRIORITY_99 /* FLM task					*/
#endif

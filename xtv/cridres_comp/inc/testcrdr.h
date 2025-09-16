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
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : testcrdr.h
*  Author              : Nitzachon Azani
*  Originated          : 1/10/2006
*  
*  Description         : 
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:08:47 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:08:47 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/
#ifndef _TESTCRDR_H_
#define _TESTCRDR_H_


#ifdef XTVSER_CONFIG_TEST_CRIDRES_ON
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug.h"
#include "xutils_staticlist.h"

/* project include files */
#include "cridres.h"
extern PUBFUNC XSTATUS TEST_CRIDRES_CB_ResultAvailable(_in_ XULONG client_data_handle,_in_ XCRIDRES_HANDLE handle);
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*Change the CRIDRES Api calls which are implemented in XPUSH to the testing function calls*/
#define CRIDRES_CB_ResultAvailable  TEST_CRIDRES_CB_ResultAvailable
/*#define CRIDRES_CB_Query            TEST_CRIDRES_CB_Query*/
#define CRIDRES_HandleMsg           ORIGINAL_CRIDRES_HandleMsg


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



#endif /*XTVSER_CONFIG_TEST_CRIDRES_ON*/

#endif /* _TESTCRDR_H_ */


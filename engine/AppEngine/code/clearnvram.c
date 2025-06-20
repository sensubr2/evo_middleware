/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application NVRAM                                   *
*  File Name           :  nvram.c                                             *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application NVRAM            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Apr 07 2007 12:46:08  $ *
*                                                                             *
******************************************************************************/

/* System includes */
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"

/* AppEngine Includes */
#include "applog.h"


STATUS
	CLEARNVRAM_ClearNvRam(void);

STATUS
	CLEARNVRAM_ClearNvRam()
	{
		STATUS status = ERROR;
		
		extern void NCIEraseNdsNvram( UBYTE value);
		EPGE_ENTRY_DBG(("CLEARNVRAM_ClearNvRam"));
			
		NCIEraseNdsNvram(0);
		EPGE_EXIT_DBG(("CLEARNVRAM_ClearNvRam status"));
		
		return status;			
	}

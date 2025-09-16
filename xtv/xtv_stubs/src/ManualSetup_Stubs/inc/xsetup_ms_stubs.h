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
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : xsetup_ms_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some XSetup's functions - based on the simulation developed in RCM for labrat-testing.
*                      : The simulation is based on setting values for the XSetup's vars, by the MY_XSETUP_Set<> functions below,
*                      : and then getting them by the standard XSetup's APIs.
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XSETUP_MS_STUBS_H_
#define _XSETUP_MS_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XSTATUS XSETUP_MS_STUB_GetMinimumRecordingDiskSize (_out_ XULONG *pSize);

PUBFUNC XSTATUS XSETUP_MS_STUB_GetDeletionMode (_out_ XDEL_MODE *pMode);

/**************************************************************************/

#endif /* _XSETUP_MS_STUBS_H_ */




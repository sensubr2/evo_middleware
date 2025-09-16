/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Interface between application and XTV Services

\*****************************************************************************/

#ifndef _XTV1_037_H_
#define _XTV1_037_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "x37_common.h"  /* generic part of API */
#include "x37_priorities.h" /* general priorities h file */
#include "x37_ctlg.h"  /* catalog part of API */
#include "x37_ctlg_proj.h"  /*  project specifc catalog part of API. */
#include "x37_rcm.h"  /* rcm part of API */
#include "x37_setup.h"  /* xsetup part of API */
#include "x37_pvr.h"  /* pvr part of API */
#include "x37_client.h"  /* xclient part of API */
#include "x37_psched.h"  /* psched part of API */
#include "x37_utils.h"  /* xutils part of API */
#include "x37_utils_high.h"  /* xutils High part of API */
#include "x37_deviceman.h"  /* device manager part of API */
#include "x37_conflict.h"  /* old conflict part of API */
#include "x37_init.h"     /*new xinit interface*/	

#ifdef XTVSER_FEATURE_HDD_EXTENDER
#include "x37_ehddmgr.h" /* ehddmgr part of API */
#endif

#include "x37_xtag.h"     /* new XTag interface*/
#include "xinc_version.h"
#include "x37_xdevman.h" /* new API for external disk in device manager */
    
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define VERSION_37 X37_COMMON_VERSION

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _XTV1_037_H_ */


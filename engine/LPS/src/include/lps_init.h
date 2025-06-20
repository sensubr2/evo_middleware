/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_init.h
 *  \brief LPS initializaion.
 *
 *  Internal interfaces to LPS initialization Module
 *
 *  $$Author: Chinnusamy R $
 *
 */

#ifndef _LPS_INIT_H_
#define _LPS_INIT_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apippm.h"
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
extern PPM_API_STATUS PPM_UTIL_LockMutex(void);
extern PPM_API_STATUS PPM_UTIL_UnlockMutex(void);
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */
#define LPS_MUTEX_LOCK
#define LPS_MUTEX_UNLOCK

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

#ifdef FEATURE_XTV_TWO_STEP_INIT
LPS_SYSTEM_MODE LPSINIT_GetSystemMode(void);
#endif /* FEATURE_XTV_TWO_STEP_INIT */


#endif /* _LPS_INIT_H_ */


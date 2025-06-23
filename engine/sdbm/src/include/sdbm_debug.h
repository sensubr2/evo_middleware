/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_debug.h
 *  \brief sdbm debug declaration.
 *
 *  \author Franklin Suvi J
 *
 *  $$Author: Franklin Suvi J $
 */
#ifndef _SDBMDEBUG_H
#define _SDBMDEBUG_H

#include "coredbg.h"
#include "apixdbg.h"

#define SDBM_FUNC_ENTRY(X) SDBM_DBG(X)
#define SDBM_FUNC_EXIT(X) SDBM_DBG(X)
#define SDBM_MSG(X) SDBM_DBG(X)
#define SDBM_ERR(X) SDBM_DBG(X)

/*Below macro is used to print the batinfo content*/
#ifdef ENABLE_SDBM_DBG
#define  SDBM_ENABLE_BAT_INFO_DBG
#define MAX_NUM_SERVICES_DBG (100)  /* Number of BATservices to be displayed */
#endif /* ENABLE_SDBM_DBG */

#endif /* _SDBMDEBUG_H */

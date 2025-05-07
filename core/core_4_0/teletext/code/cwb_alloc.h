#ifndef  _CWB_ALLOC_H_
#define  _CWB_ALLOC_H_

/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
** PROJECT   	:
** PACKAGE  	:
**
** COMPONENT	: CWB
** IDENTIFIER	:
**
** CREATION 	:
** AUTHOR	    :
**
** DESCRIPTION	: 
**   Declarations publiques des fonctions d'allocation.
*/

#include <stdlib.h>

#include "cwb_error.h"
#include "cwb_friend.h"


#define CWB_ALLOC(x)      MEMMAN_API_AllocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x) )
#define CWB_REALLOC(x,y)  MEMMAN_API_ReallocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x), (y) )
#define CWB_FREE(p)       MEMMAN_API_FreeStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (p) )

#endif /*_CWB_ALLOC_H_*/


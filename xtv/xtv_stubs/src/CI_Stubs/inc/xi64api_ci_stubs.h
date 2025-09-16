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
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XI64API_CI_STUBS_H_
#define _XI64API_CI_STUBS_H_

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
#include "xi64api.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef long long XI64h;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void XI64_COMMON_IMPL_Set(XI64* ptarget, const XI64* porigin);

XBOOL64	XI64_COMMON_IMPL_Equal(const XI64* ptarget, const XI64* porigin);

XBOOL64	XI64_COMMON_IMPL_Equal0(const XI64* ptarget);

char*	XI64_COMMON_IMPL_ToChar(const XI64* ptarget);

XBOOL64	XI64_COMMON_IMPL_GE(const XI64* ptargetf, const XI64* poriginf);

XBOOL64	XI64_COMMON_IMPL_Negative(const XI64* ptargetf);

void XI64_COMMON_IMPL_SetLong(XI64* ptargetf, XLONG high, XULONG low);

void XI64_COMMON_IMPL_GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow);

void XI64_COMMON_IMPL_Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf);

void	XI64_COMMON_IMPL_Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf);

void XI64_COMMON_IMPL_Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf);

void XI64_COMMON_IMPL_Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf);

void	XI64_COMMON_IMPL_ShiftL(XI64* presultf, const XI64* poriginf, int numBits);

void	XI64_COMMON_IMPL_ShiftR(XI64* presultf, const XI64* poriginf, int numBits);

#endif /* _XI64API_CI_STUBS_H_ */




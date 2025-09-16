/*
    Copyright (c) NDS Limited 2006
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef META_DAR_INT_H_
#define META_DAR_INT_H_

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "meta_def.h"
#include "systemtime.h"
#include "systemobject.h"

META_STATUS  MetaDarConvertMsbUtcToNum (const XUCHAR				*pMsbBuffer,
										 unsigned int				msbLength,
										 SYSTEMTIME_TIMEDATE	   *pSystemtime);

META_STATUS  MetaDarConvertNumUtcToMsb      (SYSTEMTIME_TIMEDATE		systemtime,
											XUCHAR					   *pMsbBuffer);

META_STATUS MetaDarGetVideoInfoFromServiceComponentInfo(
										META_CONTEXT			contextHandle,
										SYSTEMOBJECT_HANDLE		msoHandle
										);
#endif



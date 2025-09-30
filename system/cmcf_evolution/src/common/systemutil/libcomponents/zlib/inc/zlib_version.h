/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#ifndef ZLIB_VERSION_H_
#define ZLIB_VERSION_H_

#include "system_common.h"

/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string 
  *  
  *	 @retval #ZLIB_STATUS_OK if success
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH 
  */
  SYSTEM_STATUS ZLIB_GetVersionString(char *pStaticVersionString);

#endif /*ZLIB_VERSION_H_*/



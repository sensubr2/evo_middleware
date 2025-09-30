/*
 *    Copyright (c) NDS Limited 2006-2009
 *  
 *    P R O P R I E T A R Y  & C O N F I D E N T I A L
 * 
 *    The copyright of this code and related documentation together with
 *    any other associated intellectual property rights are vested in
 *    NDS Limited and may not be used except in accordance with the terms
 *    of the licence that you have entered into with NDS Limited.
 *    Use of this material without an express licence from NDS Limited
 *    shall be an infringement of copyright and any other intellectual
 *    property rights that may be incorporated with this material.
 */

#ifndef HTTP_H_
#define HTTP_H_

#include "system_common.h"

/**
 * @if STANDALONE_ICD
 * @mainpage HTTP - Hypertext Transfer Protocol
 *
 * @author Thierry Danis
 * @version F43.0.REL
 * @date 24/02/2011
 *
 * @endif
 */





/** @addtogroup HTTP_API
  *  @{
  */

/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string 
  *  @retval     HTTP_VERSION_STATUS_OK 
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  *
  */
SYSTEM_STATUS HTTP_GetVersionString(char *pStaticVersionString);


/** @} 
    * End of group belonging (HTTP_API)
    */

#endif                          /* HTTP_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */


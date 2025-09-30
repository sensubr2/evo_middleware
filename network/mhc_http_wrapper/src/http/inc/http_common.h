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

#ifndef HTTP_COMMON_H_
#define HTTP_COMMON_H_

/**
 * @if STANDALONE_ICD
 * @mainpage HTTP - Hypertext Transfer Protocol
 *
 * @author Thierry Danis
 * @version F34.2.REL
 * @date 18/02/2010
 *
 * @endif
 */





/** @addtogroup HTTP_API
  *  @{
  */

#include "system_common.h"
#include <http.h>

/* ICD GLOSSARY 

    HTTP       : Http module
    API        : Main interface for the Http Management

*/

/** @brief Interface ID for COMMON */
#define HTTP_COMMON_ID      (1)

/*!
 * @brief 
 * Short name of the HTTP component
 */
#define HTTP_COMPONENT_NAME        "HTTP"


/** @brief Success value for exit status of COMMON methods */
#define HTTP_STATUS_OK             (SYSTEM_MAKE_COMPONENT_STATUS(HTTP_COMP_ID, HTTP_COMMON_ID, SEVERITY_NONE, 0))

/** @brief Failure value for exit status of COMMON methods */
#define HTTP_STATUS_FAILURE        (SYSTEM_MAKE_COMPONENT_STATUS(HTTP_COMP_ID, HTTP_COMMON_ID, SEVERITY_SEVERE, 1))

/** @} 
    * End of group belonging (HTTP_API)
    */

#endif                          /* HTTP_COMMON_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */


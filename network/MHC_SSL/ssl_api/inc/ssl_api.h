
/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSL_API_H_
#define SSL_API_H_

#include "ssl_common.h"

/** @defgroup SSL_Methods SSL Methods definition
  *  @{
  */

/**  @brief Initialises the component client's library
  *  @return returns SSL_API_STATUS_OK or SSL_API_STATUS_FAILURE
  *
  *  Initializes the component's client library
  */
SYSTEM_STATUS SSL_API_Init(void);


/**  @brief Terminates the component client's library
  *  @return returns SSL_API_STATUS_OK or SSL_API_STATUS_FAILURE
  *
  *  Terminates the component's client library
  */
SYSTEM_STATUS SSL_API_Term(void);


/** @} defgroup SSL_Methods */


#endif

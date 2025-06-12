/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
 * implements memory allocation routines used by AVCU component,
 * for fusion product
 */

#include <string.h>
#include <stdarg.h> 

#include "diag_log.h"
#include "avcu_api.h"

#define DEBUG_MESSAGE_MAX_SIZE	512

/*===========================================================================*/
char *Create_debug_message(char *fmt, ...)
{
	va_list l;
	static char built_message[DEBUG_MESSAGE_MAX_SIZE];

	memset(built_message, 0, DEBUG_MESSAGE_MAX_SIZE);

    va_start(l, fmt);
    (void) vsnprintf(built_message, (size_t) DEBUG_MESSAGE_MAX_SIZE, fmt, l);
    va_end(l);

	return built_message;
}




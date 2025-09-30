/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#include <stdint.h>
#include <string.h> /* memset() */
#include <stdlib.h>

#include "xbtdebug.h"

#ifdef XBT_DEBUG
char *g_xbt_verbose_str[]=
{
    "-",
    "fatal",
    "error",
    "user",
    "-",
    "-",
    "warn",
    "info"
};
unsigned int g_xbt_verbose;
unsigned int out_fd = 0;

int32_t xbt_debug_init(void)
{
    char *verbose = getenv("BT_HELPER_VERBOSE");

    if (verbose == NULL)
    {
        g_xbt_verbose = BT_DEFAULT_DEBUG_LEVEL;
    }
    else
    {
        g_xbt_verbose = (unsigned int)atoi(verbose);

        if (g_xbt_verbose >= XBT_D_MAX_VERBOSE)
        {
            g_xbt_verbose = XBT_D_INFO_VERBOSE;
        }
    }

    XBT_D_INFO(("Verbose {%u}\n", g_xbt_verbose));
    return 0;
}
#endif /*XBT_DEBUG*/

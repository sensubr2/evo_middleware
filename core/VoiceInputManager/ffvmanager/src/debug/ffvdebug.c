/*****************************************************************************
        Copyright (c) Synamedia Limited 
     
        P R O P R I E T A R Y & C O N F I D E N T I A L
     
        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
    *******************************************************************************/

#include <stdint.h>
#include <string.h> /* memset() */
#include <stdlib.h>

#include "ffvdebug.h"

#ifdef XFFV_DEBUG
char *g_ffv_verbose_str[]=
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
unsigned int g_ffv_verbose;

int32_t ffv_debug_init(void)
{
    char *verbose = getenv("FFV_VERBOSE");
    if (verbose == NULL)
    {
        g_ffv_verbose = FFV_D_INFO_VERBOSE;//If FFV_VERBOSE flag is not present in systemenv file then assign max value by default.
    }
    else
    {
        g_ffv_verbose = (unsigned int)atoi(verbose);

        if (g_ffv_verbose >= FFV_D_MAX_VERBOSE)
        {
            g_ffv_verbose = FFV_D_INFO_VERBOSE;
        }
    }
    FFV_D_INFO(("Verbose {%u}\n", g_ffv_verbose));
    return 0;
}
#endif /*XFFV_DEBUG*/

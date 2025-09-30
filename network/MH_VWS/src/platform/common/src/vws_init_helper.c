/*
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdbool.h>
#include <stddef.h>

#include "system_common.h"
#include "vws.h"
//#include "vwss_diag.h"

#include "vws_init_helper.h"

/**********************/
/* Exported Functions */
/**********************/
SYSTEM_STATUS VWS_IH_Init(const struct vws_submodule *modules,
                          size_t n_modules)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    bool failed = false;
    uint16_t    vwsEnabledModules;
    int i;

//    VWSS_DECLARE_FN();

    VWS_GetServerActivatedModules(&vwsEnabledModules);

    for (i = 0; i < (int) n_modules; i++)
    {
        if ( (modules[i].init != NULL) &&
             (modules[i].scope & vwsEnabledModules) )
        {
            SYSTEM_STATUS st = modules[i].init();

            if (!SYSTEM_STATUS_IS_OK(st))
            {
// TODO: move diag macro to common?
//                VWSS_LOG_FATAL(("Failed to init %s (0x%x)",
//                               modules[i].name, st));
                failed = true;
                break;
            }
        }
    }

    if (failed == true)
    {
        for (i--; i >= 0; i--)
        {
            if ((modules[i].term != NULL) &&
                (modules[i].scope & vwsEnabledModules))
            {
                (void) modules[i].term();
            }
        }
    }
    else
    {
        status = VWS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS VWS_IH_Term(const struct vws_submodule *modules,
                          size_t n_modules)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    uint16_t    vwsEnabledModules;
    int i;

//    VWSS_DECLARE_FN();

    VWS_GetServerActivatedModules(&vwsEnabledModules);

    for (i = (int) n_modules - 1; i >= 0; i--)
    {
        if ((modules[i].term != NULL) &&
            (modules[i].scope & vwsEnabledModules))
        {
            SYSTEM_STATUS st = modules[i].term();

            if (!SYSTEM_STATUS_IS_OK(st))
            {
// TODO: move diag macro to common?
//                VWSS_LOG_WARN(("Failed to terminate %s (0x%x)",
//                              modules[i].name, st));
                status = VWS_STATUS_FAILED;
            }
        }
    }

    return status;
}

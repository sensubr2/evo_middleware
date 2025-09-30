/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ums_if.c
 * Description : Implementation of UMS component interface.
 */

#include "system_common.h"

#include "ums.h"
#include "systemalarm.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_hash.h"

#include "ums_diag.h"
#include "ums_init_helper.h"
#include "ums_cfg_mem.h"
#include "ums_cfg.h"
#include "ums_common_priv.h"
#include "ums_ixml.h"
#include "ums_upnp_err.h"
#include "ums_prop_conv.h"
#include "ums_conv.h"


static SYSTEM_STATUS ReadConfigSetupMem(void);

/*******************/
/* Local variables */
/*******************/

static bool f_ums_init = false;

/* Set to true if the UMS config is supplied via the API and not via the cfg file */
static bool f_ums_cfg_set_via_api = false;

/** CDS and SRS common modules to be initialised */
static const struct ums_submodule f_submodules[] = {
    {"MEMMAN",            UMS_InitMemory,            UMS_UninitMemory},
    {"DIAG",              UMS_InitialiseDiagnostics, UMS_UninitialiseDiagnostics},
    {"SYSTEMSTRING",      SYSTEMSTRING_Init,         SYSTEMSTRING_Term},
    {"SYSTEMLOCATOR",     SYSTEMLOCATOR_Init,        SYSTEMLOCATOR_Term},
    {"SYSTEMALARM",       SYSTEMALARM_Init,          SYSTEMALARM_Term},
    {"SYSTEMTIME",        SYSTEMTIME_Init,           SYSTEMTIME_Term},
    {"SYSTEMUTIL_HASH",   SYSTEMUTIL_HASH_Init,      SYSTEMUTIL_HASH_Term},
    {"CONFIGURE MEMORY",  ReadConfigSetupMem,        UMS_UnconfigureMemory},
    {"SYSTEMXML",         UMS_IXML_Init ,            UMS_IXML_Term},
    {"UPNP ERRORS",       UMS_ERR_Init,              UMS_ERR_Term},
    {"PROP CONVERSION",   UMS_PROP_Init,             UMS_PROP_Term}
};


/*******************/
/* Local functions */
/*******************/

/** Read and setup server memory pools.
 *
 * @return UMS_STATUS_OK memory pools setup.
 * @return UMS_STATUS_FAILED memory pools not setup.
 */
static SYSTEM_STATUS ReadConfigSetupMem(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const struct UMS_Configuration *cfg;

    /* If UMS's config hasn't been supplied via its API then we need to read it
     * from the config. file. */
    if (f_ums_cfg_set_via_api == false)
    {
        status = UMS_ReadConfiguration(&cfg);
    }
    else
    {
        cfg = UMS_GetConfiguration();
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        UMS_SetLocatorFormat(cfg->common_options.use_locator_type_uri);

        status = UMS_ConfigureMemory(cfg);
    }

    return status;
}


/**********************/
/* Exported functions */
/**********************/


SYSTEM_STATUS UMS_Init(const struct UMS_Configuration *ums_config)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();

    if (f_ums_init == false)
    {
        if (ums_config != NULL)
        {
            UMS_SetConfiguration(ums_config);
            f_ums_cfg_set_via_api = true;
        }
        else
        {
            f_ums_cfg_set_via_api = false;
        }

        status = UMS_IH_Init(f_submodules, ARRAY_SIZE(f_submodules));

        if (status == UMS_STATUS_OK)
        {
            f_ums_init = true;
        }
    }

    UMS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS UMS_Term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();

    if (f_ums_init == true)
    {
        status = UMS_IH_Term(f_submodules, ARRAY_SIZE(f_submodules));

        f_ums_init = false;
    }

    UMS_LOG_FN_EXIT(status);
    return status;
}


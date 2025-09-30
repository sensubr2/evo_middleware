/*
 * Copyright (c) NDS Limited 2011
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

#include <stdint.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"

#include "cds_st_vars.h"

/***************/
/* Local types */
/***************/
struct cds_state_var
{
    char name[UMS_CDS_MAX_SV_NAME_BUFSIZE];
    void *priv;
    UMS_CDS_GetStVar get;
    UMS_CDS_FreeStVar free;
    UMS_CDS_StVarUpdate update;
};

/*******************/
/* Local Variables */
/*******************/
static uint32_t f_max_num_st_vars = 0u;

static struct cds_state_var *f_state_vars = NULL;

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_CDSS_STVAR_Init(uint32_t max_num_st_vars)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (max_num_st_vars == 0u)
    {
        UMS_LOG_ERROR(("Zero state variables requested."));
        status = UMS_STATUS_FAILED;
    }
    else
    {
        if (f_state_vars == NULL)
        {
            size_t memsize = (size_t)(sizeof(*f_state_vars) * max_num_st_vars);
            f_state_vars = UMS_SV_alloc(memsize);

            if (f_state_vars == NULL)
            {
                UMS_LOG_FATAL(("Failed to alloc %u bytes", memsize));
                status = UMS_STATUS_FAILED;
            }
            else
            {
                memset(f_state_vars, 0, memsize);
                f_max_num_st_vars = max_num_st_vars;
            }
        }
    }

    return status;
}

void UMS_CDSS_STVAR_Term(void)
{
    UMS_DECLARE_FN();

    if (f_state_vars != NULL)
    {
        (void)UMS_SV_free(f_state_vars);
        f_state_vars = NULL;
        f_max_num_st_vars = 0u;
    }
}

SYSTEM_STATUS UMS_CDSS_STVAR_registerStVar(const char *name,
                                           void *priv,
                                           UMS_CDS_GetStVar get_cb,
                                           UMS_CDS_FreeStVar free_cb,
                                           UMS_CDS_StVarUpdate update_cb)
{
    const uint32_t NULL_ENTRY = 0xFFFFFFFFu;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t i;
    uint32_t name_len;
    uint32_t free_entry = NULL_ENTRY;

    UMS_DECLARE_FN();

    name_len = strlen(name);

    if ((name_len == 0u) ||
        (name_len > UMS_CDS_MAX_SV_NAME_LEN))
    {
        UMS_LOG_ERROR(("State variable name too long (%u bytes)",
                UMS_CDS_MAX_SV_NAME_LEN));
    }
    else if (get_cb == NULL)
    {
        UMS_LOG_ERROR(("Get callback is NULL"));
    }
    else
    {
        for (i = 0u; i < f_max_num_st_vars; i++)
        {
            if ((f_state_vars[i].name[0] == '\0') &&
                (free_entry == NULL_ENTRY))
            {
                free_entry = i;
            }
            else if (strncmp(name, f_state_vars[i].name, UMS_CDS_MAX_SV_NAME_BUFSIZE) == 0)
            {
                UMS_LOG_ERROR(("Duplicate state variable registration (\"%s\"",
                        name));
                free_entry = NULL_ENTRY;
                break;
            }
            else
            {

            }
        }
    }

    if (free_entry != NULL_ENTRY)
    {
        strncpy(f_state_vars[free_entry].name, name, UMS_CDS_MAX_SV_NAME_LEN);
        f_state_vars[free_entry].name[UMS_CDS_MAX_SV_NAME_LEN] = 0;
        f_state_vars[free_entry].get = get_cb;
        f_state_vars[free_entry].free = free_cb;
        f_state_vars[free_entry].update = update_cb;
        f_state_vars[free_entry].priv = priv;

        status = UMS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_STVAR_getStateVarList(uint32_t list_length,
                                             char *names_list[],
                                             char *value_list[],
                                             uint32_t *num_updated_vars)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t i;

    UMS_DECLARE_FN();

    (*num_updated_vars) = 0u;

    for (i = 0u; i < f_max_num_st_vars; i++)
    {
        if (f_state_vars[i].name[0] != '\0')
        {
            void *priv;
            UMS_CDS_GetStVar get_cb;

            if (*num_updated_vars >= list_length)
            {
                UMS_LOG_ERROR(("List length too small (%u) to add variable \"%s\".",
                        list_length, f_state_vars[i].name));
                status = UMS_STATUS_FAILED;
                break;
            }

            priv = f_state_vars[i].priv;
            get_cb = f_state_vars[i].get;

            (void)get_cb(priv, &value_list[*num_updated_vars]);

            if (value_list[*num_updated_vars] != NULL)
            {
                names_list[*num_updated_vars] = f_state_vars[i].name;
                (*num_updated_vars)++;
            }
        }
    }

    return status;
}

void UMS_CDSS_STVAR_freeStateVars(const char * const name_list[],
                                  char *value_list[],
                                  uint32_t num_vars)
{
    uint32_t i, j;

    UMS_DECLARE_FN();

    for ((i = 0u), (j = 0u);
         (i < f_max_num_st_vars) && (j < num_vars);
         i++)
    {
        if (strncmp(f_state_vars[i].name, name_list[j],
                    UMS_CDS_MAX_SV_NAME_BUFSIZE) == 0)
        {
            if (f_state_vars[i].free != NULL)
            {
                (void)f_state_vars[i].free(f_state_vars[i].priv, value_list[j]);
            }
            value_list[j] = NULL;
            j++;
        }
    }
}

SYSTEM_STATUS UMS_CDSS_STVAR_stateVarUpdated(const char *name,
                                             uint32_t system_update_id,
                                             uint32_t container_id,
                                             uint32_t cont_update_id,
                                             void *up_priv)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t i;

    UMS_DECLARE_FN();

    for (i = 0u; (i < f_max_num_st_vars); i++)
    {
        if (strncmp(f_state_vars[i].name, name,
                    UMS_CDS_MAX_SV_NAME_BUFSIZE) == 0)
        {
            if (f_state_vars[i].update != NULL)
            {
                (void)f_state_vars[i].update(f_state_vars[i].priv,
                                             system_update_id,
                                             container_id,
                                             cont_update_id,
                                             up_priv);
            }

            status = UMS_STATUS_OK;
            break;
        }
    }

    if (status == UMS_STATUS_FAILED)
    {
        UMS_LOG_ERROR(("State Variable \"%s\" not recognised", name));
    }

    return status;
}


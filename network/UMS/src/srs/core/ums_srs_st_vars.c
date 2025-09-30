/*
 * Copyright (c) NDS Limited 2013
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
#include "systemalarm.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ums_srs.h"
#include "ums_srs_thread.h"
#include "ums_cfg.h"
#include "ums_srs_ssm.h"

#include "ums_srs_state.h"
#include "ums_srs_st_vars.h"
#include "ums_srs_st_vars_priv.h"

/***************/
/* Local types */
/***************/

/* Holds details of a vendor state variable */
struct srs_state_var
{
    char name[UMS_SRS_MAX_SV_NAME_BUFSIZE];
    void *st_var_priv;
    bool updated;
    UMS_SRS_GetStVar get;
    UMS_SRS_InitStVar init;
    UMS_SRS_FreeStVar free;
    UMS_SRS_StVarUpdate update;
};

/* Holds array of state variable updates to be passed to SSM */
struct ums_srss_st_vars_to_ssm
{
     char **name_arr;
     char **value_arr;
};

/* Payload of event sent when vendor state variable is updated */
struct st_var_update_event
{
    char st_var_name[UMS_SRS_MAX_SV_NAME_BUFSIZE];
    void *update_priv;
    uint32_t state_update_id;
};

/*******************/
/* Local Variables */
/*******************/

/* Number of registered state variables */
static uint32_t f_num_st_vars;

/* Dynamically allocated table of registered state variables */
static struct srs_state_var *f_state_vars;

/* Event moderation timer */
static SYSTEMALARM_ALARM_HANDLE f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

/*******************/
/* Local Functions */
/*******************/

/**
 * Callback function to post timer fired event.
 *
 * @param[in] handle - timer handle
 * @param[in] user_data_handle - handle for user data (not used)
 */
static void timerCallback(SYSTEMALARM_ALARM_HANDLE handle,
                          uint32_t user_data_handle)
{
    UMS_DECLARE_FN();

    if (handle == f_updateAlarmHdl)
    {
        (void)UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_UPDATE_ALARM, NULL, 0u);
    }
    else
    {
        UMS_LOG_ERROR(("Timer handle not recognised (exp 0x%08x, actual 0x%08x)",
                       f_updateAlarmHdl, handle));
    }
}

/**
 * Starts the update timer.
 */
static void startUpdateTimer(void)
{
    SYSTEMALARM_ALARM_INFO alarm_info;

    UMS_DECLARE_FN();

    if (f_updateAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        UMS_LOG_INFO(("State variable timer in progress, nothing to do."));
    }
    else
    {

        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.timeout =
                UMS_GetConfiguration()->srs_options.st_var_period_ms;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)NULL;
        alarm_info.alarm_data.rel_info.callback = timerCallback;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Set(&alarm_info,
                                                 &f_updateAlarmHdl)))
        {
            UMS_LOG_ERROR(("Failed to set update alarm."));
            f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }
}

/** Iterates through registered state variables and creates name/value arrays for
 *  variables that have been updated.
 *
 * @param[out] st_vars - contains arrays of state variable names and values that
 *             have been updated. Caller must then free via a call to
 *             freeStateVars();
 * @param[out] num_updated_vars - number of updated variables returned in
 *             \p st_vars.
 *
 * @retval UMS_STATUS_OK - State variable values retrieved.
 * @retval UMS_STATUS_FAILED - State variable values retrieval failure.
 */
static SYSTEM_STATUS getStateVarList(struct ums_srss_st_vars_to_ssm *st_vars,
                                     uint32_t *num_updated_vars)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    uint32_t i;
    uint32_t num_updates = 0u;
    struct ums_srss_st_vars_to_ssm vars;
    UMS_DECLARE_FN();

    /* calculate the number of outstanding updates */
    for (i = 0u; i < f_num_st_vars; i++)
    {
        if (f_state_vars[i].updated == true)
        {
            num_updates++;
        }
    }

    if (num_updates == 0u)
    {
        /* should have found at least one */
        UMS_LOG_WARN(("No updates found"));
    }
    else
    {
        /* allocate memory for arrays and populate */
        vars.name_arr = UMS_SV_alloc((size_t)num_updates * sizeof(*vars.name_arr));

        if (vars.name_arr == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
            ret_status = UMS_STATUS_FAILED;
        }
        else
        {
            vars.value_arr = UMS_SV_alloc((size_t)num_updates * sizeof(*vars.value_arr));

            if (vars.value_arr == NULL)
            {
                (void)UMS_SV_free(vars.name_arr);
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                ret_status = UMS_STATUS_FAILED;
            }
            else
            {
                uint32_t j = 0u;

                for (i = 0u; i < f_num_st_vars; i++)
                {
                    if (f_state_vars[i].updated == true)
                    {
                        void *priv = f_state_vars[i].st_var_priv;
                        UMS_SRS_GetStVar get_cb = f_state_vars[i].get;

                        vars.name_arr[j] = f_state_vars[i].name;
                        get_cb(priv, &vars.value_arr[j]);
                        j++;

                        f_state_vars[i].updated = false;
                    }
                }

                *st_vars = vars;
                *num_updated_vars = num_updates;
            }
        }
    }

    return ret_status;
}

/** Iterates through state variable list, freeing all entries.
 *
 * @param[in] st_vars - contains arrays of state variable names and values to be
 *                      freed.
 * @param[in] num_vars - number of entries in \p st_vars.
 */
static void freeStateVars(const struct ums_srss_st_vars_to_ssm *st_vars,
                          uint32_t num_vars)
{
    uint32_t i, j;

    UMS_DECLARE_FN();

    for (i = 0u; i < num_vars; i++)
    {
        for (j = 0u; j < f_num_st_vars; j++)
        {
            if (strncmp(f_state_vars[j].name, st_vars->name_arr[i],
                        UMS_SRS_MAX_SV_NAME_BUFSIZE) == 0)
            {
                if (f_state_vars[j].free != NULL)
                {
                    f_state_vars[j].free(f_state_vars[j].st_var_priv,
                                         st_vars->value_arr[i]);
                }
                break;
            }
        }

        if (j == f_num_st_vars)
        {
            UMS_LOG_ERROR(("%s not a registered state variable", st_vars->name_arr[i]));
        }
    }

    (void)UMS_SV_free(st_vars->name_arr);
    (void)UMS_SV_free(st_vars->value_arr);
}

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_STVAR_Init(void)
{
    f_num_st_vars = 0u;
    f_state_vars = NULL;

    return UMS_STATUS_OK;
}

SYSTEM_STATUS UMS_SRSS_STVAR_Term(void)
{
    UMS_DECLARE_FN();

    if (f_state_vars != NULL)
    {
        (void)UMS_SV_free(f_state_vars);
        f_state_vars = NULL;
        f_num_st_vars = 0u;
    }

    return UMS_STATUS_OK;
}

SYSTEM_STATUS UMS_SRSS_STVAR_registerStVar(const char *st_var_name,
                                           void *st_var_priv,
                                           UMS_SRS_GetStVar get_cb,
                                           UMS_SRS_InitStVar init_cb,
                                           UMS_SRS_FreeStVar free_cb,
                                           UMS_SRS_StVarUpdate update_cb)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t i;
    UMS_DECLARE_FN();

    /* Check not already registered */
    for (i = 0u; i < f_num_st_vars; i++)
    {
        if (strncmp(st_var_name, f_state_vars[i].name, UMS_SRS_MAX_SV_NAME_BUFSIZE) == 0)
        {
            UMS_LOG_ERROR(("Duplicate state variable registration : %s", st_var_name));
            break;
        }
    }

    if (i == f_num_st_vars)
    {
        struct srs_state_var *new_table;
        size_t new_table_size;

        new_table_size = sizeof(*new_table) * (size_t)(f_num_st_vars + 1u);
        new_table = UMS_SV_realloc(f_state_vars, new_table_size);

        if (new_table == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_realloc failed"));
        }
        else
        {
            f_state_vars = new_table;

            strncpy(f_state_vars[f_num_st_vars].name, st_var_name, UMS_SRS_MAX_SV_NAME_LEN);
            f_state_vars[f_num_st_vars].name[UMS_SRS_MAX_SV_NAME_LEN] = 0;
            f_state_vars[f_num_st_vars].get = get_cb;
            f_state_vars[f_num_st_vars].init = init_cb;
            f_state_vars[f_num_st_vars].free = free_cb;
            f_state_vars[f_num_st_vars].update = update_cb;
            f_state_vars[f_num_st_vars].st_var_priv = st_var_priv;
            f_state_vars[f_num_st_vars].updated = false;

            f_num_st_vars++;
            ret_status = UMS_STATUS_OK;
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_STVAR_stateVarUpdated(const char *st_var_name,
                                             void *update_priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t i;
    struct st_var_update_event msg;
    UMS_DECLARE_FN();

    /* Check variable has been registered */
    for (i = 0u; i < f_num_st_vars; i++)
    {
        if (strncmp(st_var_name, f_state_vars[i].name, UMS_SRS_MAX_SV_NAME_BUFSIZE) == 0)
        {
            break;
        }
    }

    if (i == f_num_st_vars)
    {
        UMS_LOG_ERROR(("Unknown vendor state variable : %s", st_var_name));
    }
    else
    {
        UMS_SRSS_ST_IncrementUpdateID(&msg.state_update_id);
        strncpy(msg.st_var_name, st_var_name, UMS_SRS_MAX_SV_NAME_LEN);
        msg.st_var_name[UMS_SRS_MAX_SV_NAME_LEN] = '\0';
        msg.update_priv = update_priv;

        ret_status = UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_ST_VAR_UPDATED, &msg, sizeof(msg));

        if (ret_status != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_THR_Post failed"));
        }
    }

    return ret_status;
}

void UMS_SRSS_STVAR_stateVarUpdateHandler(const void *payload)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t i;
    const struct st_var_update_event *msg = payload;

    UMS_DECLARE_FN();

    for (i = 0u; (i < f_num_st_vars); i++)
    {
        if (strncmp(f_state_vars[i].name, msg->st_var_name,
                    UMS_SRS_MAX_SV_NAME_BUFSIZE) == 0)
        {
            f_state_vars[i].update(f_state_vars[i].st_var_priv,
                                   msg->state_update_id,
                                   msg->update_priv);
            f_state_vars[i].updated = true;

            startUpdateTimer();
            status = UMS_STATUS_OK;
            break;
        }
    }

    if (status == UMS_STATUS_FAILED)
    {
        UMS_LOG_ERROR(("State Variable %s not recognised", msg->st_var_name));
    }
}

void UMS_SRSS_STVAR_updateAlarmHandler(const void *payload)
{
    struct ums_srss_st_vars_to_ssm st_vars = {NULL, NULL};
    uint32_t num_vars = 0u;
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Update alarm fired, passing SRS state variables to SSM."));

    f_updateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

    if (getStateVarList(&st_vars, &num_vars) == UMS_STATUS_OK)
    {
        if (UMS_SRSS_SSM_UpdateStateVars((size_t)num_vars,
                                         (const char **)st_vars.name_arr,
                                         (const char **)st_vars.value_arr)
                                         != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_SSM_UpdateStateVars failed"));
        }

        freeStateVars(&st_vars,
                      num_vars);
    }
    else
    {
        UMS_LOG_ERROR(("getStateVarList failed"));
    }
}

void UMS_SRSS_STVAR_InitStateVars(void)
{
    uint32_t i;

    /* Get UMS client to initialise all its variables */
    for (i = 0u; i < f_num_st_vars; i++)
    {
        if (f_state_vars[i].init != NULL)
        {
            f_state_vars[i].init(f_state_vars[i].st_var_priv);
            f_state_vars[i].updated = true;
        }
    }

    /* We now need to send them to SSM. This function will be executing in the
     * context of the UMS client's thread. Usually the callback functions execute
     * in the context of the SRS thread, so send event so it executes in SRS
     * context. (This event is the one that is sent when the update timer has
     * expired.
     */
    (void)UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_UPDATE_ALARM, NULL, 0u);

}


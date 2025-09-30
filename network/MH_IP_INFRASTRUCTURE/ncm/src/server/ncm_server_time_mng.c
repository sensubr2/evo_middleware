/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


/**************************/
/*        Include         */
/**************************/

#include <ncm_server_util.h>

#include <ncm_server_time_mng.h>
#include <ncm_server_ntp.h>
#include <ncm_config_file.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/



/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/

/*!
 * @brief  Structure defining the time manager.
 */
typedef struct _ncm_server_time_mng {
    ncm_server_conf_time_t * timeConf;   /*<! @brief  Current time configuration. */
} ncm_server_time_mng_t;


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Time manager. */
static ncm_server_time_mng_t s_timeMng = { NULL };


/***************************************************************************
 *          Macros
 ***************************************************************************/


/***************************************************************************
 *          Private functions prototypes
 ***************************************************************************/


/***************************************************************************
 *          Private functions
 ***************************************************************************/



/***************************************************************************
 *          Public functions
 ***************************************************************************/

/*! @brief  Takes action based on Time Manger's current & requested Configuration. */
SYSTEM_STATUS ncm_server_time_mng_set_config(const ncm_server_conf_time_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_time_mng_set_config");

    NCM_COMMON_ASSERT( NULL != config );
#if 0
    if (NULL == config)
    {
        /* Nothing to apply. Exit with success. */
        NCM_LOG_INFO(("No new Time config to apply."));
        goto Error;
    }
#endif

    l_status = ncm_server_conf_time_apply(s_timeMng.timeConf, config);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply Time configuration: %#lx.", l_status));
        goto Error;
    }

    /* In case of success, replace the previous conf with new one. */
    l_status = ncm_server_conf_time_delete(&s_timeMng.timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to save new Time configuration: %#lx.", l_status));
        goto Error;
    }

    /* Save the applied configuration. */
    l_status = ncm_server_conf_time_copy(&s_timeMng.timeConf, config);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to save new Time configuration: %#lx.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


const ncm_server_conf_time_t * ncm_server_time_mng_get_config_instance(void)
{
    return s_timeMng.timeConf;
}


SYSTEM_STATUS ncm_server_time_mng_get_config(ncm_server_conf_time_t ** config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_time_mng_get_config");

    NCM_COMMON_ASSERT( NULL != config );

    l_status = ncm_server_conf_time_copy(config, s_timeMng.timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy the Time configuration: %#lx.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_time_mng_init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_time_mng_init");

    memset(&s_timeMng, 0, sizeof(s_timeMng));

    l_status = ncm_server_conf_time_create(&s_timeMng.timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the initial Time configuration: %#lx.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_time_mng_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t * l_shutdownConfig = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_time_mng_term");

    l_status = ncm_server_conf_time_create(&l_shutdownConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the shutdown Time configuration: %#lx.", l_status));
        goto Error;
    }

    l_status = ncm_server_conf_time_apply(s_timeMng.timeConf, l_shutdownConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to apply shutdown Time configuration: %#lx.", l_status));
    }

    l_status = ncm_server_conf_time_delete(&l_shutdownConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to delete shutdown Time configuration: %#lx.", l_status));
    }

Error:
    l_status = ncm_server_conf_time_delete(&s_timeMng.timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to delete current Time configuration: %#lx.", l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_time_mng_reset_default_config(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t * l_defaultConfig = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_time_mng_reset_default_config");

    /* Read ncm_default_factory.cfg ' default_config. */
    l_status = ncm_config_file_read_time_config(&l_defaultConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("set time mng config error: %#lx.", l_status));
        goto Error;
    }

    /* Set time mng config. */
    l_status = ncm_server_time_mng_set_config(l_defaultConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("set time mng config error: %#lx.", l_status));
        goto Error;
    }

Error:
    /* This default conf can now be freed. */
    l_status = ncm_server_conf_time_delete(&l_defaultConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to save new Time configuration: %#lx.", l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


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
#include <ncm_server_ntp.h>

#include <ncm_server_conf_time.h>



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
 * @brief  Structure containing the time synchronization configuration.
 */
struct _ncm_server_conf_time {
    bool        isEnabled;          /*<! @brief  True if the time synchronization is enabled. False otherwise. */
    NCM_URL_t   primaryServerURL;   /*<! @brief  URL of the primary time server. */
    NCM_URL_t   secondaryServerURL; /*<! @brief  URL of the secondary time server. */
    NCM_Time_t  period;             /*<! @brief  Synchronization period in seconds. */
    NCM_Time_t  reqTimeout;         /*<! @brief  Timeout for a synchronization request in seconds. */
    NCM_Time_t  retryDelay;         /*<! @brief  Delay in seconds before retrying synchronization in case of failure. */

    bool        isServerEnabled;    /*<! @brief  True if the time server is enabled. False otherwise. */
};


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Structure holding the default parameters for time configuration. */
static struct _ncm_server_conf_time s_ncm_server_conf_time_default = {
        .isEnabled = false,
        .primaryServerURL = "",
        .secondaryServerURL = "",
        .period = 3600U,
        .reqTimeout = 3U,
        .retryDelay = 3U,
        .isServerEnabled = false  };



/***************************************************************************
 *          Macros
 ***************************************************************************/

#if 0
/*! @brief  This function allocate a TIME config at the given pointer, when needed. */
#define NCM_SERVER_CONF_TIME_APPEND_CONF(l_timeConf, timeConf)              \
    do {                                                                    \
        l_timeConf = ncm_server_conf_time_get_config_append(timeConf);      \
        if (NULL == l_timeConf)                                             \
        {                                                                   \
            NCM_LOG_ERROR(("Failed to get TIME configuration."));           \
            goto Error;                                                     \
        }                                                                   \
    } while (0);

#define NCM_SERVER_CONF_TIME_APPEND_CONF(timeConf)                                          \
    do {                                                                                    \
        if (NULL == timeConf)                                                               \
        {                                                                                   \
            l_status = ncm_server_conf_time_alloc_and_init(&timeConf);                      \
            if (!SYSTEM_STATUS_IS_OK(l_status))                                             \
            {                                                                               \
                NCM_LOG_ERROR(("Failed to create TIME configuration: %#x.", l_status));     \
                goto Error;                                                                 \
            }                                                                               \
        }                                                                                   \
    } while (0);
#endif


#define NCM_SERVER_CONF_TIME_DISPLAY( timeConf , params_or_info )   \
    do                                                              \
    {                                                               \
        NCM_LOG_##params_or_info(("- Time synchronization enabled: %s", ncm_util_bool_to_str((timeConf)->isEnabled)));\
        NCM_LOG_##params_or_info(("- Time protocol: %s", "NTP"));      /* Only one protocol handled for now. */    \
        NCM_LOG_##params_or_info(("- Primary time server: %s", (timeConf)->primaryServerURL));                     \
        NCM_LOG_##params_or_info(("- Secondary time server: %s", (timeConf)->secondaryServerURL));                 \
        NCM_LOG_##params_or_info(("- Period: %d sec", (timeConf)->period));                 \
        NCM_LOG_##params_or_info(("- Timeout: %d sec", (timeConf)->reqTimeout));                 \
        NCM_LOG_##params_or_info(("- Retry delay: %d sec", (timeConf)->retryDelay));                 \
    } while (0)


#define NCM_SERVER_CONF_TIME_SERVER_DISPLAY( timeConf , params_or_info )   \
    do                                                              \
    {                                                               \
        NCM_LOG_##params_or_info(("- Time server enabled: %s", ncm_util_bool_to_str((timeConf)->isServerEnabled)));\
    } while (0)


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Return true if the time client configuration has changed. */
static bool ncm_server_conf_time_client_has_changed(
        const ncm_server_conf_time_t  * oldTimeConf,
        const ncm_server_conf_time_t  * newTimeConf)
{
    bool l_has_changed = false;

    NCM_COMMON_ASSERT( NULL != oldTimeConf );
    NCM_COMMON_ASSERT( NULL != newTimeConf );

    l_has_changed = ((oldTimeConf->isEnabled != newTimeConf->isEnabled) ||
                    (oldTimeConf->period != newTimeConf->period) ||
                    (oldTimeConf->reqTimeout != newTimeConf->reqTimeout) ||
                    (oldTimeConf->retryDelay != newTimeConf->retryDelay) || l_has_changed);
    l_has_changed = ((strncmp(oldTimeConf->primaryServerURL, newTimeConf->primaryServerURL, sizeof(NCM_URL_t)) != 0) || l_has_changed);
    l_has_changed = ((strncmp(oldTimeConf->secondaryServerURL, newTimeConf->secondaryServerURL, sizeof(NCM_URL_t)) != 0) || l_has_changed);

    return l_has_changed;
}


/*! @brief  Allocate and init a time configuration. */
static SYSTEM_STATUS ncm_server_conf_time_alloc_and_init(
        ncm_server_conf_time_t ** timeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t * l_timeConf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_alloc_and_init");


    l_timeConf = NCM_SERVER_ALLOC(sizeof(ncm_server_conf_time_t));
    if (NULL == l_timeConf)
    {
        NCM_LOG_ERROR(("Failed to allocate memory for TIME configuration."));
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }
    memcpy(l_timeConf, &s_ncm_server_conf_time_default, sizeof(*l_timeConf));

    /* Return the allocated structure. */
    *timeConf = l_timeConf;

#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated TIME configuration (sizeof(ncm_server_conf_time_t)=%u) at address %#x.",
            sizeof(ncm_server_conf_time_t),
            l_timeConf));
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef NCM_CONF_TIME_ALLOC_AT_SET
/*! @brief  Get the config, and allocate it if needed. */
static SYSTEM_STATUS ncm_server_conf_time_get_config_append(
        ncm_server_conf_time_t ** timeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_get_config_append");

    if (NULL == *timeConf)
    {
        l_status = ncm_server_conf_time_alloc_and_init(timeConf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create TIME configuration: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/***************************************************************************
 *          Public functions
 ***************************************************************************/


SYSTEM_STATUS ncm_server_conf_time_set_enable(
        ncm_server_conf_time_t   ** timeConf,
        bool                        enable)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t   * l_timeConf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_set_enable");

    NCM_COMMON_ASSERT( NULL != timeConf );

#ifdef NCM_CONF_TIME_ALLOC_AT_SET
    l_status = ncm_server_conf_time_get_config_append(timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get TIME configuration."));
        goto Error;
    }
#else
    NCM_COMMON_UNUSED_PARAM(timeConf);
#endif

    l_timeConf = *timeConf;

    l_timeConf->isEnabled = enable;

    NCM_LOG_INFO(("Set time synch enable state: %s.", ncm_util_bool_to_str(l_timeConf->isEnabled)));

#ifdef NCM_CONF_TIME_ALLOC_AT_SET
Error:
#endif
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_get_enable(
        const ncm_server_conf_time_t  * timeConf,
        bool                          * enable)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_get_enable");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != enable );


    if (NULL != timeConf) {
        *enable = timeConf->isEnabled;
    }
    else {
        *enable = false;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_set_servers(
        ncm_server_conf_time_t   ** timeConf,
        const NCM_URL_t             primaryServerURL,
        const NCM_URL_t             secondaryServerURL)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t   * l_timeConf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_set_servers");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != primaryServerURL );
    NCM_COMMON_ASSERT( NULL != secondaryServerURL );

#ifdef NCM_CONF_TIME_ALLOC_AT_SET
    l_status = ncm_server_conf_time_get_config_append(timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get TIME configuration."));
        goto Error;
    }
#else
    NCM_COMMON_UNUSED_PARAM(timeConf);
#endif

    l_timeConf = *timeConf;

    /* Copy the primary server. */
    strncpy(l_timeConf->primaryServerURL, primaryServerURL, sizeof(NCM_URL_t)/*sizeof(l_timeConf->primaryServerURL)*/);
    strncpy(l_timeConf->secondaryServerURL, secondaryServerURL, sizeof(NCM_URL_t)/*sizeof(l_timeConf->secondaryServerURL)*/);

    NCM_LOG_INFO(("Primary time server: %s.", l_timeConf->primaryServerURL));
    NCM_LOG_INFO(("Secondary time server: %s.", l_timeConf->secondaryServerURL));

#ifdef NCM_CONF_TIME_ALLOC_AT_SET
Error:
#endif
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_get_servers(
        const ncm_server_conf_time_t  * timeConf,
        NCM_URL_t                       primaryServerURL,
        NCM_URL_t                       secondaryServerURL)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_get_servers");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != primaryServerURL );
    NCM_COMMON_ASSERT( NULL != secondaryServerURL );

    if (NULL != timeConf) {
        strncpy(primaryServerURL, timeConf->primaryServerURL, sizeof(NCM_URL_t));
        strncpy(secondaryServerURL, timeConf->secondaryServerURL, sizeof(NCM_URL_t));
    }
    else {
        memset(primaryServerURL, 0, sizeof(NCM_URL_t));
        memset(secondaryServerURL, 0, sizeof(NCM_URL_t));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_set_period(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  period)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_set_period");

    NCM_COMMON_ASSERT( NULL != timeConf );

    timeConf->period = period;
    NCM_LOG_INFO(("Set time synch period: %u sec.", timeConf->period));

    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_time_get_period(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * period)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_get_period");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != period );

    *period = timeConf->period;
    NCM_LOG_INFO(("Get time synch period: %u sec.", timeConf->period));

    return l_status;
}
#endif  /* NCM_UNUSED_CODE */


SYSTEM_STATUS ncm_server_conf_time_set_request_timeout(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  reqTimeout)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_set_request_timeout");

    NCM_COMMON_ASSERT( NULL != timeConf );

    timeConf->reqTimeout = reqTimeout;
    NCM_LOG_INFO(("Set time synch request timeout: %u sec.", timeConf->reqTimeout));

    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_time_get_request_timeout(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * reqTimeout)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_get_request_timeout");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != reqTimeout );

    *reqTimeout = timeConf->reqTimeout;
    NCM_LOG_INFO(("Get time synch request timeout: %u sec.", timeConf->reqTimeout));

    return l_status;
}
#endif /* NCM_UNUSED_CODE */


SYSTEM_STATUS ncm_server_conf_time_set_retry_delay(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  retryDelay)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_set_retry_delay");

    NCM_COMMON_ASSERT( NULL != timeConf );

    timeConf->retryDelay = retryDelay;
    NCM_LOG_INFO(("Set time synch retry delay: %u sec.", timeConf->retryDelay));

    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_time_get_retry_delay(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * retryDelay)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_get_retry_delay");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != retryDelay );

    *retryDelay = timeConf->retryDelay;
    NCM_LOG_INFO(("Get time synch retry delay: %u sec.", timeConf->retryDelay));

    return l_status;
}
#endif  /* NCM_UNUSED_CODE */


SYSTEM_STATUS ncm_server_conf_time_server_set_enable(
        ncm_server_conf_time_t    * timeConf,
        bool                        enable)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_server_set_enable");

    NCM_COMMON_ASSERT( NULL != timeConf );

    timeConf->isServerEnabled = enable;
    NCM_LOG_INFO(("Set time server enable state: %s.", ncm_util_bool_to_str(timeConf->isServerEnabled)));

    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_time_server_get_enable(
        const ncm_server_conf_time_t  * timeConf,
        bool                          * enable)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_time_server_get_enable");

    NCM_COMMON_ASSERT( NULL != timeConf );
    NCM_COMMON_ASSERT( NULL != enable );

    *enable = timeConf->isServerEnabled;
    NCM_LOG_INFO(("Get time server enable state: %s.", ncm_util_bool_to_str(timeConf->isServerEnabled)));

    return l_status;
}
#endif  /* NCM_UNUSED_CODE */


SYSTEM_STATUS ncm_server_conf_time_apply(
        const ncm_server_conf_time_t  * oldTimeConf,
        const ncm_server_conf_time_t  * newTimeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_apply");

    NCM_COMMON_ASSERT( NULL != oldTimeConf );
    NCM_COMMON_ASSERT( NULL != newTimeConf );



    /* Handle Time client changes. */

    if (ncm_server_conf_time_client_has_changed(oldTimeConf, newTimeConf))
    {
        NCM_LOG_INFO(("Prev time configuration:"));
        NCM_SERVER_CONF_TIME_DISPLAY(oldTimeConf, INFO);
        NCM_LOG_INFO(("New time configuration:"));
        NCM_SERVER_CONF_TIME_DISPLAY(newTimeConf, INFO);

        /* A previous time config was present: stop the service. */
        if (oldTimeConf->isEnabled)
        {
            /* Stop the NTP. */
            l_status = ncm_server_ntp_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to stop NTP service: %#x", l_status));
                goto Error;
            }
            NCM_LOG_INFO(("Stopped the time service. "));
        }

        /* A new time config is present: start the service. */
        if (newTimeConf->isEnabled)
        {
            ncm_server_ntp_params_t l_ntpParams;

            NCM_LOG_INFO(("Prev time server configuration:"));
            NCM_SERVER_CONF_TIME_SERVER_DISPLAY(oldTimeConf, INFO);
            NCM_LOG_INFO(("New time server configuration:"));
            NCM_SERVER_CONF_TIME_SERVER_DISPLAY(newTimeConf, INFO);

            /* Fill NTP parameters. */
            l_ntpParams.isEnabled = newTimeConf->isEnabled;
            strncpy(l_ntpParams.primaryServerURL, newTimeConf->primaryServerURL, sizeof(NCM_URL_t)/*sizeof(l_ntpParams.primaryServerURL)*/);
            strncpy(l_ntpParams.secondaryServerURL, newTimeConf->secondaryServerURL, sizeof(NCM_URL_t)/*sizeof(l_ntpParams.secondaryServerURL)*/);
            l_ntpParams.period = newTimeConf->period;
            l_ntpParams.reqTimeout = newTimeConf->reqTimeout;
            l_ntpParams.retryDelay = newTimeConf->retryDelay;

            /* Start the NTP. */
            l_status = ncm_server_ntp_init(&l_ntpParams);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to start NTP service: %#x", l_status));
                goto Error;
            }
            NCM_LOG_INFO(("Started the time service. "));
        }
    }


    /* Handle Time server changes. */

    if (oldTimeConf->isServerEnabled && !newTimeConf->isServerEnabled)
    {
        /* Stop the NTP. */
        l_status = ncm_server_ntp_server_term();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to stop NTP server: %#x", l_status));
            goto Error;
        }
        NCM_LOG_INFO(("Stopped the NTP server. "));
    }
    else if (!oldTimeConf->isServerEnabled && newTimeConf->isServerEnabled)
    {
        /* Start the NTP. */
        l_status = ncm_server_ntp_server_init();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to start NTP server: %#x", l_status));
            goto Error;
        }
        NCM_LOG_INFO(("Started the NTP server. "));
    }
    else {
        /* MISRA */
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_create(
        ncm_server_conf_time_t       ** timeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_create");

    NCM_COMMON_ASSERT( NULL != timeConf );

    /*l_status = ncm_server_conf_time_get_config_append(timeConf);*/
    l_status = ncm_server_conf_time_alloc_and_init(timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate TIME configuration."));
        goto Error;
    }

    NCM_LOG_INFO(("Created time configuration:"));
    NCM_SERVER_CONF_TIME_DISPLAY(*timeConf, INFO);
    NCM_SERVER_CONF_TIME_SERVER_DISPLAY(*timeConf, INFO);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_copy(
        ncm_server_conf_time_t       ** destTimeConf,
        const ncm_server_conf_time_t  * srcTimeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t * l_destTimeConf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_copy");

    NCM_COMMON_ASSERT( NULL != destTimeConf );
    /*NCM_COMMON_ASSERT( NULL != srcTimeConf );*/

    /* If a configuration exists, copy it. */
    if (NULL != srcTimeConf)
    {
        /*l_status = ncm_server_conf_time_get_config_append(destTimeConf);*/
        l_status = ncm_server_conf_time_alloc_and_init(&l_destTimeConf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate TIME configuration."));
            goto Error;
        }

        memcpy(l_destTimeConf, srcTimeConf, sizeof(*l_destTimeConf));
    }

Error:
    *destTimeConf = l_destTimeConf;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_time_delete(
        ncm_server_conf_time_t       ** timeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_time_t * l_timeConf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_time_delete");

    NCM_COMMON_ASSERT( NULL != timeConf );

    /* Exit with success if no config was set. */
    if (NULL != *timeConf)
    {
        l_timeConf = *timeConf;
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing TIME configuration at address %#x.", l_timeConf));
#endif
        memset(l_timeConf, 0, sizeof(*l_timeConf));
        NCM_SERVER_FREE(l_timeConf);

        /* Erase the pointer. */
        *timeConf = NULL;

        NCM_LOG_INFO(("Deleted TIME configuration."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


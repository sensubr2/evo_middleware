/*
   Copyright (c) NDS Limited 2010-2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
/*
 * dhcp_api.c is for dhcp api functions implementation.
 * Should not contain iscdhcp code.
 * Should not contain internal dhcp functions.
 */

#include <dhcp_api.h>
#include <dhcp_int.h>
#include <dhcp_iscdhcp.h>
#include <system_common.h>
#include <diag_log.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <errno.h>
#include <unistd.h>
#include <sys/time.h>

char * DHCP_StatusToText(SYSTEM_STATUS status)
{
    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_StatusToText"));

    switch (status) {
        case DHCP_STATUS_OK:
        {
            return "DHCP_STATUS_OK";
        }
        case DHCP_STATUS_ERR_SERVER_TIMEOUT:
        {
            return "DHCP_STATUS_ERR_SERVER_TIMEOUT";
        }
        case DHCP_STATUS_ERR_INVALID_PARAMETER:
        {
            return "DHCP_STATUS_ERR_INVALID_PARAMETER";
        }
        case DHCP_STATUS_ERR_NO_MEMORY:
        {
            return "DHCP_STATUS_ERR_NO_MEMORY";
        }
        case DHCP_STATUS_ERR_INTERNAL:
        {
            return "DHCP_STATUS_ERR_INTERNAL";
        }
        case DHCP_STATUS_ERR_OVERFLOW:
        {
            return "DHCP_STATUS_ERR_OVERFLOW";
        }
        case DHCP_STATUS_ERR_RENEWAL_REFUSED:
        {
            return "DHCP_STATUS_ERR_RENEWAL_REFUSED";
        }
        case DHCP_STATUS_ERR_UNKNOWN_OPTION:
        {
            return "DHCP_STATUS_ERR_UNKNOWN_OPTION";
        }
        case DHCP_STATUS_ERR_NOT_INITIALIZED:
        {
            return "DHCP_STATUS_ERR_NOT_INITIALIZED";
        }
        default:
        {
            return "ERROR NOT IN DHCP SCOPE";
        }
    }
    DHCP_DIAG_LOG_FN_EXIT(0);
}


SYSTEM_STATUS DHCP_Init(void)
{
    SYSTEM_STATUS status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Init");

    if (g_StepLevelApiInitialised > 2)
    {
        g_StepLevelApiInitialised++;
    }
    else
    {
        status = DHCP_First_Level_Init();
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_First_Level_Init failed with %#x", status));
            goto init_failure;
        }
        status = DHCP_Second_Level_Init();
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Second_Level_Init failed with %#x", status));
            goto init_failure;
        }
    }

    return DHCP_STATUS_OK;

init_failure:
    DHCP_DIAG_LOG_FATAL(("DHCP_API_Init failed: %s\n", DHCP_StatusToText(status)));
    return status;
}

SYSTEM_STATUS DHCP_Term(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_Term"));

    (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

    if (g_StepLevelApiInitialised > 2)
    {
        g_StepLevelApiInitialised--;
    }
    else if (g_StepLevelApiInitialised == 0)
    {
        DHCP_DIAG_LOG_ERROR(("DHCP_API_Term called too many times"));
    }
    else if( (g_StepLevelApiInitialised == 1)
            || (g_StepLevelApiInitialised == 2) )
    {
        if(g_StepLevelApiInitialised == 2)
        {
            DHCP_DIAG_LOG_INFO(("Terminating stage 2 ..."));

            l_status = DHCP_Terminate_Thread();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Thread failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }

            l_status = DHCP_Terminate_Iscdhcp();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Iscdhcp failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
        }

        if(SYSTEM_STATUS_IS_OK(ret_status))
        {
            DHCP_DIAG_LOG_INFO(("Terminating stage 1 ..."));

            g_StepLevelApiInitialised = 0;

            l_status = DHCP_Terminate_MD5();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_MD5 failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            l_status = DHCP_Terminate_Dlist();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Dlist failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            l_status = DHCP_Terminate_Context();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Context failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            l_status = DHCP_Terminate_Time();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Time failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            l_status = DHCP_Terminate_Memory();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Memory failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            l_status = DHCP_Terminate_Traces();
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                DHCP_DIAG_LOG_FATAL(("DHCP_Terminate_Traces failed  (status : %#x)",l_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }

            g_DHCP_context = NULL;
        }
        else
        {
            DHCP_DIAG_LOG_ERROR(("DHCP_API_Term failed : %s\n", DHCP_StatusToText(ret_status)));
        }
    }
    else
    {
        DHCP_DIAG_LOG_INFO(("case not handled in DHCP_API_Term \n"));
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&apiToken);

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DHCP_StartNegociation(    const DHCP_InterfaceConfig_t  * ifConfig,
        uint32_t                     nbRequestedParameters,
        const uint8_t               *parameterRequestList,
        uint32_t                     nbRequiredParameters,
        const uint8_t               *parameterRequiredList,
        DHCP_NotifyCb                dhcpNotifyCb,
        void                        *userContext,
        uint32_t                     nbClientOptions,
        const DHCP_ClientOptions_t * clientOptions,
        int                          stateMode,
        sa_family_t                  family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_cb_usrdata_t * cb_userdata_ref = NULL;
    int l_family = AF_INET;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_StartNegociation"));
    DHCP_DIAG_LOG_PARAMS(("ifConfig : %#x, nbRequestedParameters : %u, parameterRequestList : %#x, nbRequiredParameters : %u, parameterRequiredList : %#x, dhcpNotifyCb: %#x, userContext : %#x, nbClientOptions : %u, clientOptions : %#x, stateMode : %i, family : %d", ifConfig, nbRequestedParameters, parameterRequestList, nbRequiredParameters, parameterRequiredList, dhcpNotifyCb, userContext, nbClientOptions, clientOptions, stateMode, family));

    if (2 > g_StepLevelApiInitialised)
    {
        /* DIAG is thus not initialized */
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
    else if((NULL == ifConfig)
            || (NULL == ifConfig->interfaceName)
            || (NULL == dhcpNotifyCb)
            || ((0U != nbRequestedParameters)
                && (NULL == parameterRequestList))
            || ((NULL != parameterRequestList)
                && (0U == nbRequestedParameters))
            || ((0U != nbRequiredParameters)
                && (NULL == parameterRequiredList))
            || ((NULL != parameterRequiredList)
                && (0U == nbRequiredParameters))
            || ((0U != nbClientOptions)
                && (NULL == clientOptions))
            || ((NULL != clientOptions)
                && (0U == nbClientOptions)))
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else if((AF_INET == family)
            && (DHCP_MODE_STATELESS == stateMode))
    {
        DHCP_DIAG_LOG_ERROR(("Stateless mode is not compatible with v4"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else if((AF_INET != family)
            && (AF_INET6 != family))
    {
        DHCP_DIAG_LOG_ERROR(("Family(%d) must be AF_INET for DHCPv4 or AF_INET6 for DHCPv6.", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else if((DHCP_MODE_STATELESS != stateMode)
            && (DHCP_MODE_STATEFUL != stateMode))
    {
        DHCP_DIAG_LOG_ERROR(("stateMode(%d) must be DHCP_MODE_STATELESS (%u) or DHCP_MODE_STATEFUL (%u).", family, DHCP_MODE_STATELESS, DHCP_MODE_STATEFUL));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                break;
            }
        }

        ret_status = DHCP_Find_or_createAndAdd_cb_usrdata(ifConfig->interfaceName,
                l_family,
                dhcpNotifyCb,
                userContext,
                true,
                &cb_userdata_ref);
        if (!SYSTEM_STATUS_IS_OK(ret_status))
        {
            DHCP_DIAG_LOG_ERROR((" Failed to create the internal user context for the interface \"%s\" and family %u: %#x", ifConfig->interfaceName, l_family, ret_status));
            goto end;
        }

        DHCP_DIAG_LOG_PARAMS(("interface name : \"%s\", HW addr: %02x:%02x:%02x:%02x:%02x:%02x, family : %d, stateMode : %s", ifConfig->interfaceName, ifConfig->hardwareAddress[0], ifConfig->hardwareAddress[1], ifConfig->hardwareAddress[2], ifConfig->hardwareAddress[3], ifConfig->hardwareAddress[4], ifConfig->hardwareAddress[5], family, ((stateMode==DHCP_MODE_STATELESS)?"Stateless":"Stateful")));

        /* Start handshake */
        (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

        ret_status = DHCP_start_handshake(ifConfig,
                nbRequestedParameters,
                parameterRequestList,
                nbRequiredParameters,
                parameterRequiredList,
                nbClientOptions,
                clientOptions,
                stateMode,
                l_family);

        (void)SYSTEMUTIL_THR_MutexUnlock(&apiToken);
    }

end:
    if (!SYSTEM_STATUS_IS_OK(ret_status))
    {
        if(NULL != cb_userdata_ref)
        {
            (void)DHCP_Remove_and_destroy_cb_usrdata(&cb_userdata_ref);
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DHCP_Release( const DHCP_InterfaceConfig_t  * ifConfig,
        sa_family_t             family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_cb_usrdata_t * cb_usrdata_found = NULL;
    int l_family = AF_INET;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_Release"));
    DHCP_DIAG_LOG_PARAMS(("interface configuration : %x, family : %d",ifConfig, family));

    if (2 > g_StepLevelApiInitialised)
    {
        /* DIAG is thus not initialized */
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
    else if((NULL == ifConfig)
            || (NULL == ifConfig->interfaceName)
            || ((AF_INET != family)
                && ((AF_INET6 != family))))
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                /* There is a later check on bad parameters */
                break;
            }
        }

        ret_status = DHCP_Find_and_lock_cb_usrdata(ifConfig->interfaceName,
                l_family,
                &cb_usrdata_found);
        if (!SYSTEM_STATUS_IS_OK(ret_status))
        {
            DHCP_DIAG_LOG_ERROR(("DHCP_Find_and_lock_cb_usrdata failed: %#x", ret_status));
        }
        else
        {
            DHCP_DIAG_LOG_PARAMS(("interface name : %s",ifConfig->interfaceName));

            (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

            ret_status = DHCP_release_internal(ifConfig,
                    l_family);
            if (!SYSTEM_STATUS_IS_OK(ret_status))
            {
                DHCP_DIAG_LOG_ERROR(("DHCP_release_internal : %#x",ret_status));
            }

            (void)SYSTEMUTIL_THR_MutexUnlock(&apiToken);

            /*
             * Unlock the cb usrdata struct now
             * even if the structure is used just after.
             * It is to allow the iscdhcp to retrieve the structure
             * and does the sem_post.
             */
            ret_status = DHCP_Unlock_cb_usrdata(cb_usrdata_found);
            if (!SYSTEM_STATUS_IS_OK(ret_status))
            {
                DHCP_DIAG_LOG_ERROR(("Failed to unlock the cb usrdata struct: %#x",ret_status));
            }

            /* Wait for semaphore to be posted */
            /* TODO : see with NCM if in the future, it would be better
             * or not to call the notification callback for release.
             */
            (void)sem_wait(&(cb_usrdata_found->release_sem));

            /* Remove cb usrdata object from dlist. */
            ret_status = DHCP_Remove_and_destroy_cb_usrdata(&cb_usrdata_found);
            if(!SYSTEM_STATUS_IS_OK(ret_status))
            {
                DHCP_DIAG_LOG_ERROR(("DHCP_Remove_and_destroy_cb_usrdata failed and returned %#x", ret_status));
            }
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DHCP_GetOptionValue(  const char      interfaceName[IF_NAMESIZE],
                                    uint8_t         optionCode,
                                    uint8_t         optionValueIndex,
                                    uint8_t *       optionValue,
                                    uint8_t         optionValueMaxSize,
                                    sa_family_t     family)
{
    struct timeval tv;
    struct timespec ts;
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS * status = NULL;
    int l_family = AF_INET;
    sem_t * getoption_sem = NULL;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_GetOptionValue"));
    DHCP_DIAG_LOG_PARAMS(("interfaceName : %#x, optionCode : %u, optionValueIndex : %u, Option content pointer : %#x, family : %d", interfaceName, optionCode, optionValueIndex, optionValue, family));

    if (2 > g_StepLevelApiInitialised)
    {
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
    else if((NULL == interfaceName)
            || (NULL == optionValue))
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else if((AF_INET != family)
            && (AF_INET6 != family))
    {
        DHCP_DIAG_LOG_ERROR(("Family(%d) must be AF_INET for DHCPv4 or AF_INET6 for DHCPv6.", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        DHCP_DIAG_LOG_PARAMS(("interface name : %s, family : %d",interfaceName,family));

        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                break;
            }
        }

        /* Parameters seems to be valid */
        (void)memset(optionValue,
                    0,
                    (size_t)optionValueMaxSize);

        /* Allocate semaphore */
        getoption_sem = DHCP_CTX_malloc(sizeof(sem_t));
        if(NULL == getoption_sem)
        {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        }
        else if(NULL == (status = DHCP_CTX_malloc(sizeof(SYSTEM_STATUS))))
        {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        }
        else
        {
            /* Init sem here */
            (void)sem_init(getoption_sem,
                    0,
                    0U);

            /* Init status */
            *status = DHCP_STATUS_OK;

            (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

            /* The following var will be updated by dhcp thread :
             * + allocated semaphore and status
             * + optionValue
             */
            ret_status = DHCP_get_option_internal(interfaceName,
                    optionCode,
                    optionValueIndex,
                    optionValue,
                    optionValueMaxSize,
                    l_family,
                    getoption_sem,
                    status);

            (void)SYSTEMUTIL_THR_MutexUnlock(&apiToken);

            /*
             * Warning.
             * If the semaphore timeout, there will be a memory leak as the semaphore wont be freed.
             * It must not be freed in this case as it might be used later by dhcp thread.
             */
            (void)gettimeofday(&tv,
                    NULL);
            ts.tv_sec = tv.tv_sec;
            ts.tv_nsec = (tv.tv_usec * 1000U);
            ts.tv_sec += g_dhcp_config.getoption_timeout;
            if(0 != sem_timedwait(getoption_sem,
                        &ts))
            {
                DHCP_DIAG_LOG_ERROR(("sem_wait on getoption sem failed (errno : %d)",errno));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            else
            {
                /* Destroy semaphore here */
                (void)sem_destroy(getoption_sem);

                /* free semaphore */
                (void)DHCP_CTX_free(getoption_sem);
                getoption_sem = NULL;

                /* Update return status only if there was no error in this function */
                if(SYSTEM_STATUS_IS_OK(ret_status))
                {
                    ret_status = *status;
                }

                /* free status */
                (void)DHCP_CTX_free(status);
                status = NULL;
            }

            if (!SYSTEM_STATUS_IS_OK(ret_status))
            {
                DHCP_DIAG_LOG_ERROR(("DHCP_get_option_internal failed : %#x",ret_status));
            }
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS DHCP_GetAllOptionValues(  const char              interfaceName[IF_NAMESIZE],
                                        uint8_t                 optionCode,
                                        uint8_t               * optionContentArray,
                                        uint32_t                nbAvailableBytes,
                                        uint32_t              * nbRequestedBytes,
                                        sa_family_t             family)
{
    struct timeval tv;
    struct timespec ts;
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS * status = NULL;
    int l_family = AF_INET;
    sem_t * getoption_sem = NULL;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_GetOptionAllValues"));
    DHCP_DIAG_LOG_PARAMS(("interfaceName : %#x, optionCode : %u, optionContentArray : %#x, nbAvailableBytes : %u, nbRequestedBytes : %#x, family : %d", interfaceName, optionCode, optionContentArray, nbAvailableBytes, nbRequestedBytes, family));

    if (2 > g_StepLevelApiInitialised)
    {
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
    else if((NULL == interfaceName)
            || ((NULL == optionContentArray) && (nbAvailableBytes > 0))
            || (NULL == nbRequestedBytes))
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else if((AF_INET != family)
            && (AF_INET6 != family))
    {
        DHCP_DIAG_LOG_ERROR(("Family(%d) must be AF_INET for DHCPv4 or AF_INET6 for DHCPv6.", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        DHCP_DIAG_LOG_PARAMS(("interface name : %s, family : %d", interfaceName, family));

        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                break;
            }
        }

        /* Allocate semaphore */
        getoption_sem = DHCP_CTX_malloc(sizeof(sem_t));
        if(NULL == getoption_sem)
        {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        }
        else if(NULL == (status = DHCP_CTX_malloc(sizeof(SYSTEM_STATUS))))
        {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        }
        else
        {
            /* Init sem here */
            (void)sem_init(getoption_sem,
                    0,
                    0U);

            /* Init status */
            *status = DHCP_STATUS_OK;

            /* Init the array. */
            if ((optionContentArray != NULL) &&
                (nbAvailableBytes > 0))
            {
                (void)memset(optionContentArray,
                        0,
                        nbAvailableBytes);
            }

            (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

            /* The following var will be updated by dhcp thread :
             * + allocated semaphore and status
             * + optionContent
             */
            ret_status = DHCP_get_option_all_value_internal(interfaceName,
                                                            optionCode,
                                                            nbAvailableBytes,
                                                            optionContentArray,
                                                            nbRequestedBytes,
                                                            l_family,
                                                            getoption_sem,
                                                            status);

            (void)SYSTEMUTIL_THR_MutexUnlock(&apiToken);

            /*
             * Warning.
             * If the semaphore timeout, there will be a memory leak as the semaphore wont be freed.
             * It must not be freed in this case as it might be used later by dhcp thread.
             */
            (void)gettimeofday( &tv,
                                NULL);
            ts.tv_sec = tv.tv_sec;
            ts.tv_nsec = (tv.tv_usec * 1000U);
            ts.tv_sec += g_dhcp_config.getoption_timeout;
            if(0 != sem_timedwait(getoption_sem,
                        &ts))
            {
                DHCP_DIAG_LOG_ERROR(("sem_wait on getoption sem failed (errno : %d)",errno));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
            else
            {
                /* Destroy semaphore here */
                (void)sem_destroy(getoption_sem);

                /* free semaphore */
                (void)DHCP_CTX_free(getoption_sem);

                /* Update return status only if there was no error in this function */
                if(SYSTEM_STATUS_IS_OK(ret_status))
                {
                    ret_status = *status;
                }

                /* free status */
                (void)DHCP_CTX_free(status);
            }

            if (!SYSTEM_STATUS_IS_OK(ret_status))
            {
                DHCP_DIAG_LOG_ERROR(("DHCP_get_option_internal failed : %#x",ret_status));
            }
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS DHCP_SetOptionFilter( const char      interfaceName[IF_NAMESIZE],
                                    uint8_t         optionCode,
                                    const uint8_t * filterValue,
                                    uint8_t         length,
                                    sa_family_t     family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    int l_family = AF_INET;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_SetOptionFilter"));
    DHCP_DIAG_LOG_PARAMS(("interfaceName : %#x, optionCode : %d, filter value pointer : %#x, length : %u", interfaceName, optionCode, filterValue, length));

    if (2 > g_StepLevelApiInitialised)
    {
        /* DIAG is thus not initialized */
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
#ifdef DHCP_IPv6_FILTER /* SetFitlerOption is not yet implemented in IPv6. */
    else if((AF_INET != family)
            && (AF_INET6 != family))
    {
        DHCP_DIAG_LOG_ERROR(("Family(%d) must be AF_INET for DHCPv4 or AF_INET6 for DHCPv6.", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
#else
    else if(AF_INET != family)
    {
        DHCP_DIAG_LOG_ERROR(("Only v4 family is supported. (family = %d)", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
#endif /* DHCP_IPv6_FILTER */
    else if((NULL == interfaceName)
            || (NULL == filterValue)
            || (0U == length))
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        DHCP_DIAG_LOG_PARAMS(("interface name : %s, family : %d", interfaceName, family));

#ifdef DHCP_IPv6_FILTER /* SetFitlerOption is not yet implemented in IPv6. */
        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                break;
            }
        }
#endif /* DHCP_IPv6_FILTER */

        ret_status = DHCP_filter_set(interfaceName,
                optionCode,
                filterValue,
                length,
                l_family);
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DHCP_UnSetOptionFilter(   const char  interfaceName[IF_NAMESIZE],
        sa_family_t   family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    int l_family = AF_INET;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_UnSetOptionFilter"));

    if (2 > g_StepLevelApiInitialised)
    {
        /* DIAG is thus not initialized */
        write (STDERR_FILENO, "API not initialized\n", strlen("API not initialized\n"));
        ret_status = DHCP_STATUS_ERR_NOT_INITIALIZED;
    }
#ifdef DHCP_IPv6_FILTER /* SetFitlerOption is not yet implemented in IPv6. */
    else if((AF_INET != family)
            && (AF_INET6 != family))
    {
        DHCP_DIAG_LOG_ERROR(("Family(%d) must be AF_INET for DHCPv4 or AF_INET6 for DHCPv6.", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
#else /* DHCP_IPv6_FILTER */
    else if(AF_INET != family)
    {
        DHCP_DIAG_LOG_ERROR(("Only v4 family is supported. (family = %d)", family));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
#endif /* DHCP_IPv6_FILTER */
    else if(NULL == interfaceName)
    {
        DHCP_DIAG_LOG_ERROR(("One or several parameters are not valid"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }
    else
    {
        DHCP_DIAG_LOG_PARAMS(("interface name : %s, family : %d", interfaceName, family));

#ifdef DHCP_IPv6_FILTER /* SetFitlerOption is not yet implemented in IPv6. */
        /* sa_family_t is uint16_t and internally iscdhcp uses uint32_t */
        switch(family)
        {
            case AF_INET6:
            {
                l_family = AF_INET6;
                break;
            }
            default:
            {
                break;
            }
        }
#endif /* DHCP_IPv6_FILTER */

        ret_status = DHCP_filter_unset(interfaceName,
                l_family);
    }

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


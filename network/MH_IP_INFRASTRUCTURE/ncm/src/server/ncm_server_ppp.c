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

#include <semaphore.h>
#include <string.h>
#include <errno.h>

#include <systemutil_thread.h>

#include <ncm.h>
#include <ncm_ppp_protocol.h>

#include <ncm_server_util.h>
#include <ncm_server_ppp.h>

static NCM_PPP_Registration_t * s_ppp_reg = NULL;

static ncm_server_ppp_conf_t * s_net_ppp_conf = NULL;

static SYSTEMUTIL_THR_Mutex_t  s_ncm_ppp_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Dial type set by the user */
static NCM_PPP_DialType_t s_pppDialType = NCM_PPP_DIAL_TYPE_TONE;

/* Dial prefix set by the user */
static NCM_PPP_DialPrefix_t s_pppDialPrefix = "";
static bool s_is_ppp_dial_prefix_available = false;

bool s_ncm_ppp_is_init = false;

static PPPD_ClientHandle s_ppp_handle = 0U;

SYSTEM_STATUS ncm_server_ppp_register(
        NCM_PPP_Registration_t *registration)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_register");

    if (s_ppp_reg != NULL)
    {
        NCM_LOG_ERROR(("PPP protocol is already registered."));
        l_status = NCM_STATUS_ALREADY_DEFINED;
    }
    else
    {
        s_ppp_reg = registration;
        NCM_LOG_INFO(("PPP protocol is now registered."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_is_registered(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_is_registered");

    if (s_ppp_reg != NULL)
    {
        NCM_LOG_INFO(("PPP protocol is registered."));
        /* l_status = NCM_STATUS_OK; */
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_init");

    if (s_ppp_reg != NULL)
    {
        if (s_ncm_ppp_is_init == false)
        {
            l_status = s_ppp_reg->init();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to register PPP callback: %#x", l_status));
                l_status = NCM_STATUS_FAILURE;
                goto Error;
            }
            
            l_status = s_ppp_reg->registerCallback(NCM_PPP_NetConfCallBack, &s_ppp_handle, NULL);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to register PPP callback: %#x", l_status));
                l_status = NCM_STATUS_FAILURE;
                goto Error;
            }
            
            NCM_LOG_INFO(("PPP has been successfully initialised."));
            s_ncm_ppp_is_init = true;
            l_status = NCM_STATUS_OK;
            
        }
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_term");

    if (s_ppp_reg != NULL)
    {
        if (s_ncm_ppp_is_init == true)
        {
            l_status = s_ppp_reg->unregisterCallback(s_ppp_handle);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to unregister PPP callback: %#x", l_status));
                l_status = NCM_STATUS_FAILURE;
                goto Error;
            }
            
            l_status = s_ppp_reg->term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to terminate PPP : %#x", l_status));
                l_status = NCM_STATUS_FAILURE;
                goto Error;
            }

            NCM_LOG_INFO(("PPP has been successfully terminated."));
            s_ncm_ppp_is_init = false;
            l_status = NCM_STATUS_OK;
        }
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ppp_prefixed_phone_number_create(
        char                 ** prefixedPhoneNumber,
        NCM_PPP_DialPrefix_t    prefix,
        const char            * phoneNumber)
{
    SYSTEM_STATUS  l_status = NCM_STATUS_OK;
    size_t l_phone_number_size = 0;
    char * l_prefixedPhoneNumber = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_prefixed_phone_number_create");
    NCM_COMMON_ASSERT( NULL != prefixedPhoneNumber );
    NCM_COMMON_ASSERT( NULL != phoneNumber );

    l_prefixedPhoneNumber = *prefixedPhoneNumber;

    l_phone_number_size = 2U + strlen(prefix) + strlen(phoneNumber);

    /* Allocate string for each phone numbers */
    l_status = ncm_server_alloc(
            &l_prefixedPhoneNumber,
            l_phone_number_size,
            "prefixedPhoneNumber");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate prefixedPhoneNumber: %#x.",
                l_status));
        goto Error;
    }
    memset(l_prefixedPhoneNumber, 0, (size_t)l_phone_number_size);

    if (strlen(prefix) > 0U)
    {
        /* Concatenate prefix and phone number */
        (void)ncm_strlcpy(l_prefixedPhoneNumber, prefix, l_phone_number_size);

        (void)ncm_strlcat(l_prefixedPhoneNumber, ",", l_phone_number_size);
    }

    (void)ncm_strlcat(l_prefixedPhoneNumber,
            phoneNumber,
            l_phone_number_size);

    *prefixedPhoneNumber = l_prefixedPhoneNumber;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ppp_add_prefix_and_dial_type(
                                    const PPPD_PhoneNumbers * ppp_phone_numbers,
                                          PPPD_PhoneNumbers * ppp_prefixed_phone_numbers,
                                    const bool                ppp_is_prefix_used)
{
    uint32_t       l_loop_count;
    uint32_t       l_nb_phone_numbers = ppp_phone_numbers->NbPhoneNumbers;
    SYSTEM_STATUS  l_status           = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_add_prefix_and_dial_type");

    if (ppp_is_prefix_used && s_is_ppp_dial_prefix_available == false)
    {
        NCM_LOG_ERROR(("No dial prefix has been previously set even if empty."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* Allocate array for addresses of strings containing phone numbers */
    l_status = ncm_server_alloc(
            &ppp_prefixed_phone_numbers->PhoneNumber,
            (l_nb_phone_numbers * sizeof(*ppp_prefixed_phone_numbers->PhoneNumber)),
            "ppp_prefixed_phone_numbers->PhoneNumber[]");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate ppp_prefixed_phone_numbers->PhoneNumber array: %#x.",
                l_status));
        goto Error;
    }

    /* Set number of phone numbers and dial type */
    ppp_prefixed_phone_numbers->NbPhoneNumbers = l_nb_phone_numbers;
    ppp_prefixed_phone_numbers->DialType       = (PPPD_DialType)s_pppDialType;

    /* Zero the addresses of the strings containing the phone numbers - so
       if there is an error during the allocation of the strings, the ones to
       free are the non-null. */
    memset(ppp_prefixed_phone_numbers->PhoneNumber,
            0,
            (size_t)l_nb_phone_numbers * sizeof((*ppp_prefixed_phone_numbers->PhoneNumber)));

    for ( l_loop_count = 0U ;
          (l_loop_count < l_nb_phone_numbers) && (NCM_STATUS_OK == l_status) ;
          l_loop_count ++)
    {
        l_status = ncm_server_ppp_prefixed_phone_number_create(
                &ppp_prefixed_phone_numbers->PhoneNumber[l_loop_count],
                ppp_is_prefix_used ? s_pppDialPrefix : "",
                ppp_phone_numbers->PhoneNumber[l_loop_count]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add prefix to ppp_prefixed_phone_numbers->PhoneNumber[%u]: %#x.",
                    l_loop_count,
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("ppp_prefixed_phone_numbers->PhoneNumber[%d] = \"%s\"",
                l_loop_count,
                ppp_prefixed_phone_numbers->PhoneNumber[l_loop_count]));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_ppp_free_prefixed_numbers(PPPD_PhoneNumbers * ppp_prefixed_phone_numbers)
{
    uint32_t       l_loop_count;
    uint32_t       l_nb_phone_numbers = ppp_prefixed_phone_numbers->NbPhoneNumbers;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_free_prefixed_numbers");

    if (NULL != ppp_prefixed_phone_numbers->PhoneNumber)
    {
        for (l_loop_count = 0U ; l_loop_count < l_nb_phone_numbers ; l_loop_count++)
        {
            if (ppp_prefixed_phone_numbers->PhoneNumber[l_loop_count] != NULL)
            {
                /* Free string for each phone numbers */
                ncm_server_free(&ppp_prefixed_phone_numbers->PhoneNumber[l_loop_count],
                        "ppp_prefixed_phone_numbers->PhoneNumber[l_loop_count]");
            }
        }

        /* Free array for addresses of strings containing phone numbers */
        ncm_server_free(&ppp_prefixed_phone_numbers->PhoneNumber,
                "ppp_prefixed_phone_numbers->PhoneNumber[]");
        ppp_prefixed_phone_numbers->NbPhoneNumbers = 0U;
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}

/* ncm_server_ppp_open is not thread safe. */
SYSTEM_STATUS ncm_server_ppp_open(
        const PPPD_TTYConfiguration     * ppp_tty_conf,
        const PPPD_ChatConfiguration    * ppp_chat_conf,
        const PPPD_UserConfiguration    * ppp_user_conf,
        const PPPD_PPPConfiguration     * ppp_conf,
        const PPPD_IPConfiguration      * ppp_ip_conf,
        const PPPD_AppConfiguration     * ppp_app_conf,
        const PPPD_ProgressCB           * ppp_progress_callback,
        const PPPD_PhoneNumbers         * ppp_phone_numbers,
        const bool                        ppp_is_prefix_used,
        PPPD_Baudrate                     ppp_min_baud_rate,
        PPPD_Baudrate                     ppp_max_baud_rate,
        uint32_t                          ppp_timeout,
        PPPD_IfName                       interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    PPPD_PhoneNumbers ppp_prefixed_phone_numbers;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_open");

    if (s_ppp_reg != NULL)
    {
        NCM_LOG_INFO(("Opening the PPP..."));
        if (s_ncm_ppp_is_init == false)
        {
            l_status = ncm_server_ppp_init();
        }
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialise PPP: %#x.",
                        l_status));
        }
        else
        {
            memset(&ppp_prefixed_phone_numbers, 0, sizeof(ppp_prefixed_phone_numbers));
            /* Add the dial type and dial prefix to the phone numbers. For this,
            allocate enough memory for each number + prefix and strcat them */
            l_status = ncm_server_ppp_add_prefix_and_dial_type(ppp_phone_numbers, &ppp_prefixed_phone_numbers, ppp_is_prefix_used);

            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                 NCM_LOG_ERROR(("Failed add prefix to phone numbers: %#x.",
                               l_status));
            }
            else
            {
#if 0
                NCM_COMMON_LOCK_MUTEX(&s_ncm_ppp_mutex,"s_ncm_ppp_mutex");
#endif
                s_net_ppp_conf->is_applied = false;

                l_status = s_ppp_reg->open(
                        ppp_tty_conf,
                        ppp_chat_conf,
                        ppp_user_conf,
                        ppp_conf,
                        ppp_ip_conf,
                        ppp_app_conf,
                        ppp_progress_callback,
                        &ppp_prefixed_phone_numbers,
                        ppp_min_baud_rate,
                        ppp_max_baud_rate,
                        ppp_timeout,
                        interface_name);
#if 0
                NCM_COMMON_UNLOCK_MUTEX(&s_ncm_ppp_mutex,"s_ncm_ppp_mutex");
#endif
                switch (l_status)
                {
                    case PPPD_STATUS_INVALID_OPTIONS:
                    {
                        NCM_LOG_ERROR(("Invalid PPP options"));
                        l_status = NCM_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    case PPPD_STATUS_OK:
                    {
                        NCM_LOG_INFO(("PPP has been opened on \"%s\".",
                                    interface_name));
                        l_status = NCM_STATUS_OK;
                        break;
                    }
                    default:
                    {
                        NCM_LOG_ERROR(("PPP has failed when opening: %#x",
                                    l_status));
                        l_status = NCM_STATUS_FAILURE;
                        break;
                    }
                }

                /* Free prefixed phone numbers */
                ncm_server_ppp_free_prefixed_numbers(&ppp_prefixed_phone_numbers);
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_close(NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_close");

    if (s_ppp_reg != NULL)
    {
        if (interface_name[0] != '\0')
        {
            l_status = s_ppp_reg->close(interface_name);
            switch (l_status)
            {
                case PPPD_STATUS_INVALID_INTERFACE_NAME:
                {
                    NCM_LOG_ERROR(("Bad interface: \"%s\".",
                                interface_name));
                    l_status = NCM_STATUS_NO_INTERFACE;
                    break;
                }
                case PPPD_STATUS_OK:
                {
                    NCM_LOG_INFO(("PPP has been closed on \"%s\".",
                                interface_name));
                    l_status = NCM_STATUS_OK;
                    break;
                }
                default:
                {
                    NCM_LOG_ERROR(("PPP has failed when closing the tunnel on \"%s\": %#x",
                            interface_name, l_status));
                    l_status = NCM_STATUS_FAILURE;
                    break;
                }
            }
        }
        else
        {
            NCM_LOG_INFO(("Interface name is an empty string"));
        }
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_get_options(
        NCM_IF_Name_t        interface_name,
        uint32_t             * MTU,
        uint32_t             * MRU,
        NCM_AddressString_t  ppp_local_address,
        NCM_AddressString_t  ppp_peer_address,
        NCM_AddressString_t  ppp_gateway,
        NCM_AddressString_t  ppp_dns_addresses_primary,
        NCM_AddressString_t  ppp_dns_addresses_secondary)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_get_options");

    if (s_ppp_reg != NULL)
    {
        if (s_ncm_ppp_is_init == false)
        {
            l_status = ncm_server_ppp_init();
        }
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialise PPP: %#x.",
                        l_status));
        }
        else
        {
            if ((MTU != NULL) &&
                (MRU != NULL) &&
                (ppp_local_address != NULL) &&
                (ppp_peer_address != NULL) &&
                (ppp_gateway != NULL) &&
                (ppp_dns_addresses_primary != NULL) &&
                (ppp_dns_addresses_secondary != NULL))
            {
                l_status = s_ppp_reg->getOptions(
                        interface_name,
                        MTU,
                        MRU,
                        ppp_local_address,
                        ppp_peer_address,
                        ppp_gateway,
                        ppp_dns_addresses_primary,
                        ppp_dns_addresses_secondary);
                switch (l_status)
                {
                    case PPPD_STATUS_INVALID_INTERFACE_NAME:
                    {
                        NCM_LOG_ERROR(("Bad interface: \"%s\".",
                                    interface_name));
                        l_status = NCM_STATUS_NO_INTERFACE;
                        break;
                    }
                    case PPPD_STATUS_OK:
                    {
                        NCM_LOG_INFO(("Getting the PPP options "
                                    "of \"%s\" has succeeded.",
                                    interface_name));
                        l_status = NCM_STATUS_OK;
                        break;
                    }
                    default:
                    {
                        NCM_LOG_ERROR(("PPP has failed when "
                                    "geting PPP options on \"%s\": %#x",
                                    interface_name, l_status));
                        l_status = NCM_STATUS_FAILURE;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("PPP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

void ncm_server_ppp_unregister(void)
{
    NCM_LOG_FN_ENTRY("ncm_server_ppp_unregister");

    if (s_ppp_reg != NULL)
    {
        SYSTEM_STATUS l_status = NCM_STATUS_OK;
        if (s_ncm_ppp_is_init == true)
        {
            l_status = ncm_server_ppp_term();
        }
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to terminate PPP: %#x.",
                        l_status));
        }
#ifdef DEBUG
        memset(s_ppp_reg, 0, sizeof(*s_ppp_reg));
#endif
        NCM_SERVER_FREE(s_ppp_reg);
        s_ppp_reg = NULL;
        NCM_LOG_INFO(("PPP protocol is now unregistered."));
    }
    else
    {
        NCM_LOG_INFO(("PPP protocol is not yet registered."));
    }
    NCM_LOG_FN_EXIT(NULL);
    return;
}

/* ncm_server_ppp_free_conf is not thread safe. */
SYSTEM_STATUS ncm_server_ppp_free_conf(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_free_conf");
#if 0
    NCM_COMMON_LOCK_MUTEX(&s_ncm_ppp_mutex, "s_ncm_ppp_mutex");
#endif
    if (s_net_ppp_conf != NULL)
    {
#ifdef NCM_SERVER_PPP_FULL_FEATURE
        if (s_net_ppp_conf->tty_conf != NULL)
        {
            if (s_net_ppp_conf->tty_conf->Name != NULL)
            {
#ifdef DEBUG
                memset(s_net_ppp_conf->tty_conf->Name,
                        0,
                        strlen(s_net_ppp_conf->tty_conf->Name));
#endif
                NCM_SERVER_FREE(s_net_ppp_conf->tty_conf->Name);
                s_net_ppp_conf->tty_conf->Name = NULL;
            }
#ifdef DEBUG
            memset(s_net_ppp_conf->tty_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->tty_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->tty_conf);
            s_net_ppp_conf->tty_conf = NULL;
        }
        if (s_net_ppp_conf->chat_conf != NULL)
        {
            if (s_net_ppp_conf->chat_conf->ChatSequence != NULL)
            {
#ifdef DEBUG
                memset(s_net_ppp_conf->chat_conf->ChatSequence,
                        0,
                        strlen(s_net_ppp_conf->chat_conf->ChatSequence));
#endif
                NCM_SERVER_FREE(s_net_ppp_conf->chat_conf->ChatSequence);
                s_net_ppp_conf->chat_conf->ChatSequence = NULL;
            }
#ifdef DEBUG
            memset(s_net_ppp_conf->chat_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->chat_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->chat_conf);
            s_net_ppp_conf->chat_conf = NULL;
        }
        if (s_net_ppp_conf->user_conf != NULL)
        {
            if (s_net_ppp_conf->user_conf->UserName != NULL)
            {
#ifdef DEBUG
                memset(s_net_ppp_conf->user_conf->UserName,
                        0,
                        strlen(s_net_ppp_conf->user_conf->UserName));
#endif
                NCM_SERVER_FREE(s_net_ppp_conf->user_conf->UserName);
                s_net_ppp_conf->user_conf->UserName = NULL;
            }
            if (s_net_ppp_conf->user_conf->ChapSecrets != NULL)
            {
#ifdef DEBUG
                memset(s_net_ppp_conf->user_conf->ChapSecrets,
                        0,
                        strlen(s_net_ppp_conf->user_conf->ChapSecrets));
#endif
                NCM_SERVER_FREE(s_net_ppp_conf->user_conf->ChapSecrets);
                s_net_ppp_conf->user_conf->ChapSecrets = NULL;
            }
            if (s_net_ppp_conf->user_conf->PapSecrets != NULL)
            {
#ifdef DEBUG
                memset(s_net_ppp_conf->user_conf->PapSecrets,
                        0,
                        strlen(s_net_ppp_conf->user_conf->PapSecrets));
#endif
                NCM_SERVER_FREE(s_net_ppp_conf->user_conf->PapSecrets);
                s_net_ppp_conf->user_conf->PapSecrets = NULL;
            }
#ifdef DEBUG
            memset(s_net_ppp_conf->user_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->user_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->user_conf);
            s_net_ppp_conf->user_conf = NULL;
        }
        if (s_net_ppp_conf->ppp_conf != NULL)
        {
#ifdef DEBUG
            memset(s_net_ppp_conf->ppp_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->ppp_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->ppp_conf);
            s_net_ppp_conf->ppp_conf = NULL;
        }
        if (s_net_ppp_conf->phone_numbers != NULL)
        {
            if ((s_net_ppp_conf->phone_numbers->PhoneNumber != NULL) &&
                    (s_net_ppp_conf->phone_numbers->NbPhoneNumbers != 0))
            {
                uint32_t l_i = 0U;
                for(l_i = 0;
                        l_i < s_net_ppp_conf->phone_numbers->NbPhoneNumbers;
                        l_i ++)
                {
#ifdef DEBUG
                    memset(s_net_ppp_conf->phone_numbers->PhoneNumber[l_i],
                            0,
                            strlen(s_net_ppp_conf->phone_numbers->PhoneNumber[l_i]));
#endif
                    NCM_SERVER_FREE(s_net_ppp_conf->phone_numbers->PhoneNumber[l_i]);
                    s_net_ppp_conf->phone_numbers->PhoneNumber[l_i] = NULL;
                }
                NCM_SERVER_FREE(s_net_ppp_conf->phone_numbers->PhoneNumber);
                s_net_ppp_conf->phone_numbers->PhoneNumber = NULL;
            }
#ifdef DEBUG
            memset(s_net_ppp_conf->phone_numbers,
                    0,
                    sizeof(*(s_net_ppp_conf->phone_numbers)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->phone_numbers);
            s_net_ppp_conf->phone_numbers = NULL;
        }
        if (s_net_ppp_conf->ip_conf != NULL)
        {
#ifdef DEBUG
            memset(s_net_ppp_conf->ip_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->ip_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->ip_conf);
            s_net_ppp_conf->ip_conf = NULL;
        }
        if (s_net_ppp_conf->app_conf != NULL)
        {
#ifdef DEBUG
            memset(s_net_ppp_conf->app_conf,
                    0,
                    sizeof(*(s_net_ppp_conf->app_conf)));
#endif
            NCM_SERVER_FREE(s_net_ppp_conf->app_conf);
            s_net_ppp_conf->app_conf = NULL;
        }
#endif
#ifdef DEBUG
        memset(s_net_ppp_conf, 0, sizeof(*s_net_ppp_conf));
#endif
        NCM_SERVER_FREE(s_net_ppp_conf);
        s_net_ppp_conf = NULL;
    }
#if 0
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_ppp_mutex, "s_ncm_ppp_mutex");
#endif
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_ppp_callback(SYSTEM_STATUS result)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_ppp_callback");

    NCM_COMMON_LOCK_MUTEX(&s_ncm_ppp_mutex,"s_ncm_ppp_mutex");

    if (s_net_ppp_conf != NULL)
    {
        s_net_ppp_conf->result = result;
        s_net_ppp_conf->is_applied = true;
    }
    else
    {
        NCM_LOG_ERROR(("No PPP tunnel has been opened."));
        l_status = NCM_STATUS_NO_INTERFACE;
    }
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_ppp_mutex, "s_ncm_ppp_mutex");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


ncm_server_ppp_conf_t * ncm_server_ppp_get_conf(bool create_if_no_exist)
{
    DIAG_DECLARE_FUNCTION("ncm_server_ppp_get_conf");
#if 0
    NCM_COMMON_LOCK_MUTEX(&s_ncm_ppp_mutex, "s_ncm_ppp_mutex");
#endif
    if ((create_if_no_exist == true) &&
        (s_net_ppp_conf == NULL))
    {
        s_net_ppp_conf = NCM_SERVER_ALLOC(sizeof(*s_net_ppp_conf));
        if (s_net_ppp_conf == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate the NCM internal structure about PPP (%u bytes).",
                        sizeof(*s_net_ppp_conf)));
        }
        else
        {
            memset(s_net_ppp_conf,
                    0,
                    sizeof(*s_net_ppp_conf));
            s_net_ppp_conf->is_applied = false;
            s_net_ppp_conf->result = NCM_STATUS_OK;
        }
    }
#if 0
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_ppp_mutex, "s_ncm_ppp_mutex");
#endif
    return s_net_ppp_conf;
}


SYSTEM_STATUS ncm_server_ppp_dial_type_set(NCM_PPP_DialType_t dialType)
{
    s_pppDialType = dialType;
    return NCM_STATUS_OK;
}

SYSTEM_STATUS ncm_server_ppp_dial_type_get(NCM_PPP_DialType_t * dialType)
{
    *dialType = s_pppDialType;
    return NCM_STATUS_OK;
}


SYSTEM_STATUS ncm_server_ppp_dial_prefix_set(const NCM_PPP_DialPrefix_t  dialPrefix)
{
    (void)ncm_strlcpy(s_pppDialPrefix, dialPrefix, NCM_PPP_DIAL_PREFIX_MAX_LEN);
    s_is_ppp_dial_prefix_available = true;

    return NCM_STATUS_OK;
}

SYSTEM_STATUS ncm_server_ppp_dial_prefix_get(NCM_PPP_DialPrefix_t  dialPrefix)
{
    if (s_is_ppp_dial_prefix_available)
    {
        (void)ncm_strlcpy(dialPrefix, s_pppDialPrefix, NCM_PPP_DIAL_PREFIX_MAX_LEN);
    }
    else
    {
        memset(dialPrefix, 0, NCM_PPP_DIAL_PREFIX_MAX_LEN);
    }
    return NCM_STATUS_OK;
}

void ncm_server_ppp_free_options (ncm_server_ppp_opt_t **ppp_options)
{
    ncm_server_ppp_opt_t *l_ppp_opt = *ppp_options;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_free_options");

    if (l_ppp_opt != NULL)
    {
        if (l_ppp_opt->tty_conf != NULL)
        {
            if (l_ppp_opt->tty_conf->Name != NULL)
            {
                memset(l_ppp_opt->tty_conf->Name,
                        0,
                        strlen(l_ppp_opt->tty_conf->Name));

                NCM_SERVER_FREE(l_ppp_opt->tty_conf->Name);
                l_ppp_opt->tty_conf->Name = NULL;
            }

            memset(l_ppp_opt->tty_conf,
                    0,
                    sizeof(*(l_ppp_opt->tty_conf)));

            NCM_SERVER_FREE(l_ppp_opt->tty_conf);
            l_ppp_opt->tty_conf = NULL;
        }
        if (l_ppp_opt->chat_conf != NULL)
        {

            if (l_ppp_opt->chat_conf->ChatSequence != NULL)
            {
                memset(l_ppp_opt->chat_conf->ChatSequence,
                        0,
                        strlen(l_ppp_opt->chat_conf->ChatSequence));

                NCM_SERVER_FREE(l_ppp_opt->chat_conf->ChatSequence);
                l_ppp_opt->chat_conf->ChatSequence = NULL;
            }

            memset(l_ppp_opt->chat_conf,
                    0,
                    sizeof(*(l_ppp_opt->chat_conf)));

            NCM_SERVER_FREE(l_ppp_opt->chat_conf);
            l_ppp_opt->chat_conf = NULL;
        }
        if (l_ppp_opt->user_conf != NULL)
        {
            if (l_ppp_opt->user_conf->UserName != NULL)
            {
                memset(l_ppp_opt->user_conf->UserName,
                        0,
                        strlen(l_ppp_opt->user_conf->UserName));

                NCM_SERVER_FREE(l_ppp_opt->user_conf->UserName);
                l_ppp_opt->user_conf->UserName = NULL;
            }
            if (l_ppp_opt->user_conf->ChapSecrets != NULL)
            {
                memset(l_ppp_opt->user_conf->ChapSecrets,
                        0,
                        strlen(l_ppp_opt->user_conf->ChapSecrets));

                NCM_SERVER_FREE(l_ppp_opt->user_conf->ChapSecrets);
                l_ppp_opt->user_conf->ChapSecrets = NULL;
            }
            if (l_ppp_opt->user_conf->AusDomain != NULL)
            {

                memset(l_ppp_opt->user_conf->AusDomain,
                        0,
                        strlen(l_ppp_opt->user_conf->AusDomain));

                NCM_SERVER_FREE(l_ppp_opt->user_conf->AusDomain);
                l_ppp_opt->user_conf->AusDomain = NULL;
            }
            if (l_ppp_opt->user_conf->PapSecrets != NULL)
            {

                memset(l_ppp_opt->user_conf->PapSecrets,
                        0,
                        strlen(l_ppp_opt->user_conf->PapSecrets));

                NCM_SERVER_FREE(l_ppp_opt->user_conf->PapSecrets);
                l_ppp_opt->user_conf->PapSecrets = NULL;
            }
            memset(l_ppp_opt->user_conf,
                    0,
                    sizeof(*(l_ppp_opt->user_conf)));

            NCM_SERVER_FREE(l_ppp_opt->user_conf);
            l_ppp_opt->user_conf = NULL;
        }

        if (l_ppp_opt->ppp_conf != NULL)
        {
            memset(l_ppp_opt->ppp_conf,
                    0,
                    sizeof(*(l_ppp_opt->ppp_conf)));

            NCM_SERVER_FREE(l_ppp_opt->ppp_conf);
            l_ppp_opt->ppp_conf = NULL;
        }

        if (l_ppp_opt->ip_conf != NULL)
        {
            memset(l_ppp_opt->ip_conf,
                    0,
                    sizeof(*(l_ppp_opt->ip_conf)));

            NCM_SERVER_FREE(l_ppp_opt->ip_conf);
            l_ppp_opt->ip_conf = NULL;
        }

        if (l_ppp_opt->app_conf != NULL)
        {
            memset(l_ppp_opt->app_conf,
                    0,
                    sizeof(*(l_ppp_opt->app_conf)));

            NCM_SERVER_FREE(l_ppp_opt->app_conf);
            l_ppp_opt->app_conf = NULL;
        }

        if (l_ppp_opt->phone_numbers != NULL)
        {
            if ((l_ppp_opt->phone_numbers->PhoneNumber != NULL) &&
                    (l_ppp_opt->phone_numbers->NbPhoneNumbers != 0U))
            {
                uint32_t l_i = 0U;
                for(l_i = 0U; 
                        l_i < l_ppp_opt->phone_numbers->NbPhoneNumbers;
                        l_i++)
                {
                    memset(l_ppp_opt->phone_numbers->PhoneNumber[l_i],
                            0,
                            strlen(l_ppp_opt->phone_numbers->PhoneNumber[l_i]));

                    NCM_SERVER_FREE(l_ppp_opt->phone_numbers->PhoneNumber[l_i]);
                    l_ppp_opt->phone_numbers->PhoneNumber[l_i] = NULL;
                }
                NCM_SERVER_FREE(l_ppp_opt->phone_numbers->PhoneNumber);
                l_ppp_opt->phone_numbers->PhoneNumber = NULL;
            }

            memset(l_ppp_opt->phone_numbers,
                    0,
                    sizeof(*(l_ppp_opt->phone_numbers)));

            NCM_SERVER_FREE(l_ppp_opt->phone_numbers);
            l_ppp_opt->phone_numbers = NULL;
        }

        memset(l_ppp_opt, 0, sizeof(*l_ppp_opt));

        NCM_SERVER_FREE(l_ppp_opt);
        *ppp_options = NULL;
    }

    NCM_LOG_FN_EXIT(NULL);
    return;
}


/* This function returns true if options are equal and false otherwise. */
static bool ncm_server_ppp_compare_tty_config(
        const NCM_PPP_TTYConfiguration_t  * tty_conf,
        const NCM_PPP_TTYConfiguration_t  * current_tty_conf)
{
    bool l_is_same = ((0 == strncmp(tty_conf->Name, current_tty_conf->Name, K_MAX_DEVICE_NAME_SIZE)) &&
            (tty_conf->StopBits == current_tty_conf->StopBits) &&
            (tty_conf->Parity == current_tty_conf->Parity) &&
            (tty_conf->DataBits == current_tty_conf->DataBits) &&
            (tty_conf->FlowControl == current_tty_conf->FlowControl) &&
            (tty_conf->XOn == current_tty_conf->XOn) &&
            (tty_conf->XOff == current_tty_conf->XOff) &&
            (tty_conf->ModemLine == current_tty_conf->ModemLine));

    return l_is_same;
}


/* This function returns true if options are equal and false otherwise. */
bool ncm_server_ppp_compare_options (
        const ncm_server_ppp_opt_t *ppp_opt,
        const ncm_server_ppp_opt_t *current_ppp_opt)
{
    bool l_cmp;
    bool l_cmp2;
    bool l_are_equal = true;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_compare_options");

    if (ppp_opt == current_ppp_opt)
    {
        NCM_LOG_INFO (("Both pointers are equal."));

        if(ppp_opt == NULL)
        {
            NCM_LOG_INFO (("Both pointers are NULL"));
        }
        goto end;
    }

    if ((ppp_opt != NULL) && (current_ppp_opt != NULL))
    {
        if ((ppp_opt->tty_conf != NULL) && (current_ppp_opt->tty_conf != NULL))
        {
            if (!ncm_server_ppp_compare_tty_config(
                    ppp_opt->tty_conf,
                    current_ppp_opt->tty_conf))
            {
                l_are_equal = false;
                goto end;
            }
        }
        if ((ppp_opt->chat_conf != NULL) && (current_ppp_opt->chat_conf != NULL))
        {
            l_cmp =   ((strncmp (ppp_opt->chat_conf->ChatSequence,
                                current_ppp_opt->chat_conf->ChatSequence,
                                K_MAX_CHAT_SEQ_SIZE)
                      != 0)
                   || (ppp_opt->chat_conf->IsFilePath 
                      != current_ppp_opt->chat_conf->IsFilePath));

            if (l_cmp == true)
            {
                l_are_equal = false;
                goto end;
            }
        }
        if ((ppp_opt->user_conf != NULL) && (current_ppp_opt->user_conf != NULL))
        {
            bool l_cmp3;
            bool l_cmp4;

            l_cmp =  (strncmp (ppp_opt->user_conf->UserName,
                                current_ppp_opt->user_conf->UserName,
                                K_MAX_USER_NAME_SIZE)
                      != 0);
            l_cmp2 = (strncmp (ppp_opt->user_conf->ChapSecrets,
                               current_ppp_opt->user_conf->ChapSecrets,
                               K_MAX_SECRETS_SIZE)
                      != 0);
            l_cmp3 = (strncmp (ppp_opt->user_conf->AusDomain,
                               current_ppp_opt->user_conf->AusDomain,
                               K_MAX_SECRETS_SIZE)
                      != 0);
            l_cmp4 = ((strncmp (ppp_opt->user_conf->PapSecrets,
                               current_ppp_opt->user_conf->PapSecrets,
                               K_MAX_SECRETS_SIZE)
                      != 0)
                   || (ppp_opt->user_conf->IsFilePath 
                      != current_ppp_opt->user_conf->IsFilePath));

            if ((l_cmp == true) || (l_cmp2 == true) || (l_cmp3 == true) || (l_cmp4 == true))
            {
                l_are_equal = false;
                goto end;
            }
        }

        if ((ppp_opt->ppp_conf != NULL) && (current_ppp_opt->ppp_conf != NULL))
        {
            if ( memcmp (ppp_opt->ppp_conf,
                         current_ppp_opt->ppp_conf,
                         sizeof(*(ppp_opt->ppp_conf)))
                      != 0 )
            {
                l_are_equal = false;
                goto end;
            }
        }
        if ((ppp_opt->ip_conf != NULL) && (current_ppp_opt->ip_conf != NULL))
        {
            if ( memcmp (ppp_opt->ip_conf,
                         current_ppp_opt->ip_conf,
                         sizeof(*(ppp_opt->ip_conf)))
                      != 0 )
            {
                l_are_equal = false;
                goto end;
            }
        }
        if ((ppp_opt->app_conf != NULL) && (current_ppp_opt->app_conf != NULL))
        {
            if ( memcmp (ppp_opt->app_conf,
                         current_ppp_opt->app_conf,
                         sizeof(*(ppp_opt->app_conf)))
                      != 0 )
            {
                l_are_equal = false;
                goto end;
            }
        }
        if ( (ppp_opt->min_baudrate != current_ppp_opt->min_baudrate)
           ||(ppp_opt->max_baudrate != current_ppp_opt->max_baudrate)
           ||(ppp_opt->timeout != current_ppp_opt->timeout))
        {
            l_are_equal = false;
            goto end;
        }
        if ((ppp_opt->phone_numbers != NULL) && (current_ppp_opt->phone_numbers != NULL))
        {
            if (ppp_opt->phone_numbers->NbPhoneNumbers != current_ppp_opt->phone_numbers->NbPhoneNumbers)
            {
                l_are_equal = false;
                goto end;
            }
            else
            {
                uint32_t l_i;

                for ( l_i = 0U; l_i < ppp_opt->phone_numbers->NbPhoneNumbers; l_i++)  
                {
                    if ( strcmp( ppp_opt->phone_numbers->PhoneNumber[l_i], 
                                 current_ppp_opt->phone_numbers->PhoneNumber[l_i])
                         != 0)
                    {
                        l_are_equal = false;
                        goto end;    
                    }
                }
            }
        }
        if (ppp_opt->is_prefix_used != current_ppp_opt->is_prefix_used)
        {
            l_are_equal = false;
            goto end;
        }
    }
    else
    {
        l_are_equal = false;
        NCM_LOG_INFO((ppp_opt?"current_ppp_opt":"ppp_opt", "is NULL"));
    }

end:

    NCM_LOG_RETURN(("<-| ncm_server_util_compare_ppp_options : return_bool = %s.",
                    NCM_COMMON_BOOL_TO_STR(l_are_equal)));
    return l_are_equal;
}


/*! @bried  Allocate and copy the PPP TTY config, if @param src is not NULL. */
static SYSTEM_STATUS ncm_server_ppp_duplicate_tty_config(
        NCM_PPP_TTYConfiguration_t       ** dest,
        const NCM_PPP_TTYConfiguration_t  * src)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_PPP_TTYConfiguration_t * l_tty_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_duplicate_tty_config");

    if (NULL == src)
    {
        /* Nothing to do. */
        goto end;
    }

    l_tty_conf = NCM_SERVER_ALLOC(sizeof(*l_tty_conf));
    if (NULL == l_tty_conf)
    {
        NCM_LOG_ERROR(("Failed to allocate TTY parameters."));
        l_status = NCM_STATUS_NO_MEMORY;
        goto end;
    }

    /* Copy the parameters, and erase the Name string pointer, which will be duplicated. */
    memcpy(l_tty_conf, src, sizeof(*l_tty_conf));
    l_tty_conf->Name = NULL;

    if (NULL != src->Name)
    {
        l_status = ncm_server_util_alloc_and_copy_string(
                &(l_tty_conf->Name),
                &(src->Name[0]));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate TTY name parameter: %#x",
                    l_status));
            goto end;
        }
    }

end:
    *dest = l_tty_conf;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ppp_duplicate_options (
        ncm_server_ppp_opt_t             ** dest,
        const ncm_server_ppp_opt_t        * src)
{
    ncm_server_ppp_opt_t      * l_ppp_options = NULL;
    NCM_PPP_PhoneNumbers_t    * l_ppp_phone_nbs = NULL;
  
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ppp_duplicate_options");
    
    l_ppp_options = NCM_SERVER_ALLOC(sizeof(*l_ppp_options));
    if (l_ppp_options == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        memset(l_ppp_options, 0, sizeof(*l_ppp_options));
        
        l_status = ncm_server_ppp_duplicate_tty_config(
                &l_ppp_options->tty_conf,
                src->tty_conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to duplicate PPP TTY parameters: %#x", l_status));
            goto end;
        }

        if (src->chat_conf != NULL)
        {
           l_ppp_options->chat_conf =
                    NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->chat_conf)));
            if (l_ppp_options->chat_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                if (src->chat_conf->ChatSequence != NULL)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_options->chat_conf->ChatSequence),
                                                                       &(src->chat_conf->ChatSequence[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }
                }
                                
                l_ppp_options->chat_conf->IsFilePath = src->chat_conf->IsFilePath;
            }
        }
        if (src->user_conf != NULL)
        {
            l_ppp_options->user_conf =
                    NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->user_conf)));
            if (l_ppp_options->user_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                if (src->user_conf->UserName != NULL)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_options->user_conf->UserName),
                                                                       &(src->user_conf->UserName[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }
                }
                if (src->user_conf->ChapSecrets != NULL)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_options->user_conf->ChapSecrets),
                                                                       &(src->user_conf->ChapSecrets[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }
                }
                if (src->user_conf->AusDomain != NULL)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_options->user_conf->AusDomain),
                                                                       &(src->user_conf->AusDomain[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }
                }
                if (src->user_conf->AusDomain != NULL)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_options->user_conf->PapSecrets),
                                                                       &(src->user_conf->PapSecrets[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }
                }

                l_ppp_options->user_conf->IsFilePath = src->user_conf->IsFilePath;
            }
        }
    
        if (src->ppp_conf != NULL)
        {
            l_ppp_options->ppp_conf = 
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->ppp_conf)));
    
            if ( l_ppp_options->ppp_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->ppp_conf, src->ppp_conf, sizeof (*(l_ppp_options->ppp_conf)));                 
            }
        }
    
        if (src->ip_conf != NULL)
        {
            l_ppp_options->ip_conf = 
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->ip_conf)));
    
            if ( l_ppp_options->ip_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->ip_conf, src->ip_conf, sizeof (*(l_ppp_options->ip_conf)));                 
            }
        }
    
        if (src->app_conf != NULL)
        {
            l_ppp_options->app_conf = 
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->app_conf)));
    
            if ( l_ppp_options->app_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->app_conf, src->app_conf, sizeof (*(l_ppp_options->app_conf)));                 
            }
        }
           
        l_ppp_options->is_prefix_used = src->is_prefix_used;
        l_ppp_options->min_baudrate = src->min_baudrate;
        l_ppp_options->max_baudrate = src->max_baudrate;
        l_ppp_options->timeout = src->timeout;
    
        l_ppp_phone_nbs =
            NCM_SERVER_ALLOC(sizeof(*(l_ppp_phone_nbs)));
    
        if (l_ppp_phone_nbs == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
            l_status = NCM_STATUS_FAILURE;
            goto end;
        }
        else
        {
            uint32_t l_nb_phone_nb = src->phone_numbers->NbPhoneNumbers;

            l_ppp_phone_nbs->NbPhoneNumbers = l_nb_phone_nb;
            l_ppp_phone_nbs->PhoneNumber = 
                NCM_SERVER_ALLOC(l_nb_phone_nb * sizeof(char *));
    
            if (l_ppp_phone_nbs->PhoneNumber == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate phone numbers container."));
                l_ppp_phone_nbs->NbPhoneNumbers = 0U;
                l_status = NCM_STATUS_FAILURE;
                /* Don't go to end because l_ppp_phone_nbs needs to be assigned. */
            }
            else
            {
                uint32_t l_i = 0U;
                for (l_i = 0U; l_i < l_nb_phone_nb; l_i++)
                {
                    if ( src->phone_numbers->PhoneNumber[l_i] != NULL)
                    {
                        l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_phone_nbs->PhoneNumber[l_i]),
                                                                            src->phone_numbers->PhoneNumber[l_i]);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to allocate phone number."));
                            l_ppp_phone_nbs->NbPhoneNumbers = l_i;

                            l_i = l_nb_phone_nb; /* Exit loop*/
                        }
                    }
                }
            }
            /* It is compulsory to assign this pointer to make possible the free of the memory later. */
            l_ppp_options->phone_numbers = l_ppp_phone_nbs;  
        }
    }

end:
    *dest = l_ppp_options;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
void ncm_server_ppp_mutex_lock (void)
{
    NCM_LOG_FN_ENTRY("ncm_server_ppp_mutex_lock");
    NCM_COMMON_LOCK_MUTEX(&s_ncm_ppp_mutex,"s_ncm_ppp_mutex");
    NCM_LOG_FN_EXIT(NULL);
}
void ncm_server_ppp_mutex_unlock (void)
{
    NCM_LOG_FN_ENTRY("ncm_server_ppp_mutex_unlock");
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_ppp_mutex,"s_ncm_ppp_mutex");
    NCM_LOG_FN_EXIT(NULL);
}

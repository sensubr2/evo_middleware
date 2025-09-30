/*
   Copyright (c) NDS Limited 2012-2013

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
 * Contains functions that are used in iscdhcp.
 * These functions may or may not use dhcp wrapper structures.
 */

#include <iscdhcp_dhcp.h>
#include <iscdhcp_diag.h>
#include <sys/time.h>

#define ISC_CVT_BUF_MAX 1023

/****************************** external vars *************************************/
extern void start_renew6(void *input);
extern void start_rebind6(void *input);
extern void do_depref(void *input);
extern void do_expire(void *input);

/****************************** static vars *************************************/
static int s_c = 0UL ;

/****************************** static functions declarations *************************************/
static int is_terminate_value(unsigned long c);

static void iscdhcp_should_build_duid(struct data_string * duid,
        int stateless_val,
        bool * shouldbuild);

static void iscdhcp_fill_event(const struct client_state *cl_state,
        int                        family,
        DHCP_EventType_e           eventType,
        SYSTEM_STATUS              errorStatus,
        DHCP_Event_t              *event);

static void iscdhcp_clean_event(DHCP_Event_t *event);

static int32_t ischdcp_SU_if_conf_list_lookup(const void *data,
        const void *key);

static int iscdhcp_cl_clean(void);

static char * iscdhcp_extract_single_option_pretty(const struct option_cache *oc,
        const char *prettyBuffer,
        int Index,
        int *prettyLen);

static char * iscdhcp_extract_single_option(const struct option_cache *oc,
        const char *prettyBuffer,
        int Index,
        int *nInstances);

static SYSTEM_STATUS iscdhcp_fill_all_option_value_pretty(const struct option_cache *oc,
        const char *prettyBuffer,
        uint8_t * cl_opt_array,
        uint32_t cl_opt_array_size,
        uint32_t *cl_opt_array_needed_size);

static SYSTEM_STATUS iscdhcp_fill_one_option_value_pretty_in_array(
        const char * option_value,
        ptrdiff_t    value_size,
        uint8_t    * buffer,
        bool       * copy_allowed,
        uint32_t   * remained_space_in_buffer,
        uint32_t   * needed_buffer_size,
        uint32_t     instance_index);

static void iscdhcp_cl_release_API_return(
        char               * if_name,
        int                  family);
/****************************global vars ***************************************/
u_int16_t local_port6;
u_int16_t remote_port6;
u_int16_t local_port4;
u_int16_t remote_port4;

struct interface_info *s_dummy_v6_interface = NULL;

SYSTEMUTIL_THR_Mutex_t g_timeoutsListToken = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/******************************** Functions implementations ********************/
void iscdhcp_config_set_default_global_vars(
#ifdef DHCPv6
        int  * local_family_set,
#endif
        int * exit_mode,
        int * release_mode,
        int * no_dhclient_pid,
        int * no_dhclient_conf,
        int * no_dhclient_db,
        int * no_dhclient_script,
        char ** server,
        int * persist)
{

    /* Parameters to set */
#ifdef DHCPv6
    *local_family_set = 1;
#endif
    *exit_mode = 0;
    *release_mode = 0;
    *no_dhclient_pid = 1;
    *no_dhclient_conf = 1;
    *no_dhclient_db = 1;
    *no_dhclient_script = 1;
    *server = NULL;
    *persist = 1;

    /* Global vars to set */
    local_family = AF_INET;
#ifdef DHCP_TEST
    local_port = htons(65001);
#endif

    if (!local_port)
        local_port = htons(68U);

    no_daemon = 1;
    quiet = 0;
    onetry = 0;
    nowait = 1;

    path_dhclient_pid = NULL;
    no_pid_file = ISC_TRUE;

    path_dhclient_conf = _PATH_DHCLIENT_CONF;
    path_dhclient_db = NULL;
    path_dhclient_script = NULL;

    mockup_relay = NULL;

    interfaces_requested = -1;


    /* Env vars */
    client_env = NULL;
    client_env_count = 0;

    /* v6 */
#ifdef DHCPv6
    stateless = 0;
    wanted_ia_na = 1;
    wanted_ia_ta = 0;
    wanted_ia_pd = 0;
#endif
}

void iscdhcp_start_negociation_handler(void * container)
{
    DHCP_option_filter_t * ofilter_found = NULL;
    DHCP_params_container_t * cl_param_cont = (DHCP_params_container_t *)container;
    DHCP_InterfaceConfig_t * if_config = NULL;
    struct client_state *state_current = NULL;
    struct interface_info *tmp = NULL;
    struct interface_info *ip = NULL;
    bool found = false;
    bool shouldbuild = false;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_start_negociation_handler"));

    /*## Step 1 : Remove the timeout from the timeout list , so it wont be called again. ##*/
    cancel_timeout(iscdhcp_start_negociation_handler,
            container);

    /*## Step 2 : Update the Interface config to the global list ##*/
    /* Step 2.1 : Lookup for existing entry */
    (void)iscdhcp_lookup_if_conf(cl_param_cont->if_config,
            &if_config);

    /* Step 2.2 : Add a new entry or update the existing one in the dlist g_If_Conf_List */
    if(NULL != if_config)
    {
        (void)iscdhcp_update_if_conf(if_config,
                cl_param_cont->if_config);
    }
    else
    {
        (void)iscdhcp_add_if_conf(cl_param_cont->if_config);
    }

    /*## Step 3 : Make the opensource know about the interfaces configs ##*/
    /* See if we've seen an interface that matches this one. */
    for (tmp = interfaces; tmp; tmp = tmp->next)
    {
        if (!strncmp(tmp->name, cl_param_cont->if_config->interfaceName, sizeof(cl_param_cont->if_config->interfaceName)))
        {
            ISCDHCP_DIAG_LOG_INFO(("%s", tmp->name));
            found = true;
            break;
        }
    }

    if(false == found)
    {
        discover_interfaces(DISCOVER_RUNNING);
    }

    ISCDHCP_DIAG_LOG_INFO(("List of interfaces known by the open source :"));
    for (tmp = interfaces; tmp; tmp = tmp->next)
    {
        if((NULL != tmp)
                && (NULL != tmp->name))
        {
            ISCDHCP_DIAG_LOG_INFO(("%s",tmp->name));
        }
        /* Get the interface matching in the open source */
        if (!strncmp(tmp->name,
                    cl_param_cont->if_config->interfaceName,
                    sizeof(cl_param_cont->if_config->interfaceName)))
        {
            ip = tmp;
        }
    }

    /*## Step 4 : the default duid may need to be recreate as it is a different one for v6 stateful or v6 stateless (not used in v4) ##*/
    if (AF_INET6 == cl_param_cont->family)
    {
        /*
         * There is an assumption here that v6 stateful and v6 stateless wont be used at the same time.
         */
        if(1 == cl_param_cont->stateless)
        {
            stateless = 1;
        }
        else
        {
            stateless = 0;
        }

        iscdhcp_should_build_duid(&default_duid,
                cl_param_cont->stateless,
                &shouldbuild);

        if(true == shouldbuild)
        {
            data_string_forget(&default_duid, MDL);
            form_duid(&default_duid, MDL);
            (void)write_duid(&default_duid);
            ISCDHCP_DIAG_LOG_INFO(("duid was build"));
        }
    }

    /*## Step 5 : Look for client, create or update it with config##*/
    iscdhcp_client_update(ip,
            cl_param_cont->family,
            cl_param_cont->client_config,
            &state_current);

    /*## Step 6 : Look for filter that matches interface/family and link the interface to it ##*/
    (void)iscdhcp_ofilter_get(cl_param_cont->if_name,
            cl_param_cont->family,
            &ofilter_found);
    if(NULL != ofilter_found)
    {
        ofilter_found->ip = ip;
    }

    /*## Step 7 : Start the negociation ##*/
    /*
     * Launch the negociation process.
     */
    if(NULL != state_current)
    {
        if (AF_INET == cl_param_cont->family)
        {
            state_reboot(state_current);
        }
#ifdef DHCPv6
        else if (AF_INET6 == cl_param_cont->family)
        {
            if (1 == cl_param_cont->stateless)
            {
                start_info_request6(state_current);
            }
            else if ((state_current->active_lease != NULL)
                    && (!state_current->active_lease->released))
            {
                start_confirm6(state_current);
            }
            else
            {
                start_init6(state_current);
            }
        }
#endif
        else
        {
            ISCDHCP_DIAG_LOG_ERROR(("Unsupported family."));
        }
    }
    else
    {
        ISCDHCP_DIAG_LOG_ERROR(("Client is NULL : cannot proceed"));
    }

    /*## Step 8 : Free the container and its content##*/
    (void)DHCP_destroy_container(&cl_param_cont);

    ISCDHCP_DIAG_LOG_FN_EXIT(0);
    return;
}

void iscdhcp_release_handler(void * container)
{
    DHCP_params_container_t * cl_param_cont = (DHCP_params_container_t *)container;
    struct interface_info *ip = NULL;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_release_handler"));

    /*## Step 1 : Remove the timeout from the timeout list , so it wont be called again. ##*/
    cancel_timeout(iscdhcp_release_handler,
            container);

    /*## Step 2 : Update the Interface config to the global list ##*/
    (void)iscdhcp_remove_if_conf(cl_param_cont->if_config);

    /*## Step 3 : Get the interface in the open source interfaces list ##*/
    /* See if we've seen an interface that matches this one. */
    for (ip = interfaces; ip; ip = ip->next)
    {
        if (!strncmp(ip->name, cl_param_cont->if_config->interfaceName, sizeof(cl_param_cont->if_config->interfaceName)))
        {
            ISCDHCP_DIAG_LOG_INFO(("\"%s\" has been found.", ip->name));
            break;
        }
    }

    /*## Step 4 : Release what was negociated ##*/
    /*
     * Launch the release process.
     */
    if(NULL != ip)
    {
        if(AF_INET == cl_param_cont->family)
        {
            if (ip -> client -> active &&
                ip -> client -> active -> expiry > cur_time) {
                ISCDHCP_DIAG_LOG_INFO(("do_release"));
                do_release(ip -> client);
            }
            else
            {
                /* Cancel any timeouts. */
	            cancel_timeout (state_bound, ip -> client);
            	cancel_timeout (send_discover, ip -> client);
            	cancel_timeout (state_init, ip -> client);
            	cancel_timeout (send_request, ip -> client);
            	cancel_timeout (state_reboot, ip -> client);
            	ip -> client -> state = S_STOPPED;
            }

            /* API client can go on */
            iscdhcp_cl_release(ip->client,
                    AF_INET,
                    MDL);
        }
#ifdef DHCPv6
        else if(AF_INET6 == cl_param_cont->family)
        {
            if(0 == stateless)
            {
                ISCDHCP_DIAG_LOG_INFO(("start_release6"));

                /* release in v6 is asynchronous
                 * as we have to wait for a reply from the server.
                 * iscdhcp_cl_release() is called in reply_handler().
                 */
                cancel_timeout(start_renew6, ip->client6);
                cancel_timeout(start_rebind6, ip->client6);
                cancel_timeout(do_depref, ip->client6);
                cancel_timeout(do_expire, ip->client6);

                start_release6(ip->client6);
            }
            else
            {

                ISCDHCP_DIAG_LOG_INFO(("start_release6_stateless"));

                /*
                 * Special release for v6 stateless, dont send any request,
                 * just reinitialize the client.
                 */
                iscdhcp_start_release6_stateless(ip->client6);
            }
        }
#endif
        else
        {
            /* Should never be reached */
            ISCDHCP_DIAG_LOG_ERROR(("Unsupported family: %u", cl_param_cont->family));

            /* API client can go on */
            iscdhcp_cl_release(ip->client,
                    cl_param_cont->family,
                    MDL);
        }
    }
    else
    {
        ISCDHCP_DIAG_LOG_ERROR(("No interface \"%s\" found", cl_param_cont->if_config->interfaceName));

        /* API client can go on */
        iscdhcp_cl_release_API_return(
                cl_param_cont->if_config->interfaceName,
                cl_param_cont->family);
    }

    /*## Step 5 : Free the container and its content##*/
    (void)DHCP_destroy_container(&cl_param_cont);

    ISCDHCP_DIAG_LOG_FN_EXIT(0);
    return;
}

void iscdhcp_get_option_handler(void * container)
{
    DHCP_params_container_t * cl_param_cont = (DHCP_params_container_t *)container;
    DHCP_Option_t * dhcp_option = cl_param_cont->option;
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    struct interface_info *ip = NULL;
    bool found = false;
    struct universe *lUniverse = NULL;
    struct client_state * client = NULL;
    struct option_state *ost = NULL;
    char *b = NULL;
    uint32_t i;
    struct option_cache *oc = NULL;
    char *single_option = NULL;
    int option_size = -1;
    char l_addr[INET6_ADDRSTRLEN] = "";


    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_get_option_handler"));

    /*## Step 1 : Remove the timeout from the timeout list , so it wont be called again. ##*/
    cancel_timeout(iscdhcp_get_option_handler,
            container);

    /*## Step 2 : Get the interface in the open source interfaces list ##*/
    for (ip = interfaces; ip; ip = ip->next)
    {
        if (0 == strncmp(cl_param_cont->if_name, ip->name, sizeof(cl_param_cont->if_name)))
        {
            ISCDHCP_DIAG_LOG_INFO(("interface %s was found", (cl_param_cont->if_name)));
            found = true;
            break;
        }
    }

    if(false == found)
    {
        ISCDHCP_DIAG_LOG_INFO(("%s is not a valid interface", cl_param_cont->if_name));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        goto end;
    }

    /*## Step 3 : Get the information  ##*/
    if (AF_INET == cl_param_cont->family)
    {
        uint8_t authorized_options[] = {
            DHO_SUBNET_MASK,
            DHO_ROUTERS,
            DHO_TIME_SERVERS,
            DHO_DOMAIN_NAME_SERVERS,
            DHO_HOST_NAME,
            DHO_DOMAIN_NAME,
            DHO_BROADCAST_ADDRESS,
            DHO_DHCP_REQUESTED_ADDRESS};

        found = false;
        for (i = 0; i < (sizeof(authorized_options)/sizeof(authorized_options[0])); i++)
        {
            if (dhcp_option->option_code == authorized_options[i])
            {
                found = true;
                break;
            }
        }

        if(false == found)
        {
            ISCDHCP_DIAG_LOG_ERROR(("parameter %u cannot be used here", dhcp_option->option_code));
            ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            goto end;
        }

        lUniverse = &dhcp_universe;
        client = ip->client;
        /* Check if a active client lease is available. */
        if (NULL == client->active)
        {
            ISCDHCP_DIAG_LOG_ERROR(("Active lease is NULL for v4 client"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        /*
         * If we're bound and the lease has already expired,
         * don't return any value.
         */
        if ((client -> state == S_REBOOTING) &&
            (cur_time > client -> active -> expiry))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Client is S_REBOOTING and the lease has expired (%li > %li).",
                        cur_time, client -> active -> expiry));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        /* If we're not yet bound, don't return any value. */
        if ((client -> state != S_REBOOTING) &&
            (client -> state != S_BOUND) &&
            (client -> state != S_RENEWING) &&
            (client -> state != S_REBINDING))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Wrong client state %u ( != (%u,%u,%u,%u)).",
                        client -> state, S_REBOOTING, S_BOUND, S_RENEWING, S_REBINDING));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        ost = client->active->options;
        switch (dhcp_option->option_code)
        {
            case DHO_DHCP_REQUESTED_ADDRESS:
            {
                (void)inet_ntop(AF_INET,
                        client->active->address.iabuf,
                        l_addr,
                        sizeof(l_addr));
                if (dhcp_option->maxSize < (strlen(l_addr)+1))
                {
                    ISCDHCP_DIAG_LOG_ERROR(("length of given buffer for option storage is too short: %u < %u", dhcp_option->maxSize, (strlen(l_addr)+1)));
                    ret_status = DHCP_STATUS_ERR_OVERFLOW;
                }
                else
                {
                    (void)strncpy(&(((char *)(dhcp_option->option_content))[1]),
                            l_addr,
                            (dhcp_option->maxSize - 1U));
                    ((uint8_t *)(dhcp_option->option_content))[0] = strlen(l_addr);
                    ISCDHCP_DIAG_LOG_INFO(("Options : %s", (&(((char *)(dhcp_option->option_content))[1]))));
                    ISCDHCP_DIAG_LOG_INFO(("Instances : 1, index : 0, length : %d", ((uint8_t *)(dhcp_option->option_content))[0] ));
                }
                goto end;
            }

            default:
                goto lookup;
        }
    }
#ifdef DHCPv6
    else if (AF_INET6 == cl_param_cont->family)
    {
        uint8_t authorized_options[] = {
            D6O_IAADDR,
            D6O_NAME_SERVERS,
            D6O_DOMAIN_SEARCH,
            D6O_SNTP_SERVERS};

        found = false;
        for (i = 0; i < (sizeof(authorized_options)/sizeof(authorized_options[0])); i++)
        {
            if (dhcp_option->option_code == authorized_options[i])
            {
                found = true;
                break;
            }
        }

        if(false == found)
        {
            ISCDHCP_DIAG_LOG_ERROR(("parameter %u cannot be used here", dhcp_option->option_code));
            ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            goto end;
        }

        lUniverse = &dhcpv6_universe;
        client = ip->client6;
        /* Check if there is an active lease (active_lease != NULL) */
        if (!active_prefix(client))
        {
            ISCDHCP_DIAG_LOG_ERROR(("No active lease for v6 client"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        if (((client -> state != S_REBOOTING) &&
             (client -> state != S_BOUND) &&
             (client -> state != S_RENEWING) &&
             (client -> state != S_REBINDING)) ||
            (ISC_TRUE==client->active_lease->released))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Wrong client state %u ( != (%u,%u,%u,%u)) or lease has been released (\"%s\").",
                        client -> state,
                        S_REBOOTING, S_BOUND, S_RENEWING, S_REBINDING,
                        (ISC_TRUE==client->active_lease->released?"true":"false")));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        ost = client->active_lease->options;
        switch (dhcp_option->option_code)
        {
            case D6O_IAADDR:
            {
                /*
                 * If bindings is NULL we probably are in stateless mode, so there is no IP address values.
                 * So API user should not ask for it.
                 */
                if (NULL != client->active_lease->bindings)
                {
                    if (client->active_lease->bindings->addrs->flags & DHC6_ADDR_EXPIRED)
                    {
                        ISCDHCP_DIAG_LOG_ERROR(("The address has expired."));
                        ret_status = DHCP_STATUS_ERR_INTERNAL;
                    }
                    else
                    {
                        (void)inet_ntop(AF_INET6,
                                client->active_lease->bindings->addrs->address.iabuf,
                                l_addr,
                                sizeof(l_addr));
                        if (dhcp_option->maxSize < (strlen(l_addr)+1))
                        {
                            ISCDHCP_DIAG_LOG_ERROR(("length of given buffer for option storage is too short: %u < %u", dhcp_option->maxSize, (strlen(l_addr) + 1)));
                            ret_status = DHCP_STATUS_ERR_OVERFLOW;
                        }
                        else
                        {
                            (void)strncpy(&(((char *)(dhcp_option->option_content))[1]),
                                    l_addr,
                                    (dhcp_option->maxSize - 1U));
                            ((uint8_t *)(dhcp_option->option_content))[0] = strlen(l_addr);
                            ISCDHCP_DIAG_LOG_INFO(("Options : %s", (&(((char *)(dhcp_option->option_content))[1]))));
                            ISCDHCP_DIAG_LOG_INFO(("Instances : 1, index : 0, length : %d", ((uint8_t *)(dhcp_option->option_content))[0] ));
                        }
                    }
                }
                else
                {
                    /* IP address should not be asked here as we are in stateless */
                    ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
                }
                goto end;
            }

            default:
                goto lookup;
        }
    }
#endif
    else
    {
        ISCDHCP_DIAG_LOG_ERROR(("Unsupported family"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        goto end;
    }

lookup:
    oc = lookup_option(lUniverse,
            ost,
            dhcp_option->option_code);
    if (NULL == oc)
    {
        ISCDHCP_DIAG_LOG_ERROR(("option %d not found", dhcp_option->option_code));
        ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
        goto end;
    }

    /* option length might be null */
    if (0U < oc->data.len)
    {

        /* Get all instances of the option in a human readable string */
        b = (char *)pretty_print_option(oc->option,
                oc->data.data,
                oc->data.len,
                1,
                0);
        if (0 == strcmp(b, "<error>"))
        {
            ISCDHCP_DIAG_LOG_ERROR(("cannot format option"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        /* Get instance of option and its size and "Index", in pretty print */
            single_option = iscdhcp_extract_single_option_pretty(oc,
                    (const char *)b,
                    dhcp_option->Index,
                    &option_size);

        if (NULL == single_option)
        {
            ISCDHCP_DIAG_LOG_WARN(("Cannot extract single option"));
            ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
            goto end;
        }

        /* Returned buffer contains data of length data.len + length (1 byte) */
        if ((option_size + 1) > dhcp_option->maxSize)
        {
            ISCDHCP_DIAG_LOG_ERROR(("length of given buffer for option storage is too short: %u < %u", dhcp_option->maxSize, (option_size + 1)));
            ret_status = DHCP_STATUS_ERR_OVERFLOW;
            goto end;
        }

        /* TODO: code the length on 32 bits */
        ((uint8_t *)(dhcp_option->option_content))[0] = option_size;

        (void)strncpy(&((char *)(dhcp_option->option_content))[1],
                single_option,
                option_size);
    }
    else
    {
        /* advise user that length is null */
        if (dhcp_option->maxSize > 1)
        {
            ((uint8_t *)(dhcp_option->option_content))[0] = 0U;
        }
        if (dhcp_option->maxSize > 2)
        {
            ((uint8_t *)(dhcp_option->option_content))[1] = 0U;
        }

    }

end:

    /*## Step 4 : Update return status and release semaphore ##*/
    *(dhcp_option->errorStatus) = ret_status;

    /*
     * This semaphore has a short lifetime and should not be used elsewhere than here.
     */
    if(0 != sem_post(dhcp_option->getoption_sem))
    {
        ISCDHCP_DIAG_LOG_ERROR(("sem_post on getoption sem failed (errno : %d)",errno));
    }

    /*## Step 5 : Free the container and its content ##*/
    (void)DHCP_destroy_container(&cl_param_cont);

    ISCDHCP_DIAG_LOG_FN_EXIT(0);
    return;
}

void iscdhcp_get_all_option_handler(void *container)
{
    DHCP_params_container_t * cl_param_cont = (DHCP_params_container_t *)container;
    DHCP_Option_t * dhcp_option = cl_param_cont->option;
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    struct interface_info *ip = NULL;
    bool found = false;
    struct universe *lUniverse = NULL;
    struct client_state * client = NULL;
    struct option_state *ost = NULL;
    char *b = NULL;
    uint32_t i = 0U, l_cl_opt_max_nb = dhcp_option->maxSize;
    struct option_cache *oc = NULL;
    char l_addr[INET6_ADDRSTRLEN] = "";

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_get_all_option_handler"));

    /*## Step 1 : Remove the timeout from the timeout list , so it wont be called again. ##*/
    cancel_timeout( iscdhcp_get_all_option_handler,
                    container);

    /*## Step 2 : Get the interface in the open source interfaces list ##*/
    for (ip = interfaces; ip; ip = ip->next)
    {
        if (0 == strncmp(cl_param_cont->if_name, ip->name, sizeof(cl_param_cont->if_name)))
        {
            ISCDHCP_DIAG_LOG_INFO(("interface %s was found", (cl_param_cont->if_name)));
            found = true;
            break;
        }
    }

    if(false == found)
    {
        ISCDHCP_DIAG_LOG_INFO(("%s is not a valid interface", cl_param_cont->if_name));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        goto end;
    }

    /*## Step 3 : Get the information  ##*/
    if (AF_INET == cl_param_cont->family)
    {
        uint8_t authorized_options[] = {
            DHO_SUBNET_MASK,
            DHO_ROUTERS,
            DHO_TIME_SERVERS,
            DHO_DOMAIN_NAME_SERVERS,
            DHO_HOST_NAME,
            DHO_DOMAIN_NAME,
            DHO_BROADCAST_ADDRESS,
            DHO_DHCP_REQUESTED_ADDRESS};

        found = false;
        for (i = 0; i < (sizeof(authorized_options)/sizeof(authorized_options[0])); i++)
        {
            if (dhcp_option->option_code == authorized_options[i])
            {
                found = true;
                break;
            }
        }

        if(false == found)
        {
            ISCDHCP_DIAG_LOG_ERROR(("Parameter %u cannot be used here",dhcp_option->option_code));
            ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            goto end;
        }

        lUniverse = &dhcp_universe;
        client = ip->client;
        /* Check if a active client lease is available. */
        if (NULL == client->active)
        {
            ISCDHCP_DIAG_LOG_ERROR(("Active lease is NULL for v4 client"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        /*
         * If we're bound and the lease has already expired,
         * don't return any value.
         */
        if ((client -> state == S_REBOOTING) &&
            (cur_time > client -> active -> expiry))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Client is S_REBOOTING and the lease has expired (%li > %li).",
                        cur_time, client -> active -> expiry));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        /* If we're not yet bound, don't return any value. */
        if ((client -> state != S_REBOOTING) &&
            (client -> state != S_BOUND) &&
            (client -> state != S_RENEWING) &&
            (client -> state != S_REBINDING))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Wrong client state %u ( != (%u,%u,%u,%u)).",
                        client -> state, S_REBOOTING, S_BOUND, S_RENEWING, S_REBINDING));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        ost = client->active->options;
        switch (dhcp_option->option_code)
        {
            case DHO_DHCP_REQUESTED_ADDRESS:
            {
                (void)inet_ntop(AF_INET,
                        client->active->address.iabuf,
                        l_addr,
                        sizeof(l_addr));
                (*dhcp_option->nbRequestedBytes) = (strlen(l_addr)+1);
                if (l_cl_opt_max_nb < (*dhcp_option->nbRequestedBytes))
                {
                    ISCDHCP_DIAG_LOG_ERROR(("length of given buffer for option storage is too short: %u < %u", l_cl_opt_max_nb, (*dhcp_option->nbRequestedBytes)));
                    ret_status = DHCP_STATUS_ERR_OVERFLOW;
                }
                else
                {
                    (void)strncpy(&(((char *)(dhcp_option->option_content))[1]),
                            l_addr,
                            (dhcp_option->maxSize - 1U));
                    ((uint8_t *)(dhcp_option->option_content))[0] = strlen(l_addr);
                    ISCDHCP_DIAG_LOG_INFO(("Options : %s", (&(((char *)(dhcp_option->option_content))[1]))));
                    ISCDHCP_DIAG_LOG_INFO(("Instances : 1, index : 0, length : %d", ((uint8_t *)(dhcp_option->option_content))[0] ));
                }
                goto end;
                break;
            }
            default:
            {
                goto lookup;
                break;
            }
        }
    }
#ifdef DHCPv6
    else if (AF_INET6 == cl_param_cont->family)
    {
        uint8_t authorized_options[] = {
            D6O_IAADDR,
            D6O_NAME_SERVERS,
            D6O_DOMAIN_SEARCH,
            D6O_SNTP_SERVERS};

        found = false;
        for (i = 0; i < (sizeof(authorized_options)/sizeof(authorized_options[0])); i++)
        {
            if (dhcp_option->option_code == authorized_options[i])
            {
                found = true;
                break;
            }
        }

        if(false == found)
        {
            ISCDHCP_DIAG_LOG_ERROR(("Parameter %u cannot be used here",dhcp_option->option_code));
            ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            goto end;
        }

        lUniverse = &dhcpv6_universe;
        client = ip->client6;
        /* Check if there is a active lease (active_lease != NULL) */
        if (!active_prefix(client))
        {
            ISCDHCP_DIAG_LOG_ERROR(("No active lease for v6 client"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }
        if (((client -> state != S_REBOOTING) &&
             (client -> state != S_BOUND) &&
             (client -> state != S_RENEWING) &&
             (client -> state != S_REBINDING)) ||
            (ISC_TRUE==client->active_lease->released))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Wrong client state %u ( != (%u,%u,%u,%u)) or lease has been released (\"%s\").",
                        client -> state,
                        S_REBOOTING, S_BOUND, S_RENEWING, S_REBINDING,
                        (ISC_TRUE==client->active_lease->released?"true":"false")));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        ost = client->active_lease->options;
        switch (dhcp_option->option_code)
        {
            case D6O_IAADDR:
            {
                /*
                 * If bindings is NULL we probably are in stateless mode, so there is no IP address values.
                 * So API user should not ask for it.
                 */
                if (NULL != client->active_lease->bindings)
                {
                    if (client->active_lease->bindings->addrs->flags & DHC6_ADDR_EXPIRED)
                    {
                        ISCDHCP_DIAG_LOG_ERROR(("The address has expired."));
                        ret_status = DHCP_STATUS_ERR_INTERNAL;
                    }
                    else
                    {
                        (void)inet_ntop(AF_INET6,
                                client->active_lease->bindings->addrs->address.iabuf,
                                l_addr,
                                sizeof(l_addr));
                        (*dhcp_option->nbRequestedBytes) = (strlen(l_addr)+1);
                        if (l_cl_opt_max_nb < (*dhcp_option->nbRequestedBytes))
                        {
                            ISCDHCP_DIAG_LOG_INFO(("length of given buffer for option storage is too short: %u < %u", l_cl_opt_max_nb, (*dhcp_option->nbRequestedBytes)));
                            ret_status = DHCP_STATUS_ERR_OVERFLOW;
                        }
                        else
                        {
                            (void)strncpy(&(((char *)(dhcp_option->option_content))[1]),
                                    l_addr,
                                    (dhcp_option->maxSize - 1U));
                            ((uint8_t *)(dhcp_option->option_content))[0] = strlen(l_addr);
                            ISCDHCP_DIAG_LOG_INFO(("Options : %s", (&(((char *)(dhcp_option->option_content))[1]))));
                            ISCDHCP_DIAG_LOG_INFO(("Instances : 1, index : 0, length : %d", ((uint8_t *)(dhcp_option->option_content))[0] ));
                        }
                    }
                }
                else
                {
                    /*
                     * IP address should not be asked here as we are in stateless
                     * or the address has expired.
                     */
                    ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
                }
                goto end;
                break;
            }
            default:
            {
                goto lookup;
                break;
            }
        }
    }
#endif
    else
    {
        ISCDHCP_DIAG_LOG_ERROR(("Unsupported family"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        goto end;
    }

lookup:
    oc = lookup_option(lUniverse,
            ost,
            dhcp_option->option_code);
    if (NULL == oc)
    {
        ISCDHCP_DIAG_LOG_ERROR(("option %d not found", dhcp_option->option_code));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
        goto end;
    }

    /* option length might be null */
    if (0U < oc->data.len)
    {
        /* Get all instances of the option in a human readable string */
        b = (char *)pretty_print_option(oc->option,
                oc->data.data,
                oc->data.len,
                1,
                0);
        if (0 == strcmp(b, "<error>"))
        {
            ISCDHCP_DIAG_LOG_ERROR(("cannot format option"));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        ISCDHCP_DIAG_LOG_INFO(("Options : %d", dhcp_option->option_code));
        ret_status = iscdhcp_fill_all_option_value_pretty(  oc,
                                                            (const char *)b,
                                                            dhcp_option->option_content,
                                                            dhcp_option->maxSize,
                                                            dhcp_option->nbRequestedBytes);
    }
    else
    {
        /* advise user that length is null */
        if (dhcp_option->maxSize > 1)
        {
            ((uint8_t *)(dhcp_option->option_content))[0] = 0U;
        }
        if (dhcp_option->maxSize > 2)
        {
            ((uint8_t *)(dhcp_option->option_content))[1] = 0U;
        }
        (*dhcp_option->nbRequestedBytes) = 0U;
    }


end:

    /*## Step 4 : Update return status and release semaphore ##*/
    *(dhcp_option->errorStatus) = ret_status;

    /*
     * This semaphore has a short lifetime and should not be used elsewhere than here.
     */
    if(0 != sem_post(dhcp_option->getoption_sem))
    {
        ISCDHCP_DIAG_LOG_ERROR(("sem_post on getoption sem failed (errno : %d)",errno));
    }

    /*## Step 5 : Free the container and its content ##*/
    (void)DHCP_destroy_container(&cl_param_cont);

    ISCDHCP_DIAG_LOG_FN_EXIT(0);
    return;
}

void iscdhcp_wakeup_dispatch(void)
{
    unsigned long c = 0U;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("wakeup_dispatch");

    c = (1 << 16 & (s_c ++ % (1 << 16)));

    ret = write(dispatch_write_fd, &c, 4);
    if (ret != 4)
    {
        ISCDHCP_DIAG_LOG_ERROR(("Failed to write in dispatch fifo %s", strerror(errno)));
    }

    return ;
}

void iscdhcp_read_dispatch_fd(fd_set * r,
        isc_result_t * result)
{
    char buf[4];
    ssize_t ret = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_read_dispatch_fd");

    if (FD_ISSET(dispatch_read_fd, r))
    {
        if (4 != (ret = read(dispatch_read_fd, buf, 4)))
        {
            ISCDHCP_DIAG_LOG_ERROR(("Cannot read dhcp service fd, ret = %d\n", ret));
            *result = ISC_R_UNEXPECTED;
            goto end;
        }
        else if (is_terminate_value(*(unsigned long*)&buf[0]) == 1)
        {
            ISCDHCP_DIAG_LOG_INFO(("terminate the dispatcher"));
            *result = ISC_R_TASKDONE;
            goto end;
        }
        else
        {
            /* Misra */
        }
    }
    *result = ISC_R_SUCCESS;

end:
    return;
}

void iscdhcp_add_read_dispatch_fd_to_set(fd_set * r,
        int * max)
{
    DIAG_DECLARE_FUNCTION("iscdhcp_add_read_dispatch_fd_to_set");

    FD_SET(dispatch_read_fd, r);
    if (dispatch_read_fd > *max)
    {
        *max = dispatch_read_fd ;
    }
}

#ifdef DHCPv6
int iscdhcp_if_readsocket6(omapi_object_t *h)
{
    struct interface_info *ip;

    DIAG_DECLARE_FUNCTION("iscdhcp_if_readsocket6");

    if (h -> type != dhcp_type_interface)
        return -1;
    ip = (struct interface_info *)h;
    return ip -> v6fdesc;
}

void iscdhcp_if_dummy_v6_add(int * setup_dummy_v6_flag,
        int   state)
{
    int setup_dummy_v6 = *setup_dummy_v6_flag;
    isc_result_t status = ISC_R_SUCCESS;
    struct interface_info *tmp = NULL;

    DIAG_DECLARE_FUNCTION("iscdhcp_if_dummy_v6_add");

    if((NULL != interfaces)
            && (!setup_dummy_v6))
    {
        ISCDHCP_DIAG_LOG_INFO(("Register once and for all, one handler on one v6 fd on the first interface we found "));

        setup_dummy_v6 = 1;

        /* Only register one dummy interface for V6, since they all
         * use the same socket.  XXX: This has some messy side
         * effects if we start dynamically adding and removing
         * interfaces, but we're well beyond that point in terms of
         * mess.
         */
        status = interface_allocate(&tmp,
                MDL);
        if (status != ISC_R_SUCCESS)
        {
            ISCDHCP_DIAG_LOG_FATAL(("Error allocating interface %s: %s",
                        "dummy v6 interface", isc_result_totext(status)));
        }
        /* Temporarily use an existing interface name (required in if_register6)*/
        if (interfaces)
        {
            strcpy(tmp->name,
                    interfaces->name);
        }

        /* Set sockets */
        if ((state == DISCOVER_SERVER) ||
                (state == DISCOVER_RELAY))
        {
            if_register6(tmp,
                    1);
        }
        else
        {
            if_register6(tmp,
                    0);
        }

        (void)strcpy(tmp->name,
                "__dummy__");

        ISCDHCP_DIAG_LOG_INFO(("registering as io object %s %p, socket %d\n",
                    tmp->name,
                    tmp,
                    iscdhcp_if_readsocket6((omapi_object_t *)tmp)));

        status = omapi_register_io_object((omapi_object_t *)tmp,
                iscdhcp_if_readsocket6,
                0,
                got_one_v6,
                0,
                0);
        if (status != ISC_R_SUCCESS)
        {
            ISCDHCP_DIAG_LOG_FATAL(("Can't register I/O handle for %s: %s\n",
                        "dummy v6 interface", isc_result_totext(status)));
        }

        interface_reference(&s_dummy_v6_interface,
                tmp,
                MDL);
        interface_dereference(&tmp,
                MDL);
    }

    *setup_dummy_v6_flag = setup_dummy_v6;
}

void iscdhcp_dhcpv6_client_unassignments(void)
{
    clientid_option = NULL;
    elapsed_option = NULL;
    ia_na_option = NULL;
    ia_ta_option = NULL;
    ia_pd_option = NULL;
    iaaddr_option = NULL;
    iaprefix_option = NULL;
    oro_option = NULL;
    irt_option = NULL;
}

void iscdhcp_start_release6_stateless(struct client_state *client)
{
    /* Cancel any pending transmissions */
    cancel_timeout(do_confirm6, client);
    cancel_timeout(do_select6, client);
    cancel_timeout(do_refresh6, client);
    cancel_timeout(do_release6, client);

    cancel_timeout(start_renew6, client);
    cancel_timeout(start_rebind6, client);
    cancel_timeout(do_depref, client);
    cancel_timeout(do_expire, client);

    client->state = S_STOPPED;

    iscdhcp_cl_release(client,
            AF_INET6,
            MDL);

    dhc6_lease_destroy(&client->active_lease, MDL);
    client->active_lease = NULL;
}
#endif

int iscdhcp_add_if_conf(const DHCP_InterfaceConfig_t * if_config)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    DHCP_InterfaceConfig_t * if_config_new = NULL;
    DHCP_InterfaceConfig_t * if_config_old = NULL;
    int ret = -1;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_add_if_conf"));

    ret = iscdhcp_copy_if_conf(if_config,
            &if_config_new);
    if(0 != ret)
    {
        ISCDHCP_DIAG_LOG_ERROR(("Cannot copy the if config struct"));
        goto end;
    }

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find(g_If_Conf_List,
            if_config_new,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)ischdcp_SU_if_conf_list_lookup);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        ISCDHCP_DIAG_LOG_INFO(("There is already a if_conf object matching the interface/family criteria : removing the old one"));

        (void)SYSTEMUTIL_DLIST_Remove(g_If_Conf_List,
                l_node);

        if_config_old = SYSTEMUTIL_DLIST_NodeGet(l_node);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);

        (void)DHCP_destroy_if_config(&if_config_old);
    }

    /* Create node with data */
    l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    l_status = SYSTEMUTIL_DLIST_NodeCreate(&l_node,
            g_DHCP_context,
            if_config_new);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed with status : %#x",l_status));
        goto end;
    }

    /* Append created node to the global list */
    l_status =  SYSTEMUTIL_DLIST_Append(g_If_Conf_List,
            l_node);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        ISCDHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed with status : %#x",l_status));
        goto end;
    }

end:

    if(-1 == ret)
    {
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
        {
            (void)SYSTEMUTIL_DLIST_Remove(g_If_Conf_List,
                    l_node);

            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        }
    }

    return ret;
}

/*
 * To be used when the open source is destroying
 */
int iscdhcp_remove_if_conf(const DHCP_InterfaceConfig_t * if_config_to_remove)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    int ret = -1;
    DHCP_InterfaceConfig_t * if_config_int = NULL;

    DIAG_DECLARE_FUNCTION("iscdhcp_remove_if_conf");

    if(NULL != if_config_to_remove)
    {
        /* Find node in the list */
        l_node = SYSTEMUTIL_DLIST_Find(g_If_Conf_List,
                if_config_to_remove,
                (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)ischdcp_SU_if_conf_list_lookup);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_node)
        {
            goto end;
        }

        /* remove node from the list */
        l_status = SYSTEMUTIL_DLIST_Remove(g_If_Conf_List,
                l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto end;
        }

        /* Extract the data from node */
        if_config_int = SYSTEMUTIL_DLIST_NodeGet(l_node);

        /* Destroy node */
        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto end;
        }

        if(NULL != if_config_int)
        {
            (void)DHCP_CTX_free(if_config_int);
            if_config_int = NULL;
        }

        ret = 0;
    }

end:

    return ret;
}

int iscdhcp_update_if_conf(const DHCP_InterfaceConfig_t * if_config_new,
        const DHCP_InterfaceConfig_t * if_config_ref)
{
    /*
     * TODO : to be implemented.
     */
    return 0;
}

int iscdhcp_lookup_if_conf(const DHCP_InterfaceConfig_t * if_config,
        DHCP_InterfaceConfig_t ** if_config_found)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DIAG_DECLARE_FUNCTION("iscdhcp_lookup_if_conf");

    *if_config_found = NULL;

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find(g_If_Conf_List,
            if_config,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)ischdcp_SU_if_conf_list_lookup);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        *if_config_found = SYSTEMUTIL_DLIST_NodeGet(l_node);
    }

    return 0;
}

int iscdhcp_copy_if_conf(const DHCP_InterfaceConfig_t * if_config,
        DHCP_InterfaceConfig_t      ** if_config_new)
{
    DHCP_InterfaceConfig_t * if_config_new_int = NULL;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_copy_if_conf");

    if(NULL != if_config_new)
    {
        /* Allocate new DHCP_InterfaceConfig_t struct */
        if_config_new_int = DHCP_CTX_malloc(sizeof(DHCP_InterfaceConfig_t));
        if(NULL == if_config_new_int)
        {
            goto end;
        }
        (void)memset(if_config_new_int,
                0,
                sizeof(DHCP_InterfaceConfig_t));

        /* Copy the data from api client given struct to internal struct*/
        (void)memcpy(if_config_new_int,
                if_config,
                sizeof(DHCP_InterfaceConfig_t));

        /* Give back the pointer of the new struct */
        *if_config_new = if_config_new_int;

        ret = 0;
    }

end:

    if(0 != ret)
    {
        if(NULL != if_config_new_int)
        {
            (void)DHCP_CTX_free(if_config_new_int);
            if_config_new_int = NULL;
        }
    }

    return ret;
}

int iscdhcp_scan_interfaces(int state,
        int ir)
{
    struct interface_info *tmp = NULL;
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    SYSTEMUTIL_DLIST_Count_t lNbIf = 0U;
    int ret = -1;
    int i = -1;
    DHCP_InterfaceConfig_t * if_config = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_scan_interfaces"));

    l_status = SYSTEMUTIL_DLIST_Count(g_If_Conf_List,
            &lNbIf);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_FATAL(("failed to get the number of interfaces"));
        goto end;
    }

    ISCDHCP_DIAG_LOG_INFO(("Get the new interfaces into the main interface list"));
    ISCDHCP_DIAG_LOG_INFO(("Number of interfaces found: %d",lNbIf));

    if (lNbIf > 0)
    {
        l_node = SYSTEMUTIL_DLIST_First(g_If_Conf_List);
        for (i = 0; i < lNbIf; i++)
        {
            /* Check if node is valid */
            if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_node)
            {
                ISCDHCP_DIAG_LOG_ERROR(("No interfaces found when there should be at least one"));
                goto end;
            }

            /* Get the info from the current node */
            if_config = SYSTEMUTIL_DLIST_NodeGet(l_node);
            if(NULL == if_config)
            {
                ISCDHCP_DIAG_LOG_ERROR(("Node empty : no config found for this interface"));
                goto end;
            }

            /* Move cursor to the next node */
            l_node = SYSTEMUTIL_DLIST_Next(g_If_Conf_List,
                    l_node);

            /* See if we've seen an interface that matches this one. */
            ISCDHCP_DIAG_LOG_INFO(("Looking for existing interface named %s",if_config->interfaceName));
            if (interface_or_dummy (&tmp, if_config->interfaceName))
            {
                if (dhcp_interface_discovery_hook)
                {
                    ISCDHCP_DIAG_LOG_INFO(("Processing dummy interfaces"));

                    (*dhcp_interface_discovery_hook)(tmp);
                    interface_snorf(tmp, ir); // among other things, puts tmp at the start of the interfaces list
                    interface_dereference(&tmp, MDL); /* Dereference for interface_snorf() */
                    tmp = interfaces; /* XXX */

                    ISCDHCP_DIAG_LOG_INFO(("interfaces : %p", interfaces));
                    if(NULL != interfaces)
                    {
                        ISCDHCP_DIAG_LOG_INFO(("Adding interfaces named %s", interfaces->name));
                    }
                }
            }
        }
    }

    ret = 0;

end:
    return ret;
}

void iscdhcp_client_update(struct interface_info *ip,
        int                    family,
        struct client_config  *config_new,
        struct client_state  **state_current)
{
    struct client_state *cl_state = NULL;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_client_update"));

    if(NULL != ip)
    {
        /* Create client struct if necessary */
        if(AF_INET == family)
        {
            if(NULL == ip->client)
            {
                make_client_state (&ip->client);
                ip->client->interface = ip;
            }
            cl_state = ip->client;
        }
        else if(AF_INET6 == family)
        {
            if(NULL == ip->client6)
            {
                make_client_state (&ip->client6);
                ip->client6->interface = ip;
            }
            cl_state = ip->client6;
        }
        else
        {
            /* not supported */
        }

        /* destroy cleanly the client_config struct */
        (void)iscdhcp_destroy_client_config(&cl_state->config,
                true);

        /* Update config struct */
        make_client_config(cl_state,
                config_new);
    }

    *state_current = cl_state;

    return;
}

void iscdhcp_get_hw_addr_from_if_conf(const char *name,
        struct hardware *hw)
{
    DHCP_InterfaceConfig_t if_config_ref;
    DHCP_InterfaceConfig_t * if_config_found = NULL;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_get_hw_addr_from_if_conf"));

    (void)memset(&if_config_ref,0,sizeof(DHCP_InterfaceConfig_t));

    if(NULL != name)
    {
        (void)strncpy(if_config_ref.interfaceName, name, sizeof(if_config_ref.interfaceName));
    }

    /* Look for the interface hw address in the list */
    (void)iscdhcp_lookup_if_conf(&if_config_ref,
            &if_config_found);
    if(NULL != if_config_found)
    {
        (void)memset(hw,0,sizeof(struct hardware));
        hw->hlen = 7U;
        hw->hbuf[0] = ARPHRD_ETHER;
        /* As sizeof(if_config_found->hardwareAddress) = 6 is lower than hw->hlen = 7, we use the source length */
        (void)memcpy(&hw->hbuf[1],if_config_found->hardwareAddress,sizeof(if_config_found->hardwareAddress));

        ISCDHCP_DIAG_LOG_INFO(("Getting interface %s MAC address (%02x:%02x:%02x:%02x:%02x:%02x)",
                    name,
                    if_config_found->hardwareAddress[0],
                    if_config_found->hardwareAddress[1],
                    if_config_found->hardwareAddress[2],
                    if_config_found->hardwareAddress[3],
                    if_config_found->hardwareAddress[4],
                    if_config_found->hardwareAddress[5]));
    }

    ISCDHCP_DIAG_LOG_FN_EXIT(0);
    return;
}

void iscdhcp_cl_notify(struct client_state *cl_state,
        int                  family,
        DHCP_EventType_e     eventType,
        SYSTEM_STATUS        errorStatus,
        const char          *file,
        int                  line)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;
    DHCP_NotifyCb notifcb = NULL;
    void * userdata = NULL;
    DHCP_Event_t event;
    DHCP_cb_usrdata_t * cb_usrdata_found = NULL;
    bool                is_notif_required = false;
    int i = 0;
    uint8_t l_eventChangedParamNb = 0U, *l_eventChangedParam = NULL;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_cl_notify"));
    ISCDHCP_DIAG_LOG_PARAMS(("Called in file \"%s\" at line %d",file,line));

    /* First of all, Check client state is not NULL. */
    if(NULL == cl_state)
    {
        ISCDHCP_DIAG_LOG_WARN(("Client is NULL and should not be"));
        l_status = DHCP_STATUS_ERR_INTERNAL;
        goto end_with_unlock;
    }

    /* Look for user callback. */
    l_status = DHCP_Find_and_lock_cb_usrdata(
                    cl_state->interface->name,
                    family,
                    &cb_usrdata_found);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("Failed to find the internal user context for the interface \"%s\": %#x", cl_state->interface->name, l_status));
        goto end_with_unlock;
    }
    /* The function DHCP_Find_and_lock_cb_usrdata already check if the cb_usrdata_found is not NULL. */

    /* Keep the user context. */
    notifcb = cb_usrdata_found->usrCb;
    userdata = cb_usrdata_found->usrdata;
    is_notif_required = cb_usrdata_found->notifRequired;
    /* Anyway, after notifiying the cb, set it to false if DHCP is bound. */
    if (DHCP_EVENT_BOUND == eventType)
    {
        cb_usrdata_found->notifRequired = false;
    }
    else
    {
        /* Always notified the next callback if this notification is an error one. */
        cb_usrdata_found->notifRequired = true;
    }

    /* Prepare callback notification */
    if(NULL != notifcb)
    {
        iscdhcp_fill_event(cl_state,
                family,
                eventType,
                errorStatus,
                &event);

        /* Some debug traces */
        ISCDHCP_DIAG_LOG_INFO(("Now ready to notify with params :"));
        ISCDHCP_DIAG_LOG_INFO(("userdata : %p",userdata));
        ISCDHCP_DIAG_LOG_INFO(("notifRequired : %s",(is_notif_required?"true":"false")));

        ISCDHCP_DIAG_LOG_INFO(("event content :"));
        ISCDHCP_DIAG_LOG_INFO(("interfaceName : %s",event.interfaceName));
        ISCDHCP_DIAG_LOG_INFO(("eventType : %d",event.eventType));
        ISCDHCP_DIAG_LOG_INFO(("errorStatus : %#x",event.data.errorStatus));
        ISCDHCP_DIAG_LOG_INFO(("family : %d",event.family));
        DHCP_EVENT_GET_CHANGED_PARAM_NB( event, l_eventChangedParamNb );
        ISCDHCP_DIAG_LOG_INFO(("changedParamNb : %d", l_eventChangedParamNb));

        DHCP_EVENT_GET_CHANGED_PARAM( event , l_eventChangedParam );
        for(i = 0; i < l_eventChangedParamNb; i++)
        {
            ISCDHCP_DIAG_LOG_INFO(("changedParam[%d] : %d",i,l_eventChangedParam[i]));
        }

        /* Notify only when needed*/
        if((DHCP_EVENT_BOUND != event.eventType)
                || (is_notif_required == true)
                || (0U != l_eventChangedParamNb))
        {
            ISCDHCP_DIAG_LOG_INFO(("Notifying the client..."));
            notifcb(&event,
                    userdata);
            ISCDHCP_DIAG_LOG_INFO(("Client notified."));
        }
        else
        {
            ISCDHCP_DIAG_LOG_INFO(("The client is not notified."));
        }

        iscdhcp_clean_event(&event);
    }
    /* Unlock the cb_usrdata. */
    DHCP_Unlock_cb_usrdata(cb_usrdata_found);

end_with_unlock:
    ISCDHCP_DIAG_LOG_FN_EXIT(l_status);
    return;
}

void iscdhcp_cl_release(struct client_state *cl_state,
        int                  family,
        const char          *file,
        int                  line)
{
    struct client_state *l_cl_state = NULL;
    bool                 l_remove_interface = false;
    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_cl_release"));
    ISCDHCP_DIAG_LOG_PARAMS(("Called for %d(%s) in file %s at line %d",family,((AF_INET==family)?"AF_INET":((AF_INET6==family)?"AF_INET6":"unknown")),file,line));

    /* Take the client structure of the other family of the same interface. */
    if (AF_INET == family)
    {
        /*
         * We release the IPv4 DHCP on the interface.
         * So, check if the IPv6 DHCP is already released.
         * The client status structure can be NULL (if never started),
         * the client state shall be S_STOPPED and
         * the active lease shall be NULL (end of the release).
         * If true, the interface can be removed.
         */
        l_cl_state = cl_state->interface->client6;
        if (NULL == l_cl_state)
        {
            l_remove_interface = true;
        }
        else if ((S_STOPPED == l_cl_state->state) &&
            (NULL == l_cl_state->active_lease))
        {
            l_remove_interface = true;
        }
        else
        {
            l_remove_interface = false;
        }
    }
    else if (AF_INET6 == family)
    {
        /*
         * We release the IPv6 DHCP on the interface.
         * So, check if the IPv4 DHCP is already released.
         * The client status structure can be NULL (if never started),
         * the client state shall be S_STOPPED.
         * If true, the interface can be removed.
         */
        l_cl_state = cl_state->interface->client;
        if (NULL == l_cl_state)
        {
            l_remove_interface = true;
        }
        else if (S_STOPPED == l_cl_state->state)
        {
            l_remove_interface = true;
        }
        else
        {
            l_remove_interface = false;
        }
    }
    else
    {
        ISCDHCP_DIAG_LOG_ERROR(("Unexpected case: unknown family %d.", family));
    }
    if (true == l_remove_interface)
    {
        ISCDHCP_DIAG_LOG_INFO(("Remove the interface \"%s\".", cl_state->interface->name));
        /* Move the interface_info from interfaces list to dummy one */
        dhcp_interface_remove(
                (omapi_object_t *)cl_state->interface,
                NULL);
    }
    /* Look for user callback */
    iscdhcp_cl_release_API_return(
            cl_state->interface->name,
            family);
    ISCDHCP_DIAG_LOG_FN_EXIT(0U);
    return;
}

static void iscdhcp_cl_release_API_return(
        char               * if_name,
        int                  family)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;
    DHCP_cb_usrdata_t * cb_usrdata_found = NULL;

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_cl_release_API_return"));
    /* Look for user callback */
    l_status = DHCP_Find_and_lock_cb_usrdata(
                    if_name,
                    family,
                    &cb_usrdata_found);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ISCDHCP_DIAG_LOG_ERROR(("Failed to find the internal user context for the interface \"%s\": %#x", if_name, l_status));
        goto end_with_unlock;
    }
    /* The function DHCP_Find_and_lock_cb_usrdata already check if the cb_usrdata_found is not NULL. */

    /* post the release semaphore */
    (void)sem_post(&(cb_usrdata_found->release_sem));

    /* Unlock the cb_usrdata. */
    DHCP_Unlock_cb_usrdata(cb_usrdata_found);

end_with_unlock:
    ISCDHCP_DIAG_LOG_FN_EXIT(l_status);
    return;
}



int iscdhcp_ofilter_get(char                   * if_name,
        int                     family,
        DHCP_option_filter_t  ** ofilter)
{
    DHCP_option_filter_t * ofilter_to_find = NULL;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_ofilter_get");

    if(0 == DHCP_create_ofilter(if_name,
                family,
                &ofilter_to_find))
    {
        if(0 == DHCP_lookup_ofilter(ofilter_to_find,
                    ofilter))
        {
            ret = 0;
        }
    }

    if(NULL != ofilter_to_find)
    {
        ret = DHCP_destroy_ofilter(&ofilter_to_find);
    }

    return ret;
}

/**  @brief test if filter value is the expected one
 *  @param[in] ofilter pointer to filtering list
 *  @param[in] opt_cache pointer to received option (in a Offer packet)
 *
 *  @see       iscdhcp_ofilter_process()
 *  @retval #0            expected value or not filtered option
 *  @retval #-1           not expected value
 */


int iscdhcp_ofilter_process(DHCP_option_filter_t * ofilter,
        struct option_cache  * opt_cache)
{
    int j = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_ofilter_process");

    ISCDHCP_DIAG_LOG_INFO(("Option found in dhcp offer, option %s", opt_cache->option->name));
    dump_raw(opt_cache->data.data, opt_cache->data.len);

    /*printf("option found in dhcp offer, option %s, value %x %x %x %x \n ", opt_cache->option->name, *(opt_cache->data.data), *(opt_cache->data.data+1), *(opt_cache->data.data+2), *(opt_cache->data.data+3));*/

    if(true == ofilter->enabled)
    {

        for(j = 0; j < ofilter->nb_elem; j++)
        {
            if(ofilter->options[j].optionCode == opt_cache->option->code)
            {
                if(ofilter->options[j].optionValueLength == opt_cache->data.len)
                {
                    if(memcmp(ofilter->options[j].optionValue,
                                opt_cache->data.data,
                                opt_cache->data.len) == 0)
                    {

                        ISCDHCP_DIAG_LOG_INFO(("Expected Filter value received"));
                        /* dhcp offer match fitler's option criteria, select the offer*/
                        ofilter->match = true;
                        return 0;
                    }
                    else
                    {
                        ISCDHCP_DIAG_LOG_INFO(("Unexpected Filter value received"));
                        dump_raw((const unsigned char *)&ofilter->options[j].optionValue, ofilter->options[j].optionValueLength);
                        return -1;
                    }
                }
                else
                {
                    ISCDHCP_DIAG_LOG_INFO(("Ill sized Filter value received (filter:%d  packet:%d)",ofilter->options[j].optionValueLength,opt_cache->data.len));
                    dump_raw((const unsigned char *)&ofilter->options[j].optionValue, ofilter->options[j].optionValueLength);
                    return -1;
                }
            }
        }

    }
    /*------------------------------------------------*/
    /* received option is not in filtered option list */
    /*        or filterring is not activated          */
    /*------------------------------------------------*/
    return 0;
}

int iscdhcp_clean_iscdhcp_resources(void)
{
    isc_result_t result = ISC_R_SUCCESS;

    DIAG_DECLARE_FUNCTION("iscdhcp_clean_iscdhcp_resources");

#if defined (DEBUG_MEMORY_LEAKAGE_ON_EXIT)
    (void)iscdhcp_cl_clean();

    if (listener) {
        result = omapi_listener_destroy(listener, MDL);
        if (result != ISC_R_SUCCESS) {
            return -1;
        }
    }

    if (leaseFile)
    {
        fclose(leaseFile);
    }

    relinquish_free_pairs ();
    relinquish_free_expressions ();
    relinquish_free_binding_values ();
    relinquish_free_option_caches ();
    relinquish_free_packets ();
    relinquish_hash_bucket_hunks ();
    /* omapi_type_relinquish (); */
#endif

    return 0;
}

/*
 * Careful the lists are not freed, but it should not be needed for now.
 */
int iscdhcp_destroy_client_config(struct client_config  **config_to_destroy,
        bool                    destoy_options)
{
    struct client_config  *config_to_destroy_int = NULL;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_destroy_client_config");

    if(NULL != *config_to_destroy)
    {
        config_to_destroy_int = *config_to_destroy;

        /* deallocate statements*/
        /* start NDS */
        /*
           if (config_to_destroy_int->on_transmission->statements)
           {
           (void)executable_statement_dereference(&(config_to_destroy_int->on_transmission->statements),
           MDL);
           }
           if (config_to_destroy_int->on_receipt->statements)
           {
           (void)executable_statement_dereference(&(config_to_destroy_int->on_receipt->statements),
           MDL);
           }
         */
        /* end NDS */
        /* deallocate statement groups */

        (void)group_dereference(&(config_to_destroy_int->on_transmission), MDL);
        (void)group_dereference(&(config_to_destroy_int->on_receipt), MDL);

        /* deallocate options */
        if(true == destoy_options)
        {
            (void)iscdhcp_destroy_option_list(&config_to_destroy_int->requested_options);
            (void)iscdhcp_destroy_option_list(&config_to_destroy_int->required_options);
        }

        /* free the client_config struct */
        dfree(*config_to_destroy, MDL);
        *config_to_destroy = NULL;

        ret = 0;
    }

    return ret;
}

/*
 * optionlist_to_destroy should never be NULL.
 */
int iscdhcp_destroy_option_list(struct option  ***optionlist_to_destroy)
{
    struct option ** optionlist_to_destroy_int = NULL;
    struct option * current_option = NULL;
    int ret = -1;
    int i = 0;

    DIAG_DECLARE_FUNCTION("iscdhcp_destroy_option_list");

    if(NULL == optionlist_to_destroy)
    {
        goto end;
    }

    if(NULL != *optionlist_to_destroy)
    {
        optionlist_to_destroy_int = *optionlist_to_destroy;
        if(NULL != *optionlist_to_destroy_int)
        {
            /* Destroy all option structs in the list */
            current_option = optionlist_to_destroy_int[0];
            while(NULL != current_option)
            {
                (void)option_dereference(&current_option,
                        MDL);
                i++;
                current_option = optionlist_to_destroy_int[i];
            }
        }

        /* free the client_config struct */
        dfree(*optionlist_to_destroy, MDL);
        *optionlist_to_destroy = NULL;

        ret = 0;
    }

end:

    return ret;
}

void iscdhcp_destroy_lease(struct client_lease **lease_to_destroy)
{
    if((lease_to_destroy)
            && (*lease_to_destroy))
    {
        destroy_client_lease (*lease_to_destroy);
        *lease_to_destroy = (struct client_lease *)0;
    }
}

/************************ Static functions implementation **********************/
static char * iscdhcp_extract_single_option_pretty(const struct option_cache *oc,
        const char *prettyBuffer,
        int Index,
        int *prettyLen)
{
    char *p = NULL;
    char *beg = (char *) prettyBuffer; /* Beginning of the pretty print option */
    char *end = NULL;                  /* End       of the pretty print option */
    int loopCount = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_extract_single_option_pretty");

    /* Parse the pretty print buffer, where options are separated with a comma, to count the
       number of instances and get the length of the Index-th instance of the option */
    for (loopCount = 1, p = strchr(prettyBuffer, ','); p; loopCount++, p = strchr(p + 1, ','))
    {
        if (loopCount == Index)
        {
            beg = (p + 1);
        }
        else if (loopCount == Index + 1)
        {
            end = p;
        }
        else
        {

        }
    }

    /* Index must belong to [0 ; *nInstances - 1] */
    if (Index >= loopCount)
    {
        ISCDHCP_DIAG_LOG_WARN(("Index value %d is too big", Index));
        beg = NULL;
        goto end;
    }

    /* Determine the length of the Index-th instance of the option */
    if (NULL != prettyLen)
    {
        if (NULL == end) /* The option was the last one in the buffer */
        {
            end = (char *) prettyBuffer + strlen(prettyBuffer);
        }
        *prettyLen = (end - beg);

        ISCDHCP_DIAG_LOG_INFO(("Options : %s", prettyBuffer));
        ISCDHCP_DIAG_LOG_INFO(("Instances : %d, index : %d, length : %d", loopCount, Index, *prettyLen));
    }

end:
    /* Return the address where the pretty print option corresponding to Index can be found */
    return beg;
}

static char * iscdhcp_extract_single_option(const struct option_cache *oc,
        const char *prettyBuffer,
        int Index,
        int *nInstances)
{
    char *p;
    int loopCount;

    DIAG_DECLARE_FUNCTION("iscdhcp_extract_single_option");

    /* Parse the pretty print buffer, where options are separated with a comma, to count the
       number of instances and get the length of the Index-th instance of the option */
    for (loopCount = 1, p = strchr(prettyBuffer, ','); p; loopCount++, p = strchr(p+1, ','));

    /* Index must belong to [0 ; *nInstances - 1] */
    if (Index >= loopCount)
    {
        ISCDHCP_DIAG_LOG_WARN(("Index value %d is too big", Index));
        return NULL;
    }

    *nInstances = loopCount;

    /* Return the address where the raw option (not the pretty print one) corresponding
       to Index can be found */
    return (char *)( (oc->data.data) + Index*( (oc->data.len) / (loopCount) ) );
}

static SYSTEM_STATUS iscdhcp_fill_one_option_value_pretty_in_array(
        const char * option_value,
        ptrdiff_t    value_size,
        uint8_t    * buffer,
        bool       * copy_allowed,
        uint32_t   * remained_space_in_buffer,
        uint32_t   * needed_buffer_size,
        uint32_t     instance_index)
{
    SYSTEM_STATUS   l_ret_status = DHCP_STATUS_OK;
    uint32_t        l_remained_space_in_buffer = *remained_space_in_buffer, l_needed_buffer_size = *needed_buffer_size;
    bool            l_copy_allowed = *copy_allowed;
    uint8_t         l_value_size = 0U;

    DIAG_DECLARE_FUNCTION("iscdhcp_fill_one_option_value_pretty_in_array");

    /* Today, due to API limitation, we can manage option smaller than 255*/
    /* The size is store in a uint8_t */
    if ((value_size >= 255) &&
        (value_size < 0))
    {
        ISCDHCP_DIAG_LOG_ERROR(("An option has been skipped due to DHCP API limitation (option size can not be stored in a unit8_t (%#x)", value_size));
        l_ret_status = DHCP_STATUS_ERR_INTERNAL;
        goto end;
    }
    l_value_size = value_size;

    /*
     * Check if:
     *  there is enough space in the buffer and
     *  also that all previous option values has been copied successfully.
     */
    if ((l_remained_space_in_buffer >= (l_value_size+1)) &&
        (true == l_copy_allowed))
    {
        /* When have enough space to copy the option value, so decrease the space available. */
        l_remained_space_in_buffer -= (l_value_size+1);

        buffer[l_needed_buffer_size] = l_value_size;
        (void)memcpy( &(buffer[l_needed_buffer_size+1]),
                option_value,
                l_value_size);
        ISCDHCP_DIAG_LOG_INFO(("Index : %u, length : %d", instance_index, l_value_size));
        dump_raw((const unsigned char *)option_value,l_value_size);
    }
    else
    {
        /*
         * As the option can be ordered, if one value can not be copied,
         * all next options shall not been copied.
         */
        if (true == l_copy_allowed)
        {
            /* First time an option can not be copyed, a nice log is appreciated. */
            ISCDHCP_DIAG_LOG_ERROR(("length of given buffer is too short the %u%s option value: missing %u byte%s to store one option value (length %u byte%s).", (instance_index+1), ((instance_index==0)?"st":((instance_index==1)?"nd":((instance_index==2)?"rd":"th"))), l_remained_space_in_buffer, ((l_remained_space_in_buffer>1)?"s":""), l_value_size, ((l_value_size>1)?"s":"")));
        }
        l_copy_allowed = false;
    }
    /* Always increase the needed size. */
    l_needed_buffer_size += (l_value_size+1);
    /* Update the loop variable */
    *needed_buffer_size = l_needed_buffer_size;
    *remained_space_in_buffer = l_remained_space_in_buffer;
    *copy_allowed = l_copy_allowed;
end:
    return l_ret_status;
}

static SYSTEM_STATUS iscdhcp_fill_all_option_value_pretty(const struct option_cache *oc,
        const char *prettyBuffer,
        uint8_t * cl_opt_array,
        uint32_t cl_opt_array_size,
        uint32_t *cl_opt_array_needed_size)
{
    SYSTEM_STATUS l_ret_status = DHCP_STATUS_OK;
    char *p = NULL;
    char *beg = (char *) prettyBuffer; /* Beginning of the pretty print option */
    bool l_copy_allowed = true;
    uint32_t l_needed_cl_opt_buffer_size = 0U, l_remained_space_in_buffer = cl_opt_array_size;
    uint32_t l_instance_index = 0U;

    DIAG_DECLARE_FUNCTION("iscdhcp_fill_all_option_value_pretty");

    /* Parse the pretty print buffer, where options are separated with a comma, to count the
       number of instances and get the length of the Index-th instance of the option */
    for (l_instance_index = 0U, p = strchr(prettyBuffer, ','); p; p = strchr(p + 1, ','), l_instance_index++)
    {
        /* p is not null. So, p points to the end of the option value. */
        l_ret_status = iscdhcp_fill_one_option_value_pretty_in_array(   beg,
                                                        (p - beg),
                                                        cl_opt_array,
                                                        &l_copy_allowed,
                                                        &l_remained_space_in_buffer,
                                                        &l_needed_cl_opt_buffer_size,
                                                        l_instance_index);
       if (!SYSTEM_STATUS_IS_OK(l_ret_status))
       {
           goto end;
       }
       beg = (p + 1);
    }
    l_ret_status = iscdhcp_fill_one_option_value_pretty_in_array(  beg,
                                                    strlen(beg),
                                                    cl_opt_array,
                                                    &l_copy_allowed,
                                                    &l_remained_space_in_buffer,
                                                    &l_needed_cl_opt_buffer_size,
                                                    l_instance_index);
   if (!SYSTEM_STATUS_IS_OK(l_ret_status))
   {
       goto end;
   }


end:
    if ((l_needed_cl_opt_buffer_size > cl_opt_array_size) &&
        (SYSTEM_STATUS_IS_OK(l_ret_status)))
    {
        ISCDHCP_DIAG_LOG_ERROR(("length of given buffer is too short to store the %u%s values: %u < %u", l_instance_index, ((l_instance_index>1)?"s":""), cl_opt_array_size, l_needed_cl_opt_buffer_size));
        l_ret_status = DHCP_STATUS_ERR_OVERFLOW;
    }
    *cl_opt_array_needed_size = l_needed_cl_opt_buffer_size;
    /* Return the address where the pretty print option corresponding to Index can be found */
    return l_ret_status;
}


static void iscdhcp_should_build_duid(struct data_string * duid,
        int stateless_val,
        bool * shouldbuild)
{
    /*
     * 2 bytes for the 'duid type' field.
     * 2 bytes for the 'htype' field.
     * (not stateless) 4 bytes for the 'current time'.
     * enough bytes for the hardware address (note that hw_address has
     * the 'htype' on byte zero).
     * For ethernet it is 6.
     *
     * So it is 10 for stateless duid
     * and 14 for stateful duid.
     */

    ISCDHCP_DIAG_LOG_FN_ENTRY(("iscdhcp_should_build_duid"));

    *shouldbuild = false;

    if((0 == duid->len)
            || ((0 == stateless_val)
                && (10 == duid->len))
            || ((1 == stateless_val)
                && (14 == duid->len)))
    {
        *shouldbuild = true;
    }
}

static void iscdhcp_fill_event(const struct client_state *cl_state,
        int                        family,
        DHCP_EventType_e           eventType,
        SYSTEM_STATUS              errorStatus,
        DHCP_Event_t              *event)
{
    struct client_lease * l_active = NULL, *l_new = NULL;
    struct dhc6_lease *l_oldv6 = NULL, *l_actv6 = NULL;
    int codeCount = -1;
    struct option_cache *ocActive = NULL;
    char *buffActive = NULL;
    char *optionActive = NULL;
    int nInstancesActive = -1;
    int optionSize = -1;
    int instanceCount = -1;
    uint8_t * pchangedParam = NULL, * l_p_eventChangedParamNb = NULL;

    DIAG_DECLARE_FUNCTION("iscdhcp_fill_event");

    /* ## Step 0 : clean the structure ##*/
    (void)memset(event,
            0,
            sizeof(*event));

    /* ## Step 1 : set the event type and family ##*/
    event->eventType = eventType;
    event->family = family;

    /* ## Step 2 : get the interface name ##*/
    (void)strncpy(event->interfaceName,
            cl_state->interface->name,
            sizeof(event->interfaceName));

    /* ## Step 3 : Check that we are bound else fill only the eventStatus ##*/
    if(DHCP_EVENT_BOUND != eventType)
    {
        ISCDHCP_DIAG_LOG_INFO(("Notifying an error..."));
        event->data.errorStatus = errorStatus;
        goto end;
    }
    event->data.errorStatus = DHCP_STATUS_OK;

    if (AF_INET == family)
    {
        l_p_eventChangedParamNb = &(event->data.leasev4.changedParamNb);
    }
    else if (AF_INET6 == family)
    {
        l_p_eventChangedParamNb = &(event->data.leasev6.changedParamNb);
    }
    else
    {
        /* Nothing to do. */
    }

    /* ## Step 4 : Get changed options accordingly to the selected family ##*/
    if(AF_INET == family)
    {
        /* Subset of options for client notification */
        uint8_t codes[] = {DHO_DHCP_REQUESTED_ADDRESS,
            DHO_SUBNET_MASK,
            DHO_ROUTERS,
            DHO_TIME_SERVERS,
            DHO_DOMAIN_NAME_SERVERS,
            DHO_HOST_NAME,
            DHO_DOMAIN_NAME,
            DHO_BROADCAST_ADDRESS};
        uint8_t changedParam[sizeof codes];
        int paramNb = sizeof codes;
        struct option_cache *ocNew = NULL;
        char *buffNew = NULL;
        char *optionNew = NULL;
        int nInstancesNew = -1;

        pchangedParam = changedParam;

        if ( (NULL != cl_state -> active)
                && (cur_time < cl_state -> active -> expiry) )
        {
            ISCDHCP_DIAG_LOG_INFO(("Active lease is still valid: cur_time: %u < expiry %u.",
                        cur_time, cl_state -> active -> expiry));
            l_active = cl_state -> active;
        }
        else
        {
            ISCDHCP_DIAG_LOG_INFO(("Active lease is NULL."));
            l_active = NULL;
        }
        if ( (NULL != cl_state -> new)
                && (cur_time < cl_state -> new -> expiry) )
        {
            ISCDHCP_DIAG_LOG_INFO(("New lease is still valid: cur_time: %u < expiry %u.",
                        cur_time, cl_state -> new -> expiry));
            l_new = cl_state -> new;
        }
        else
        {
            ISCDHCP_DIAG_LOG_INFO(("New lease is NULL."));
            l_new = NULL;
        }
        /* Get changed options as notification is not required */
        /* Nominal case of lease renewal */
        if ( (NULL != l_active)
                && (NULL != l_new) )
        {
            ISCDHCP_DIAG_LOG_INFO(("V4 : Nominal case of lease renewal"));

            /* check if the following parameters have changed :
               - IP address
               - subnet mask
               - default gateway
               - DNS servers
             */

            (void)memset(changedParam,
                    0,
                    sizeof(changedParam));

            /* Special case for IP address : is not strictly speaking an option, and lookup_option would not find it */
            if ( memcmp(cl_state -> active -> address.iabuf,
                        cl_state -> new    -> address.iabuf,
                        cl_state -> new    -> address.len) )
            {
                changedParam       [0] = DHO_DHCP_REQUESTED_ADDRESS;
                (*l_p_eventChangedParamNb) = 1U;
            }
            else
            {
                (*l_p_eventChangedParamNb) = 0U;
            }

            for (codeCount = 1 /* 0 is for IP address */; codeCount < paramNb; codeCount++)
            {
                /* Get option in new and active lease */
                ocNew    = lookup_option (&dhcp_universe,
                        cl_state->new->options,
                        codes[codeCount]);
                ocActive = lookup_option (&dhcp_universe,
                        cl_state->active->options,
                        codes[codeCount]);
                /* Check option has been found */
                if ((NULL == ocNew)
                        || (NULL == ocActive)) 
                {
                    if (ocNew != ocActive)
                    {
                        /*
                         * As one option is NULL and the other is not (different from the first one), 
                         * the option has changed. Notify.
                         */
                        ISCDHCP_DIAG_LOG_INFO(("Option %u is no more present or newly added.",codes[codeCount]));
                        changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                        (*l_p_eventChangedParamNb)++;
                    }
                    else
                    {
                        /* Both are NULL, no change. */
                        ISCDHCP_DIAG_LOG_INFO(("Skipping option %u (not found)",codes[codeCount]));
                    }
                    continue;
                }
                /* Format options so that they can be used by extract_single_option */
                buffNew    = (char *) pretty_print_option(ocNew->option,
                        ocNew->data.data,
                        ocNew->data.len,
                        1,
                        0);
                buffActive = (char *) pretty_print_option(ocActive->option,
                        ocActive->data.data,
                        ocActive->data.len,
                        1,
                        0);
                /* Check options have been formatted successfully in new and active lease */
                if ((0 == strcmp(buffNew, "<error>") )
                        || (0 == strcmp(buffActive, "<error>")))
                {
                    ISCDHCP_DIAG_LOG_ERROR(("pretty_print_option failed on option (%u). Skipping this option.",codes[codeCount]));
                    changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                    (*l_p_eventChangedParamNb)++;
                    continue;
                }
                optionNew    = iscdhcp_extract_single_option(ocNew,
                        buffNew,
                        0,
                        &nInstancesNew);
                optionActive = iscdhcp_extract_single_option(ocActive,
                        buffActive,
                        0,
                        &nInstancesActive);
                /* Check same number of instances has been found in new and active lease */
                if (nInstancesNew != nInstancesActive)
                {
                    changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                    (*l_p_eventChangedParamNb)++;
                    continue;
                }

                optionSize = (ocNew->data.len / nInstancesNew);

                for (instanceCount = 0; instanceCount < nInstancesNew; instanceCount++)
                {
                    /* get option's next instance */
                    if (instanceCount != 0)
                    {
                        optionNew    = iscdhcp_extract_single_option(ocNew,
                                buffNew,
                                instanceCount,
                                &nInstancesNew);
                        optionActive = iscdhcp_extract_single_option(ocActive,
                                buffActive,
                                instanceCount,
                                &nInstancesActive);
                    }
                    /* compare option in new and active lease */
                    if (0 != memcmp(optionNew,
                                optionActive,
                                optionSize))
                    {
                        changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                        (*l_p_eventChangedParamNb)++;
                        break; /* do not check next instances if one has already been found as changed */
                    }
                    if (codes[codeCount] == DHO_ROUTERS)
                    {
                        break; /* Do only one loop because no more than one gateway can change. */
                    }
                }   /* for (instanceCount = 0; instanceCount < nInstancesNew; instanceCount++) */
            }    /* for (codeCount = 0; codeCount < paramNb; codeCount++) */
        }
        /* First negociation or notification required */
        else if ((NULL == l_active)
                  && (NULL != l_new))
        {
            ISCDHCP_DIAG_LOG_INFO(("V4 : First negociation"));

            /* consider all available parameters have changed : all available options + IP address */
            changedParam       [0] = DHO_DHCP_REQUESTED_ADDRESS;
            (*l_p_eventChangedParamNb) = 1U;

            for (codeCount = 1 ; codeCount < paramNb; codeCount ++)
            {
                ocNew = lookup_option (&dhcp_universe,
                        cl_state->new->options,
                        codes[codeCount]);
                if(NULL != ocNew)
                {
                    changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                    (*l_p_eventChangedParamNb)++;
                }
            }
        }
        else
        {
            ISCDHCP_DIAG_LOG_WARN(("V4 : Unexpected case where new lease is NULL."));
            (*l_p_eventChangedParamNb) = 0U;
        }
    }
    else if(AF_INET6 == family)
    {
        uint8_t codes[] = {D6O_IAADDR,
            D6O_NAME_SERVERS,
#if 0 /* TODO : investigate why these options core (pretty print)*/
            D6O_DOMAIN_SEARCH,
#endif
            D6O_SNTP_SERVERS};
        uint8_t changedParam[sizeof codes];
        int paramNb = sizeof codes;
        struct option_cache *ocOld = NULL;
        char *buffOld = NULL;
        char *optionOld = NULL;
        int nInstancesOld = -1;

        pchangedParam = changedParam;

        /* Get changed options */
        /* stateful */
        if(!(stateless))
        {
            l_oldv6 = cl_state -> old_lease;
            ISCDHCP_DIAG_LOG_INFO(("V6 stateful: Oldv6 is %#x.", l_oldv6));

            if (active_prefix(cl_state) &&
                    (ISC_FALSE == cl_state -> active_lease -> released))
            {
                l_actv6 = cl_state -> active_lease;
            }
            else
            {
                l_actv6 = NULL;
            }
            ISCDHCP_DIAG_LOG_INFO(("V6 stateful: Actv6 is %#x.", l_actv6));
            /* Stateful nominal lease renewal */
            if ((NULL != l_oldv6)
                 && (NULL != l_actv6))
            {

                /* check if the following parameters have changed :
                   - IPv6 address
                   - DNS servers
                 */
                ISCDHCP_DIAG_LOG_INFO(("V6 stateful: Nominal lease renewal"));

                (void)memset(changedParam,
                        0,
                        sizeof(changedParam));

                /* Special case for IP address : is not strictly speaking an option, and lookup_option would not find it */
                if (( memcmp(l_oldv6 -> bindings ->addrs->address.iabuf,
                                l_actv6 -> bindings ->addrs->address.iabuf,
                                l_actv6 -> bindings ->addrs->address.len) ))
                {
                    changedParam       [0] = D6O_IAADDR;
                    (*l_p_eventChangedParamNb) = 1U;
                }
                else
                {
                    (*l_p_eventChangedParamNb) = 0U;
                }

                for (codeCount = 1 /* 0 is for IP address */; codeCount < paramNb; codeCount++)
                {
                    /* Get option in old and active lease */
                    ocOld    = lookup_option (&dhcpv6_universe,
                            l_oldv6->options,
                            codes[codeCount]);
                    ocActive = lookup_option (&dhcpv6_universe,
                            l_actv6->options,
                            codes[codeCount]);
                    /* Check option has been found */
                    if ((NULL == ocActive)
                            || (NULL == ocOld))
                    {
                        if (ocOld != ocActive)
                        {
                            /*
                             * As one option is NULL and the other is not (different from the first one), 
                             * the option has changed. Notify.
                             */
                            ISCDHCP_DIAG_LOG_INFO(("Option %u is no more present or newly added.",codes[codeCount]));
                            changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                            (*l_p_eventChangedParamNb)++;
                        }
                        else
                        {
                            /* Both are NULL, no change. */
                            ISCDHCP_DIAG_LOG_INFO(("Skipping option %u (not found)",codes[codeCount]));
                        }
                        continue;
                    }
                    /* Format options so that they can be used by extract_single_option */
                    buffOld    = (char *) pretty_print_option(ocOld->option,
                            ocOld->data.data,
                            ocOld->data.len,
                            1,
                            0);
                    buffActive = (char *) pretty_print_option(ocActive->option,
                            ocActive->data.data,
                            ocActive->data.len,
                            1,
                            0);
                    /* Check options have been formatted successfully in old and active lease */
                    if ((0 == strcmp(buffOld, "<error>") )
                            || (0 == strcmp(buffActive, "<error>")))
                    {
                        ISCDHCP_DIAG_LOG_ERROR(("pretty_print_option failed on option (%u). Skipping this option.",codes[codeCount]));
                        changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                        (*l_p_eventChangedParamNb)++;
                        continue;
                    }
                    optionOld    = iscdhcp_extract_single_option(ocOld,
                            buffOld,
                            0,
                            &nInstancesOld);
                    optionActive = iscdhcp_extract_single_option(ocActive,
                            buffActive,
                            0,
                            &nInstancesActive);
                    /* Check same number of instances has been found in old and active lease */
                    if (nInstancesOld != nInstancesActive)
                    {
                        changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                        (*l_p_eventChangedParamNb)++;
                        continue;
                    }

                    optionSize = (ocOld->data.len / nInstancesOld);

                    for (instanceCount = 0; instanceCount < nInstancesOld; instanceCount++)
                    {
                        /* get option's next instance */
                        if (instanceCount != 0)
                        {
                            optionOld    = iscdhcp_extract_single_option(ocOld,
                                    buffOld,
                                    instanceCount,
                                    &nInstancesOld);
                            optionActive = iscdhcp_extract_single_option(ocActive,
                                    buffActive,
                                    instanceCount,
                                    &nInstancesActive);
                        }
                        /* compare option in new and active lease */
                        if (0 != memcmp(optionOld,
                                    optionActive,
                                    optionSize))
                        {
                            changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                            (*l_p_eventChangedParamNb)++;
                            break; /* do not check next instances if one has already been found as changed */
                        }

                    }   /* for (instanceCount = 0; instanceCount < nInstancesOld; instanceCount++) */
                }    /* for (codeCount = 0; codeCount < paramNb; codeCount++) */
            }
            /* Stateful first negociation or notification required */
            else if ((NULL == l_oldv6)
                       && (NULL != l_actv6))
            {
                ISCDHCP_DIAG_LOG_INFO(("V6 stateful: First negociation"));

                /* consider all available parameters have changed : all available options + IPv6 address */
                changedParam       [0] = D6O_IAADDR;
                (*l_p_eventChangedParamNb) = 1U;

                for (codeCount = 1 ; codeCount < paramNb; codeCount ++)
                {
                    ocActive = lookup_option (&dhcpv6_universe,
                            l_actv6->options,
                            codes[codeCount]);
                    if(NULL != ocActive)
                    {
                        changedParam[(*l_p_eventChangedParamNb)] = codes[codeCount];
                        (*l_p_eventChangedParamNb)++;
                    }
                }
            }
            else
            {
                ISCDHCP_DIAG_LOG_WARN(("V6 stateful: Unexpected case where new lease is NULL."));
                (*l_p_eventChangedParamNb) = 0U;
            }
        }
        /* Stateless use case */
        else
        {
            l_oldv6 = cl_state -> old_lease;
            ISCDHCP_DIAG_LOG_INFO(("V6 stateless: Oldv6 is %#x.", l_oldv6));

            if (active_prefix(cl_state) &&
                    (ISC_FALSE == cl_state -> active_lease -> released))
            {
                ISCDHCP_DIAG_LOG_INFO(("V6 stateless: Actv6 is not NULL."));
                l_actv6 = cl_state -> active_lease;
            }
            else
            {
                ISCDHCP_DIAG_LOG_INFO(("V6 stateless: Actv6 is NULL (active_prefix: %s).",
                            (active_prefix(cl_state)?"true":"false")));
                l_actv6 = NULL;
            }

            /* consider all parameters have changed : all options but not ip address*/
            /*
             * TODO : needs to be more accurate about what changed and what did not.
             */
            (*l_p_eventChangedParamNb) = paramNb;
            if((*l_p_eventChangedParamNb) > 0U)
            {
                (*l_p_eventChangedParamNb)--;
            }
            for (codeCount = 0 ; codeCount < (*l_p_eventChangedParamNb); codeCount ++)
            {
                changedParam[codeCount] = codes[(codeCount + 1U)];
            }
        }
    }
    else
    {
        /* Unsupported family */
        goto end;
    }

    if(0U != (*l_p_eventChangedParamNb))
    {
        uint8_t *l_eventChangedParams = NULL;
        if (AF_INET == event->family)
        {
            event->data.leasev4.changedParam = DHCP_CTX_malloc(((event->data.leasev4.changedParamNb) * sizeof(uint8_t)));
        }
        else if (AF_INET6 == event->family)
        {
            event->data.leasev6.changedParam = DHCP_CTX_malloc(((event->data.leasev6.changedParamNb) * sizeof(uint8_t)));
        }
        else
        {
            /* Nothing to do */
        }
        DHCP_EVENT_GET_CHANGED_PARAM( (*event), l_eventChangedParams);

        if(NULL == l_eventChangedParams)
        {
            ISCDHCP_DIAG_LOG_ERROR(("Cannot allocate memory"));
            event->eventType = DHCP_EVENT_ERROR;
            event->data.errorStatus = DHCP_STATUS_ERR_NO_MEMORY;
            (*l_p_eventChangedParamNb) = 0U;
            goto end;
        }
        else
        {
            (void)memcpy(l_eventChangedParams,
                    pchangedParam,
                    ((*l_p_eventChangedParamNb) * sizeof(uint8_t)));
        }
    }

end:
    return;
}

static void iscdhcp_clean_event(DHCP_Event_t *event)
{
    uint8_t *l_eventChangedParams = NULL;
    DIAG_DECLARE_FUNCTION("iscdhcp_clean_event");

    DHCP_EVENT_GET_CHANGED_PARAM( (*event), l_eventChangedParams);
    if(NULL != l_eventChangedParams)
    {
        (void)DHCP_CTX_free(l_eventChangedParams);
    }
    (void)memset(event,0,sizeof(DHCP_Event_t));
}

static int32_t ischdcp_SU_if_conf_list_lookup(const void *data,
        const void *key)
{
    DHCP_InterfaceConfig_t * if_config_data = (DHCP_InterfaceConfig_t *)data;
    DHCP_InterfaceConfig_t * if_config_key = (DHCP_InterfaceConfig_t *)key;

    DIAG_DECLARE_FUNCTION("ischdcp_SU_if_conf_list_lookup");

    if(0 == strncmp(if_config_key->interfaceName,
                if_config_data->interfaceName,
                sizeof(if_config_key->interfaceName)))
    {
        return 0;
    }
    return 1;
}

static int is_terminate_value(unsigned long c)
{
    DIAG_DECLARE_FUNCTION("is_terminate_value");

    if (((c >> 16) == 2) && ((c & 0xFFFF) == 0x5624))
    {
        return(1);
    }
    return(0);
}

static int iscdhcp_cl_clean(void)
{
    struct interface_info *ic = (struct interface_info *)0;
    struct interface_info *in = (struct interface_info *)0;
    struct interface_info *ip = NULL;
    int i = -1;

    DIAG_DECLARE_FUNCTION("iscdhcp_cl_clean");

    /* Free Everything */
    omapi_object_dereference((omapi_object_t **)&dhcp_control_object,
            MDL);

    /* clean client statements */
    if (top_level_config.on_transmission->statements)
    {
        executable_statement_dereference(&top_level_config.on_transmission->statements,
                MDL);
    }
    if (top_level_config.on_receipt->statements)
    {
        executable_statement_dereference(&top_level_config.on_receipt->statements,
                MDL);
    }

    /* deallocate statement groups */
    group_dereference(&top_level_config.on_transmission, MDL);
    group_dereference(&top_level_config.on_receipt, MDL);

    /* clean client config and then the client */
    for (ip = interfaces; ip; ip = ip->next)
    {
        if (ip->client)
        {
            ISCDHCP_DIAG_LOG_INFO(("freeing ip->client->config\n"));
            dfree(ip->client->config, MDL);
            ip->client->config = NULL;
            dfree(ip->client, MDL);
            ip->client = NULL;
        }

        /* should be done in dhclient_clean, but since we are already looping here, do it now. */
        if (ip->ifp)
        {
            dfree(ip->ifp, MDL);
            ip->ifp = NULL;
        }
    }

    if (interface_vector)
    {
        for (i = 0; i < interface_count; i++)
        {
            if (interface_vector [i])
            {
                interface_dereference(&interface_vector [i], MDL);
            }
        }
        dfree(interface_vector, MDL);
        interface_vector = 0;
    }

    if (interfaces)
    {
        interface_reference(&in, interfaces, MDL);
        do
        {
            if (in)
            {
                interface_reference(&ic, in, MDL);
                interface_dereference(&in, MDL);
            }
            if (ic -> next)
            {
                interface_reference(&in, ic -> next, MDL);
                interface_dereference(&ic -> next, MDL);
            }
            omapi_unregister_io_object((omapi_object_t *)ic);
            if (ic -> shared_network)
            {
                if (ic -> shared_network -> interface)
                {
                    interface_dereference
                        (&ic -> shared_network -> interface, MDL);
                }
                shared_network_dereference(&ic -> shared_network, MDL);
            }

            if_deregister_send(ic);
            if_deregister_receive(ic);
#ifdef DHCPv6
            if_deregister6(ic);
#endif /* DHCPv6 */
            interface_dereference(&ic, MDL);
        }
        while (in);

        interface_dereference(&interfaces, MDL);
    }
    interface_count = 0;
    interface_max = 0;

#ifdef DHCPv6
    if (s_dummy_v6_interface)
    {
        omapi_unregister_io_object((omapi_object_t *)s_dummy_v6_interface);
        if_deregister6(s_dummy_v6_interface);
        interface_dereference(&s_dummy_v6_interface, MDL);
    }
#endif /* DHCPv6 */

    cancel_all_timeouts();
    relinquish_timeouts();
    timeouts = (struct timeout*) 0;

    omapi_object_dereference((omapi_object_t **)&icmp_state, MDL);

    for (i = 0; i < universe_count; i++)
    {
        if (universes [i])
        {
#if 0 /* TODO : Introduce here a memory leak due to a bug at free not yet found  */
            if (universes[i]->name_hash)
            {
                option_name_free_hash_table(&universes[i]->name_hash, MDL);
            }
#endif

            if (universes[i]->code_hash)
            {
                option_code_free_hash_table(&universes[i]->code_hash, MDL);
            }
        }
    }
    universe_free_hash_table(&universe_hash, MDL);

    if (universes)
    {
        dfree(universes, MDL);
    }
    universe_count = 0;


#ifdef DHCPv6
    iscdhcp_dhcpv6_client_unassignments();
#endif

    return 0;
}

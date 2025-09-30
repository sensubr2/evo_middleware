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
 * dhcp_iscdhcp.c is for dhcp internal functions that are made using iscdhcp functions.
 */

#include <dhcp_api.h>
#include <dhcp_int.h>
#include <dhcp_iscdhcp.h>
#include <dhcpd.h>
#include <diag_log.h>
#include <arpa/inet.h>
#include <sys/time.h>

/*********************** Static functions declarations ****************************/
static SYSTEM_STATUS DHCP_Set_Client_Options(uint32_t                    nbClientOptions,
                                             const DHCP_ClientOptions_t  * client_options,
                                             char                     ** buffer,
                                             size_t                    * buffer_size,
                                             int                       * offset,
                                             int                         family);

static SYSTEM_STATUS DHCP_Set_Requested_Parameters(uint32_t                    nRequestedParameters,
                                                   const uint8_t             * parameterRequestList,
                                                   char                     ** buffer,
                                                   size_t                    * buffer_size,
                                                   int                       * offset,
                                                   int                         family);

static SYSTEM_STATUS DHCP_Set_Required_Parameters(uint32_t                    nbRequiredParameters,
                                                  const uint8_t             * parameterRequiredList,
                                                  char                     ** buffer,
                                                  size_t                    * buffer_size,
                                                  int                       * offset,
                                                  int                         family);

static SYSTEM_STATUS DHCP_cl_set_custom_config(uint32_t                  nRequestedParameters,
                                               const uint8_t            *parameterRequestList,
                                               uint32_t                  nbRequiredParameters,
                                               const uint8_t            *parameterRequiredList,
                                               uint32_t                  nbClientOptions,
                                               const DHCP_ClientOptions_t *client_options,
                                               int                       family,
                                               struct client_config    **client_conf);

static int DHCP_option_code_to_option_struct(uint8_t          opcode,
                                             struct option ** option,
                                             int              family);

static int DHCP_format_option_statement(const char *format,
                                        void *option_value,
                                        int option_value_size,
                                        char *buffer);

/*********************** Public functions implementation**************************/

/*
 * Setting directly these options would require manipulating the global interface list,
 * which is accessed all the time in the dispatcher thread.
 * To avoid calling this list in the client thread, an alarm is set with a handler and an arg.
 */
SYSTEM_STATUS DHCP_start_handshake(const DHCP_InterfaceConfig_t *if_config,
                                   uint32_t                      nRequestedParameters,
                                   const uint8_t                *parameterRequestList,
                                   uint32_t                      nbRequiredParameters,
                                   const uint8_t                *parameterRequiredList,
                                   uint32_t                      nbClientOptions,
                                   const DHCP_ClientOptions_t   *client_options,
                                   int                           stateless,
                                   int                           family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_params_container_t * cl_param_cont = NULL;
    DHCP_InterfaceConfig_t * if_config_elem = NULL;
    struct client_config *client_conf = NULL;
    struct timeval tv;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("DHCP_start_handshake");

    /* Allocate the container to be passed as arg with the timeout handler.
     * These allocation is to be freed when the timeout function is called in the dispatcher thread.
     */
    if(0 != DHCP_create_container(&cl_param_cont))
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    /*
     * Allocate an interface config element, copy from the source
     * and add the copy to the global list.
     */
    ret = iscdhcp_copy_if_conf(if_config,
                               &if_config_elem);
    if(0 != ret)
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    /* Prepare the structures client config and client state
     * to be passed as arg to the timeout handler
     */
    ret_status = DHCP_cl_set_custom_config(nRequestedParameters,
                                           parameterRequestList,
                                           nbRequiredParameters,
                                           parameterRequiredList,
                                           nbClientOptions,
                                           client_options,
                                           family,
                                           &client_conf);
    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        goto end;
    }

    /*
     * Fill the container.
     */
    (void)DHCP_fill_container(cl_param_cont,
                              if_config_elem,
                              NULL,
                              client_conf,
                              if_config_elem->interfaceName,
                              family,
                              stateless);

    /*
     * Set the timeout (to now) that will be handled in the dispatcher thread.
     */
    (void)gettimeofday(&tv, NULL);
    add_timeout(&tv,
                iscdhcp_start_negociation_handler,
                (void *)cl_param_cont,
                0,
                0);

    end:
    return(ret_status);
}

SYSTEM_STATUS DHCP_release_internal(const DHCP_InterfaceConfig_t *if_config,
                                    int                     family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_params_container_t * cl_param_cont = NULL;
    DHCP_InterfaceConfig_t * if_config_elem = NULL;
    struct timeval tv;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("DHCP_release_internal");

    /* Allocate the container to be passed as arg with the timeout handler.
     * These allocation is to be freed when the timeout function is called in the dispatcher thread.
     */
    if(0 != DHCP_create_container(&cl_param_cont))
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    /*
     * Allocate an interface config element, copy from the source
     * and add the copy to the global list.
     */
    ret = iscdhcp_copy_if_conf(if_config,
                               &if_config_elem);
    if(0 != ret)
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    /*
     * Fill the container.
     */
    (void)DHCP_fill_container(cl_param_cont,
                              if_config_elem,
                              NULL,
                              NULL,
                              if_config_elem->interfaceName,
                              family,
                              false);

    /*
     * Set the timeout (to now) that will be handled in the dispatcher thread.
     */
    (void)gettimeofday(&tv, NULL);
    add_timeout(&tv,
                iscdhcp_release_handler,
                (void *)cl_param_cont,
                0,
                0);

    end:

    return(ret_status);
}

SYSTEM_STATUS DHCP_get_option_internal(const char       if_name[IF_NAMESIZE],
                                       uint8_t          option_code,
                                       uint8_t          option_index,
                                       uint8_t        * option_content,
                                       uint32_t         max_size,
                                       int              family,
                                       sem_t          * option_sem,
                                       SYSTEM_STATUS  * status)
{
   SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
   DHCP_params_container_t * cl_param_cont = NULL;
   DHCP_Option_t * cl_option = NULL;
   struct timeval tv;

   DIAG_DECLARE_FUNCTION("DHCP_get_option_internal");

   /* Allocate the container to be passed as arg with the timeout handler.
    * These allocation is to be freed when the timeout function is called in the dispatcher thread.
    */
   if(0 != DHCP_create_container(&cl_param_cont))
   {
       ret_status = DHCP_STATUS_ERR_NO_MEMORY;
       goto end;
   }

   /* Allocate the option struct to be passed as arg with the timeout handler.
    * It contains parameters for retrieving the wanted content to put in the option_content buffer.
    */
   if(0 != DHCP_create_option(&cl_option))
   {
       ret_status = DHCP_STATUS_ERR_NO_MEMORY;
       goto end;
   }

   /*
    * Fill option struct.
    */
   (void)DHCP_fill_option(cl_option,
                          option_code,
                          option_index,
                          option_content,
                          max_size,
                          NULL,
                          status,
                          option_sem);

   /*
    * Fill the container.
    */
   (void)DHCP_fill_container(cl_param_cont,
                             NULL,
                             cl_option,
                             NULL,
                             (char *)if_name,
                             family,
                             false);

   /*
    * Set the timeout (to now) that will be handled in the dispatcher thread.
    */
   (void)gettimeofday(&tv, NULL);
   add_timeout(&tv,
               iscdhcp_get_option_handler,
               (void *)cl_param_cont,
               0,
               0);

   end:

   return(ret_status);
}

SYSTEM_STATUS DHCP_get_option_all_value_internal(   const char      if_name[IF_NAMESIZE],
                                                    uint8_t         option_code,
                                                    uint32_t        nb_available_bytes,
                                                    uint8_t       * option_content_array,
                                                    uint32_t      * nb_existing_bytes,
                                                    int             family,
                                                    sem_t         * option_sem,
                                                    SYSTEM_STATUS * status)
{
   SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
   DHCP_params_container_t * cl_param_cont = NULL;
   DHCP_Option_t * cl_option = NULL;
   struct timeval tv;

   DIAG_DECLARE_FUNCTION("DHCP_get_option_all_value_internal");

   /* Allocate the container to be passed as arg with the timeout handler.
    * These allocation is to be freed when the timeout function is called in the dispatcher thread.
    */
   if(0 != DHCP_create_container(&cl_param_cont))
   {
       ret_status = DHCP_STATUS_ERR_NO_MEMORY;
       goto end;
   }

   /* Allocate the option struct to be passed as arg with the timeout handler.
    * It contains parameters for retrieving the wanted content to put in the option_content buffer.
    */
   if(0 != DHCP_create_option(&cl_option))
   {
       ret_status = DHCP_STATUS_ERR_NO_MEMORY;
       goto end;
   }

   /*
    * Fill option struct.
    */
   (void)DHCP_fill_option(cl_option,
                          option_code,
                          0U,
                          option_content_array,
                          nb_available_bytes,
                          nb_existing_bytes,
                          status,
                          option_sem);

   /*
    * Fill the container.
    */
   (void)DHCP_fill_container(cl_param_cont,
                             NULL,
                             cl_option,
                             NULL,
                             (char *)if_name,
                             family,
                             false);

   /*
    * Set the timeout (to now) that will be handled in the dispatcher thread.
    */
   (void)gettimeofday(&tv, NULL);
   add_timeout(&tv,
               iscdhcp_get_all_option_handler,
               (void *)cl_param_cont,
               0,
               0);

   end:

   return(ret_status);

}

int DHCP_create_container(DHCP_params_container_t ** container)
{
    DHCP_params_container_t * container_int = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_create_container");

    container_int = DHCP_CTX_malloc(sizeof(DHCP_params_container_t));
    if(NULL == container_int)
    {
        return -1;
    }

    (void)memset(container_int,0,sizeof(DHCP_params_container_t));

    *container = container_int;
    return 0;
}

int DHCP_destroy_container(DHCP_params_container_t ** container)
{
    DHCP_params_container_t * container_int = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_destroy_container");

    if(NULL != container)
    {
        container_int = *container;

        /* Dont destroy the options list as they were not clone */
        (void)iscdhcp_destroy_client_config((struct client_config  **)(&container_int->client_config),
                                            false);

        if(NULL != container_int->if_config)
        {
            (void)DHCP_CTX_free(container_int->if_config);
            container_int->if_config = NULL;
        }

        /* Destroy option struct */
        if(NULL != container_int->option)
        {
           (void)DHCP_destroy_option(&(container_int->option));
        }

        /* Dont destroy the option struct as it contains in/out params*/

        memset(container_int, 0, sizeof(*container));
        (void)DHCP_CTX_free(container_int);
        *container = NULL;
    }

    return 0;
}

int DHCP_fill_container(DHCP_params_container_t * container,
                        DHCP_InterfaceConfig_t  * if_config,
                        DHCP_Option_t           * option,
                        void                    * client_config,
                        char                      if_name[IF_NAMESIZE],
                        int                       family,
                        int                       stateless)
{
    DIAG_DECLARE_FUNCTION("DHCP_fill_container");

    container->client_config = client_config;
    strncpy(container->if_name, if_name, sizeof(container->if_name));
    container->family = family;
    container->stateless = stateless;
    container->if_config = if_config;
    container->option = option;

    return 0;
}

int DHCP_create_option(DHCP_Option_t ** option)
{
   DHCP_Option_t * option_int = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_create_option");

    option_int = DHCP_CTX_malloc(sizeof(DHCP_Option_t));
    if(NULL == option_int)
    {
        return -1;
    }

    (void)memset(option_int,0,sizeof(DHCP_Option_t));

    *option = option_int;
    return 0;
}

int DHCP_destroy_option(DHCP_Option_t ** option)
{
   DHCP_Option_t * option_int = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_destroy_option");

    if(NULL != option)
    {
       option_int = *option;

        (void)DHCP_CTX_free(option_int);
        *option = NULL;
    }

    return 0;
}

int DHCP_fill_option(DHCP_Option_t * option,
                     uint8_t         option_code,
                     uint8_t         option_index,
                     uint8_t       * option_content,
                     uint32_t        max_size,
                     uint32_t      * nb_existing_elem,
                     SYSTEM_STATUS * error_status,
                     sem_t         * option_sem)
{
    DIAG_DECLARE_FUNCTION("DHCP_fill_option");

    option->Index = option_index;
    option->maxSize = max_size;
    option->option_code = option_code;
    option->option_content = option_content;
    option->nbRequestedBytes = nb_existing_elem;
    option->errorStatus = error_status;
    option->getoption_sem = option_sem;

    return 0;
}

int DHCP_clean_iscdhcp_resources(void)
{
    return iscdhcp_clean_iscdhcp_resources();
}

/********************************* Static Functions implementation*********************/
/*
 * A temporary struct client config is generated (along with a temporary struct client state).
 * The parsing normally used to parse  the dhclient.conf are used here to fill the structures.
 */
static SYSTEM_STATUS DHCP_cl_set_custom_config(uint32_t                  nRequestedParameters,
                                               const uint8_t            *parameterRequestList,
                                               uint32_t                  nbRequiredParameters,
                                               const uint8_t            *parameterRequiredList,
                                               uint32_t                  nbClientOptions,
                                               const DHCP_ClientOptions_t *client_options,
                                               int                       family,
                                               struct client_config    **client_conf)
{
    struct client_config *clientconf_int = NULL;
    char * client_config_buffer = NULL;
    size_t client_config_buffer_size = 1024U;
    struct parse* parse = NULL;
    isc_result_t  status;
    SYSTEM_STATUS  ret_status = DHCP_STATUS_OK;
    const char *val = NULL;
    int token = -1;
    int i = -1;
    int offset = 0;
    uint32_t nbParsing = 0U;

    DIAG_DECLARE_FUNCTION("DHCP_cl_set_custom_config");

    /* ### Step 1 : Create a client state object and a client config object ###*/
    clientconf_int = (struct client_config *)dmalloc (sizeof (struct client_config),
                                                      __FILE__,
                                                      __LINE__);

    /* ### Step 2 : Set some basic config in the config structure ###*/
    /* Set some defaults... */
    clientconf_int->timeout = g_dhcp_config.timeout;
    clientconf_int->select_interval = g_dhcp_config.select_interval;
    clientconf_int->reboot_timeout = g_dhcp_config.reboot_timeout;
    clientconf_int->retry_interval = g_dhcp_config.retry_interval;
    clientconf_int->backoff_cutoff = g_dhcp_config.backoff_cutoff;
    clientconf_int->initial_interval = g_dhcp_config.initial_interval;

    /*
     * RFC 2131, section 4.4.1 specifies that the client SHOULD wait a
     * random time between 1 and 10 seconds. However, we choose to not
     * implement this default. If user is inclined to really have that
     * delay, he is welcome to do so, using 'initial-delay X;' parameter
     * in config file.
     */
    clientconf_int->initial_delay = g_dhcp_config.initial_delay;

    clientconf_int->bootp_policy = P_ACCEPT;
    clientconf_int->script_name = NULL;
    clientconf_int->requested_options = NULL;
    clientconf_int->omapi_port = -1;
    clientconf_int->do_forward_update = 1;
    /* Requested lease time, used by DHCPv6 (DHCPv4 uses the option cache)
     */
    clientconf_int->requested_lease = g_dhcp_config.requested_lease;

    (void)group_allocate(&clientconf_int->on_receipt,
                         __FILE__,
                         __LINE__);
    if (!clientconf_int->on_receipt)
    {
        ret_status = DHCP_STATUS_ERR_INTERNAL;
        goto end;
    }

    (void)group_allocate(&clientconf_int->on_transmission,
                         __FILE__,
                         __LINE__);
    if (!clientconf_int->on_transmission)
    {
        ret_status = DHCP_STATUS_ERR_INTERNAL;
        goto end;
    }


    /* ### Step 3 : Prepare the config buffer to be parsed ###*/
    /* Step 3.1 Allocate a buffer that will contain the config to be parsed */
    client_config_buffer = DHCP_CTX_malloc((uint32_t)client_config_buffer_size);
    if(NULL == client_config_buffer)
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }
    else
    {
        (void)memset(client_config_buffer,0,client_config_buffer_size);
    }

    /* Step 3.2 Set client options */
    ret_status = DHCP_Set_Client_Options(nbClientOptions,
                                         client_options,
                                         &client_config_buffer,
                                         &client_config_buffer_size,
                                         &offset,
                                         family);
    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        DHCP_DIAG_LOG_ERROR(("DHCP_Set_Client_Options failed with status : %#x", ret_status));
        goto end;
    }

    /* Step 3.3 Set requested options */
    ret_status = DHCP_Set_Requested_Parameters(nRequestedParameters,
                                               parameterRequestList,
                                               &client_config_buffer,
                                               &client_config_buffer_size,
                                               &offset,
                                               family);
    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        DHCP_DIAG_LOG_ERROR(("DHCP_Set_Requested_Parameters failed with status : %#x", ret_status));
        goto end;
    }

    /* Step 3.4 Set required options */
    ret_status = DHCP_Set_Required_Parameters(nbRequiredParameters,
                                              parameterRequiredList,
                                              &client_config_buffer,
                                              &client_config_buffer_size,
                                              &offset,
                                              family);
    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        DHCP_DIAG_LOG_ERROR(("DHCP_Set_Required_Parameters failed with status : %#x", ret_status));
        goto end;
    }

    /*## Step 4 : Create the parse structure to be used to read config ##*/
    parse = (struct parse *)0;
    status = new_parse (&parse,
                        -1,
                        client_config_buffer,
                        ((client_config_buffer_size) - 1U),
                        "client configuration",
                        0);
    if (status != ISC_R_SUCCESS)
    {
        DHCP_DIAG_LOG_FATAL(("can't begin client config!"));
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    /*## Step 5 : Parse the string of options using the parse struct ##*/
    DHCP_DIAG_LOG_INFO(("buffer to parse : \n%s",client_config_buffer));
    nbParsing = nbClientOptions;
    if((0 < nRequestedParameters)
          && (0 != parameterRequestList[0]))
    {
       nbParsing++;
    }
    if((0 < nbRequiredParameters)
          && (0 != parameterRequiredList[0]))
    {
       nbParsing++;
    }
    i = 1;
    do {
        /* If we've been through all options, faking a END_OF_FILE */
        if (i > nbParsing)
            parse -> bufix = parse -> buflen;
        token = peek_token (&val, (unsigned *)0, parse);
        if (token == END_OF_FILE)
        {
            break;
        }
        parse_client_statement (parse,
                                (struct interface_info *)0,
                                clientconf_int);
        i++;
    } while (1);
    status = (parse -> warnings_occurred ? ISC_R_BADPARSE : ISC_R_SUCCESS);
    (void)end_parse (&parse);

    if (ISC_R_BADPARSE == status)
    {
        DHCP_DIAG_LOG_ERROR(("bad option value\n"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        goto end;
    }

    end:

    *client_conf = clientconf_int;

    if(NULL != client_config_buffer)
    {
        (void)DHCP_CTX_free(client_config_buffer);
        client_config_buffer = NULL;
    }

    return ret_status;
}

static SYSTEM_STATUS DHCP_Set_Client_Options(uint32_t                    nbClientOptions,
                                             const DHCP_ClientOptions_t  * client_options,
                                             char                     ** buffer,
                                             size_t                    * buffer_size,
                                             int                       * offset,
                                             int                         family)
{
    char option_arg[DHCP_MAX_OPTION_LEN + 1];
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    size_t tmp_size = 0U;
    char * tmp_buf = NULL;
    int i = -1;
    struct option * option = NULL;
    uint32_t nbClientOptions_int = nbClientOptions;

    DIAG_DECLARE_FUNCTION("DHCP_Set_Client_Options");

    DHCP_DIAG_LOG_PARAMS(("nbClientOptions : %u",nbClientOptions));
    DHCP_DIAG_LOG_PARAMS(("client_options : %p",client_options));

    /* Update the number of parameters */
    if((0U < nbClientOptions_int)
            && (0U == client_options[(nbClientOptions_int - 1U)].optionCode))
    {
       nbClientOptions_int--;
    }

    for (i = 0; i < (int)nbClientOptions_int; i++)
    {
/*
 * According to the file src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/includes/dhcp.h:48
 * the DHCP_MAX_OPTION_LEN = 1500 - 236 - 28 = 1236
 * The biggest value which can be contained in a unit8_t is 256.
 * So, always true.
 */
#if 0
        if (client_options[i].optionValueLength > DHCP_MAX_OPTION_LEN)
        {
            DHCP_DIAG_LOG_ERROR(("cannot process option argument with length higher than 50\n"));
            ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            break;
        }
#endif

        option = NULL;
        if (DHCP_option_code_to_option_struct(client_options[i].optionCode,
                                              &option,
                                              family) != 0)
        {
            DHCP_DIAG_LOG_ERROR(("option unknown or invalid option number %d: %u\n",i,client_options[i].optionCode));
            ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
            break;
        }

        tmp_size = *offset;
        tmp_size += strlen("send");
        tmp_size += 2U /* 2 spaces */;
        tmp_size += strlen(option->name);
        tmp_size += strlen(";");
        tmp_size += strlen("\n");
        tmp_size += strlen(option_arg);
        tmp_size++;

        if(AF_INET6 == family)
        {
           tmp_size += strlen("dhcp6.");
        }

        if(*buffer_size <= tmp_size)
        {
            tmp_buf = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool, *buffer, (*buffer_size + 1024U));
            if(NULL == tmp_buf)
            {
                ret_status = DHCP_STATUS_ERR_NO_MEMORY;
                break;
            }
            else
            {
                *buffer = tmp_buf;
                *buffer_size += 1024U;
            }
        }

        if(AF_INET6 == family)
        {
           *offset += sprintf((*buffer + *offset),"send dhcp6.%s ", option->name);
        }
        else
        {
           *offset += sprintf((*buffer + *offset),"send %s ", option->name);
        }

        if (DHCP_format_option_statement(option->format,
                                         client_options[i].optionValue,
                                         client_options[i].optionValueLength,
                                         option_arg) != 0)
        {
            /* should never happen */
            ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
            break;
        }

        *offset += sprintf((*buffer + *offset),"%s;", option_arg);
        if (i != (int)(nbClientOptions_int))
        {
            *offset += sprintf((*buffer + *offset),"\n");
        }
    }

    return ret_status;
}

static SYSTEM_STATUS DHCP_Set_Requested_Parameters(uint32_t                    nRequestedParameters,
                                                   const uint8_t             * parameterRequestList,
                                                   char                     ** buffer,
                                                   size_t                    * buffer_size,
                                                   int                       * offset,
                                                   int                         family)
{
   SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
   size_t tmp_size = 0U;
   char * tmp_buf = NULL;
   int i = -1;
   struct option * option = NULL;
   uint32_t nRequestedParameters_int = nRequestedParameters;
   int offset_to_remove = 0;

   DIAG_DECLARE_FUNCTION("DHCP_Set_Requested_Parameters");

   DHCP_DIAG_LOG_PARAMS(("nRequestedParameters : %u",nRequestedParameters));
   DHCP_DIAG_LOG_PARAMS(("parameterRequestList : %p",parameterRequestList));

   /* Update the number of parameters */
   if((0U < nRequestedParameters_int)
         && (0U == parameterRequestList[(nRequestedParameters_int - 1U)]))
   {
      DHCP_DIAG_LOG_INFO(("Fixing nb requested parameters"));
      nRequestedParameters_int--;
   }

   tmp_size = *offset;
   tmp_size += strlen("request ");
   tmp_size++;
   if(*buffer_size <= tmp_size)
   {
      tmp_buf = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool, *buffer, (*buffer_size + 1024U));
      if(NULL == tmp_buf)
      {
         ret_status = DHCP_STATUS_ERR_NO_MEMORY;
         goto end;
      }
      else
      {
         *buffer = tmp_buf;
         *buffer_size += 1024U;
      }
   }
   *offset += sprintf((*buffer + *offset),"request ");
   offset_to_remove++;
   if(0 < nRequestedParameters_int)
   {
      offset_to_remove++;
   }

   for (i = 0; i < (int)nRequestedParameters_int; i++)
   {
      /* Get the string matching the option code */
      option = NULL;
      if (DHCP_option_code_to_option_struct(parameterRequestList[i],
                                            &option,
                                            family) != 0)
      {
         DHCP_DIAG_LOG_ERROR(("option unknown or invalid option number %d: %u\n",i,parameterRequestList[i]));
         ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
         break;
      }

      /* Add the string to the buffer */
      tmp_size = *offset;
      tmp_size += strlen(option->name);
      tmp_size += strlen(", ");
      tmp_size++;

      if(AF_INET6 == family)
      {
         tmp_size += strlen("dhcp6.");
      }

      if(*buffer_size <= tmp_size)
      {
         tmp_buf = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool,
                                             *buffer,
                                             (*buffer_size + 1024U));
         if(NULL == tmp_buf)
         {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
            break;
         }
         else
         {
            *buffer = tmp_buf;
            *buffer_size += 1024U;
         }
      }

      if(AF_INET6 == family)
      {
         *offset += sprintf((*buffer + *offset),"dhcp6.");
      }
      *offset += sprintf((*buffer + *offset),"%s, ", option->name);
   }

   if ((SYSTEM_STATUS_IS_OK(ret_status))
         && (i == (int)(nRequestedParameters_int)))
   {
      *offset -= offset_to_remove;
      *offset += sprintf((*buffer + *offset),";\n");  /* If it is the last one, move 2 bytes backward ", " */
   }

   end:

   return ret_status;
}

static SYSTEM_STATUS DHCP_Set_Required_Parameters(uint32_t                    nbRequiredParameters,
                                                  const uint8_t             * parameterRequiredList,
                                                  char                     ** buffer,
                                                  size_t                    * buffer_size,
                                                  int                       * offset,
                                                  int                         family)
{
   SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
   size_t tmp_size = 0U;
   char * tmp_buf = NULL;
   int i = -1;
   struct option * option = NULL;
   uint32_t nbRequiredParameters_int = nbRequiredParameters;
   int offset_to_remove = 0;

   DIAG_DECLARE_FUNCTION("DHCP_Set_Required_Parameters");

   DHCP_DIAG_LOG_PARAMS(("nbRequiredParameters : %u",nbRequiredParameters));
   DHCP_DIAG_LOG_PARAMS(("parameterRequiredList : %p",parameterRequiredList));

   /* Update the number of parameters */
   if((0U < nbRequiredParameters_int)
         && (0U == parameterRequiredList[(nbRequiredParameters_int - 1U)]))
   {
      nbRequiredParameters_int--;
   }

   tmp_size = *offset;
   tmp_size += strlen("require ");
   tmp_size++;

   if(*buffer_size <= tmp_size)
   {
      tmp_buf = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool,
                                          *buffer,
                                          (*buffer_size + 1024U));
      if(NULL == tmp_buf)
      {
         ret_status = DHCP_STATUS_ERR_NO_MEMORY;
         goto end;
      }
      else
      {
         *buffer = tmp_buf;
         *buffer_size += 1024U;
      }
   }
   *offset += sprintf((*buffer + *offset),"require ");
   offset_to_remove++;
   if(0 < nbRequiredParameters_int)
   {
      offset_to_remove++;
   }

   for (i = 0; i < (int)nbRequiredParameters_int; i++)
   {
      /* Get the string matching the option code */
      option = NULL;
      if (DHCP_option_code_to_option_struct(parameterRequiredList[i],
                                            &option,
                                            family) != 0)
      {
         DHCP_DIAG_LOG_ERROR(("option unknown or invalid option number %d: %u\n",i,parameterRequiredList[i]));
         ret_status = DHCP_STATUS_ERR_UNKNOWN_OPTION;
         break;
      }

      /* Add the string to the buffer */
      tmp_size = *offset;
      tmp_size += strlen(option->name);
      tmp_size += strlen(", ");
      tmp_size++;

      if(AF_INET6 == family)
      {
         tmp_size += strlen("dhcp6.");
      }

      if(*buffer_size <= tmp_size)
      {
         tmp_buf = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool,
                                             *buffer,
                                             (*buffer_size + 1024U));
         if(NULL == tmp_buf)
         {
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
            break;
         }
         else
         {
            *buffer = tmp_buf;
            *buffer_size += 1024U;
         }
      }

      if(AF_INET6 == family)
      {
         *offset += sprintf((*buffer + *offset),"dhcp6.");
      }
      *offset += sprintf((*buffer + *offset),"%s, ", option->name);
   }

   if ((SYSTEM_STATUS_IS_OK(ret_status))
         && (i == (int)(nbRequiredParameters_int)))
   {
      *offset -= offset_to_remove;
      *offset += sprintf((*buffer + *offset),";\n");  /* If it is the last one, move 2 bytes backward ", " */
   }

   end:

   return ret_status;
}

static int DHCP_option_code_to_option_struct(uint8_t          opcode,
                                             struct option ** option,
                                             int              family)
{
    int ret = -1;
    int idx = 0;
    uint8_t opcode_entry = 0U;

    DIAG_DECLARE_FUNCTION("DHCP_option_code_to_option_struct");
    DHCP_DIAG_LOG_PARAMS(("opcode : %u",opcode));

    if (family == AF_INET)
    {
       do
       {
          opcode_entry = dhcp_options[idx].code;
          if(opcode == opcode_entry)
          {
             *option = &dhcp_options[idx];
             DHCP_DIAG_LOG_INFO(("Option name %s (code :%d)",(*option)->name,(*option)->code));
             ret = 0;
             break;
          }
          idx++;

       }while(opcode_entry != 0U);
    }
#ifdef DHCPv6
    else if (family == AF_INET6)
    {

       do
       {
          opcode_entry = dhcpv6_options[idx].code;
          if(opcode == opcode_entry)
          {
             *option = &dhcpv6_options[idx];
             DHCP_DIAG_LOG_INFO(("Option name %s (code :%d)",(*option)->name,(*option)->code));
             ret = 0;
             break;
          }
          idx++;

       }while(opcode_entry != 0U);
    }
#endif
    else
    {
        DHCP_DIAG_LOG_ERROR(("Unsupported family\n"));
    }

    return ret;
}

static int DHCP_format_option_statement(const char   * format,
                                        void         * option_value,
                                        int            option_value_size,
                                        char         * buffer)
{
    uint8_t *b = (uint8_t *)option_value;
    int i = -1;
    int offset = -1;

    DIAG_DECLARE_FUNCTION("DHCP_format_option_statement");

    (void)memset((char *)buffer, 0, 51);  /* TODO : Why this is 51? Is it enough/too much ?*/

    switch (*format)
    {
        case 't':
            string:
            offset = sprintf(buffer, "\"");
        (void)strncpy((char *)(buffer + offset), (char *)b, option_value_size);
        (void)sprintf((char *)(buffer + offset) + option_value_size, "\"");
        break;

        case 'I':
            if(NULL == (inet_ntop(AF_INET,
                                  option_value,
                                  buffer,
                                  51)))
            {
                DHCP_DIAG_LOG_ERROR(("inet_ntop failed with errno : %d",errno));
                return -1;
            }
            break;

        case '6' :
            if(NULL == (inet_ntop(AF_INET6,
                                  option_value,
                                  buffer,
                                  51)))
            {
                DHCP_DIAG_LOG_ERROR(("inet_ntop failed with errno : %d",errno));
                return -1;
            }
            break;

        case 'X':
            for (i = 0; i < option_value_size; i++)
            {
                if ((!isascii(b [i]))
                        || (!isprint(b [i])))
                {
                    DHCP_DIAG_LOG_FATAL(("invalid parameter\n"));
                    return -1;
                }
            }
            /* hex format is used, hex number must be separated by ':' */
            if (strstr((char *)b, ":"))
            {
                (void)strcat(buffer, (const char *)option_value);
            }
            else
            {
                goto string;
            }
            break;

        case 'l':
            (void)sprintf(buffer, "%d", *((int32_t *)option_value));
            break;

        case 'L':
            u32:
            (void)sprintf(buffer, "%u", *((uint32_t *)option_value));
        break;

        case 's':
            (void)sprintf(buffer, "%d", *((int16_t *)option_value));
            break;

        case 'S':
            (void)sprintf(buffer, "%u", *((uint16_t *)option_value));
            break;

        case 'b':
            (void)sprintf(buffer, "%d", *((int8_t *)option_value));
            break;

        case 'B':
            (void)sprintf(buffer, "%u", *((uint8_t *)option_value));
            break;

        case 'T':
            goto u32;

        case 'f':
            (void)sprintf(buffer, "%d", *((uint8_t *)option_value));
            break;

        default:
            DHCP_DIAG_LOG_INFO(("format not handled\n"));
            return -1;
    }

    return 0;
}

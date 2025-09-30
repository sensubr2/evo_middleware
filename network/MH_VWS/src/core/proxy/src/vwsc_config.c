/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*########################## INCLUDE ######################*/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <openssl/md5.h>

#include "vwsc_config.h"
#include "vwsc_uhe_api.h"
#include "vwsc_api_rest.h"
#include "systemconfig.h"
#include "vwsc_common.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/


/*########################## TYPES ########################*/

/** @brief VWSC servers */
typedef enum
{
   VWSC_SERVER_CONFIG_OP_UNDEF = 0U,
   VWSC_SERVER_CONFIG_OP_UPDATE_MD5,
   VWSC_SERVER_CONFIG_OP_CHECK_MD5,
   VWSC_SERVER_CONFIG_OP_LASTVALUE
} VWSC_SERVER_CONFIG_OPERATION;


/*########################## MACROS #######################*/


/*#################### INTERNAL FUNCTIONS ##################*/
VWSC_STATIC SYSTEM_STATUS VWSC_MD5OnStoredUheServerConfiguration(VWSC_SERVER_CONFIG_OPERATION operation);


/** @brief Convert the destination value such as uhe_cmdc/uhe_pps/uhe_upm/uhe_hep
 *       /uhe_ctap/uhe_dctap/uhe_sgw to its corresponding integer value.
 *
 *  @param *destination_value - string (char *)
 *  @param *destination           - integer value (out)
 *
 *  @retval none
 */

VWSC_STATIC void VWSC_ConvertDestStringValueToIntValue
                                            (char *destination_value, int32_t *destination)
{
    int32_t ret_strcmp = 0;

    if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_cmdc", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_CMDC;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_pps", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_PPS;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_upm", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_UPM;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_hep", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_HEP;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_ctap", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_CTAP;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_dctap", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_DCTAP;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_sgw", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_SGW;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "platform", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_PLATFORM;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "gateway", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_GATEWAY;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "uhe_vgemultidrm", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "certificateprovisioning", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_PROVISIONING;
    }
    else if ((strcasecmp_s((const char *)destination_value, VWSC_MAX_CONFIG_PARAM_LENGTH,
            "csds", &ret_strcmp) == EOK) && (!ret_strcmp))
    {
        *destination = VWSC_REST_API_DESTINATION_UHE_CSDS;
    }
    else
    {
        VWSC_DIAG_LOG_WARN(("Invalid destination %s from vws.cfg", destination_value));
    }
    return;
}

/** @brief Read UHE Server (such as CMDC/PPS/UPM/HEP configurations)
 *
 *  @param config_handle - SYSTEMCONFIG handle
 *  @param server_type
 *  @param server_name (name used in configuration file, such as cmdc, pps, hep, upm
 *
 *  @retval VWS_STATUS_OK
 */
VWSC_STATIC SYSTEM_STATUS VWSC_ReadUheServerConfiguration(SYSTEMCONFIG_HANDLE config_handle,
                                                          const char *server_type,
                                                          const char *server_name,
                                                          VWSC_SERVER_t *server)
{
    char              section_name[80];
    char              keyword[80];
    uint32_t          server_name_len        = sizeof(server->name);
    uint32_t          server_scheme_len      = sizeof(server->scheme);
    uint32_t          server_userinfo_len    = sizeof(server->userinfo);
    uint32_t          server_url_len         = sizeof(server->url);
    uint32_t          server_prefix_len      = sizeof(server->prefix);
    uint32_t          server_timezone_len    = sizeof(server->timezone);
    int               str_status             = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_ReadUheServerConfiguration"));

    if(ERR_IS_NOTOK(strncpy_s((char *)server->server_type,
                             sizeof(server->server_type), (const char *)server_type,
                             strnlen_s(server_type, (size_t)(sizeof(server->server_type) -1)))))
    {
        VWSC_DIAG_LOG_WARN(("ERROR in copying server type param %s", server_type));
    }

    snprintf (section_name, sizeof (section_name), "vwsc_%s_server_configuration", server_name);
    section_name [sizeof (section_name) -1] = '\0';

    snprintf (keyword, sizeof (keyword), "%s_server_portnum", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->portnum) )
    {
        server->portnum = 8080;
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->portnum));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_connect_timeout", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->connect_timeout) )
    {
        server->connect_timeout = 15;  /* 15 seconds wait for connection to UHE */
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->connect_timeout));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_transfer_timeout", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->transfer_timeout) )
    {
        server->transfer_timeout = 60; /* max 60 seconds transfer time */
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->transfer_timeout));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_scheme", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_scheme_len,
                                                               server->scheme) )
    {
        strcpy(server->scheme, "http");
        VWSC_DIAG_LOG_WARN(("ERROR in reading %sfrom vws.cfg, default to %s", keyword, server->scheme));
    }
    else if (strcmp(server->scheme, "http") && strcmp(server->scheme, "https"))
    {
        VWSC_DIAG_LOG_WARN(("Invalid %s %s from vws.cfg, default to %s", keyword, server->scheme, "http"));
        strcpy(server->scheme, "http");
    }

    snprintf (keyword, sizeof (keyword), "%s_server_userinfo", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_userinfo_len,
                                                               server->userinfo) )
    {
        VWSC_DIAG_LOG_INFO(("No %s from vws.cfg", keyword));
        server->userinfo[0] = '\0';
    }

    snprintf (keyword, sizeof (keyword), "%s_server_name", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_name_len,
                                                               server->name) )
    {
        VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg", keyword));
        server->name[0] = '\0';
    }

    snprintf (keyword, sizeof (keyword), "%s_server_prefix", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_prefix_len,
                                                               server->prefix) )
    {
        VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg", keyword));
        server->prefix[0] = '\0';
    }

    snprintf (keyword, sizeof (keyword), "%s_server_url", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_url_len,
                                                               server->url) )
    {
        VWSC_DIAG_LOG_INFO(("ERROR in reading %s from vws.cfg", keyword));
        server->url[0] = '\0';
    }

    snprintf (keyword, sizeof (keyword), "%s_server_timezone", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                               section_name,
                                                               keyword,
                                                               &server_timezone_len,
                                                               server->timezone) )
    {
        VWSC_DIAG_LOG_INFO(("ERROR in reading %s from vws.cfg", keyword));
        server->timezone[0] = '\0';
    }
    snprintf (keyword, sizeof (keyword), "%s_server_number_of_tries", server_name);
    keyword [sizeof (keyword) -1] = '\0';

    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->no_of_tries) )
    {
        server->no_of_tries = 3;
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->no_of_tries));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_min_tls_version", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->min_tls_version) )
    {
        server->min_tls_version = 6;
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->no_of_tries));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_verify_host", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->verify_host) )
    {
        server->verify_host = 0;
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->verify_host));
    }

    snprintf (keyword, sizeof (keyword), "%s_server_verify_peer", server_name);
    keyword [sizeof (keyword) -1] = '\0';
    if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &server->verify_peer) )
    {
        server->verify_peer = 0;
        VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",
                            keyword,
                            server->verify_peer));
    }

    if(!strcmp(server_type,"pc_ctap"))
    {
        snprintf (keyword, sizeof (keyword), "%s_server_use_pc_ctap", server_name);
        keyword [sizeof (keyword) -1] = '\0';

        if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                                    section_name,
                                                                    keyword,
                                                                    &server->use_pc_ctap) )
        {
            server->use_pc_ctap = false;
            VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws_pc_ctap cfg, default to %u",
                                keyword,
                                server->use_pc_ctap));
        }

        VWSC_DIAG_LOG_INFO(("%s, use_pc_ctap: %u", server_name, server->use_pc_ctap));

        if(strcmp_s(server->name,server_name_len,"255.255.255.255",&str_status)== OK)
        {
            VWSC_DIAG_LOG_ERROR(("ERROR configuring IP to PC CTAP, set the right IP %s",
                                server->name));
        }
        if(server->portnum == 99999)
        {
            VWSC_DIAG_LOG_ERROR(("ERROR configuring portnum to PC CTAP, set the right portnum %d",
                                server->portnum));
        }
    }

    VWSC_DIAG_LOG_INFO(("%s server name : %s ", server_name, server->name ));

    VWSC_DIAG_LOG_INFO(("%s server port number : %d ", server_name, server->portnum ));

    VWSC_DIAG_LOG_INFO(("%s server conn timeout: %d ", server_name, server->connect_timeout ));

    VWSC_DIAG_LOG_INFO(("%s server xfer timeout: %d ", server_name, server->transfer_timeout ));

    VWSC_DIAG_LOG_INFO(("%s server timezone: %s ", server_name, server->timezone ));

    VWSC_DIAG_LOG_INFO(("%s server no_of_tries: %d ", server_name, server->no_of_tries ));

    return VWS_STATUS_OK;
}


/** @brief Read UHE Server (such as CMDC/PPS/UPM/HEP configurations)
 *
 *  @param config_handle - SYSTEMCONFIG handle
 *  @param server_type
 *  @param server_name (name used in configuration file, such as cmdc, pps, hep, upm
 *
 *  @retval VWS_STATUS_OK
 */
VWSC_STATIC SYSTEM_STATUS VWSC_ReadStoredUheServerConfiguration(const char *server_type,
                                                                    const char *server_type_name,
                                                                    VWSC_SERVER_TYPE server_type_enum)
{
    SYSTEM_STATUS        status = VWS_STATUS_ERROR;
    SYSTEM_STATUS        system_status;
    SYSTEMCONFIG_HANDLE  store_config_handle;

    do
    {
        if( VWS_STATUS_ERROR == VWSC_MD5OnStoredUheServerConfiguration(VWSC_SERVER_CONFIG_OP_CHECK_MD5) )
        {
           break;
        }

        system_status = SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_STORE_PATHNAME, &store_config_handle);
        if( SYSTEM_STATUS_IS_OK(system_status) )
        {
            status = VWS_STATUS_OK;
            VWSC_ReadUheServerConfiguration(store_config_handle, server_type, server_type_name,
                                                            VWSC_GET_UHE_SERVER(server_type_enum));
            SYSTEMCONFIG_CloseFile(store_config_handle);
        }
    } while(0);

    return status;
}


VWSC_STATIC SYSTEM_STATUS VWSC_ReadUHEServerInstaceListConfiguration(SYSTEMCONFIG_HANDLE config_handle,
                                                                    const char *server_type,
                                                                    const char *server_type_name,
                                                                    VWSC_SERVER_TYPE server_type_enum)
{
    SYSTEM_STATUS system_status = VWS_STATUS_ERROR;
    char servers_type_instance_name[64] = {'\0'};
    VWSC_SERVER_t *server_type_instance_list = NULL;
    VWSC_SERVER_t *active_server = VWSC_GET_UHE_SERVER(server_type_enum);
    int active_server_name_length = strlen(active_server->name);
    int active_server_available = FALSE;
    int servers_type_instance_total = 0;
    int int_value = 0;
    int instance_not_matched = 0;

    do
    {
        snprintf (servers_type_instance_name, sizeof (servers_type_instance_name), "vwsc_%s_servers_instance",server_type_name);
        if( !SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    "vwsc_servers_settings",
                                                    servers_type_instance_name,
                                                    &servers_type_instance_total)) )
        {
           break;
        }

        if(servers_type_instance_total > 0)
        {
          system_status = VWS_STATUS_OK;
          VWSC_SET_UHE_SERVERS_INSTANCE_LIST_COUNT(server_type_enum,servers_type_instance_total);
          VWSC_SET_UHE_SERVERS_INSTANCE_LIST(server_type_enum,NULL);
          VWSC_SET_UHE_SERVERS_INSTANCE_LIST(server_type_enum,((VWSC_SERVER_t*)malloc(sizeof(VWSC_SERVER_t)*servers_type_instance_total)));
          server_type_instance_list = VWSC_GET_UHE_SERVERS_INSTANCE_LIST(server_type_enum);
          for (int_value=0; int_value<servers_type_instance_total; int_value++)
          {
            snprintf (servers_type_instance_name, sizeof (servers_type_instance_name), "%s_%d",server_type_name,int_value);
            servers_type_instance_name [sizeof (servers_type_instance_name) -1] = '\0';
            VWSC_ReadUheServerConfiguration(config_handle, server_type, servers_type_instance_name, &server_type_instance_list[int_value]);

            strcmp_s(active_server->name,active_server_name_length,server_type_instance_list[int_value].name,&instance_not_matched);
            if (!instance_not_matched)
            {
                server_type_instance_list[int_value].active_status = true;
                active_server_available = TRUE;
            }
          }
          if (!active_server_available)
          {
             /* no name matched, indicates stb points to edited server address */
             server_type_instance_list[int_value-1].active_status = true;
          }
        }
    }
    while(0);

    return system_status;
}


VWSC_STATIC SYSTEM_STATUS VWSC_MD5OnStoredUheServerConfiguration(VWSC_SERVER_CONFIG_OPERATION operation)
{
    #define BUFFER_SIZE 1024
    #define MD5_CALCULATED_BUFFER_LENGTH MD5_DIGEST_LENGTH*2+2  /* Write 32 bytes to .md5 file + buffer 2 bytes*/
    SYSTEM_STATUS system_status = VWS_STATUS_ERROR;
    unsigned char md5_digest[MD5_DIGEST_LENGTH];
    unsigned char md5_calculated_print[MD5_DIGEST_LENGTH*2+2];
    int int_value = 0;
    FILE *file_ptr = NULL;
    MD5_CTX mdContext = {0};
    int bytes;
    unsigned char buffer[BUFFER_SIZE];
    unsigned char *open_mode = NULL;

    do
    {
        file_ptr = fopen (VWSC_DEFAULT_STORE_PATHNAME, "rb");
        if (file_ptr == NULL)
        {
           VWSC_DIAG_LOG_ERROR(("File Creation Error!!!"));
           break;
        }
        MD5_Init (&mdContext);
        while ((bytes = fread (buffer, 1, BUFFER_SIZE, file_ptr)) != 0)
        {
            MD5_Update (&mdContext, buffer, bytes);
        }
        MD5_Final (md5_digest,&mdContext);
        fclose (file_ptr);

        memset(buffer, 0, BUFFER_SIZE);
        int_value = snprintf(buffer, BUFFER_SIZE, "%s.md5", VWSC_DEFAULT_STORE_PATHNAME);
        buffer[int_value] = '\0';
        if(operation == VWSC_SERVER_CONFIG_OP_UPDATE_MD5)
        {
            open_mode = "w+" ;
        }
        else
        {
            open_mode = "r" ;
        }
        file_ptr = fopen (buffer, open_mode);
        if (file_ptr == NULL)
        {
           VWSC_DIAG_LOG_ERROR(("File Creation Error!!!"));
           break;
        }
        if(operation == VWSC_SERVER_CONFIG_OP_UPDATE_MD5)
        {
            for(int_value = 0; int_value < MD5_DIGEST_LENGTH; int_value++)
            {
                fprintf(file_ptr,"%02x", md5_digest[int_value]);
            }
            fprintf(file_ptr, "-%s-%s", VWSC_DEFAULT_STORE_VERSION, VWSC_DEFAULT_STORE_PATHNAME);
            system_status = VWS_STATUS_OK;
        }
        else if(operation == VWSC_SERVER_CONFIG_OP_CHECK_MD5)
        {
            bytes = fread (buffer, 1, MD5_DIGEST_LENGTH*2, file_ptr);
            for(int_value = 0; int_value < MD5_DIGEST_LENGTH; int_value++)
            {
                snprintf(&(md5_calculated_print[int_value*2]), (MD5_DIGEST_LENGTH-int_value+1)*2, "%02x", md5_digest[int_value]);
            }
            if(memcmp(md5_calculated_print, buffer, MD5_DIGEST_LENGTH*2) == 0)
            {
                system_status = VWS_STATUS_OK;
            }
        }

        fclose(file_ptr);

    } while(0);

    return system_status;
}



/*#################### PUBLIC FUNCTIONS ##################*/

/** -------------------------------------------------------------------------------- **/
/** @brief Read the values from memory_configuration and list_configuration sections in vws.cfg.
 *  @retval : VWS_STATUS_OK or VWS_STATUS_ERROR
 */
/** @brief Read all values from vws.cfg.*/
SYSTEM_STATUS VWSC_Read_InitialisationValues(void)
{
   SYSTEM_STATUS        status = VWS_STATUS_ERROR;
   SYSTEM_STATUS        system_status;
   SYSTEMCONFIG_HANDLE  config_handle;
   const char    httpserver_section[] = "vwsc_httpserver_configuration";
   const char    https_server_section[] = "vwsc_https_server_configuration";
   const char    vwsc_common_section[] = "vwsc_common_configuration";
   const char    memory_section[] = "vwsc_memory_configuration";
   uint32_t      pool_name_len = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
   uint32_t      ctrlfile_length = (uint32_t) VWS_URL_MAX_LENGTH;
   uint32_t      httpserver_ipaddr_len = sizeof(VWSC_GET_HTTPSERVER_IPADDR());
   uint32_t      https_server_ipaddr_len = sizeof(VWSC_GET_HTTPS_SERVER_IPADDR());
   uint32_t      https_server_realm_len = sizeof(VWSC_GET_HTTPS_SERVER_REALM());
   uint32_t      https_server_user_len = sizeof(VWSC_GET_HTTPS_SERVER_USER());
   uint32_t      https_server_passwd_len = sizeof(VWSC_GET_HTTPS_SERVER_PASSWD());
   uint32_t      sgw_security_scheme_len = sizeof(VWSC_GET_SGW_SECURITY_SCHEME());

   uint32_t      i=0;

   VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Read_InitialisationValues()"));

   /* Populate default values */
   strcpy(VWSC_GET_HTTPSERVER_IPADDR(), "0.0.0.0");
   VWSC_GET_HTTPSERVER_PORTNUM() = 8080;
   VWSC_GET_UHE_PROVISIONING_ENABLE() = true;
   VWSC_GET_GW_PROVISIONING_ENABLE() = false;
   VWSC_GET_BLOCK_LIST_NUM() = 0U;

   VWSC_GET_HTTPS_SERVER_ENABLE() = false;
   strcpy(VWSC_GET_HTTPS_SERVER_IPADDR(), "0.0.0.0");
   VWSC_GET_HTTPS_SERVER_PORTNUM() = 8082;
   VWSC_GET_HTTPS_SERVER_REALM()[0] = '\0';
   VWSC_GET_HTTPS_SERVER_USER()[0] = '\0';
   VWSC_GET_HTTPS_SERVER_PASSWD()[0] = '\0';
   strcpy(VWSC_GET_BASE_URI(), "/*");

   VWSC_GET_SGWSERVER_IPADDR()[0] = '\0';
   VWSC_GET_SGWSERVER_PORTNUM() = 0;

   strcpy((char*)VWSC_GET_MEM_POOL_NAME(), "VWSC_POOL");
   VWSC_GET_MEM_POOL_SIZE() = 65536;
   VWSC_GET_MEM_POOL_FLAG() = 65536;

   /* Open the file */
    system_status = SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_PATHNAME, &config_handle);

   /* No error in opening file */
   if( SYSTEM_STATUS_IS_OK(system_status) )
   {
      /* Get HTTP server configuration */
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 httpserver_section,
                                                                 "vwsc_httpserver_ipaddr",
                                                                 &httpserver_ipaddr_len,
                                                                 VWSC_GET_HTTPSERVER_IPADDR()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_httpserver_ipaddr from vws.cfg, default to %s",
                             VWSC_GET_HTTPSERVER_IPADDR()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                  httpserver_section,
                                                                  "vwsc_httpserver_portnum",
                                                                  &VWSC_GET_HTTPSERVER_PORTNUM()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_httpserver_portnum from vws.cfg, default to %u",
                             VWSC_GET_HTTPSERVER_PORTNUM()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                                  httpserver_section,
                                                                  "vwsc_gw_provisioning_enabled",
                                                                  &VWSC_GET_GW_PROVISIONING_ENABLE()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_gw_provisioning_enabled from vws.cfg, default to %u",
                             VWSC_GET_GW_PROVISIONING_ENABLE()));
      }
      /* Get HTTPS server configuration */
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                                  https_server_section,
                                                                  "vwsc_https_server_enable",
                                                                  &VWSC_GET_HTTPS_SERVER_ENABLE()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_enable from vws.cfg, default to %u",
                             VWSC_GET_HTTPS_SERVER_ENABLE()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 https_server_section,
                                                                 "vwsc_https_server_ipaddr",
                                                                 &https_server_ipaddr_len,
                                                                 VWSC_GET_HTTPS_SERVER_IPADDR()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_ipaddr from vws.cfg, default to %s",
                             VWSC_GET_HTTPS_SERVER_IPADDR()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                  https_server_section,
                                                                  "vwsc_https_server_portnum",
                                                                  &VWSC_GET_HTTPS_SERVER_PORTNUM()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_portnum from vws.cfg, default to %u",
                             VWSC_GET_HTTPS_SERVER_PORTNUM()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 https_server_section,
                                                                 "vwsc_https_server_realm",
                                                                 &https_server_realm_len,
                                                                 VWSC_GET_HTTPS_SERVER_REALM()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_realm from vws.cfg, default to %s",
                             VWSC_GET_HTTPS_SERVER_REALM()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 https_server_section,
                                                                 "vwsc_https_server_user",
                                                                 &https_server_user_len,
                                                                 VWSC_GET_HTTPS_SERVER_USER()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_user from vws.cfg, default to %s",
                             VWSC_GET_HTTPS_SERVER_USER()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 https_server_section,
                                                                 "vwsc_https_server_passwd",
                                                                 &https_server_passwd_len,
                                                                 VWSC_GET_HTTPS_SERVER_PASSWD()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_https_server_passwd from vws.cfg, default to %s",
                             VWSC_GET_HTTPS_SERVER_PASSWD()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 httpserver_section,
                                                                 "vwsc_httpserver_uri",
                                                                 &httpserver_ipaddr_len,
                                                                 VWSC_GET_BASE_URI()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_httpserver_uri from vws.cfg, default to %s",
                             VWSC_GET_BASE_URI()));
      }

      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 vwsc_common_section,
                                                                 "sgw_security_scheme",
                                                                 &sgw_security_scheme_len,
                                                                 VWSC_GET_SGW_SECURITY_SCHEME()) )
      {
         VWSC_DIAG_LOG_ERROR(("ERROR in reading sgw_security_scheme from vws.cfg"));
      }

      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                                 vwsc_common_section,
                                                                 "vwsc_uhe_provisioning_enabled",
                                                                 &VWSC_GET_UHE_PROVISIONING_ENABLE()))
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_uhe_provisioning_enabled from vws.cfg, default to %u",
                             VWSC_GET_UHE_PROVISIONING_ENABLE()));
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                 vwsc_common_section,
                                                                 "vwsc_number_of_whitelist_urls",
                                                                 &VWSC_GET_NUMBER_OF_WHITELIST_URL()))
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_number_of_whitelist_urls from vws.cfg, default to %u",
                             VWSC_GET_NUMBER_OF_WHITELIST_URL()));
      }
      else
      {
         char      whitelistUrlKey[25]={'\0'};
         uint32_t  whitelistUrlLen = VWS_MAX_URI_LEN;

         if(VWSC_GET_NUMBER_OF_WHITELIST_URL()>MAX_WHITELIST_URL)
            VWSC_DIAG_LOG_WARN(("WARNING: Number of Whitelist URl is more than MAX."));

         for (i=0U; i<VWSC_GET_NUMBER_OF_WHITELIST_URL() && i<MAX_WHITELIST_URL; i++)
          {

            snprintf(whitelistUrlKey, sizeof(whitelistUrlKey), "vwsc_whitelist_url_%u", i+1);

            if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 vwsc_common_section,
                                                                 whitelistUrlKey,
                                                                 &whitelistUrlLen,
                                                                 VWSC_GET_WHITELIST_URLS(i).whitelist_url) )
            {
                VWSC_DIAG_LOG_ERROR(("ERROR in reading whitelist url  %d from vws.cfg", i+1));
                VWSC_GET_WHITELIST_URLS(i).whitelist_url[0U] = '\0';
            }
            VWSC_DIAG_LOG_INFO(("Config whitelist url %d: %s ", i+1, VWSC_GET_WHITELIST_URLS(i).whitelist_url));
          }
      }
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                 vwsc_common_section,
                                                                 "vwsc_cache_block_list_num",
                                                                 &VWSC_GET_BLOCK_LIST_NUM()))
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_cache_block_list_num from vws.cfg, default to %u",
                             VWSC_GET_BLOCK_LIST_NUM()));
      }
      else
      {
          for (i=0U; i<VWSC_GET_BLOCK_LIST_NUM() && i<CACHE_BLOCK_LIST_MAX; i++)
          {
            char      blockKey[25];
            uint32_t  blockHostLen = VWS_MAX_REST_HOST_LENGTH;

            snprintf(blockKey, sizeof(blockKey), "vwsc_cache_block_%u", i+1);

            if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                 vwsc_common_section,
                                                                 blockKey,
                                                                 &blockHostLen,
                                                                 VWSC_GET_BLOCK_LIST_Array(i).host) )
            {
                VWSC_DIAG_LOG_ERROR(("ERROR in reading block list item %d from vws.cfg", i+1));
                VWSC_GET_BLOCK_LIST_Array(i).host[0U] = '\0';
            }
            VWSC_DIAG_LOG_INFO(("Config block list item %d: %s ", i+1, VWSC_GET_BLOCK_LIST_Array(i).host));
          }
      }

      VWSC_ReadUheServerConfiguration(config_handle, "cmdc", "cmdc", VWSC_GET_UHE_SERVER(VWSC_SERVER_CMDC));

      VWSC_ReadUheServerConfiguration(config_handle, "pps", "pps", VWSC_GET_UHE_SERVER(VWSC_SERVER_PPS));

      VWSC_ReadUheServerConfiguration(config_handle, "upm", "upm", VWSC_GET_UHE_SERVER(VWSC_SERVER_UPM));

      VWSC_ReadUheServerConfiguration(config_handle, "hep", "hep", VWSC_GET_UHE_SERVER(VWSC_SERVER_HEP));

      VWSC_ReadUheServerConfiguration(config_handle, "ctap",  "ctap", VWSC_GET_UHE_SERVER(VWSC_SERVER_CTAP));

      VWSC_ReadUheServerConfiguration(config_handle, "dctap",  "dctap", VWSC_GET_UHE_SERVER(VWSC_SERVER_DCTAP));

      VWSC_ReadUheServerConfiguration(config_handle, "gateway",  "gateway", VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY));

      VWSC_ReadUheServerConfiguration(config_handle, "vgemultidrm", "vgemultidrm", VWSC_GET_UHE_SERVER(VWSC_SERVER_VGEMULTIDRM));

      VWSC_ReadUheServerConfiguration(config_handle, "certificateprovisioning", "certificateprovisioning", VWSC_GET_UHE_SERVER(VWSC_SERVER_PROVISIONING));

      if( VWS_STATUS_OK != VWSC_ReadStoredUheServerConfiguration("csds", "csds", VWSC_SERVER_CSDS) )
      {
        /* Read from Project config only if flash read fails */
        VWSC_ReadUheServerConfiguration(config_handle, "csds", "csds", VWSC_GET_UHE_SERVER(VWSC_SERVER_CSDS));
      }

      VWSC_ReadUHEServerInstaceListConfiguration(config_handle, "csds", "csds", VWSC_SERVER_CSDS);

      VWSC_ReadUheServerConfiguration(config_handle, "pc_ctap", "pc_ctap", VWSC_GET_UHE_SERVER(VWSC_SERVER_PC_CTAP));

      if (SYSTEM_STATUS_IS_OK(system_status))
      {
         /* return OK */
         status = VWS_STATUS_OK;

         VWSC_DIAG_LOG_INFO(("http server ip address : %s ", VWSC_GET_HTTPSERVER_IPADDR() ));

         VWSC_DIAG_LOG_INFO(("http server port number : %d ", VWSC_GET_HTTPSERVER_PORTNUM() ));

         VWSC_DIAG_LOG_INFO(("base uri : %s ", VWSC_GET_BASE_URI() ));

         VWSC_DIAG_LOG_INFO(("https server ip address : %s ", VWSC_GET_HTTPS_SERVER_IPADDR() ));

         VWSC_DIAG_LOG_INFO(("https server port number: %d ", VWSC_GET_HTTPS_SERVER_PORTNUM() ));

         VWSC_DIAG_LOG_INFO(("https server realm      : %s ", VWSC_GET_HTTPS_SERVER_REALM() ));

         VWSC_DIAG_LOG_INFO(("https server user name  : %s ", VWSC_GET_HTTPS_SERVER_USER() ));

         VWSC_DIAG_LOG_INFO(("https server password   : %s ", VWSC_GET_HTTPS_SERVER_PASSWD() ));

         VWSC_DIAG_LOG_INFO(("sgw security scheme : %s ", VWSC_GET_SGW_SECURITY_SCHEME() ));
      }


      /* Initialize the classif keys buffer */
      memset(VWSC_GET_MEM_POOL_NAME(), 0x00, (size_t)MEMMAN_API_MAX_POOL_NAME_LEN);

      /* Get memory pool setting */
      if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                memory_section,
                                                                "vwsc_pool_name",
                                                                &pool_name_len,
                                                                (char*)VWSC_GET_MEM_POOL_NAME()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_pool_name from vws.cfg, default to %s",
                             (char*)VWSC_GET_MEM_POOL_NAME()));
         strcpy((char*)VWSC_GET_MEM_POOL_NAME(), "VWSC_POOL");
      }
      if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                 memory_section,
                                                                 "vwsc_pool_size",
                                                                 &VWSC_GET_MEM_POOL_SIZE()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_pool_size from vws.cfg, default to %u",
                             VWSC_GET_MEM_POOL_SIZE()));
      }
      if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                 memory_section,
                                                                 "vwsc_pool_flags",
                                                                 &VWSC_GET_MEM_POOL_FLAG()) )
      {
         VWSC_DIAG_LOG_WARN(("ERROR in reading vwsc_pool_flags from vws.cfg, default to %u",
                             VWSC_GET_MEM_POOL_FLAG()));
      }

      /* return OK */
      status = VWS_STATUS_OK;

      VWSC_DIAG_LOG_INFO(("vws memory pool name : %s ", VWSC_GET_MEM_POOL_NAME() ));

      VWSC_DIAG_LOG_INFO(("vws memory pool size : %d ", VWSC_GET_MEM_POOL_SIZE() ));

      VWSC_DIAG_LOG_INFO(("vws memory pool flag : %d ", VWSC_GET_MEM_POOL_FLAG() ));


      /* close the file */
      system_status =  SYSTEMCONFIG_CloseFile(config_handle);
      if (!SYSTEM_STATUS_IS_OK(system_status))
      {
        VWSC_DIAG_LOG_ERROR(("ERROR in closing vws.cfg"));
        status = VWS_STATUS_ERROR;
      }
   }
   else /* error in opening the file */
   {
      VWSC_DIAG_LOG_ERROR(("ERROR in opening vws.cfg"));
      status = VWS_STATUS_ERROR;
   }

   VWSC_DIAG_LOG_FN_EXIT(status);

   return VWS_STATUS_OK; /* default value is ok */
}


/** @brief Update UHE Server (such as GATEWAY configurations)
 *
 *  @param server_type
 *  @param server_ip - IP Address of the server
 *
 *  @retval VWS_STATUS_OK
 */
SYSTEM_STATUS VWSC_Update_ServerIPAddress(VWSC_SERVER_TYPE server_type,
                                                            char *server_ip)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;

    VWSC_SERVER_t *server = VWSC_GET_UHE_SERVER(server_type);

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Update_ServerIPAddress"));

    if((server != NULL ) && (server_ip != NULL))
    {
        strcpy_s(server->name, 16, server_ip);

        VWSC_DIAG_LOG_INFO((" server type: %d,server name: %s, server ip: %s ", server_type, server->name ,server_ip ));

        status = VWS_STATUS_OK;
    }
    return status;
}


/** -------------------------------------------------------------------------------- **/
/** @brief Read the values from restful_configuration in vws.cfg.
 *  @retval : VWS_STATUS_OK or VWS_STATUS_ERROR
 */
SYSTEM_STATUS VWSC_Read_RestfulConfiguration(void)
{
   SYSTEM_STATUS        system_status;
   SYSTEMCONFIG_HANDLE  config_handle;
   const char    restful_section[] = "vwsc_restful_configuration";
   const char    http_section[] = "vwsc_http_configuration";
   uint32_t      api_paths_count;
   uint32_t      restful_api_count;
   uint32_t      http_async_thread_priority=HTTP_API_ASYNC_THR_PRIORITY_DEFAULT;
   int32_t       i;
   VWSC_SERVER_t *server = NULL;

   VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Read_RestfulConfiguration()"));

   VWSC_SET_API_PATHS_Array(NULL);
   VWSC_SET_REST_API_Array(NULL);

   /* Open the file */
   system_status = SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_PATHNAME, &config_handle);

   /* No error in opening file */
   if( SYSTEM_STATUS_IS_OK(system_status) )
   {
      /* Get HTTP async thread priority */
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                  http_section,
                                                                  "vwsc_http_async_thread_priority",
                                                                  &http_async_thread_priority) )
      {
         VWSC_DIAG_LOG_ERROR(("ERROR in reading VWSC_HTTP_ASYNC_PRIO from vws.cfg"));
         http_async_thread_priority=HTTP_API_ASYNC_THR_PRIORITY_DEFAULT;
      }
      VWSC_SET_HTTP_ASYNC_THREAD_PRIORITY(http_async_thread_priority);

      /* Get HTTP server configuration */
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                  http_section,
                                                                  "vwsc_paths_count",
                                                                  &api_paths_count) )
      {
         VWSC_DIAG_LOG_ERROR(("ERROR in reading vwsc_restful_paths_count from vws.cfg"));
      }
      else if (api_paths_count > 0)
      {
         VWSC_SET_API_PATHS_Array((VWSC_API_PATH_t*)VWSC_Util_Alloc(sizeof(VWSC_API_PATH_t)*api_paths_count));
         VWSC_SET_NUM_API_PATHS(api_paths_count);

         for (i = 0; i < api_paths_count; i++)
         {
             char path_prefix[80] = {0};
             uint32_t path_prefix_len = VWSC_MAX_REST_PATH_LENGTH;

             memset(&VWSC_GET_API_PATHS_Array()[i], 0, sizeof(VWSC_API_PATH_t));

             snprintf(path_prefix, sizeof(path_prefix), "vwsc_path_prefix_%u", i+1);

             if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                        http_section,
                                                                        path_prefix,
                                                                        &path_prefix_len,
                                                                        VWSC_GET_API_PATHS_Array()[i].uri_path) )
             {
                 VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg", path_prefix));
             }
             else
             {
                 char host[80] = {0};
                 uint32_t host_len = VWS_MAX_REST_HOST_LENGTH;
                 char port[80] = {0};

                 snprintf(host, sizeof(host), "vwsc_path_host_%u", i+1);
                 snprintf(port, sizeof(port), "vwsc_path_port_%u", i+1);

                 if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                        http_section,
                                                                        host,
                                                                        &host_len,
                                                                        VWSC_GET_API_PATHS_Array()[i].host) )
                 {
                     VWSC_DIAG_LOG_INFO(("Couldn't read host for prefix %s",  VWSC_GET_API_PATHS_Array()[i].uri_path));
                 }
                 else
                 {
                     VWSC_DIAG_LOG_INFO(("READ host %s for prefix %s",  VWSC_GET_API_PATHS_Array()[i].host, VWSC_GET_API_PATHS_Array()[i].uri_path));
                 }

                 VWSC_GET_API_PATHS_Array()[i].port = 0;
                 system_status = SYSTEMCONFIG_GetIntegerValue( config_handle,
                                                               http_section,
                                                               port,
                                                               &VWSC_GET_API_PATHS_Array()[i].port);
                 if (system_status != SYSTEMCONFIG_STATUS_OK)
                 {
                     VWSC_DIAG_LOG_INFO(("Couldn't read port for prefix %s status %d",  VWSC_GET_API_PATHS_Array()[i].uri_path, system_status));
                 }
                 else
                 {
                     VWSC_DIAG_LOG_INFO(("READ port %d for prefix %s",  VWSC_GET_API_PATHS_Array()[i].port, VWSC_GET_API_PATHS_Array()[i].uri_path));
                 }
             }
         }
      }

      /* Get HTTP server configuration */
      if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                  restful_section,
                                                                  "vwsc_restful_api_count",
                                                                  &restful_api_count) )
      {
         VWSC_DIAG_LOG_ERROR(("ERROR in reading vwsc_restful_api_count from vws.cfg"));
      }
      else if (restful_api_count > 0)
      {
         VWSC_SET_REST_API_Array((VWSC_REST_API_t*)VWSC_Util_Alloc(sizeof(VWSC_REST_API_t)*restful_api_count));
         VWSC_SET_NUM_REST_API(restful_api_count);

         for (i = 0; i < restful_api_count; i++)
         {
             char command_param[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char query_param[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char destination_param[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char destination_value[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char alternate_dest_param[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char alternate_dest_value[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};
             char connectivity_check_param[VWSC_MAX_CONFIG_PARAM_LENGTH] = {0};

             uint32_t command_value_len = VWSC_MAX_REST_PATH_LENGTH;
             uint32_t query_value_len = VWSC_MAX_REST_PATH_LENGTH;
             uint32_t destination_value_len = sizeof(destination_value);
             uint32_t alt_dest_value_len = sizeof(alternate_dest_value);

             memset(&VWSC_GET_REST_API_Array()[i], 0, sizeof(VWSC_REST_API_t));

             snprintf(command_param, sizeof(command_param), "vwsc_restful_api_command_%u", i+1);
             snprintf(query_param, sizeof(query_param), "vwsc_restful_api_query_%u", i+1);
             snprintf(destination_param, sizeof(destination_param), "vwsc_restful_api_destination_%u", i+1);
             snprintf(alternate_dest_param, sizeof(alternate_dest_param), "vwsc_restful_api_alter_dest_%u", i+1);
             snprintf(connectivity_check_param, sizeof(connectivity_check_param), "vwsc_restful_api_conn_param_%u", i+1);

             if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                        restful_section,
                                                                        command_param,
                                                                        &command_value_len,
                                                                        VWSC_GET_REST_API_Array()[i].command) )
             {
                 VWSC_DIAG_LOG_ERROR(("ERROR in reading %s from vws.cfg", command_param));
             }

             else
             {
                 VWSC_DIAG_LOG_INFO(("RESTFUL[%u].command = %s", i+1, VWSC_GET_REST_API_Array()[i].command));
                 int regerr = regcomp(&VWSC_GET_REST_API_Array()[i].regex_cmd, VWSC_GET_REST_API_Array()[i].command, (REG_EXTENDED|REG_NOSUB));

                 if (regerr)
                 {
                     char regerr_buf[1000] = "";
                     regerror(regerr, &VWSC_GET_REST_API_Array()[i].regex_cmd, regerr_buf, sizeof(regerr_buf));
                     VWSC_DIAG_LOG_ERROR(("ERROR process regular expression %s, error code %u, error msg: %s",
                                          VWSC_GET_REST_API_Array()[i].command, regerr, regerr_buf));
                 }

                 VWSC_GET_REST_API_Array()[i].query[0] = '\0';
                 SYSTEMCONFIG_GetStringValue(config_handle,
                                             restful_section,
                                             query_param,
                                             &query_value_len,
                                             VWSC_GET_REST_API_Array()[i].query);

                 if (VWSC_GET_REST_API_Array()[i].query[0]) // query param is an optional field, so just skip it when it is not present or empty
                 {
                     regerr = regcomp(&VWSC_GET_REST_API_Array()[i].regex_query, VWSC_GET_REST_API_Array()[i].query, (REG_EXTENDED|REG_NOSUB));
                     if (regerr)
                     {
                         char regerr_buf[1000] = "";
                         regerror(regerr, &VWSC_GET_REST_API_Array()[i].regex_query, regerr_buf, sizeof(regerr_buf));
                         VWSC_DIAG_LOG_ERROR(("ERROR process regular expression %s, error code %u, error msg: %s",
                                              VWSC_GET_REST_API_Array()[i].query, regerr, regerr_buf));
                     }
                 }

                 VWSC_GET_REST_API_Array()[i].destination = VWSC_REST_API_DESTINATION_PLATFORM;
                 if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                            restful_section,
                                                                            destination_param,
                                                                            &destination_value_len,
                                                                            destination_value) )
                 {
                     VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg", destination_param));
                 }
                 else
                 {
                    VWSC_ConvertDestStringValueToIntValue(destination_value,
                                               &VWSC_GET_REST_API_Array()[i].destination);
                    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PC_CTAP);
                    VWSC_DIAG_LOG_INFO(("checking if PC CTAP has to be used %u from vws_PC_CTAP.cfg", server->use_pc_ctap));
                    if(server->use_pc_ctap == TRUE)
                    {
                        if(!strncmp(VWSC_GET_REST_API_Array()[i].command,"^/ctap",6))
                        {
                            VWSC_GET_REST_API_Array()[i].destination = VWSC_REST_API_DESTINATION_UHE_PC_CTAP;
                            VWSC_DIAG_LOG_WARN(("Overwriting destination as PC CTAP is to be used %u", VWSC_GET_REST_API_Array()[i].destination));
                        }
                    }
                 }

                 VWSC_GET_REST_API_Array()[i].alternate_dest = VWSC_REST_API_DESTINATION_INVALID;
                 if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                            restful_section,
                                                                            alternate_dest_param,
                                                                            &alt_dest_value_len,
                                                                            alternate_dest_value))
                 {
                     VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg", alternate_dest_param));
                 }
                 else
                 {
                    VWSC_ConvertDestStringValueToIntValue(alternate_dest_value,
                                              &VWSC_GET_REST_API_Array()[i].alternate_dest);
                 }
                 /* Read connectivity check requirement from cfg */
                 if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue( config_handle,
                                                               restful_section,
                                                               connectivity_check_param,
                                                               &VWSC_GET_REST_API_Array()[i].is_connectivity_check_req))
                 {
                     VWSC_DIAG_LOG_WARN(("ERROR in reading %s from vws.cfg", connectivity_check_param));
                     VWSC_GET_REST_API_Array()[i].is_connectivity_check_req = FALSE;
                 }
             }
         }
      }
   }
   return VWS_STATUS_OK;
}


SYSTEM_STATUS VWSC_UpdateStoredUheServerConfiguration (VWSC_SERVER_t *server)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    FILE *file_ptr = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_UpdateStoredUheServerConfiguration()"));

    do
    {
        file_ptr = fopen(VWSC_DEFAULT_STORE_PATHNAME, "w+");
        if(file_ptr == NULL)
        {
            VWSC_DIAG_LOG_ERROR(("File Creation Error!!!"));
            break;
        }

        // format: [vwsc_csds_server_configuration]
        fprintf (file_ptr, "[vwsc_%s_%s]\n", server->server_type, VWSC_SERVER_CONFIG_STRING);
        fprintf (file_ptr, "%s_%s = \"%s\"\n", server->server_type,VWSC_SERVER_CONFIG_SCHEME,server->scheme);
        fprintf (file_ptr, "%s_%s = \"%s\"\n", server->server_type,VWSC_SERVER_CONFIG_NAME,server->name);
        fprintf (file_ptr, "%s_%s = %d\n", server->server_type,VWSC_SERVER_CONFIG_PORT_NUMBER,server->portnum);
        fprintf (file_ptr, "%s_%s = \"%s\"\n", server->server_type,VWSC_SERVER_CONFIG_USER_INFO,server->userinfo);
        fprintf (file_ptr, "%s_%s = %d\n", server->server_type,VWSC_SERVER_CONFIG_CONNECT_TIMEOUT,server->connect_timeout);
        fprintf (file_ptr, "%s_%s = %d\n", server->server_type,VWSC_SERVER_CONFIG_TRANSFER_TIMEOUT,server->transfer_timeout);
        fprintf (file_ptr, "%s_%s = \"%s\"\n", server->server_type,VWSC_SERVER_CONFIG_TIME_ZONE,server->timezone);
        fclose(file_ptr);
        status = VWSC_MD5OnStoredUheServerConfiguration(VWSC_SERVER_CONFIG_OP_UPDATE_MD5);

    } while(0);
    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}


/** -------------------------------------------------------------------------------- **/
/** @brief Free internal allocated memory */
void VWSC_Free_ConfigValues(void)
{
   if (VWSC_GET_API_PATHS_Array() != NULL)
   {
        VWSC_Util_Free(VWSC_GET_API_PATHS_Array());
        VWSC_SET_API_PATHS_Array(NULL);
   }

   if (VWSC_GET_REST_API_Array() != NULL)
   {
        VWSC_Util_Free(VWSC_GET_REST_API_Array());
        VWSC_SET_REST_API_Array(NULL);
   }
 }


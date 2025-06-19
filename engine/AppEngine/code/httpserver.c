#ifdef ENABLE_HTTP_SERVER
#include "type.h"
#include "apitype.h"

/* For HttpServer */
#include "httpserver.h"
#include "httpserver_api.h"

/* Maximum Directory alias name length supported for app storage */
#define MAX_ALIAS_NAME_LEN	32


static SYSTEM_STATUS HTTPSERVER_Configurate_Alias_mode(HTTPSERVER_CLIENT_ALIAS_CONFIGURATION *config);
static SYSTEM_STATUS HTTPSERVER_Configurate_Alias_mode(HTTPSERVER_CLIENT_ALIAS_CONFIGURATION *config)
{
    SYSTEM_STATUS           status  = ERROR;
    HTTPSERVER_API_PBag_t   pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
	UBYTE					alias[MAX_ALIAS_NAME_LEN] = {0};

    char                    *ipaddr = NULL;  /*for ipv4 for instance.*/
    char                    *path_to_alias = NULL;
    uint16_t                port = 0;

    ipaddr = config->ip_addr;
    path_to_alias = config->alias_path;
    port = config->port_num;
	

	CLIENT_GetHttpServerAliasName(alias);
	


    status = HTTPSERVER_API_PBAG_Create(&pbag);

    if (status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag, alias);
    }
    
    if (status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag, path_to_alias);
    }
    
    if (status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, ipaddr);
    }

    if (status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_PBAG_SetParam_Port(pbag, port);
    }
    
    if (status == HTTPSERVER_API_STATUS_OK)
    {
        status = HTTPSERVER_API_Register_Uri_CB(pbag);
    }

    return status;
}

STATUS HTTPSERVER_Client_Init(void)
{
    STATUS                                  status = ERROR;
    HTTPSERVER_CLIENT_MODE                  mode = HTTPSERVER_CLIENT_MODE_NOT_INIT;
    HTTPSERVER_CLIENT_ALIAS_CONFIGURATION   alias_config = {0};

    mode = CLIENT_GetHTTPServerClientMode();
    
    switch (mode)
    {
        case HTTPSERVER_CLIENT_MODE_ALIAS:
        {
            CLIENT_GetHTTPSeverAliasClientConfiguration(&alias_config);
            if (HTTPSERVER_Configurate_Alias_mode(&alias_config) == HTTPSERVER_API_STATUS_OK)
            {
                status = OK;
            }
        }
        break;

        case HTTPSERVER_CLIENT_MODE_CALLBACK:
        {
            /*1. read callback mode configurations from client */
            
            /*2. do callback configuration */
        }
        break;

        case HTTPSERVER_CLIENT_MODE_SOCKET_MANAGEMENT:
        {
            /*1. read socket management mode configurations from client */
            
            /*2. do socket management configuration */
        }
        break;

        default:
        {
        }
        break;
    }

    return status;
}
#endif

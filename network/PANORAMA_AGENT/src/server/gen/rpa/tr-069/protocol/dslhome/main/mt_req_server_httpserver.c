/*
		Copyright (c) NDS Limited 2011

		P R O P R I E T A R Y & C O N F I D E N T I A L

		The copyright of this code and related documentation together with
		any other associated intellectual property rights are vested in
		NDS Limited and may not be used except in accordance with the terms
		of the licence that you have entered into with NDS Limited.
		Use of this material without an express licence from NDS Limited
		shall be an infringement of copyright and any other intellectual
		property rights that may be incorporated with this material.
*/

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>

#include "mt_req_server.h"
#include "mt_cwmp.h"
#include "rg_conf_entries.h"

#include <misc_funcs.h>
#include <main/mt_main.h>

#include "pan_common.h"
#include "dcf.h"
#include "pan_conf.h"
#include "pan_mt.h"
#include "tr069_rpa.h"

#include "httpserver_api.h"

static HTTPSERVER_API_PBag_t f_pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
const char *resource = NULL;
char resource2 [100]; /* "/"+resource, as HTTPSERVER require*/

extern int mt_req_server_port_get(int num);

static void CNR_cb (HTTPSERVER_API_Connection_t conn, HTTPSERVER_API_CB_STATUS_t cb_status, HTTPSERVER_API_UserData_t user_data);
static void CNR_cb_from_pan_mt (void *data);
static void mt_req_server_open_imp(void);
static void mt_req_server_close_imp(void);
static bool mt_req_server_is_auth(void);

static void CNR_cb(HTTPSERVER_API_Connection_t conn, HTTPSERVER_API_CB_STATUS_t cb_status, HTTPSERVER_API_UserData_t user_data)
{
	PANOS_DECLARE_FUNCTION("CNR_cb");
	if (cb_status == HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED)
	{
		/* context switch to pan_mt */
		if (!SYSTEM_STATUS_IS_OK(PAN_MT_CallByVal(CNR_cb_from_pan_mt, &conn, sizeof(HTTPSERVER_API_Connection_t))))
		{
			PANOS_LOG_ERROR("PAN_MT_CallByVal failed");
		}
	}
}

static void CNR_cb_from_pan_mt (void *data)
{
		SYSTEM_STATUS sysStat = PAN_STATUS_OK;
		HTTPSERVER_API_Connection_t conn = *((HTTPSERVER_API_Connection_t*)data);
		PANOS_DECLARE_FUNCTION("CNR_cb_from_pan_mt");
		/* Send feedback to requester (likely, the ACS) */
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_Add_Custom_Header(conn,"Content-Type","text/xml");
				if (!SYSTEM_STATUS_IS_OK(sysStat))
				{
					PANOS_LOG_ERROR("HTTPSERVER_API_Add_Custom_Header failed");
				}
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_SendBody(conn,(uint8_t*)"",0,200U);
				if (!SYSTEM_STATUS_IS_OK(sysStat))
				{
					PANOS_LOG_ERROR("HTTPSERVER_API_SendBody failed");
				}
		}

		/* To send to the browser from the CNR callback */
		PANOS_LOG_INFO("CNR processing");
		mt_cwmp_init_transaction(CWMP_EVENT_CODE_CONNECTION_REQUEST, NULL);
}


static void mt_req_server_open_imp(void)
{
		SYSTEM_STATUS sysStat = PAN_STATUS_OK;
		char *realm = NULL, *user = NULL,*pass = NULL;
		int internalPort = 0;
		PANOS_DECLARE_FUNCTION("mt_req_server_open_imp");

		E_GO_IF((f_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE), "HTTP server is already opened");
	  
		/* - get all data needed */
		realm = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_realm);
        	user = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_username);
	        pass = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_password);
		internalPort = mt_req_server_port_get(0);
		 
	        /* Get the random URI and build the full resource path */
	        resource = mt_random_cgi_path_get();
                if (resource != NULL) 
				{
                    PANOS_LOG_INFO("RESOURCE retrieved %s", resource);
				}
                else
				{
                    PANOS_LOG_ERROR("RESOURCE NULL");
				}

                if (realm != NULL) 
				{
                    PANOS_LOG_INFO("REALM retrieved %s", realm);
				}
                else
				{
                    PANOS_LOG_ERROR("REALM NULL");
				}
		/*JUNGO_ORIGINAL_CODE_START*/

		E_GO_IF((!resource), "Cannot get the random URL Path");
   
		E_GO_IF((realm[0] == '\0'), "No auth realm");

        PANOS_LOG_INFO("AFTER E_GO_IF");

		/*JUNGO_ORIGINAL_CODE_END*/

		/* - set params for httpserver */
		sysStat = HTTPSERVER_API_Init();

        PANOS_LOG_INFO("STARTING HTTPSERVER PROCS");

		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
		    sysStat = HTTPSERVER_API_PBAG_Create(&f_pbag);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				 sysStat = HTTPSERVER_API_PBAG_SetParam_UriCb(f_pbag, CNR_cb);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			snprintf(resource2, sizeof(resource2), "/%s", resource);
			sysStat = HTTPSERVER_API_PBAG_SetParam_Uri(f_pbag, resource2);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			/* using INADDR_ANY IP to allow connection from any network interface */
			sysStat = HTTPSERVER_API_PBAG_SetParam_IpAddr(f_pbag, "0.0.0.0");
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			PANOS_LOG_INFO("HTTPSERVER internalPort=%d",internalPort);
			sysStat = HTTPSERVER_API_PBAG_SetParam_Port(f_pbag, internalPort);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_PBAG_SetParam_Ssl(f_pbag, false);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_PBAG_SetParam_Realm(f_pbag, realm);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_PBAG_SetParam_User(f_pbag, user);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_PBAG_SetParam_Passwd(f_pbag, pass);
		}

		E_GO_IF((!SYSTEM_STATUS_IS_OK(sysStat)), "Cannot start httpserver");

		/* - start the server */
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
				sysStat = HTTPSERVER_API_Register_Uri_CB(f_pbag);
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			PANOS_LOG_INFO("Connection request server open successfully. internal port:%d,uri:%s,user:%s,pass:%s",internalPort,resource2,user,pass);
		}

		E_GO_IF((!SYSTEM_STATUS_IS_OK(sysStat)), "Starting server failed");
        PANOS_LOG_INFO("Calling port mapping handler");
		mt_req_server_get_port_mapping_handler()->httpServerOpened(internalPort);
		
		sysStat = PAN_STATUS_OK;

E_EXIT:
		if(PAN_STATUS_OK != sysStat){
		    PANOS_LOG_ERROR("Connection request server open failed");
		    mt_req_server_close_imp();
		}
}

static void mt_req_server_close_imp(void)
{
	SYSTEM_STATUS sysStat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("mt_req_server_close_imp");

	if (f_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
	{
		mt_req_server_get_port_mapping_handler()->httpServerClosed();
		sysStat = HTTPSERVER_API_Unregister_Uri_CB(f_pbag);
		if (!SYSTEM_STATUS_IS_OK(sysStat))
		{
			PANOS_LOG_WARN("HTTPSERVER_API_Unregister_Uri_CB failed");
		}
		sysStat = HTTPSERVER_API_PBAG_Destroy(f_pbag);
		if (!SYSTEM_STATUS_IS_OK(sysStat))
		{
			PANOS_LOG_WARN("HTTPSERVER_API_PBAG_Destroy failed");
		}
		f_pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
		HTTPSERVER_API_Term();
    	}
}

static bool mt_req_server_is_auth(void)
{
	PANOS_DECLARE_FUNCTION("mt_req_server_is_auth");
	int isUsernameEmpty = strlen(set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_username)); //added for consistency with the next line
	int isPasswordEmpty = strlen(set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_password)); //added to avoid MISRA warning
        
        if (isUsernameEmpty==0)
        {
            PANOS_LOG_INFO("Username empty");
        }
        if (isPasswordEmpty==0)
        {
            PANOS_LOG_INFO("Password empty");
        }

	return  (isUsernameEmpty>0
            	&& isPasswordEmpty >0 );
}
void mt_req_server_open(void* ptr)
{
	PANOS_DECLARE_FUNCTION("mt_req_server_open");

	if(f_pbag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
	{
		PANOS_LOG_ERROR("req server already open!!!");
	}
       	if (mt_req_server_is_auth())
	{
             PANOS_LOG_INFO("Calling mt_req_server_open_imp");
             mt_req_server_open_imp();
	}
        else
        {
            PANOS_LOG_INFO("Authentication failed - no username or password");
        }
}
void mt_req_server_close(void)
{
    mt_req_server_close_imp();
}

void mt_req_server_update_auth_params(void)
{
	PANOS_DECLARE_FUNCTION("mt_req_server_update_auth_params");
	/* - close server (if server not open tolerate) */
	mt_req_server_close();
	/* - reopen server, will use new auth params */
	mt_req_server_open(NULL);
}


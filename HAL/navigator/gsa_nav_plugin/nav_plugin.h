/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA Navigator Plugin
*  Task/Module Name    : Handler Interfaces prototypes
*  File Name           :
*  Author              : Megha Gupta
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _NAV_PLUGIN_H_
#define _NAV_PLUGIN_H_


#define MAX_NUM_OF_RETRIES                  2

void GSA_NAV_Plugin_Init(
                    NAV_IN char* server_url,
                    NAV_IN void* data);

void GSA_NAV_Plugin_DeInit(
                    NAV_IN char* server_url,
                    NAV_IN void* data);


GSA_API_STATUS NAV_Plugin_GetServerURIList(
                                NAV_IN  GSA_PARAMETER_BAG criteria_bag,
                                NAV_OUT GSA_SERVER_INFO_LIST* pserv_uri_list);

NAV_API_STATUS NAV_Search_Plugin_NotifySearchStatusCB(
                            NAV_IN NAV_OPERATION_HANDLE  nav_search_session_handle,
                            NAV_IN NAV_SEARCH_RESPONSE* search_response,
                            NAV_IN NAV_SEARCH_NOTIFY_TYPE ntfy_type,
                            NAV_IN NAV_API_TYPE api_type,
                            NAV_IN NAV_INT32 upnp_error_code,
                            NAV_IN NAV_USER_COOKIE user_ctx);


void NAV_Plugin_DeRegisterPluginInstanceWithGSA(
                        NAV_IN  NAV_SRH_PGN_INSTANCE* nav_pgn_instance) ;

NAV_PGN_INT_STATUS NAV_Plugin_RegisterPluginInstanceWithGSA(
                            NAV_IN  NAV_SRH_PGN_INSTANCE* nav_pgn_instance) ;

#endif /* _GSA_CMDC_PLUGIN_HANDLER_H_ */


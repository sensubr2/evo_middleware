/**
******************************************************************
* @file mocks_priv.h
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
#ifndef _MOCKS_PRIV_H_INC
#define _MOCKS_PRIV_H_INC

#define NGI_OVERVIEW_FILE "/NDS/config/ngi_overview.json"
#define NGI_DEVICE_INFO_FILE "/NDS/config/ngi_device_info.json"
#define NGI_CABLE_LINK_FILE "/NDS/config/ngi_cable_link.json"
#define NGI_WANIPCONNECTION_FILE "/NDS/config/ngi_wanipconnection.json"
#define NGI_WIFI_FILE "/NDS/config/ngi_wifi.json"
#define NGI_LANHOST_FILE "/NDS/config/ngi_lanhost.json"

void print_NGIIpAddress(NGIIpAddress *);
int create_update_value_listener_thread(const int priority);
int create_event_posting_thread(const int priority);
void terminate_event_posting_thread(void);
int exit_update_value_listner_thread(void);
void destroy_update_value_lists(void);

#if defined (NGI_MOCKS_DEBUG) && defined (__linux__)
#define NGI_MOCKS_INFO(fmt) \
do \
{  \
  printf("\nNGI_MOCKS: info: %s(%d): ", __FUNCTION__, __LINE__); \
  printf fmt; printf("\n");\
}while (0) 

#define NGI_MOCKS_ERROR(fmt) \
do \
{ \
  printf("\nNGI_MOCKS_ERROR: info: %s(%d): ", __FUNCTION__, __LINE__); \
  printf fmt; printf("\n");\
}while (0)

#else /* */
#define NGI_MOCKS_INFO(fmt) \
do \
{  \
}while (0)    
#define NGI_MOCKS_ERROR(fmt) \
do \
{  \
}while (0)
#endif                          /*  */
#define NGI_MOCKS_ENTER()  NGI_MOCKS_INFO((">enter"))
#define NGI_MOCKS_EXIT(retStat) NGI_MOCKS_INFO(("< exit. return value=0x%x", retStat))
#endif                          /* _MOCKS_PRIV_H_INC */

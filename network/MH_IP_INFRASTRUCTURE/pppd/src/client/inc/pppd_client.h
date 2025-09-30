/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd client structures
 * This file exposes message formats and APIs to manipulates these messages
 * between pppd server and pppd client.
 *

 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */
#ifndef PPPD_CLIENT_H_
#define PPPD_CLIENT_H_

#include <ipc_common.h>
#include <pppd_api.h>
#include <systemitc_api.h>
#include <pppd_itc.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_messages.h>
#include <net/if.h>


/** @brief Default PPP Configuration File Max Line Length */
#define PPPD_DEF_CONFIG_LINE_LEN        100

/** @brief Defines the different clients information */

typedef struct PPPD_CLIENT_DeviceInterfaceTag{
	PPPD_IfName interface_name;
	PPPD_ProgressCB* progress_info;
	struct PPPD_CLIENT_DeviceInterfaceTag* prev;
	struct PPPD_CLIENT_DeviceInterfaceTag* next;
	}PPPD_CLIENT_DeviceInterface;

/** @brief Defines the different clients instances */
typedef struct PPPD_CLIENT_Info_tag {
	uint8_t component_name[IF_NAMESIZE];
	IPC_ConnectionHandle ipc_connection_handle;
	PPPD_CLIENT_DeviceInterface* dlist_head;
	bool IsInit;
	pthread_mutex_t threadSync;
	}PPPD_CLIENT_Info;


SYSTEM_STATUS PPPD_GetNode_ifname(
				PPPD_CLIENT_DeviceInterface* list_head,
				PPPD_IfName if_name,
				PPPD_CLIENT_DeviceInterface** node);


SYSTEM_STATUS PPPD_AddListNode(
				PPPD_CLIENT_DeviceInterface** list_head,
				PPPD_CLIENT_DeviceInterface* node);

SYSTEM_STATUS PPPD_DelListNode(
				PPPD_CLIENT_DeviceInterface** list_head,
				PPPD_IfName if_name);

SYSTEM_STATUS PPPD_CLIENT_ipc_init(IPC_ConnectionHandle* ipc_conn_handle);
SYSTEM_STATUS PPPD_CLIENT_ipc_term(IPC_ConnectionHandle ipc_conn_handle);

#endif /* PPPD_CLIENT_H_ */

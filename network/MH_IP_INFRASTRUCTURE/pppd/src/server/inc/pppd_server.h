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
 * pppd Messages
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

#ifndef PPPD_SERVER_H_
#define PPPD_SERVER_H_
#include <pppd_messages.h>
#include <ipc_common.h>
#include <systemitc_api.h>
#include <pppd_itc.h>
#include <semaphore.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <poll.h>
#define TIMEOUT 0
#define ERROR -1
#define IPDATA_LENGTH MAX_MRU 
#define PPPD_SERVER_THREAD_NAME "pppd_server_thread"
#define PPPD_OPTIONS_THREAD_NAME "pppd_options_thread"
#define TTY_NAMESIZE 30
#define MAX_DATASTORE_SIZE 15

/* 1-ITC poll
 * 2-Read Poll
 * 3-Tunnel Poll
 * 4&5-Extra available
 */
#define ITC_FD 0
#define READ_FD 1
#define TUN_FD 2
#define MAX_POLL_FD	 5
/* Events are:
 * -Read, 
 * -Priority Read, 
 * -Error, and 
 * -Invalid FD
 *  */
#define POLL_EVENTS (POLLIN | POLLPRI)

/** @brief Defines the Report Callback to be sent to PPPD Client Process */ 
#define REPORT_ASYNC_ERROR(ConnHandle, ifname, error)    \
							strcpy(srv_response.ServerAsyncErrorMsg.interfaceName, ifname);\
							srv_response.ServerAsyncErrorMsg.error_code = error; \
							srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR; \
							lret =  PPPD_SERVER_ipc_send(ConnHandle, 0, \
															&srv_response)

void* PPPD_SERVER_thread(void*);

typedef struct PPPD_SERVER_ipc_infoTag{
		IPC_SERVER_Handle srv_ipc_handle; /*Ipc connection handle */
		IPC_SERVER_Address srv_addr;
		SSM_API_ComponentRecord_Hdl comp_record_hdl;
		}PPPD_SERVER_ipc_info;

typedef struct PPPD_SERVER_poll_infoTag{
	struct pollfd fds[MAX_POLL_FD]; /* Max FD one can have */
	int max_fds; /*max fds initiated*/
		uint32_t selectDef_timeout;
		}PPPD_SERVER_poll_info;

typedef enum{
	    OPEN_PROGRESS,
 	    OPEN_ABORTED,
	    OPENED,
	    OPEN_FAILED,
	    CLOSED,
	    UNDEF
	}ePPPD_SERVER_Status;

typedef enum{
	    IPC_OPENED,
	    IPC_CLOSED,
	    IPC_UNDEF
	}ePPPD_CLIENT_IPC_Status;

/** @brief PPPD Server Process State Machine. */
typedef enum {
	PPPD_State_Invalid,
	PPPD_State_Init,
	PPPD_State_Start
}PPPD_State_e;

/** @brief Defines the Message ID mapping enumeration for the Dial Comamand response */
typedef enum
{
	PPPD_Messages_UNDEF = 0,
	PPPD_Messages_CONNECT,
	PPPD_Messages_NO_CARRIER,
	PPPD_Messages_ERROR,
	PPPD_Messages_NO_DIALTONE,
	PPPD_Messages_BUSY,
	PPPD_Messages_NO_ANSWER,
	PPPD_Messages_BLACKLISTED,
	PPPD_Messages_NOLINE,
	PPPD_Messages_LINE_IN_USE,
	PPPD_Messages_UN_OBTAINABLE_NO,
	PPPD_Messages_OK,
	PPPD_Messages_LASTVALUE
}PPPD_MessageId;

typedef struct PPPD_SERVER_DeviceInterfaceTag{
		PPPD_ITCMsg options_itc_msg;
		PPPD_IfName interface_name; /*component Interface Name */
		IPC_MessageId	closeMsgId;
		ePPPD_SERVER_Status deviceState;
		sem_t optionsSem;
		sem_t asyncCloseSem;
		bool optionsFlag;
		SYSTEM_STATUS errorEvent;
		uint32_t timeout_orig;/*timeout provided by client */
		int32_t timeout_left; /*running clock starting from timeout_client */
		uint32_t ptProgressCb; /*pointer to report callback */
		struct bundle* bundle_info; /*bundle infor */
		struct PPPD_SERVER_ProcessListTag* ptProcessList;
		struct PPPD_SERVER_DeviceInterfaceTag* next;
		struct PPPD_SERVER_DeviceInterfaceTag* prev;
	}PPPD_SERVER_DeviceInterface;

typedef struct PPPD_SERVER_ProcessListTag{
		uint8_t ipcIfName[MAX_STRING_SIZE];
		IPC_ConnectionHandle ipcConnHandle;
		ePPPD_CLIENT_IPC_Status ipcStatus;
		PPPD_SERVER_DeviceInterface* sessionListHead;
		struct PPPD_SERVER_ProcessListTag* next;
		struct PPPD_SERVER_ProcessListTag* prev;
	}PPPD_SERVER_ProcessList;

typedef struct PPPD_SERVER_InfoTag{
		uint8_t component_name[MAX_STRING_SIZE]; /*component Name */
		PPPD_SERVER_ipc_info ipc_info;
		PPPD_itc_info itc_info;
		PPPD_SERVER_poll_info poll_info;
		PPPD_SERVER_ProcessList* processListHead;
		SYSTEMUTIL_CTX_Context thread_context;
		SYSTEMUTIL_THR_Thread_t thread_id;
		PPPD_State_e ePPPD_State;
	sem_t shutdown_sem;
    }PPPD_SERVER_Info;

SYSTEM_STATUS PPPD_SERVER_ipc_send(IPC_ConnectionHandle connection_handle,
                  IPC_MessageId id,
                  PPPD_SERVER_Msg* msg );

SYSTEM_STATUS PPPD_SERVER_ipc_init(PPPD_SERVER_Info *pServerInfo);
SYSTEM_STATUS open_tunnel(int* TunnelFd, PPPD_IfName* ifname);
bool PPPD_checkActiveSession(PPPD_SERVER_ProcessList* processlist,                                                                PPPD_SERVER_DeviceInterface** session);
SYSTEM_STATUS close_tunnel(int fd);
SYSTEM_STATUS open_modem(PPPD_ITCMsg* itc_msg, uint32_t* modemFd);
SYSTEM_STATUS close_modem(void);
SYSTEM_STATUS handleModemData(PPPD_SERVER_DeviceInterface* if_info);
void handleTunnelData(PPPD_SERVER_DeviceInterface* if_info);
SYSTEM_STATUS PPPD_ModemHangup(PPPD_SERVER_DeviceInterface* deviceInfo);

SYSTEM_STATUS PPPD_SERVER_GetNode_ifname(PPPD_IfName if_name, PPPD_SERVER_DeviceInterface** node);
SYSTEM_STATUS PPPD_SERVER_GetNode_bundle(struct bundle* bundle_info,
					PPPD_SERVER_DeviceInterface** node);
SYSTEM_STATUS PPPD_SERVER_AddListNode(PPPD_SERVER_DeviceInterface* node, IPC_ConnectionHandle connection_handle);
void PPPD_SERVER_processListInit(PPPD_SERVER_ProcessList** listHead);
SYSTEM_STATUS PPPD_SERVER_removeListNode(PPPD_SERVER_DeviceInterface* node);
SYSTEM_STATUS PPPD_SERVER_AddProcessNode(PPPD_SERVER_ProcessList* node);
SYSTEM_STATUS PPPD_SERVER_DelProcessNode(PPPD_SERVER_ProcessList* node);
SYSTEM_STATUS DialAndNegotiate(PPPD_ITCMsg* itc_msg,uint32_t);
SYSTEM_STATUS linkSetUp(PPPD_ChatInfo *, int, PPPD_MessageId *);
SYSTEM_STATUS initialize_tunnelInterface(char* , int , 
               struct in_addr , 
               struct in_addr , struct in_addr* );
SYSTEM_STATUS delete_tunnelInterface(char*,int, struct in_addr, struct in_addr);
SYSTEM_STATUS callChat(PPPD_ITCMsg*, int);
SYSTEM_STATUS DialAndNegotiate(PPPD_ITCMsg*,uint32_t);
void* PPPD_SERVER_Alloc(uint32_t size);
SYSTEM_STATUS PPPD_SERVER_Free(void* ptr);
int PPPD_SERVER_Print_Error(char* msg);
int PPPD_SERVER_Print_Debug(char* msg);
SYSTEM_STATUS PPPD_SERVER_ipc_destroy( IPC_ConnectionHandle );
SYSTEM_STATUS PPPD_SERVER_UpdateOptionsMsg(PPPD_SERVER_DeviceInterface *device_info);
void PPPD_getMaxFds(uint32_t* select_maxfds);
void PPPD_PostLinkDownMsg(struct bundle* bundle, SYSTEM_STATUS ret_status);
#endif /* PPPD_SERVER_H_ */

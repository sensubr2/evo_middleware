/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  MLC2
*  Task/Module Name		:
*  File Name			:  mlc2types.h
*  Author				:
*  Originated			:
*
*  DESCRIPTION			: API types
******************************************************************************/
#ifndef MLC2_TYPES_H
#define MLC2_TYPES_H

/*******************       INCLUDES		************************/
#include "mem_definitions.h"


/*******************       boolean       ************************/
typedef unsigned char mlc2_bool;
#define MLC2_TRUE 1
#define MLC2_FALSE 0

/*******************       HANDLES     ************************/
/*
* Handle are used to identify internal mlc objects.
* It is a requirement that however the definition of mlc2_handle and other
* handles change, other handles will be automatically casted to mlc2_handle
* without loss of data. Reason is that mlc2_callback receives various handle
* types and the parameter is defined as mlc2_handle
*/
typedef void* mlc2_handle;
typedef mlc2_handle mlc2_memory_handle;
typedef mlc2_handle mlc2_context_handle;
typedef mlc2_handle mlc2_tx_handle;
typedef mlc2_handle mlc2_listener_handle;

#define MLC2_ILLEGAL_HANDLE 0


/*******************       NOTIFICATION       ************************/
typedef enum
{
    MLC2_NOTIFY_SOURCE_OPEN,
	MLC2_NOTIFY_SOURCE_OPEN_FAILED,
    MLC2_NOTIFY_SOURCE_CLOSE_READY,
	MLC2_NOTIFY_TRANSACTION_LOADED,
	MLC2_NOTIFY_TRANSACTION_LOAD_FAILED,
	MLC2_NOTIFY_TRANSACTION_SUPERSEDED,
	MLC2_NOTIFY_TRANSACTION_FAILED_MODULE_GONE,
	MLC2_NOTIFY_INSUFFICIENT_MEMORY,
	MLC2_NOTIFY_DEM_LISTENER_UPDATE,
	MLC2_NOTIFY_DEM_LISTENER_GONE
} mlc2api_notification_type;


typedef void (*mlc2_callback)( mlc2api_notification_type type,
							  mlc2_handle handle,
							  void *pUserData);


/*******************       STATUS       ************************/
typedef enum
{
	MLC2_OK,
	MLC2_ERROR,
	MLC2_NO_RESOURCES,
	MLC2_RESOURCE_IN_USE,
	MLC2_BAD_HANDLE,
	MLC2_BAD_PARAMETER,
	MLC2_NO_SUCH_MODULE,
	MLC2_INSTANCE_NOT_LOADED
} mlc2_status;


/*******************       MEMORY       ************************/



/*******************       TRANSACTIONS       ************************/
typedef enum _mlc2_list_type
{
	MLC2_LIST_LIST,
	MLC2_LIST_PREFIX
}mlc2_list_type;

typedef  struct
{
	mlc2_list_type type;
	char** list;
} mlc2_modules_list;


#endif  /* MLC2_TYPES_H */

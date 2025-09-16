/*===========================================================================*/

/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
  \Purpose: SAM API

 ===========================================================================

 \*****************************************************************************/

#ifndef _SAM_COMMON_H_
#define _SAM_COMMON_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvser_common.h"
#include "xdevman_xtv.h"
#include "xporting.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define MAXIMUM_FILESYSTEM_SAM_OBJECT	4
#define MAX_DEVICE_SUPPORTED	5 /*Based on the File System supported*/
#define INVALID_FLAG	-1
#define INVALID_CLIENT_ID 0


#define SAM_XTVFS_OBJECT	0
#define SAM_ARA_OBJECT		1
#define SAM_LINUX_OBJECT	2
#define SAM_TMPFS_OBJECT	3
#define SAM_INVALID_OBJECT 	255


#define CHECK_SAM_INIT(func_name)	\
		if(!SAM_IsInitialised()) { \
		XDEBUG_LOW_REPORT_1(0u," SAM is not Initialized in %s !!!!!  \n",func_name); \
        return SAM_NOT_INITIALISED;}

#define CHECK_SAM_VALID_CLIENT(client_id) \
		if(client_id <= 0 || client_id > MAX_CLIENTS) { \
        XDEBUG_LOW_REPORT_1(0u,"Invalid client_id = %d ",client_id); \
        return SAM_INVALID_CLIENT;}

#define CHECK_SAM_VALID_HANDLE(sam_handle) 	\
		if(sam_handle < 0 || sam_handle >= MAX_OPEN_SESSIONS) { \
		XDEBUG_LOW_REPORT_1(0u,"Invalid handle = %d ",sam_handle); \
		return SAM_INVALID_HANDLE; }

#define CHECK_IF_ARG_IS_NOT_VALID_STRING(str) \
		if(str ==  NULL || (0 == strlen(str))) { \
		XDEBUG_LOW_REPORT_0(0u,"Invalid string"); \
		return SAM_INVALID_PARAMETERS; }


#define CHECK_IF_ARG_IS_NOT_NULL(arg)\
		if(arg ==  NULL) { \
		XDEBUG_LOW_REPORT_0(0u,"Parameter is NULL"); \
		return SAM_INVALID_PARAMETERS; }


#define IN(func_name) \
		if (NDS_OS_STATUS_OK != X_NDS_OS_RequestSemaphore(s_FileSemaphore))	{ \
		XDEBUG_LOW_REPORT_1(0u,"NDS_OS_RequestSemaphore Failed in %s !!!!!  \n",func_name); \
		return SAM_ERROR; }	

#define OUT(func_name) \
		if (NDS_OS_STATUS_OK != X_NDS_OS_ReleaseSemaphore(s_FileSemaphore))	{ \
		XDEBUG_LOW_REPORT_1(0u,"NDS_OS_ReleaseSemaphore Failed in %s !!!!!  \n",func_name); \
		return SAM_ERROR; }	


/*! @brief SAM supported File System representation. 
This is for SAM internal use only*/

typedef enum _SAM_FILE_SYSTEM_TYPE_
{
	ARA = 0,	/*!< @brief   File system : ARA*/
	XTVFS, 		/*!< @brief   File system : XTVFS*/
	LINUX,		/*!< @brief   File system : EXT4,EXT3,EXT2,EXT1 and FAT32*/
	NON_SUPPORTED_FILE_SYSTEM 	/*!< @brief   Invalid Filesystem*/
}SAM_FILE_SYSTEM_TYPE;

/*! @brief SAM device List. 
This is to keep track of all the file system(Device like ext2, ext4,xtvfs etc) available for the client of SAM
SAM internal use only*/

typedef struct _SAM_DEVICE_LIST_
{
	XBOOL IsInitialised;	/*!< @brief  */
	XDEVMAN_LOGICAL_DEVICE_HANDLE devicehandle;		/*!< @brief  */
	XCHAR  mountPath[256];	/*!< @brief  */
	SAM_FILE_SYSTEM_TYPE FsType;	/*!< @brief  */
	XLONG fsObject;	/*!< @brief  */
	XULONG caps; 	/* !< @brief  Currently we are not using it in code*/
}SAM_DEVICE_LIST;

/*! @brief SAM List of callback for registred client. 
This is to keep track of all callback registered by the client of SAM for the interested SAM_EVENTS.
*/
typedef struct _SAM_CB_CLIENT_LIST
{
	XLONG client_id;
	SAM_NotifyEventCB callbackfunction;
	XLONG events;
}SAM_CB_CLIENT_LIST;

/*! @brief SAM Initialization mode. 
*/
typedef enum sam_init_mode
{
	SAM_INIT_MODE_INVALID 	= 0,	/* SAM is not Initialized */
	SAM_INIT_MODE_LIVE 		= 1,	/* SAM is initialized in LIVE mode */
	SAM_INIT_MODE_PVR 		= 2,	/* SAM is initialized in PVR mode */
	SAM_INIT_MODE_LAST 		= 3		/* INVALID INIT MODE*/
} SAM_INIT_MODE;



#endif


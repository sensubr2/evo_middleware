/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    		: VSOAPI device
*  File Name           		: vwsd_task.h
*  Author              			: Senthil Nathan D.
*  Originated          		: 16/09/2011
*
*  Description         		: Header for Calls to support task creation and needed infrastructure
*
*
******************************************************************************/
#ifndef __VWSD_TASK_H__
#define __VWSD_TASK_H__

#include "vwsd_common.h"
#include "memman.h"
#include "memman_api.h"

#define VWSD_MAX_CONFIG_LENGTH      (25)


/******************************************************************************
 *  Function Name : VWSD_CMC_Initialize
 *****************************************************************************/
 /*!
 *  \brief        : Init  CMC components 
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_CMC_Initialize(void);

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : size
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

void* VWSD_MEM_POOL_CtxAllocMem(uint32_t size);
/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_MEM_POOL_CtxFreeMem(void *ptBuffer);
/******************************************************************************
 *  Function Name : VWSD_CtxPrintError
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : msg
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

int VWSD_CtxPrintError(char *msg);
/******************************************************************************
 *  Function Name : VWSD_CtxPrintLog
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : msg
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

int VWSD_CtxPrintLog(char *msg);

/******************************************************************************
 *  Function Name : VWSD_Task_Create
 *****************************************************************************/
 /*!
 *  \brief        : create VWSD task and run it. 
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_Task_Create (void);

/******************************************************************************
 *  Function Name : VWSD_Task_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy resources used by VWSD. 
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
VWSD_STATUS VWSD_Task_Destroy (void);
/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_MEM_POOL_Create (void);

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_MEM_POOL_Destroy (void);

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 * \param[out]  :  vwsd_alloc_ptr pointer to pool	
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   vwsd_alloc_ptr);

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : vwsd_alloc_ptr   
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_MEM_POOL_FreeMemory (void * vwsd_alloc_ptr);

/******************************************************************************
 *  Function Name : VWSD_CMC_Terminate
 *****************************************************************************/
 /*!
 *  \brief        : Terminate CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_CMC_Terminate(void);
/******************************************************************************
*  Function Name : VWSD_ThreadJoin
*****************************************************************************/
/*!
*  \brief          Thread join call. 
*
*  \param[in]      void
*
*  \return         Returns the status of the request as VWSD_STATUS.
*                  Possible values are
*                     VWSD_TASK_STATUS_OK - Request executed successfully.
*                     VWSD_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            VWSD task was created successfully..
*
*  \post           thread ends
*
*****************************************************************************/

VWSD_STATUS VWSD_ThreadJoin(void);

/******************************************************************************
*  Function Name : VWSD_GetVWSDSystemUtilCtx
*****************************************************************************/
/*!
*  \brief          Thread join call. 
*
*  \param[in]      void
*
*  \return         Returns the ctx. This is required since while creating document for GetCompatibleUI response, SYSTEMUTIL_XML requires a context.
*
*  \pre            VWSD context was created successfully in init..
*
*  \post           thread ends
*
*****************************************************************************/

SYSTEMUTIL_CTX_Context VWSD_GetVWSDSystemUtilCtx(void);


VWSD_STATUS VWSD_GetPortNum(ULONG *port_num);

#ifdef ENABLE_REF_API_SUPPORT
VWSD_STATUS VWSD_GetRefUriPrefix(char *uri_prefix);
#else
VWSD_STATUS VWSD_GetUpmUriPrefix(char *uri_prefix);
#endif
#endif /*__VWSD_TASK_H__*/


/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_task.h
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Header for Calls to support task creation and needed infrastructure
*
*
******************************************************************************/
#ifndef _INC_TASK_RUM_
#define _INC_TASK_RUM_

#include "rum_common.h"
#include "memman.h"
#include "memman_api.h"


typedef SYSTEM_STATUS (*RUMStateEventHandler)(uint32_t event, void * event_payload, uint32_t payload_size);


/******************************************************************************
 *  Function Name : RUM_CMC_Initialize
 *****************************************************************************/
 /*!
 *  \brief        : Init  CMC components 
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_CMC_Initialize(void);

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : size
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

void* RUM_MEM_POOL_CtxAllocMem(uint32_t size);
/******************************************************************************
 *  Function Name : RUM_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_MEM_POOL_CtxFreeMem(void *ptBuffer);
/******************************************************************************
 *  Function Name : RUM_CtxPrintError
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : msg
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

int RUM_CtxPrintError(char *msg);
/******************************************************************************
 *  Function Name : RUM_CtxPrintLog
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX 
 *
 *  \param[in]    : msg
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

int RUM_CtxPrintLog(char *msg);

/******************************************************************************
 *  Function Name : RUM_Task_Create
 *****************************************************************************/
 /*!
 *  \brief        : create RUM task and run it. 
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_Task_Create (void);

/******************************************************************************
 *  Function Name : RUM_Task_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy resources used by RUM. 
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_Task_Destroy (void);
/******************************************************************************
 *  Function Name : RUM_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_MEM_POOL_Create (void);

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_MEM_POOL_Destroy (void);

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 * \param[out]  :  rum_alloc_ptr pointer to pool	
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   rum_alloc_ptr);

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : rum_alloc_ptr   
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_MEM_POOL_FreeMemory (void * rum_alloc_ptr);

/******************************************************************************
 *  Function Name : RUM_CMC_Terminate
 *****************************************************************************/
 /*!
 *  \brief        : Terminate CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_CMC_Terminate(void);
/******************************************************************************
*  Function Name : RUM_ThreadJoin
*****************************************************************************/
/*!
*  \brief          Thread join call. 
*
*  \param[in]      void
*
*  \return         Returns the status of the request as RUM_STATUS.
*                  Possible values are
*                     RUM_TASK_STATUS_OK - Request executed successfully.
*                     RUM_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            RUM task was created successfully..
*
*  \post           thread ends
*
*****************************************************************************/

RUM_STATUS RUM_ThreadJoin(void);

/******************************************************************************
*  Function Name : RUM_GetRUMSystemUtilCtx
*****************************************************************************/
/*!
*  \brief          Thread join call. 
*
*  \param[in]      void
*
*  \return         Returns the ctx. This is required since while creating document for GetCompatibleUI response, SYSTEMUTIL_XML requires a context.
*
*  \pre            RUM context was created successfully in init..
*
*  \post           thread ends
*
*****************************************************************************/

SYSTEMUTIL_CTX_Context RUM_GetRUMSystemUtilCtx(void);

#endif


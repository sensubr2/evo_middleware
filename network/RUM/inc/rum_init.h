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
*  File Name           		: rum_init.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls related to service start / stop and service actions
*
*
******************************************************************************/

#include "rum.h"

/******************************************************************************
 *  Function Name : RUM_API_Init
 *****************************************************************************/
 /*!
 *  \brief        : create task and queues and all other necessary support
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_API_Init(void);

/******************************************************************************
 *  Function Name : RUM_API_TERM
 *****************************************************************************/
 /*!
 *  \brief        : tear down everything set up during init
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_Term(void);


/******************************************************************************
 *  Function Name : RUM_API_CreateService
 *****************************************************************************/
 /*!
 *  \brief        : Called to create RemoteUIService itself.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_CreateService(void);

/******************************************************************************
 *  Function Name : RUM_API_DestroyService
 *****************************************************************************/
 /*!
 *  \brief        : Called to destroy RemoteUIService itself
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_DestroyService(void);

/******************************************************************************
 *  Function Name : RUM_API_StartService
 *****************************************************************************/
 /*!
 *  \brief        : Called to Start the RemoteUIService
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_StartService(void);

/******************************************************************************
 *  Function Name : RUM_API_StopService
 *****************************************************************************/
 /*!
 *  \brief        : Called to stop the RemoteUIService.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_StopService(void);




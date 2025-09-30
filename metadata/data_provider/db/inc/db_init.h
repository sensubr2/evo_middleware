/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Database
*  File Name            : db_init.c
*  Author               : Pravallika Choudhary T & D. G. Patel
*  Originated           : 10-Sep-2013
*
*  Description          : Initializes the resources of the module
*
******************************************************************************/
#ifndef _DB_INIT_H_
#define _DB_INIT_H_

/* ANSI includes */
#include <stdbool.h>
#include "dp_api.h"

/* Variable to check if DB is intialized */
extern bool g_db_initialized;

/******************************************************************************
 *  Function Name : DB_Init
 *****************************************************************************/
 /*!
 *  \brief            Initializes the resources of the module

 *  \pre              Resources are not initialized
 *
 *  \post             Resources are initialized
 *
 *****************************************************************************/
SYSTEM_STATUS DB_Init(void);

/******************************************************************************
 *  Function Name : DB_Term
 *****************************************************************************/
 /*!
 *  \brief            Initializes the resources of the module

 *  \pre              Resources are not initialized
 *
 *  \post             Resources are initialized
 *
 *****************************************************************************/
SYSTEM_STATUS DB_Term(void);

/******************************************************************************
 *  Function Name : DB_PostEvent
 *****************************************************************************/
 /*!
 *  \brief            Post events to DB modules
 *  \pre              Resources are not initialized
 *
 *  \post             Resources are initialized
 *
 *****************************************************************************/
 SYSTEM_STATUS DB_PostEvent(
                        DP_API_DATA_TYPE    data_type,
                        uint32_t            event,
                        const void *        payload,
                        uint32_t            payload_size);

#endif /* _DB_INIT_H_ */


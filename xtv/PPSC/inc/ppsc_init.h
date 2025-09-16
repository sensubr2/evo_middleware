/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_init.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the declarations for initializing PPS client
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*Enums*/
/* Initialization levels of PPSC */
typedef enum _ppsc_init_level_
{
    PPSC_INIT_LEVEL_NONE,               /* Undefined PPSC init level. */
    PPSC_INIT_LEVEL_CONFIG,             /* PPSC init level for configuration. */
    PPSC_INIT_LEVEL_DIAG,               /* PPSC init level for diag registration. */
    PPSC_INIT_LEVEL_STRING,             /* PPSC init level for system string init. */
    PPSC_INIT_LEVEL_LOCATOR,            /* PPSC init level for system locator init. */
    PPSC_INIT_LEVEL_MEMMAN,             /* PPSC init level for memory manager init. */
    PPSC_INIT_LEVEL_QUEUE,              /* PPSC init level for task queue init. */
    PPSC_INIT_LEVEL_CONTEXT,            /* PPSC init level for context creation. */
    PPSC_INIT_LEVEL_DLIST,              /* PPSC init level for system dlist creation. */
    PPSC_INIT_LEVEL_HTTP_LIST,          /* PPSC init level for HTTP response list creation. */
    PPSC_INIT_LEVEL_MUTEX,              /* PPSC init level for mutex creation. */
    PPSC_INIT_LEVEL_REQUEST_LIST,       /* PPSC init level for HTTP request creation. */
    PPSC_INIT_LEVEL_HTTP,               /* PPSC init level for HTTP Client init. */
    PPSC_INIT_LEVEL_DONE                /* Completed level of PPSC init. */
}PPSC_INIT_LEVEL;

PPSC_INIT_LEVEL PPSC_GetInitLevel(void);

void PPSC_SetInitLevel(PPSC_INIT_LEVEL init_level);

void PPSC_Terminate(void);

/*! \brief Initialize the PPS client library
 *  called by PPM.
 *  PPS-C initialize all the resources in caller task context.
 *  Called by MW
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 */
void PPSC_Init(void);

#define PPSC_REQUEST_MAX_NODES           (10)                       /* Maximum number of Request nodes in PPSC. */
#define PPSC_HTTP_RESPONSE_MAX_NODES     (PPSC_REQUEST_MAX_NODES)   /* Maximum number of HTTP response nodes in PPSC. */


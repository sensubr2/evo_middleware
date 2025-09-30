/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : UMS DM
*  File Name         : ums_dm_init_handler.h
*  Author            : Madhusudhan Nagaraju
*  Originated        :
*
*  Description       :
*
******************************************************************************/

#ifndef UMS_DM_INIT_HANDLER_H
#define UMS_DM_INIT_HANDLER_H

/** Function prototype for initialisation functions */
typedef STATUS (*ums_dm_init_fn)(void);

/** Function prototype for termination functions */
typedef STATUS (*ums_dm_term_fn)(void);

typedef struct
{
    const char *name; /**< Component description */
    ums_dm_init_fn init; /**< Initialisation function */
    ums_dm_term_fn term; /**< Termination function */
}UMS_DM_SUB_MODULE;


STATUS UMS_DM_Init_Handler(const UMS_DM_SUB_MODULE *modules,
                           ULONG n_modules);

STATUS UMS_DM_Term_Handler(const UMS_DM_SUB_MODULE *modules,
                           ULONG n_modules);

#endif


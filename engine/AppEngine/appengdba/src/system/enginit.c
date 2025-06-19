/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file engine_init.c
 *  \brief The Client Engine componenet Initalisation file
 *
 *  This module is responsible for the initalisation of the application
 *  Engines like Java, Html... Also it inits the common modules
 *
 *  \author SatishA
 ******************************************************************************/

 /* System common headers */
#include "type.h"

#include "apitype.h"

/* project include files */
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "sqlite3.h"

#include "apputil.h"
#include "engtask.h"
#include "sidbaccess.h"
#include "eventdbaccess.h"
#include "searchinit.h"
#include "engmempool.h"

void ENGINEINIT_Initalise(void);

/*******************************************************************************
 *
 *  Function Name : ENGINEINIT_Initalise
 *  Description   : This method used to init the all engine related functions
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ENGINEINIT_Initalise(void)
{
    /* initalise the Engine memory pool */
    ENGMEMPOOL_Init();

    /* Init the engine task */
    ENGTASK_Init();

     /* Init the App Util Module */
    APPUTIL_Init();

    /* Init the Data Provide Module */
    SIDBACCESS_Init();
    EVENTDBACCESS_Init();

    /* Init the Search Module */
    SEARCH_Initalise();

    return;
}


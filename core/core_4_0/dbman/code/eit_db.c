/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager
*  File Name           :  eit_db.c
*  Author              :  Vasundhara K
*  Originated          :  21/12/2012
*  Description         :  Generic database to maintain the transport stream list
*                         and service list for EIT acquisition
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/*General  Include */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

#include "dbconfig.h"
#include "ts_db.h"
#include "eit_db.h"


static TS_DB_FREE_SLOT         f_eit_ts_db_free_slot_list[NUM_OF_SDT_SUB_TABLES * 2];
static TS_DATA                 f_eit_ts_db_ts_data[NUM_OF_SDT_SUB_TABLES];

TS_DB f_eit_ts_db =
{
    f_eit_ts_db_ts_data,
    NULL,
    f_eit_ts_db_free_slot_list,
    NULL,
    NULL,
    (NUM_OF_SDT_SUB_TABLES * 2),
    0,
    NUM_OF_SDT_SUB_TABLES,
    0,
    0,

    TsDbInit,
    TsDbAddItem,
    TsDbRemoveItem,
    TsDbLocateItem,
    TsDbRegisterCallback
};



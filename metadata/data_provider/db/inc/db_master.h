/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution MetaData
*  Task/Module Name    : EMD
*  File Name           : db_master.h
*  Author              : D.G. Patel
*  Creation Date       : 13-Feb-2014
*
*  Description         :
*
******************************************************************************/
#ifndef _DB_MASTER_INCLUDED_
#define _DB_MASTER_INCLUDED_

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "cdbcomn.h"

/* Intramodule includes */
#include "dp_db_event.h"

typedef enum _DB_MASTER_KEY_
{
    DB_MASTER_KEY_INVALID               = 0,

    DB_MASTER_KEY_EIT_START_DAY         = 1,
    DB_MASTER_KEY_EIT_STORED_IN_HDD     = 2,

    DB_MASTER_KEY_MAX_VALUE             = 3
} DB_MASTER_KEY;


STATUS DB_Master_Init(void);

STATUS DB_Master_GetAsULONG(
            DB_MASTER_KEY   master_key,
            ULONG *         p_value);

STATUS DB_Master_UpdateULONG(
            DB_MASTER_KEY   master_key,
            ULONG           value);

STATUS DB_Master_DeleteAll(void);

#endif /* _CRC_DB_INCLUDED_ */


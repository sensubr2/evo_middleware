/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DataProviderEngine                                  *
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  si_dbaccess.c                                       *
*  Author              :   Mitritius                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Providing Facility to access SI Database            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Mitritius  $$Date:   May 08 2012 18:34:02  $*
*                                                                             *
******************************************************************************/

/*Sqlite specific header*/
#include "sqlite3.h"

#include "sidbaccess.h"

#if (defined _DEBUG  || defined WIN32)
#define SI_DBACCESS_DBG(params)
#define SI_DBACCESS_ERROR_DBG(params)
#else
#define SI_DBACCESS_DBG(params)
#define SI_DBACCESS_ERROR_DBG(params)
#endif

static sqlite3 *f_si_db_handle;

/*******************************************************************************
 *
 *  Function Name : SIDBACCESS_Init
 *  Description   : Method for initalization of Engine SI DB access called only in start up.
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SIDBACCESS_Init(void)
{
    SI_DBACCESS_DBG(("Enter SI_DBACCESS Initalisation "));

    SIDBACCESS_Open();

    SI_DBACCESS_DBG(("Exit SI_DBACCESS Initalisation "));
}

/*******************************************************************************
 *
 *  Function Name : SIDBACCESS_Open
 *  Description   : Method opens the SI Sqlite Data base
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : OK On success. NULL On failure.
 *
 ******************************************************************************/
int SIDBACCESS_Open(void)
{
    int rc;

    rc = sqlite3_open("/mnt/ram/si_tables.db",&f_si_db_handle);
    if ( rc )
    {
        SI_DBACCESS_ERROR_DBG(("Can't open database: rc=%d Err_msg:%s\n", rc, sqlite3_errmsg(f_si_db_handle)));
        sqlite3_close(f_si_db_handle);
    }
    else
    {
        SI_DBACCESS_DBG(("Open SI DataBase success. status=%d \n", rc));
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : SIDBACCESS_Close
 *  Description   : Method to Close the SI Sqlite Data base
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : OK On success. NULL On failure.
 *
 ******************************************************************************/
int SIDBACCESS_Close(void)
{
    SI_DBACCESS_DBG(("Closing SI DataBase"));
    sqlite3_close(f_si_db_handle);
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : SIDBACCESS_GetSIDBHandle
 *  Description   : Method to get the DB handle for SI Sqlite Data base
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : Database handle On success. NULL On failure.
 *
 ******************************************************************************/
sqlite3* SIDBACCESS_GetSIDBHandle(void)
{
    return f_si_db_handle;
}


/******************************************************************************
*
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *
******************************************************************************/

/*! \file event_dbaccess.c
 *  \brief Data provider module.
 *
 *  This module is responsible for provide data handles for event DB required
 *  for implementation of event data access
 *
 *  \author SatishA
 */

#include "type.h"
#include <stdio.h>
#include "apitype.h"
#include "xtv1_037.h"
#include "sqlite3.h"

#include "appbase.h"
#include "eventdbaccess.h"

#if (defined _DEBUG  || defined WIN32)
#define EVENT_DBACCESS_DBG(params)
#define EVENT_DBACCESS_ERROR_DBG(params)
#else
#define EVENT_DBACCESS_DBG(params)
#define EVENT_DBACCESS_ERROR_DBG(params)
#endif

#ifndef EVENT_DB_FILE_NAME_MAX_LENGTH
#define EVENT_DB_FILE_NAME_MAX_LENGTH       (31)
#endif

#define EVNET_DB_FILE_NAME_PREFIX            "day"
#define EVNET_DB_FILE_NAME_EXTN              "db"
#define EVNET_DB_DB_FILE_SYSTEM_IDENTIFIER   "/mnt/ram/"

/* Contains DB handles for all the event Databases: One DB/Day */
static sqlite3* f_event_db_handle[EVENT_DB_EI_MAX_NUMBER_OF_DAYS];
static sqlite3 *f_event_db_handle_gsa;

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_Init
 *  Description   : Method for initalization of Engine Event DB access called only in start up.
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void EVENTDBACCESS_Init(void)
{
    EVENT_DBACCESS_DBG(("Enter EVENT_DBACCESS Initalisation "));

    EVENTDBACCESS_Open();

    EVENTDBACCESS_OpenGSA();

    EVENT_DBACCESS_DBG(("Exit EVENT_DBACCESS Initalisation "));
}

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_Open
 *  Description   : Method opens the Event Sqlite Data base
 *
 *  Parameters    : IN:
 *  Changes       :
 *  Returns       : OK On success. NULL On failure.
 *
 ******************************************************************************/
int EVENTDBACCESS_Open(void)
{
    int rc = -1;
    int sql_status = 0;
    USHORT db_index = 0;
    char db_file_name[EVENT_DB_FILE_NAME_MAX_LENGTH + 1] = {0};

    for (db_index = 0; (db_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS); ++db_index)
    {
        /* Prepare the database file name */
        sprintf(db_file_name, "%s%s_%d.%s", EVNET_DB_DB_FILE_SYSTEM_IDENTIFIER,
                EVNET_DB_FILE_NAME_PREFIX, db_index, EVNET_DB_FILE_NAME_EXTN);

        /* Open the daywise database */
        rc = sqlite3_open(db_file_name,(sqlite3 **) &f_event_db_handle[db_index]);
        if (rc)
        {
            EVENT_DBACCESS_ERROR_DBG(("Can't open database: %s\n", sqlite3_errmsg(f_event_db_handle[db_index])));
            sqlite3_close(f_event_db_handle[db_index]);
            /* Even if one DB access fails, the whole function is termed as failed */
            break;
        }
        else
        {
            EVENT_DBACCESS_DBG(("Open Event DataBase success. status=%d \n", rc));

            sql_status = sqlite3_exec(f_event_db_handle[db_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
            if (SQLITE_OK != sql_status)
            {
                EVENT_DBACCESS_ERROR_DBG(("jorunal off [%u] Failed with 0x%x", db_index, sql_status));
            }

            sql_status = sqlite3_exec(f_event_db_handle[db_index],"PRAGMA cache_size=-1;", NULL, NULL, NULL);
            if (SQLITE_OK != sql_status)
            {
                EVENT_DBACCESS_ERROR_DBG(("cache size [%u] Failed with 0x%x", db_index, sql_status));
            }
        }
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_Close
 *  Description   : Method to Close the Event Sqlite Data base
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : OK On success. NULL On failure.
 *
 ******************************************************************************/
int EVENTDBACCESS_Close(void)
{
    int rc;
    USHORT db_index = 0;

    for (db_index = 0; (db_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS); ++db_index)
    {
        /* Close the day wise database */
        rc = sqlite3_close(f_event_db_handle[db_index]);
        if (rc)
        {
            EVENT_DBACCESS_ERROR_DBG(("Can't open database: %s\n", sqlite3_errmsg(f_event_db_handle[db_index])));
        }
        else
        {
            /* Close is successful */
            f_event_db_handle[db_index] = NULL;
            EVENT_DBACCESS_DBG(("Open Event DataBase success. status=%d \n", rc));
        }
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_GetEventDBHandle
 *  Description   : GMethod to get the DB handle for Event Sqlite Data base
 *
 *  Parameters    : IN: day_index - the day index offset (0, 1, 2, ...)
 *  Changes       :
 *  Returns       : OK On success. NULL On failure.
 *
 ******************************************************************************/
sqlite3* EVENTDBACCESS_GetEventDBHandle(USHORT day_index)
{
    sqlite3 *event_db_handle = NULL;
    if (day_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS)
    {
        event_db_handle = f_event_db_handle[day_index];
    }
    return event_db_handle;
}

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_OpenGSA
 *  Description   : Open the database handle
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : Success or Not
 *
 ******************************************************************************/
int EVENTDBACCESS_OpenGSA(void)
{
    int rc = -1;
    int sql_status = 0;
    USHORT db_index = 0;
    char *zErrorMsg = 0;
    char db_file_name[EVENT_DB_FILE_NAME_MAX_LENGTH + 1] = {0};
    char attach_qry[65] = {0};

    /* Opening and Attaching Event DB */
    for (db_index = 0; db_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS; ++db_index)
    {
        sprintf(db_file_name, "%s%s_%d.%s", EVNET_DB_DB_FILE_SYSTEM_IDENTIFIER,
                EVNET_DB_FILE_NAME_PREFIX, db_index, EVNET_DB_FILE_NAME_EXTN);

        EVENT_DBACCESS_DBG(("DB FILE NAME : %s", db_file_name));

        if (db_index == 0)
        {
            rc = sqlite3_open(db_file_name, &f_event_db_handle_gsa);
            if (rc)
            {
                EVENT_DBACCESS_DBG(("Can't open database: %s\n", sqlite3_errmsg(f_event_db_handle_gsa)));
                sqlite3_close(f_event_db_handle_gsa);
                break;
            }
        }
        else
        {
            sprintf(attach_qry, "ATTACH DATABASE '%s' AS day_%d", db_file_name, db_index);
            EVENT_DBACCESS_DBG(("ATTACH QUERY : %s", attach_qry));
            sql_status = sqlite3_exec(f_event_db_handle_gsa, attach_qry, 0, 0, &zErrorMsg);
            if (SQLITE_OK != sql_status)
            {
                EVENT_DBACCESS_DBG(("Error while attaching database : %s : and status : %d", attach_qry, sql_status));
            }
        }
    }

    /* Attaching SI database */
    sprintf(attach_qry, "ATTACH DATABASE '/mnt/ram/si_tables.db' AS si_tables");
    EVENT_DBACCESS_DBG(("ATTACH QUERY : %s", attach_qry));
    sql_status = sqlite3_exec(f_event_db_handle_gsa, attach_qry, 0, 0, &zErrorMsg);
    if (SQLITE_OK != sql_status)
    {
        EVENT_DBACCESS_DBG(("Error while attaching database : %s : and status : %d", attach_qry, sql_status));
    }

    EVENT_DBACCESS_DBG(("SQL ERROR MSG FROM EVENT_DBACCESS : %s ", sqlite3_errmsg(f_event_db_handle_gsa)));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : EVENTDBACCESS_GetEventDBHandleGSA
 *  Description   : Get Event database handle
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : sqlite handle.
 *
 ******************************************************************************/
sqlite3* EVENTDBACCESS_GetEventDBHandleGSA(void)
{
    return f_event_db_handle_gsa;
}


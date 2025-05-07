/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "dbengine_api.h"
#include "cdb.h"
#include "cdbevent.h"
#include "sienq.h"
#include "si_nq.h"

/* Intramodule includes */
#include "cdbconfig.h"
#include "cdbcomn.h"

#ifdef ENABLE_SARFT_SUPPORT

#define SIDB_DUMP_BUFFER_SIZE   (2048)
#define SIDB_MAX_FILE_NAME_LENGTH       (50)
#define SIDB_MAX_NUM_TABLES             (7)
#define SI_TABLES_QUERY_SIZE            (1024)
#define DBEERR_TO_CDBERR(status)        (DBENGINE_API_STATUS_OK == status) ? OK : ERROR

typedef enum tagSidbSchemaIndices
{
    SIDB_INSERT_INTO_BOUQUET_TABLE = 7,
    SIDB_INSERT_INTO_NETWORK_TABLE,
    SIDB_INSERT_INTO_SERVICE_TABLE,
    SIDB_NONE
}SIDB_SCHEMA_INDICES;

const char* SIDB_CREATE_TABLE_STMTS[] =
{
    "CREATE TABLE Bouquet(BouquetID INTEGER PRIMARY KEY,BouquetName TEXT);",

    "CREATE TABLE Bouquet_TS_Service(Servhash_key INTEGER, ServiceID INTEGER NOT NULL,OriginalNetworkID INTEGER NOT NULL,TransportStreamID INTEGER NOT NULL,BouquetID INTEGER NOT NULL,LogicalChannelNumber INTEGER,GeneralOrder INTEGER,TypeOrder INTEGER, PRIMARY KEY(Servhash_key,BouquetID));",

    "CREATE TABLE Network(NetworkID INTEGER PRIMARY KEY,NetworkName TEXT);",

    "CREATE TABLE Network_TS(Network_TS_HashKey INTEGER PRIMARY KEY,NetworkID INTEGER,OriginalNetworkID INTEGER,TransportStreamID INTEGER, Frequency INTEGER, Modulation INTEGER, SymbolRate INTEGER );",

    "CREATE TABLE Network_TS_Service(ServiceHashKey INTEGER PRIMARY KEY,Network_TS_HashKey INTEGER,ServiceID INTEGER);",

    "CREATE TABLE Service(ServiceHashKey INTEGER PRIMARY KEY,ServiceID INTEGER,OriginalNetworkID INTEGER,TransportStreamID INTEGER,EITPresentFollowingFlag INTEGER,EITScheduleFlag INTEGER,FreeCAMode INTEGER,ServiceName TEXT,ServiceProviderName TEXT,ServiceType INTEGER, EPGInfoBits BLOB);",

    "CREATE TABLE ServiceIndex(ServiceHashKey INTEGER PRIMARY KEY,ServIndex INTEGER,StorageBit INTEGER,SubTable INTEGER);",

    "INSERT INTO Bouquet(BouquetID,BouquetName) VALUES(:A,:B);",

    "INSERT INTO Network(NetworkID,NetworkName) VALUES(:A,:B);",

    "INSERT INTO Service(ServiceHashKey,ServiceID,OriginalNetworkID,TransportStreamID,EITPresentFollowingFlag,EITScheduleFlag,FreeCAMode,ServiceName,ServiceProviderName,ServiceType,EPGInfoBits) VALUES(:A,:B,:C,:D,:E,:F,:G,:H,:I,:J,:K);"
};

#define INSERT_IN_NETWORK_TS "INSERT INTO Network_TS(Network_TS_HashKey,NetworkID,OriginalNetworkID,TransportStreamID,Frequency,Modulation,SymbolRate) VALUES(%d,%d,%d,%d,%d,%d,%d);"
#define INSERT_IN_NETWORK_TS_SERVICE "INSERT INTO Network_TS_Service(ServiceHashKey,Network_TS_HashKey,ServiceID) VALUES(%d,%d,%d);"
#define DELETE_FROM_NETWORK "DELETE FROM Network WHERE NetworkID=%d;"
#define DELETE_FROM_NETWORK_TS "DELETE FROM Network_TS WHERE NetworkID=%d;"
#define DELETE_FROM_NETWORK_TS_SERVICE "DELETE FROM Network_TS_Service WHERE Network_TS_HashKey IN (SELECT Network_TS_HashKey from Network_TS where NetworkID=%d);"

#define INSERT_IN_BOUQUET_TS_SERVICE "INSERT OR REPLACE INTO Bouquet_TS_Service(Servhash_key,ServiceID,OriginalNetworkID,TransportStreamID,BouquetID) VALUES(%d,%d,%d,%d,%d);"
#define UPDATE_LCN_IN_BOUQUET_TS_SERVICE "UPDATE Bouquet_TS_Service SET LogicalChannelNumber=%d WHERE (Servhash_key=%d AND BouquetID=%d);"
#define UPDATE_SERVICE_ORDER_IN_BOUQUET_TS_SERVICE "UPDATE Bouquet_TS_Service SET GeneralOrder=%d,TypeOrder=%d WHERE (Servhash_key=%d AND BouquetID=%d);"
#define DELETE_FROM_BOUQUET "DELETE FROM Bouquet WHERE BouquetID=%d;"
#define DELETE_FROM_BOUQUET_TS_SERVICE "DELETE FROM Bouquet_TS_Service WHERE BouquetID=%d;"
#define DELETE_FROM_SERVICE "DELETE FROM Service WHERE TransportStreamID=%d AND OriginalNetworkID=%d;"

#define INSERT_IN_SERVICE_INDEX "INSERT INTO ServiceIndex(ServiceHashKey,ServIndex,StorageBit,SubTable) VALUES(%d,%d,%d,%d);"
#define DELETE_ALL_FROM_SERVICE_INDEX "DELETE FROM ServiceIndex;"
#define DELETE_FROM_SERVICE_INDEX "DELETE FROM ServiceIndex WHERE ServiceHashKey=%d OR ServIndex=%d;"
#define UPDATE_SERVICE_INDEX_STORAGE_BIT "UPDATE ServiceIndex SET StorageBit=%d WHERE (ServIndex=%d AND SubTable=%d);"

#define SI_DB_FILE_SYSTEM_IDENTIFIER "unix://"
#define SI_TABLES_DB_NAME "/mnt/ram/si_tables.db"
#define SI_TABLES_DUMP_PATH "/NDS/bin/si_tables.db"

static DBENGINE_API_DbContext* f_sidb_tables_handle;
static DBENGINE_API_Stmt *f_nit_insert_stmt;
static DBENGINE_API_Stmt *f_bat_insert_stmt;
static DBENGINE_API_Stmt *f_sdt_insert_stmt;

static STATUS SIDBPrepareTableStmts (void);
/*******************************************************************************
 *
 *  Function Name : SITablesOpenDB
 *  Description   : Opens the SQL database and create the tables
 *  Parameters    : create_flag - to create fresh / opens the existing database
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS SITablesOpenDB(BOOLEAN create_flag)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    STATUS ret_status = OK;
    char file_name[SIDB_MAX_FILE_NAME_LENGTH];
    UBYTE indx = 0;

    do
    {
        SARFT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SITablesOpenDB", "Open SITables Database..."));

        /* Prepare the database file name */
        sprintf (file_name, "%s%s", SI_DB_FILE_SYSTEM_IDENTIFIER, SI_TABLES_DB_NAME);

        status = DBENGINE_API_Open(file_name, (DBENGINE_API_DbContext **)&f_sidb_tables_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SITablesOpenDB","DBENGINE_API_Open Failed with 0x%x", status ));
            break;
        }

        status = DBENGINE_API_Exec(f_sidb_tables_handle, "PRAGMA journal_mode=OFF;",NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SITablesOpenDB", "DBENGINE_API_Exec Failed with 0x%x", status));
        }

        status = DBENGINE_API_Exec(f_sidb_tables_handle, "PRAGMA cache_size=-1;",NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SITablesOpenDB", "DBENGINE_API_Exec Failed with 0x%x", status));
        }

        if (create_flag == TRUE)
        {
            /* Create all tables */
            for (indx = 0; indx < SIDB_MAX_NUM_TABLES; indx++)
            {
                status = DBENGINE_API_Exec(f_sidb_tables_handle, SIDB_CREATE_TABLE_STMTS[indx], NULL, NULL, NULL );
                if (DBENGINE_API_STATUS_OK != status)
                {
                    SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SITablesOpenDB", "DDBENGINE_API_Exec Failed with 0x%x", status));
                    break;
                }
            }
        }

        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SITablesOpenDB","status(0x%x) Filename(%s)", DBEERR_TO_CDBERR(status), file_name));
    } while (FALSE);

    ret_status = DBEERR_TO_CDBERR(status);

    if (OK == ret_status)
    {
        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SITablesOpenDB", "Preparing SIDB table statements"));
        ret_status = SIDBPrepareTableStmts();
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : UpdateNetworkTable
 *  Description   : Update NetworkID and NetworkName into "Network" SQLite table
 *  Parameters    : USHORT NetworkID, UBYTE *network_name, UBYTE network_name_len
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateNetworkTable(USHORT NetworkID, UBYTE *network_name, UBYTE network_name_len)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    if (f_nit_insert_stmt != NULL)
    {
        status = DBENGINE_API_BindInt(f_nit_insert_stmt, 1, (int)NetworkID);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindText(f_nit_insert_stmt, 2, (char *)network_name, network_name_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTable", "DBENGINE_API_BindText Failed with 0x%x", status));
        }

        status = DBENGINE_API_Step(f_nit_insert_stmt);
        if (DBENGINE_API_STATUS_DONE != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTable", "DBENGINE_API_Step Failed with 0x%x", status));
        }

        status = DBENGINE_API_Reset(f_nit_insert_stmt);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTable", "DBENGINE_API_Reset Failed with 0x%x", status));
        }

        NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTable", "Binding and Step completed for Network table. networkid(%u) netnamelen(%u) (%s)",
                NetworkID,
                network_name_len,
                network_name));
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateNetworkTSTable
 *  Description   : Insert NIT-A data into "Network_TS" SQLite table
 *  Parameters    : USHORT network_id, USHORT TS_ID, USHORT Orig_NetID, ULONG network_ts_hashkey
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateNetworkTSTable(USHORT network_id, USHORT TS_ID, USHORT Orig_NetID, ULONG network_ts_hashkey,
                            ULONG frequency, UBYTE modulation, ULONG symbol_rate )
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[SI_TABLES_QUERY_SIZE];

    sprintf((char *)query_string, INSERT_IN_NETWORK_TS,
                                        (int)network_ts_hashkey,
                                        network_id,
                                        Orig_NetID,
                                        TS_ID, (int)frequency, modulation,(int)symbol_rate);

    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTSTable", "QueryString => %s",query_string));

    /* Insert Network_TS_HashKey, Network_ID, OriginalNetworkID, TransportStreamID into "Network_TS" Table */
    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTSTable", "ERR!!!! In Network_TS table insertion(%u) QueryString => %s",
                status,
                query_string));
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateNetworkTSServiceTable
 *  Description   : Insert ServiceID from NIT Service list descriptor into "Network_TS_Service" SQLite table
 *  Parameters    : USHORT service_id, ULONG network_ts_hashkey, ULONG Servhash_key
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateNetworkTSServiceTable (USHORT service_id, ULONG network_ts_hashkey, ULONG Servhash_key)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    sprintf((char *)query_string, INSERT_IN_NETWORK_TS_SERVICE,
                                        (int)Servhash_key,
                                        (int)network_ts_hashkey,
                                        service_id);

    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTSServiceTable", "QueryString => %s",query_string));

    /* Insert ServiceHashKey, Network_TS_HashKey and ServiceID into "Network_TS_Service" Table */
    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkTSServiceTable", "ERR!!!! In Network_TS_Service table insertion(%u) QueryString => %s",
                status,
                query_string));
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DeleteNetworkTable
 *  Description   : Delete all data from "Network", "Network_TS" and "Network_TS_Service" SQLite table
 *  Parameters    : USHORT NetworkID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS DeleteNetworkTable(USHORT NetworkID)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[SI_TABLES_QUERY_SIZE];

    /* Delete the data in Network Table, if any */
    sprintf((char *)query_string,DELETE_FROM_NETWORK, NetworkID);
    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL );
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "ERR!!!! In Network table deletion(%u) QueryString => %s",
                status,
                query_string));
    }


    /* Delete the data in Network_TS_Service Table, if any */
    sprintf((char *)query_string,DELETE_FROM_NETWORK_TS_SERVICE, NetworkID);
    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL );
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "ERR!!!! In Network_TS_Service table deletion(%u) QueryString => %s",
                status,
                query_string));
    }

    /* Delete the data in Network_TS Table, if any */
    sprintf((char *)query_string,DELETE_FROM_NETWORK_TS, NetworkID);
    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL );
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteNetworkTable", "ERR!!!! In Network_TS table deletion(%u) QueryString => %s",
                status,
                query_string));
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateBouquetTable
 *  Description   : Update BouquetID and BouquetName into "Bouquet" SQLite table
 *  Parameters    : USHORT bouquet_id, UBYTE *bouquet_name, UBYTE bouquet_name_len
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateBouquetTable(USHORT bouquet_id, UBYTE *bouquet_name, UBYTE bouquet_name_len)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    if (f_bat_insert_stmt != NULL)
    {
        status = DBENGINE_API_BindInt(f_bat_insert_stmt, 1, (int)bouquet_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindText(f_bat_insert_stmt, 2, (char *)bouquet_name, bouquet_name_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTable", "DBENGINE_API_BindText Failed with 0x%x", status));
        }

        status = DBENGINE_API_Step(f_bat_insert_stmt);
        if (DBENGINE_API_STATUS_DONE != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTable", "DBENGINE_API_Step Failed with 0x%x", status));
        }

        status = DBENGINE_API_Reset(f_bat_insert_stmt);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTable", "DBENGINE_API_Reset Failed with 0x%x", status));
        }

        BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTable", "Binding and Step completed for Bouquet table. BouquetID(%u) BouqNamelen(%u) (%s)",
                bouquet_id,
                bouquet_name_len,
                bouquet_name));
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateBouquetTSServiceTable
 *  Description   : Insert BAT service list data into "Bouquet_TS_Service" SQLite table
 *  Parameters    : USHORT bouquet_id, USHORT ServiceID, USHORT TS_ID, USHORT Orig_NetID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateBouquetTSServiceTable (USHORT bouquet_id, ULONG Servhash_key,USHORT ServiceID, USHORT TS_ID, USHORT Orig_NetID)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    sprintf((char *)query_string, INSERT_IN_BOUQUET_TS_SERVICE,(int)Servhash_key, ServiceID,
            Orig_NetID, TS_ID, bouquet_id);

    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTSServiceTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetTSServiceTable", "ERR!!!! In Bouquet_Service table insertion(%u) QueryString => %s",
                status,
                query_string));
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateLCNInBouquetTSService
 *  Description   : Update BAT LCN data into "Bouquet_TS_Service" SQLite table
 *  Parameters    : USHORT bouquet_id, USHORT LogicalChNo, USHORT ServiceID, USHORT TS_ID, USHORT Orig_NetID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateLCNInBouquetTSService (USHORT bouquet_id, ULONG Servhash_key, USHORT LogicalChNo)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* Insert the Logical channel number into "Bouquet_TS_Service" Table */
    sprintf((char *)query_string, UPDATE_LCN_IN_BOUQUET_TS_SERVICE,LogicalChNo,(int)Servhash_key,bouquet_id);

    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateLCNInBouquetTSService", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateLCNInBouquetTSService", "ERR!!!! In Bouquet_TS_Service table insertion(%u) QueryString => %s",
                status,
                query_string));
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateServiceOrderInBouquetTSService
 *  Description   : Update BAT service order data into "Bouquet_TS_Service" SQLite table
 *  Parameters    : USHORT bouquet_id, USHORT general_order, USHORT order_by_type,
 *                  USHORT ServiceID, USHORT TS_ID, USHORT Orig_NetID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateServiceOrderInBouquetTSService(USHORT bouquet_id, ULONG Servhash_key, USHORT general_order,USHORT order_by_type)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* Insert the Logical channel number into "Bouquet_TS_Service" Table */
    sprintf((char *)query_string, UPDATE_SERVICE_ORDER_IN_BOUQUET_TS_SERVICE,general_order,order_by_type,(int)Servhash_key,bouquet_id);

    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateLCNInBouquetTSService", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateLCNInBouquetTSService", "ERR!!!! In Bouquet_TS_Service table insertion(%u) QueryString => %s",
                status,
                query_string));
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DeleteBouquetTable
 *  Description   : Delete all datas specific to Bouquet_ID from "Bouquet", "Bouquet_TS_Service" SQLite table
 *  Parameters    : USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
void DeleteBouquetTable(USHORT bouquet_id)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* Delete the data in Bouquet Table, if any */
    sprintf((char *)query_string,DELETE_FROM_BOUQUET, bouquet_id);
    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteBouquetTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteBouquetTable", "ERR!!!! In Bouquet table deletion(%u) QueryString => %s",
                status,
                query_string));
    }

    /* Delete the data in Bouquet_TS_Service Table, if any */
    sprintf((char *)query_string,DELETE_FROM_BOUQUET_TS_SERVICE, bouquet_id);
    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteBouquetTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteBouquetTable", "ERR!!!! In Bouquet_TS_Service table deletion(%u) QueryString => %s",
                status,
                query_string));
    }
}

/*******************************************************************************
 *
 *  Function Name : DeleteServiceTable
 *  Description   : Delete all service data specific to TSID and ONID  from "Service" SQLite table
 *  Parameters    : USHORT TSID, USHORT ONID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
void DeleteServiceTable(USHORT TSID, USHORT ONID)
{
    char query_string[SI_TABLES_QUERY_SIZE];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* Delete the "Service" table data if available */
    sprintf((char *)query_string,DELETE_FROM_SERVICE, TSID, ONID);

    SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteServiceTable", "QueryString => %s",query_string));

    status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteServiceTable", "ERR!!!! In Service table deletion(%u) QueryString => %s",
                status,
                query_string));
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateServiceTable
 *  Description   : Update SDT-A data into "Service" SQLite table
 *  Parameters    : SDT_HEADER sdthead, SERVICE_HEADER service_head,USHORT Servhash_key,UBYTE *serv_name,
 *                  UBYTE serv_name_len, UBYTE *serv_prov_name,UBYTE serv_prov_name_len,UBYTE serv_type
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateServiceTable( SDT_HEADER sdthead, SERVICE_HEADER service_head, ULONG Servhash_key,
                           UBYTE *serv_name, UBYTE serv_name_len,
                           UBYTE *serv_prov_name, UBYTE serv_prov_name_len, UBYTE serv_type,
                           UBYTE* epg_info_bits, UBYTE epg_info_length )
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "Updating Service table.  ServHash(%d) SID(%d) TSID(%d) ONID(%d) EIT PF(%d) SCH(%d) freeca(%d) servname(%s) Provname(%s) servtype(%d)",
            Servhash_key,
            service_head.service_id,
            sdthead.transport_stream_id,
            sdthead.original_network_id,
            service_head.eit_present_following_flag,
            service_head.eit_schedule_flag,
            service_head.free_ca_mode,
            serv_name,
            serv_prov_name,
            serv_type));

    if (f_sdt_insert_stmt != NULL)
    {
        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 1, (int)Servhash_key);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 2, (int)service_head.service_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 3, (int)sdthead.original_network_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 4, (int)sdthead.transport_stream_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 5, (int)service_head.eit_present_following_flag);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 6, (int)service_head.eit_schedule_flag);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 7, (int)service_head.free_ca_mode);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindText(f_sdt_insert_stmt, 8, (char *)serv_name, serv_name_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindText Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindText(f_sdt_insert_stmt, 9, (char *)serv_prov_name, serv_prov_name_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindText Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindInt(f_sdt_insert_stmt, 10, (int)serv_type);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_BindBlob(f_sdt_insert_stmt,11,(char*)epg_info_bits,epg_info_length);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_BindInt Failed with 0x%x", status));
        }

        status = DBENGINE_API_Step(f_sdt_insert_stmt);
        if (DBENGINE_API_STATUS_DONE != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_Step Failed with 0x%x", status));
        }

        status = DBENGINE_API_Reset(f_sdt_insert_stmt);
        if (DBENGINE_API_STATUS_OK != status)
        {
            SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "DBENGINE_API_Reset Failed with 0x%x", status));
        }

        SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "Binding and Step completed for Service table. ServName(%s) len(%d) ProvName(%s) len(%d)",
                serv_name, serv_name_len, serv_prov_name, serv_prov_name_len));
    }

    return (status);
}

/*******************************************************************************
 *
 *    Function Name : SIDBPrepareTableStmts
 *    Description   : Prepares all the required query statements in advance for NIT, BAT and SDT
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SIDBPrepareTableStmts (void)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[256] = {0};

    /* Prepare the INSERT statement for BAT */
    sprintf((char *)query_string, SIDB_CREATE_TABLE_STMTS[SIDB_INSERT_INTO_BOUQUET_TABLE]);

    status = DBENGINE_API_Prepare(f_sidb_tables_handle, (char*)query_string, strlen((char *)query_string), &f_bat_insert_stmt, (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SIDBPrepareTableStmts", "!!!! DBENGINE_API_Prepare Failed for BAT with 0x%x QueryString => %s",
                status,
                query_string));
    }

    /* Prepare the INSERT statement for NIT */
    sprintf((char *)query_string, SIDB_CREATE_TABLE_STMTS[SIDB_INSERT_INTO_NETWORK_TABLE]);

    status = DBENGINE_API_Prepare(f_sidb_tables_handle, (char*)query_string, strlen((char *)query_string), &f_nit_insert_stmt, (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SIDBPrepareTableStmts", "!!!! DBENGINE_API_Prepare Failed for NIT with 0x%x QueryString => %s",
                status,
                query_string));
    }

    /* Prepare the INSERT statement for SDT */
    sprintf((char *)query_string, SIDB_CREATE_TABLE_STMTS[SIDB_INSERT_INTO_SERVICE_TABLE]);

    status = DBENGINE_API_Prepare(f_sidb_tables_handle, (char*)query_string, strlen((char *)query_string), &f_sdt_insert_stmt, (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        SI_TABLE_ERR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SIDBPrepareTableStmts", "!!!! DBENGINE_API_Prepare Failed for SDT with 0x%x QueryString => %s",
                status,
                query_string));
    }

    SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SIDBPrepareTableStmts", "Preparing SIDB table statements status(0x%x)", DBEERR_TO_CDBERR(status)));
    return DBEERR_TO_CDBERR(status);
}
#endif

/*******************************************************************************
 *
 *    Function Name : AddEITSCServiceInServiceIndexTable
 *    Description   : Add primary storage bit, subtable index and ServiceIndex from CDB service list
 *                    to ServiceIndex SQL table.
 *    Parameters    : SERVICE_REF *service_ref, UBYTE num_of_subtables
 *    Changes       : none
 *    Returns       : none
 *
 ******************************************************************************/
void AddEITSCServiceInServiceIndexTable(SERVICE_REF *service_ref, UBYTE num_of_subtables)
{
#ifdef ENABLE_SARFT_SUPPORT
    UBYTE key[20] = {0};
    USHORT service_index = 0;
    ULONG Servhash_key;
    char query_string[255];
    STATUS status = NOT_OK;
    UBYTE count;
    UBYTE primary_storage_bit;

    sprintf((char*)key, "%u,%u,%u", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id );
    Servhash_key = GenerateHashKey(key, strlen((char *)key));

    EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEITSCServiceInServiceIndexTable", "Add EITSC in ServiceIndex DB. Serv_id(%d) TSID(%u) ONID(%u) ServHash(%d)",
            service_ref->service_id,
            service_ref->transport_stream_id,
            service_ref->original_network_id,
            Servhash_key));

    if (CDB_CC_GetServiceIndex(service_ref, &service_index) == TRUE)
    {
        for (count = 0; count < num_of_subtables; count++)
        {
            CDB_CC_GetPrimaryDataBit(service_index, (EIT_SCHED_DAYS)count, &primary_storage_bit);

            /* The hash_key & service_index must be unique values always
             * So, to ensure there is no duplication, run the delete query with
             * "OR" case, not "AND" case. Such that there will be only one entry
             * for each value */
            sprintf((char *)query_string, DELETE_FROM_SERVICE_INDEX,
                                                (int)Servhash_key,
                                                service_index);

            status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);

            EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEITSCServiceInServiceIndexTable", "status(%d) QueryString => %s",
                    status,
                    query_string));

            sprintf((char *)query_string, INSERT_IN_SERVICE_INDEX,
                                                (int)Servhash_key,
                                                service_index,
                                                primary_storage_bit,
                                                count);

            status = DBENGINE_API_Exec(f_sidb_tables_handle, query_string, NULL, NULL, NULL);
            EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddEITSCServiceInServiceIndexTable", "status(%d) QueryString => %s",
                    status,
                    query_string));
        }
    }

    status = status; /* For the sake of PCLint */
#endif
}

/*******************************************************************************
 *
 *    Function Name : DeleteAllEITSCServicesInServiceIndexTable
 *    Description   : Delete all data in ServiceIndex SQL table
 *    Parameters    : none
 *    Changes       : none
 *    Returns       : none
 *
 ******************************************************************************/
void DeleteAllEITSCServicesInServiceIndexTable(void)
{
#ifdef ENABLE_SARFT_SUPPORT
    STATUS status = NOT_OK;
    status = DBENGINE_API_Exec(f_sidb_tables_handle, DELETE_ALL_FROM_SERVICE_INDEX, NULL, NULL, NULL);
    EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteAllEITSCServicesInServiceIndexTable", "status(%d)",status));
    status = status; /* For the sake of PCLint */
#endif
}

/*******************************************************************************
 *
 *    Function Name : DeleteEITSCServiceInServiceIndexTable
 *    Description   : Delete the ServiceIndex table for given service reference
 *
 *    Parameters    : SERVICE_REF *service_ref
 *    Changes       : none
 *    Returns       : none
 *
 ******************************************************************************/
void DeleteEITSCServiceInServiceIndexTable(SERVICE_REF *service_ref)
{
#ifdef ENABLE_SARFT_SUPPORT
    UBYTE key[20] = {0};
    USHORT service_index = 0;
    ULONG Servhash_key;
    char query_string[255];
    STATUS status = NOT_OK;

    sprintf((char*)key, "%u,%u,%u", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id );
    Servhash_key = GenerateHashKey(key, strlen((char *)key));

    if (CDB_CC_GetServiceIndex(service_ref, &service_index) == TRUE)
    {
        sprintf(query_string, DELETE_FROM_SERVICE_INDEX,
                                    (int)Servhash_key,
                                    service_index);

        status = DBENGINE_API_Exec( f_sidb_tables_handle, query_string, NULL, NULL, NULL );
        EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeleteEITSCServiceInServiceIndexTable", "status(%d) QueryString => %s",
                status,
                query_string));
    }

    status = status; /* For the sake of PCLint */
#endif
}

/*******************************************************************************
 *
 *    Function Name : UpdateStorageBitInServiceIndexTable
 *    Description   : Update the primary storage bit for the given ServiceIndex and subtable
 *    Parameters    : USHORT sindx, UBYTE subtable_no, UBYTE storagebit
 *    Changes       : none
 *    Returns       : none
 *
 ******************************************************************************/
void UpdateStorageBitInServiceIndexTable(USHORT sindx, UBYTE subtable_no, UBYTE storagebit)
{
#ifdef ENABLE_SARFT_SUPPORT
    char query_string[255];
    STATUS status;

    sprintf((char *)query_string, UPDATE_SERVICE_INDEX_STORAGE_BIT,
                                        storagebit,
                                        sindx,
                                        subtable_no);

    status = DBENGINE_API_Exec( f_sidb_tables_handle, query_string, NULL, NULL, NULL );
    EITSC_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateStorageBitInServiceIndexTable", "status(%d) QueryString => %s",
            status,
            query_string));

    status = status; /* For the sake of PCLint */
#endif
}


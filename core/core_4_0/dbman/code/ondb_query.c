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
*  Project Name      :
*  Task/Module Name  : Other Network DB queries
*  File Name         : ondb_query.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the implementations related to ONDB queries
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "system_common.h"
#include "dbengine_api.h"
#include "type.h"
#include "apitype.h"
#include "ondb_fs.h"
#include "ondb_query.h"
#include "dvb.h"
/*For Debug*/
#include "apixdbg.h"
#include "coredbg.h"

#define ON_TS_DELIVERY_DESC_TABLE_NAME      " on_ts_del "
#define ON_TS_DELIVERY_DESC_TABLE_SCHEMA    " (ts_ref INTEGER PRIMARY KEY,desc_data BLOB) "
#define MAX_QUERY_LENGTH_STRING             (128)
#define READ_QUERY_TILL_END                 (-1)
#define NETWORK_ID_SHIFT_OFFSET_IN_PKID     (16)

typedef enum
{
    CREATE_ONDB_DEL_TABLE_QUERY,
    INSERT_ONDB_DEL_TABLE_QUERY,
    SELECT_ONDB_DEL_TABLE_QUERY,
    MAX_ONDB_DEL_TABLE_QUERY
}ONDB_QUERY_LIST;

typedef enum
{
    ON_DELIVERY_INVALID,
    ON_DELIVERY_TSREF,
    ON_DELIVERY_DESC_DATA,
    ON_DELIVERY_MAX_FIELD
}ON_TS_DELIVERY_DESC_FIELDS;

static char *f_ondb_queries[MAX_ONDB_DEL_TABLE_QUERY] =
{
    /*CREATE TABLE*/
    "CREATE TABLE IF NOT EXISTS"ON_TS_DELIVERY_DESC_TABLE_NAME ON_TS_DELIVERY_DESC_TABLE_SCHEMA";",

    /*INSERT TSREF delivery desc*/
    "INSERT OR REPLACE INTO"ON_TS_DELIVERY_DESC_TABLE_NAME"VALUES (?%d,?%d);",

    /*Select tsref details from the ON del desc table*/
    "SELECT desc_data FROM"ON_TS_DELIVERY_DESC_TABLE_NAME"WHERE ts_ref=?%d;"
};

static DBENGINE_API_Stmt *f_ondb_prepared_stmts[MAX_ONDB_DEL_TABLE_QUERY];

/*******************************************************************************
 *  Function Name : FinalizeONDBQueries
 *  Description   : Finalizes the prepared SQLite queries
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void FinalizeONDBQueries()
{
    ONDB_QUERY_LIST prep_stmt_indx = INSERT_ONDB_DEL_TABLE_QUERY;
    DBENGINE_API_Stmt **prepared_stmts = f_ondb_prepared_stmts;

    for(;prep_stmt_indx < MAX_ONDB_DEL_TABLE_QUERY;prep_stmt_indx++)
    {
        if(prepared_stmts[prep_stmt_indx] != NULL)
        {
            DBENGINE_API_Finalize(prepared_stmts[prep_stmt_indx]);
            prepared_stmts[prep_stmt_indx] = NULL;
        }
    }
}

/*******************************************************************************
 *  Function Name : IntializeONDBQueries
 *  Description   : Initializes queries to be queried on ONDB
 *
 *  Parameters    : [in]ondb_context => ONDB creation context
 *  Changes       :
 *  Returns       : OK => ONDB initialized properly else NOT_OK
 ******************************************************************************/
STATUS IntializeONDBQueries(DBENGINE_API_DbContext *ondb_context)
{
    STATUS status = OK;
    SYSTEM_STATUS dbe_status = DBENGINE_API_STATUS_OK;
    char query_string[MAX_QUERY_LENGTH_STRING];
    char **ondb_queries = f_ondb_queries;
    DBENGINE_API_Stmt **prepared_stmts = f_ondb_prepared_stmts;

    /*Create the table if it doesn't exist. This will happen if the db doesn't exist in flash or
      there was an error reading the db from flash*/
    dbe_status = DBENGINE_API_Exec(ondb_context,ondb_queries[CREATE_ONDB_DEL_TABLE_QUERY],NULL,NULL,NULL);

    /*Prepare the statements for inserting the TS REF details and for fetching the delivery desc
      from the table*/
    if(SYSTEM_STATUS_IS_OK(dbe_status))
    {
        /*Prepare the insert statement*/
        snprintf(query_string,MAX_QUERY_LENGTH_STRING,ondb_queries[INSERT_ONDB_DEL_TABLE_QUERY],
                                                      ON_DELIVERY_TSREF,ON_DELIVERY_DESC_DATA);

        dbe_status = DBENGINE_API_Prepare(ondb_context,query_string,READ_QUERY_TILL_END,
                                          &prepared_stmts[INSERT_ONDB_DEL_TABLE_QUERY],NULL);
    }
    else
    {
        ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"IntializeONDBQueries",
                                                        "ONDB creation failed. Status: %X",dbe_status));
    }

    /*Prepare the statements for fetching the TS REF details(delivery desc) from the table*/
    if(SYSTEM_STATUS_IS_OK(dbe_status))
    {
        snprintf(query_string,MAX_QUERY_LENGTH_STRING,ondb_queries[SELECT_ONDB_DEL_TABLE_QUERY],ON_DELIVERY_TSREF);

        dbe_status = DBENGINE_API_Prepare(ondb_context,query_string,READ_QUERY_TILL_END,
                                          &prepared_stmts[SELECT_ONDB_DEL_TABLE_QUERY],NULL);
    }
    else
    {
        ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"IntializeONDBQueries",
                                                        "ONDB query preparation failed. Status: %X",dbe_status));
    }

    if(!SYSTEM_STATUS_IS_OK(dbe_status))
    {
        ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"IntializeONDBQueries",
                                           "ONDB initialization failed. Finalizing prepared statements if any"));
        /*ONDB initialization failed. So finalize any prepared statements*/
        FinalizeONDBQueries();
        status = NOT_OK;
    }

    ONDB_Q_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"IntializeONDBQueries","Exit Status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : CalculateTsRefPKID
 *  Description   : Calculates the Primary Key for the table storing the delivery
 *                  descriptors. The format of the primary key is 'XXYY'.
 *                  XX => Network ID, YY => Transport Stream ID
 *
 *  Parameters    : [in]ts_ref => Transport stream reference
 *  Changes       :
 *  Returns       : The Primary Key as explained in Description
 ******************************************************************************/
inline static ULONG CalculateTsRefPKID(TRANSPORT_REF *ts_ref)
{
    ULONG ts_ref_pkid;

    /*Create the tsref value. This should be unique in the TS. If the same TS ref is found in the DB,
      it will be replaced by this tsref details*/
    ts_ref_pkid = ((ts_ref->original_network_id << NETWORK_ID_SHIFT_OFFSET_IN_PKID) |
                   (ts_ref->transport_stream_id));

    return ts_ref_pkid;
}

/*******************************************************************************
 *
 *  Function Name : GetDeliveryDesc
 *  Description   : Executes the prepared statement and returns the corresponding
 *                  delivery desciptor if found in the database
 *
 *  Parameters    : [in]pStmt => Prepared statement for fetching delivery descriptor
 *                  [out]delivery_desc => Delivery descriptor
 *  Changes       :
 *  Returns       : OK => If matching delivery descriptor found else NOT_OK
 *
 ******************************************************************************/
static STATUS GetDeliveryDesc(DBENGINE_API_Stmt *pStmt,DELIVERY_DESC *delivery)
{
    SYSTEM_STATUS dbe_status = DBENGINE_API_STATUS_ERROR;
    uint32_t nCol = 0, nCol_idx = 0;
    DBENGINE_API_Blob delivery_desc_data = NULL;
    DBENGINE_API_ColType col_type;
    STATUS status = NOT_OK;

    dbe_status = DBENGINE_API_Step(pStmt);
    if (dbe_status == DBENGINE_API_STATUS_ROW)
    {
        /*A matching delivery descriptor is found*/
        DBENGINE_API_CountColumns(pStmt,&nCol);
        for(;nCol_idx < nCol;nCol_idx++)
        {
            DBENGINE_API_ColumnType(pStmt,nCol_idx,&col_type);

            if(col_type == DBENGINE_API_ColTypeBlob)
            {
                dbe_status = DBENGINE_API_ColumnBlob(pStmt,nCol_idx,&delivery_desc_data);
            }
        }
    }
    else
    {
        ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"GetDeliveryDesc",
                     "No results fetched for the executed query or Error. Status: %X",dbe_status));
    }

    if((SYSTEM_STATUS_IS_OK(dbe_status)) && (delivery_desc_data != NULL))
    {
        /*Fill the delivery desc*/
        /*Delivery tag will be passed as 0 in case if only the delivery descriptor tag for a
          paritcular TS REF is required*/
        if((delivery->tag == ((DELIVERY_DESC *)delivery_desc_data)->tag)||(delivery->tag == 0x0))
        {
            memcpy(delivery,delivery_desc_data,sizeof(DELIVERY_DESC));
            status = OK;
        }
    }

    ONDB_Q_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"GetDeliveryDesc","Exit Status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : ONDB_AddDeliveryDesc
 *  Description   : Adds the delivery descriptor for the TS referred by 'ts_ref'
 *                  in to the ONDB.
 *
 *  Parameters    : [in]ts_ref => Transport stream reference
 *                : [in]delivery_desc => Delivery descriptor for the TS
 *  Changes       :
 *  Returns       : OK => If succesfully added else NOT_OK
 ******************************************************************************/
STATUS ONDB_AddDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery_desc)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS dbe_status = DBENGINE_API_STATUS_ERROR;
    ULONG ts_ref_pkid = 0;
    DBENGINE_API_Stmt *dbengine_insert_stmt = f_ondb_prepared_stmts[INSERT_ONDB_DEL_TABLE_QUERY];

    if((ts_ref != NULL)&&(delivery_desc != NULL)&&(dbengine_insert_stmt != NULL))
    {
        /*Create the tsref value. This should be unique per TS. If the same TS ref is found in the DB,
          it will be replaced by this tsref details*/
        ts_ref_pkid = CalculateTsRefPKID(ts_ref);

        /*Reset the prepared statement before binding the new values*/
        DBENGINE_API_Reset(dbengine_insert_stmt);

        /*Bind the tsref to the prepared statement*/
        dbe_status = DBENGINE_API_BindInt(dbengine_insert_stmt,(int32_t)ON_DELIVERY_TSREF,ts_ref_pkid);

        if(SYSTEM_STATUS_IS_OK(dbe_status))
        {
            /*Bind the delivery desc blob to the prepared statement*/
            dbe_status = DBENGINE_API_BindBlob(dbengine_insert_stmt,(int32_t)ON_DELIVERY_DESC_DATA,
                                               (char *)delivery_desc,sizeof(*delivery_desc));
        }
        else
        {
            ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ONDB_AddDeliveryDesc",
                                            "Error in binding PKID. Status: %X",dbe_status));
        }

        /*Execute the statement now*/
        if(SYSTEM_STATUS_IS_OK(dbe_status))
        {
            dbe_status = DBENGINE_API_Step(dbengine_insert_stmt);
            if(dbe_status == DBENGINE_API_STATUS_DONE)
            {
                status = OK;
            }
            else
            {
                ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ONDB_AddDeliveryDesc",
                                                "Error in adding Delivery descriptor to DB"));
            }
        }
        else
        {
            ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ONDB_AddDeliveryDesc",
                                            "Error in binding BLOB. Status: %X",dbe_status));
        }
    }

    ONDB_Q_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ONDB_AddDeliveryDesc",
                                                    "Return status: %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ONDB_GetDeliveryDesc
 *  Description   : Searches the delivery descriptor in the ONDB for the transport
 *                  reference passed in 'ts_ref' and returns the same in 'delivery_desc'
 *
 *  Parameters    : [in]ts_ref => TS reference for which Delvery descriptor needs to be searched
 *                  [out]delivery_desc => Delivery descriptor
 *  Changes       :
 *  Returns       : OK => If matching delivery descriptor found else NOT_OK
 *
 ******************************************************************************/
STATUS ONDB_GetDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS dbe_status = DBENGINE_API_STATUS_ERROR;
    ULONG ts_ref_pkid = 0;
    DBENGINE_API_Stmt *dbengine_select_stmt = f_ondb_prepared_stmts[SELECT_ONDB_DEL_TABLE_QUERY];

    if((ts_ref != NULL)&&(delivery != NULL)&&(dbengine_select_stmt != NULL))
    {
        /*Create the tsref value. This should be unique per TS*/
        ts_ref_pkid = CalculateTsRefPKID(ts_ref);

        /*Reset the prepared statement before binding the new values*/
        DBENGINE_API_Reset(dbengine_select_stmt);

        /*Bind the tsref to the prepared statement*/
        dbe_status = DBENGINE_API_BindInt(dbengine_select_stmt,(int32_t)ON_DELIVERY_TSREF,ts_ref_pkid);
        if(SYSTEM_STATUS_IS_OK(dbe_status))
        {
            /*Execute the statement to fetch the delivery descriptor details. Only one delivery
              desc will be returned as we are querying based on the primary key*/
            status = GetDeliveryDesc(dbengine_select_stmt,delivery);
        }
        else
        {
            ONDB_Q_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ONDB_GetDeliveryDesc",
                     "Error in binding TSREF to the prepared statement. Status: %X",dbe_status));
        }
    }

    ONDB_Q_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ONDB_GetDeliveryDesc","Exit Status: %d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ONDB_GetDeliveryDescTag
 *  Description   : Searches the delivery descriptor in the ONDB for the transport
 *                  reference passed in 'ts_ref' and returns the tag in 'delivery_desc_tag'
 *
 *  Parameters    : [in]ts_ref => TS reference for which Delvery descriptor needs to be searched
 *                  [out]delivery_desc_tag => Delivery descriptor tag
 *  Changes       :
 *  Returns       : OK => If matching delivery descriptor found else NOT_OK
 *
 ******************************************************************************/
STATUS ONDB_GetDeliveryDescTag(TRANSPORT_REF *ts_ref,UBYTE *delivery_desc_tag)
{
    STATUS status = NOT_OK;
    DELIVERY_DESC delivery_desc;

    if((ts_ref != NULL)&&(delivery_desc_tag != NULL))
    {
        memset(&delivery_desc,0x0,sizeof(delivery_desc));

        status = ONDB_GetDeliveryDesc(ts_ref,&delivery_desc);
        if(status == OK)
        {
            *delivery_desc_tag = delivery_desc.tag;
            ONDB_Q_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ONDB_GetDeliveryDescTag",
                                                "Delivery Tag: %X",delivery_desc.tag));
        }
    }

    ONDB_Q_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ONDB_GetDeliveryDescTag","Exit Status: %d",status));

    return status;
}


/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF_API
*  Task/Module Name    : DB Functionalities
*  File Name           : dpa_json_ref_ibsi_qc.h
*  Author              : REF Users, REFrees teams
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef DPA_JSON_REF_IBSI_QC_H_
#ifdef ENABLE_IBSI_SUPPORT
#define DPA_JSON_REF_IBSI_QC_H_

/******************************************************************************
#                             Defines                                         #
******************************************************************************/
#define REF_IBSI_GET_PREPARED_STATEMENTS(handle,db_type,stmnt_index) handle->prep_stmt_db[db_type].stmt[stmnt_index]
#define REF_IBSI_GET_DB_SEG_COUNT(handle,db_type) handle->prep_stmt_db[db_type].seg_count

#define REF_IBSI_IS_DB_HANDLE_USED(handle)     (handle.is_used)
#define REF_IBSI_LOCK_FREE_HANDLE(handle)  (handle.is_used = TRUE)
#define REF_IBSI_RELASE_LOCKED_HANDLE(handle)  (handle->is_used = FALSE)

/******************************************************************************
#                       Enumerations Section.                                 #
******************************************************************************/

/*Represents a 'REF_IBSI_PREP_STMTS_HANDLE'.*/
typedef enum _REF_IBSI_HDL_
{
    REF_IBSI_HDL_NUM_SER_ONLY,
    REF_IBSI_HDL_NUM,/*DB's that primarily have numeric values. DB file is expected to be in UTF-8 format.*/
    REF_IBSI_HDL_STR,/*DB's that primarily have String values. English language will be in UTF-8 format but all other language's will be in UTF-16 format.*/
    REF_IBSI_HDL_RMD_NUM,
    REF_IBSI_HDL_RMD_STR,
    REF_IBSI_HDL_MAX
} REF_IBSI_HDL;

/* Basic DBs: event dbs, service and service sequence */
typedef enum _REF_IBSI_HDL_NUM_SER_ONLY_DB_
{
    REF_IBSI_HDL_NUM_SER_ONLY_DB_SER, /*service (EVO_DB)*/
    REF_IBSI_HDL_NUM_SER_ONLY_DB_MAX /*Total number of numeric DB's*/
} REF_IBSI_NUM_SER_ONLY_DB;

/* Basic DBs: event dbs, service and service sequence */
typedef enum _REF_IBSI_HDL_DB_
{
    REF_IBSI_HDL_NUM_DB_SER, /*service (EVO_DB)*/
    REF_IBSI_HDL_NUM_DB_SSQ, /*service sequence (IBSI DB)*/
    REF_IBSI_HDL_NUM_DB_EVE, /*event segment (IBSI DB)*/
    REF_IBSI_HDL_NUM_DB_MAX /*Total number of numeric DB's*/
} REF_IBSI_DB;

/* Basic string dbs */
typedef enum _REF_IBSI_HDL_STR_DB_
{
    REF_IBSI_HDL_STR_DB_EVE, /*event strings (IBSI DB)*/

    REF_IBSI_HDL_STR_DB_MAX /*Total number of string DB's*/
} REF_IBSI_DB_STR;

/* RMD event db */
typedef enum _REF_IBSI_HDL_RMD_DB_
{
    REF_IBSI_HDL_RMD_NUM_DB_RMD, /*rich meta data segment (IBSI DB)*/

    REF_IBSI_HDL_RMD_NUM_DB_MAX
} REF_IBSI_RMD_NUM_DB;

/* RMD event string db */
typedef enum _REF_IBSI_HDL_RMD_STR_DB_
{
    REF_IBSI_HDL_RMD_STR_DB_RMD, /*rich meta data strings (IBSI DB)*/

    REF_IBSI_HDL_RMD_STR_DB_MAX /*Total number of string DB's*/
} REF_IBSI_DB_RMD_STR;

/* query indexed */
/*Service DB queries*/
typedef enum _REF_IBSI_HDL_NUM_DB_SER_QRY_
{
    REF_IBSI_HDL_NUM_DB_SER_QRY_COUNT,  /*service info count*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_INFO,   /*service info*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_IS_BLK, /*is service blocked*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_IS_FAV, /*is service favorite*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_COUNT, /*channels count for middleware/channels*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_OFFSET, /*channel offset for given LCN middleware/channels*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_INFO, /*channels info for middleware/channels*/
    REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_INFO_WITH_LCN, /*service triplet and type for given LCN*/

    REF_IBSI_HDL_NUM_DB_SER_QRY_MAX     /*Total number of service queries.*/
} REF_IBSI_HDL_NUM_DB_SER_QRY;

/*Service sequence DB queries*/
typedef enum _REF_IBSI_HDL_NUM_DB_SSQ_QRY_
{
    REF_IBSI_HDL_NUM_DB_SSQ_QRY_HDL, /*find service sequence handle based on network id,transport id and service id*/
    REF_IBSI_HDL_NUM_DB_SSQ_QRY_TRIPLET,    /*find service triplet based on service handle*/

    REF_IBSI_HDL_NUM_DB_SSQ_QRY_MAX /*Totoal number of service sequence queries.*/
} REF_IBSI_HDL_NUM_DB_SSQ_QRY;

/*Event segment DB queries*/
typedef enum _REF_IBSI_HDL_NUM_DB_EVE_QRY_
{
    REF_IBSI_HDL_NUM_DB_EVE_QRY_EVE_RID, /*find events based on event row id range and/or event id*/
    REF_IBSI_HDL_NUM_DB_EVE_QRY_GRID,   /*find events for a given time range.*/
    REF_IBSI_HDL_NUM_DB_EVE_QRY_CONTENT,    /*find events for given e_row_id*/
    REF_IBSI_HDL_NUM_DB_EVE_QRY_CURRENT_EVENT,/* find current event */

    REF_IBSI_HDL_NUM_DB_EVE_QRY_MAX /*Total number of event segment queries.*/
} REF_IBSI_HDL_NUM_DB_EVE_QRY;

/*Rich meta data segment DB queries*/
typedef enum _REF_IBSI_HDL_NUM_DB_RMD_QRY_
{
    REF_IBSI_HDL_NUM_DB_RMD_QRY_GET_RMD, /*find rmd rows based on content id*/

    REF_IBSI_HDL_NUM_DB_RMD_QRY_MAX /*Total number of rich meta data segment queries.*/
} REF_IBSI_HDL_NUM_DB_RMD_QRY;

/*event string segment DB queries*/
typedef enum _REF_IBSI_HDL_STR_DB_EVE_QRY_
{
    REF_IBSI_HDL_STR_DB_EVE_QRY_HDL_RID, /*find name and short synopsysis string handles based on event row id.*/
    REF_IBSI_HDL_STR_DB_EVE_QRY_STR_HDL, /*find string value based on string handle.*/
    REF_IBSI_HDL_STR_DB_EVE_QRY_HDL_STR, /*find name string handle from string handle for given qsearch string*/
    REF_IBSI_HDL_STR_DB_EVE_QRY_RID_HDL, /*find event row id for the given name string handle*/

    REF_IBSI_HDL_STR_DB_EVE_QRY_MAX /*Total number of event string segments*/
} REF_IBSI_HDL_STR_DB_EVE_QRY;

/*Rich meta data string segment DB queries*/
typedef enum _REF_IBSI_HDL_STR_DB_RMD_QRY_
{
    REF_IBSI_HDL_STR_DB_RMD_QRY_HDL_RID, /*find RMD string handles based on content id*/
    REF_IBSI_HDL_STR_DB_RMD_QRY_STR_HDL, /*find RMD string valued based on string handle*/

    REF_IBSI_HDL_STR_DB_RMD_QRY_MAX /*total number of rich meta data string handles*/
} REF_IBSI_HDL_STR_DB_RMD_QRY;

/******************************************************************************
#                               Structure Section.                            #
******************************************************************************/
typedef struct _PREP_STMTS_DB_
{
    USHORT seg_count;         /* number of segments of db type such as (e.g., ser,ssq,eve/eve_str/rmd/rmd_str) */
    USHORT qry_count;         /* query count: no of queries to prepare for dbtype (e.g., ser,ssq,eve/eve_str/rmd/rmd_str) */
    sqlite3_stmt ***stmt;     /* Prepared statement handles of all queries for all segments of a gitven DB type. */
} PREP_STMT_DB;

typedef struct _REF_IBSI_PREP_STMTS_HANDLE_
{
    BOOLEAN      is_used;
    sqlite3      *db_handle;/* per cluster type such as basic, basic string, rmd, rmd string */
    USHORT       db_count; /*number of DB's attached to 'db_handle' and size of 'prep_stmt_db' array(e.g., ser,ssq,eve/eve_str/rmd/rmd_str)*/
    PREP_STMT_DB *prep_stmt_db; /*array*/
} REF_IBSI_PREP_STMTS_HANDLE;

/******************************************************************************
#                               Function prototypes.                          #
******************************************************************************/

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_Init
* Description   : Initializes semaphore and re-sets all 'REF_IBSI_PREP_STMTS_HANDLE' index
*                       values to 'REF_INVALID_HANDLE'
* Returns       : DP_API_STATUS_XXX
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_Init(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_LockAndGetDBHandle
* Description   : Locks and Gets the first available REF_IBSI_PREP_STMTS_HANDLE
* Parameters    (IN): handle_type
* Parameters    (OUT): stmt_handle
* Returns       : DP_API_STATUS_XXX
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL handle_type,
                            REF_IBSI_PREP_STMTS_HANDLE **stmt_handle);

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_ReleaseLockedDBHandle
* Description   : Unlocks the REF_IBSI_PREP_STMTS_HANDLE ast handle_index
* Parameters    (IN): stmt_handle
* Returns       : DP_API_STATUS_XXX
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(
    REF_IBSI_PREP_STMTS_HANDLE *stmt_handle);

/*****************************************************************************
* Function Name : DPA_JSON_REF_HandleOpenDB
* Description   : Handle the DB close notification received from DBC.
*               : prepare all IBSI prepare stmt and notify DBC.
* Parameters    : [in]DBC_IBSI_INFO
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_IBSI_HandleOpenDB(DBC_IBSI_INFO *ibsi_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_HandleCloseDB
* Description   : Handle the DB close notification received from DBC.
*               : Release all IBSI prepare stmt and notify DBC.
* Parameters    : [in]DBC_IBSI_INFO
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_IBSI_HandleCloseDB(DBC_IBSI_INFO *ibsi_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_HandleCloseLangDB
* Description   : Handle the DB close notification received from DBC.
*               : Release all IBSI prepare stmt and notify DBC.
* Parameters    : [in]DBC_IBSI_INFO
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_IBSI_HandleCloseLangDB(DBC_IBSI_INFO *ibsi_info);


#endif /*ENABLE_IBSI_SUPPORT*/
#endif /*DPA_JSON_REF_IBSI_QC_H_*/


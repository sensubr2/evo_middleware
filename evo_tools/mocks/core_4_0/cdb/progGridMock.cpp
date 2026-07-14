/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * progGridMock.cpp
 * ============================
 *
 * @Author -GitHub CoPilot
 * @Created date - 2026-07-13
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for CDB API's. It uses Unique class object to handle C to CDB call for EIT data store and retrieval.
 */

#include "progGridMock.h"
#include <stdarg.h>

/* =========================================================================
 * C-linkage stubs — each one delegates to the active mock instance so
 * individual tests can control return values via EXPECT_CALL.
 * =========================================================================*/
extern "C" {

/* -------------------------------------------------------------------------
 * Database engine — lifecycle
 * -----------------------------------------------------------------------*/
SYSTEM_STATUS DBENGINE_API_Open(const char *db_name,
    DBENGINE_API_DbContext **pDbContext)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Open(db_name, pDbContext);
}

SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *pDbContext)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Close(pDbContext);
}

/* -------------------------------------------------------------------------
 * Database engine — exec
 * -----------------------------------------------------------------------*/
SYSTEM_STATUS DBENGINE_API_Exec(DBENGINE_API_DbContext *pDbContext,
    const char *query_string, DBENGINE_API_Callback callback,
    void *pArg, char **pErrMsg)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Exec(pDbContext, query_string, callback, pArg, pErrMsg);
}

/* -------------------------------------------------------------------------
 * Database engine — prepared statements
 * -----------------------------------------------------------------------*/
SYSTEM_STATUS DBENGINE_API_Prepare(DBENGINE_API_DbContext *pDbContext,
    char *in_sql, int32_t in_len, DBENGINE_API_Stmt **pStmt,
    const char **pzTail)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Prepare(pDbContext, in_sql, in_len, pStmt, pzTail);
}

SYSTEM_STATUS DBENGINE_API_BindInt(DBENGINE_API_Stmt *pPrepStmt,
    int32_t element, int32_t value)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_BindInt(pPrepStmt, element, value);
}

SYSTEM_STATUS DBENGINE_API_BindInt64(DBENGINE_API_Stmt *pPrepStmt,
    int32_t element, int64_t value)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_BindInt64(pPrepStmt, element, value);
}

SYSTEM_STATUS DBENGINE_API_BindText(DBENGINE_API_Stmt *pPrepStmt,
    int32_t element, char *instr, int32_t length)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_BindText(pPrepStmt, element, instr, length);
}

SYSTEM_STATUS DBENGINE_API_BindNull(DBENGINE_API_Stmt *stmt,
    int32_t paramIndex)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_BindNull(stmt, paramIndex);
}

SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt *stmt)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Step(stmt);
}

SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Reset(pPrepStmt);
}

SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Finalize(pPrepStmt);
}

/* -------------------------------------------------------------------------
 * Database engine — user-defined function
 * -----------------------------------------------------------------------*/
SYSTEM_STATUS DBENGINE_API_Create_Function(
    DBENGINE_API_DbContext *pContext, const char *zFunctionName,
    int nArg, DBENGINE_API_ENCODING enc, void *pUserdata,
    DBENGINE_API_Function func, DBENGINE_API_Function step,
    DBENGINE_API_Final final_fn)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_Create_Function(pContext, zFunctionName, nArg,
            enc, pUserdata, func, step, final_fn);
}

SYSTEM_STATUS DBENGINE_API_GetTextValue(DBENGINE_API_Value *value,
    char **text)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_GetTextValue(value, text);
}

SYSTEM_STATUS DBENGINE_API_SetIntResult(DBENGINE_API_DbContext *context,
    uint32_t result)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DBENGINE_API_SetIntResult(context, result);
}

/* -------------------------------------------------------------------------
 * CDB lock / unlock
 * -----------------------------------------------------------------------*/
STATUS CDB_Lock(void)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>().CDB_Lock();
}

STATUS CDB_Unlock(void)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>().CDB_Unlock();
}

/* -------------------------------------------------------------------------
 * CDB service helpers
 * -----------------------------------------------------------------------*/
void CDB_CCI_GetStorageBit(
    UBYTE storage_bit_array[][CDB_MAX_EIT_SUBTABLES],
    USHORT *num_of_serv)
{
    GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .CDB_CCI_GetStorageBit(storage_bit_array, num_of_serv);
}

void CDB_CCI_GetServiceRefForServIndex(USHORT servindex,
    SERVICE_REF *serv_ref)
{
    GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .CDB_CCI_GetServiceRefForServIndex(servindex, serv_ref);
}

void CDB_CC_GetPrimaryDataBit(USHORT sindx,
    EIT_SCHED_DAYS subtable_days, UBYTE *bit)
{
    GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .CDB_CC_GetPrimaryDataBit(sindx, subtable_days, bit);
}

/* -------------------------------------------------------------------------
 * CDB query execute
 * -----------------------------------------------------------------------*/
SYSTEM_STATUS CDBQueryExecute(DBENGINE_API_Stmt *stmt, void *pArg,
    int *result, cdb_ct_callback xCallBack)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .CDBQueryExecute(stmt, pArg, result, xCallBack);
}

/* -------------------------------------------------------------------------
 * DVB string helpers
 * -----------------------------------------------------------------------*/
UBYTE *DVBStringCompress(UBYTE *source, UBYTE *compressedstring,
    USHORT *length)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DVBStringCompress(source, compressedstring, length);
}

UBYTE *DVBStringUnCompress(UBYTE *compressedstring,
    UBYTE *constructedstring, USHORT *length)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .DVBStringUnCompress(compressedstring, constructedstring, length);
}

USHORT CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string,
    USHORT dvb_length, USHORT max_app_length)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .CopyDvbStringToBuffer(app_string, dvb_string,
            dvb_length, max_app_length);
}

/* -------------------------------------------------------------------------
 * Memory helpers
 * -----------------------------------------------------------------------*/
void *PseudoMalloc_Debug(size_t size, char *file_name, ULONG line_no)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .PseudoMalloc_Debug(size, file_name, line_no);
}

void *PseudoMalloc(size_t size)
{
    return PseudoMalloc_Debug(size, nullptr, 0u);
}

void PseudoFree(void *ptr)
{
    GetInstance<Core_4_0_Cdb_ProgGridMock>().PseudoFree(ptr);
}

/* -------------------------------------------------------------------------
 * Time helpers
 * -----------------------------------------------------------------------*/
STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .GetUtcNdsCurrentTime(nds_time);
}

ULONG ConvertExpiryDateToXTime(USHORT exp_date)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .ConvertExpiryDateToXTime(exp_date);
}

/* -------------------------------------------------------------------------
 * String length helper
 * -----------------------------------------------------------------------*/
STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
    return GetInstance<Core_4_0_Cdb_ProgGridMock>()
        .APIStrLen(string, length);
}

/* -------------------------------------------------------------------------
 * sqlite3_snprintf — provided as a plain stub (not mockable) since it
 * is only used internally for SQL string construction.
 * -----------------------------------------------------------------------*/
char *sqlite3_snprintf(int n, char *zBuf, const char *zFormat, ...)
{
    va_list ap;
    va_start(ap, zFormat);
    vsnprintf(zBuf, (size_t)n, zFormat, ap);
    va_end(ap);
    return zBuf;
}

} /* extern "C" */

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
 * progGridMock.h
 * ============================
 *
 * @Author -GitHub CoPilot
 * @Created date - 2026-07-13
 *
 * @brief This file contains the Mock Class header file for GTest L1 Test cases
    for CDB API's. It uses Unique class object to handle C to CDB call for EIT data store and retrieval.
 */

#ifndef PROG_GRID_MOCK_HEADER
#define PROG_GRID_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* -----------------------------------------------------------------------
 * First extern-C block: basic platform/API headers that do NOT use
 * 'class' or 'operator' as struct-field names.
 * -----------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "device.h"
#include "hditype.h"
#include "apitype.h"
#include "system_common.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apisvm.h"
#include "rtc.h"
#include "crtimes.h"
#include "dbengine_api.h"

#ifdef __cplusplus
}
#endif

/* -----------------------------------------------------------------------
 * Second extern-C block: headers that use 'class' or 'operator' as
 * struct-field names — wrap with temporary macro substitution.
 * -----------------------------------------------------------------------*/
#ifdef __cplusplus
#define class    c_struct_class_member
#define operator c_struct_operator_member
#endif

extern "C" {

#include "database.h"
#include "coretask.h"
#include "dbconfig.h"
#include "apicdb.h"
#include "cdbconfig.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#include "cdbevent.h"
/* Forward-declare CDB_SEARCH_PARAMS_EX (full definition in core/api_4_0/inc/apicdb.h;
 * only used as a pointer in cdbcomn.h so a forward declaration suffices). */
typedef struct _cdb_search_params_ex CDB_SEARCH_PARAMS_EX;
#include "cdbcomn.h"
#include "proggrid.h"
#include "cmi_cmm.h"
#include "enqutils.h"

} /* extern "C" */

#ifdef __cplusplus
#undef class
#undef operator
#endif

#include "EvoMockBase.h"

/*
 * Mock class for all external functions called by proggrid.c and
 * proggrid_common.c (when compiled together as the core_4_0/cdb component).
 */
class Core_4_0_Cdb_ProgGridMock : public EvoModuleMock
{
public:
    virtual ~Core_4_0_Cdb_ProgGridMock() {}

    /* Database engine - lifecycle */
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Open,
        (const char *db_name, DBENGINE_API_DbContext **pDbContext), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Close,
        (DBENGINE_API_DbContext *pDbContext), ());

    /* Database engine - exec */
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Exec,
        (DBENGINE_API_DbContext *pDbContext, const char *query_string,
         DBENGINE_API_Callback callback, void *pArg, char **pErrMsg), ());

    /* Database engine - prepared statements */
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Prepare,
        (DBENGINE_API_DbContext *pDbContext, char *in_sql,
         int32_t in_len, DBENGINE_API_Stmt **pStmt,
         const char **pzTail), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_BindInt,
        (DBENGINE_API_Stmt *pPrepStmt, int32_t element,
         int32_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_BindInt64,
        (DBENGINE_API_Stmt *pPrepStmt, int32_t element,
         int64_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_BindText,
        (DBENGINE_API_Stmt *pPrepStmt, int32_t element,
         char *instr, int32_t length), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_BindNull,
        (DBENGINE_API_Stmt *stmt, int32_t paramIndex), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Step,
        (DBENGINE_API_Stmt *stmt), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Reset,
        (DBENGINE_API_Stmt *pPrepStmt), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Finalize,
        (DBENGINE_API_Stmt *pPrepStmt), ());

    /* Database engine - user-defined function */
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Create_Function,
        (DBENGINE_API_DbContext *pContext, const char *zFunctionName,
         int nArg, DBENGINE_API_ENCODING enc, void *pUserdata,
         DBENGINE_API_Function func, DBENGINE_API_Function step,
         DBENGINE_API_Final final_fn), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_GetTextValue,
        (DBENGINE_API_Value *value, char **text), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_SetIntResult,
        (DBENGINE_API_DbContext *context, uint32_t result), ());

    /* CDB lock / unlock */
    MOCK_METHOD(STATUS, CDB_Lock, (), ());
    MOCK_METHOD(STATUS, CDB_Unlock, (), ());

    /* CDB service helpers */
    MOCK_METHOD(void, CDB_CCI_GetStorageBit,
        (UBYTE storage_bit_array[][CDB_MAX_EIT_SUBTABLES],
         USHORT *num_of_serv), ());
    MOCK_METHOD(void, CDB_CCI_GetServiceRefForServIndex,
        (USHORT servindex, SERVICE_REF *serv_ref), ());
    MOCK_METHOD(void, CDB_CC_GetPrimaryDataBit,
        (USHORT sindx, EIT_SCHED_DAYS subtable_days, UBYTE *bit), ());

    /* CDB query execute */
    MOCK_METHOD(SYSTEM_STATUS, CDBQueryExecute,
        (DBENGINE_API_Stmt *stmt, void *pArg, int *result,
         cdb_ct_callback xCallBack), ());

    /* DVB string helpers */
    MOCK_METHOD(UBYTE *, DVBStringCompress,
        (UBYTE *source, UBYTE *compressedstring, USHORT *length), ());
    MOCK_METHOD(UBYTE *, DVBStringUnCompress,
        (UBYTE *compressedstring, UBYTE *constructedstring,
         USHORT *length), ());
    MOCK_METHOD(USHORT, CopyDvbStringToBuffer,
        (UBYTE *app_string, UBYTE *dvb_string,
         USHORT dvb_length, USHORT max_app_length), ());

    /* Memory helpers (PseudoMalloc macro expands to PseudoMalloc_Debug) */
    MOCK_METHOD(void *, PseudoMalloc_Debug,
        (size_t size, char *file_name, ULONG line_no), ());
    MOCK_METHOD(void, PseudoFree, (void *ptr), ());

    /* Time helpers */
    MOCK_METHOD(STATUS, GetUtcNdsCurrentTime,
        (NDS_TIME *nds_time), ());
    MOCK_METHOD(ULONG, ConvertExpiryDateToXTime,
        (USHORT exp_date), ());

    /* String length helper */
    MOCK_METHOD(STATUS, APIStrLen,
        (const UBYTE *string, USHORT *length), ());
};

#endif /* PROG_GRID_MOCK_HEADER */

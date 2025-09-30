/****************************************************
 *  vws_mock_qlite.c
 *  Created on: 12-Aug-2014 3:22:54 PM
 *  Implementation of the sqlite apis mock
 *  Original author: selvakumarv
 ****************************************************/
#include "sqlite3.h"

static sqlite3_stmt *prepare_stmt = ((void *)0);

int sqlite3_open(
  const char *zFilename,
  sqlite3 **ppDb
){
    return SQLITE_OK;
}

SQLITE_API int sqlite3_exec(
  sqlite3 *db,                /* The database on which the SQL executes */
  const char *zSql,           /* The SQL to be executed */
  sqlite3_callback xCallback, /* Invoke this callback routine */
  void *pArg,                 /* First argument to xCallback() */
  char **pzErrMsg             /* Write error messages here */
){
    return SQLITE_OK;
}

int sqlite3_close(sqlite3 *db)
{
    return SQLITE_OK;
}

const char *sqlite3_errmsg(sqlite3 *db)
{
    return "???????SQLITE ERROR???????";
}

int sqlite3_prepare_v2(
  sqlite3 *db,              /* Database handle. */
  const char *zSql,         /* UTF-8 encoded SQL statement. */
  int nBytes,               /* Length of zSql in bytes. */
  sqlite3_stmt **ppStmt,    /* OUT: A pointer to the prepared statement */
  const char **pzTail       /* OUT: End of parsed string */
)
{
    if(((void *)0) != (prepare_stmt = (sqlite3_stmt *)malloc(1)))
    {
        *ppStmt = &prepare_stmt;
        return SQLITE_OK;
    }
    return SQLITE_ERROR;
}

int sqlite3_bind_text(
  sqlite3_stmt *pStmt,
  int i,
  const char *zData,
  int nData,
  void (*xDel)(void*)
){
    return SQLITE_OK;
}

int sqlite3_step(sqlite3_stmt *pStmt){
    return SQLITE_DONE;
}

int sqlite3_column_int(sqlite3_stmt *pStmt, int i){
    return SQLITE_OK;
}

int sqlite3_reset(sqlite3_stmt *pStmt){
    if(prepare_stmt)
    {
        free(prepare_stmt);
        prepare_stmt = ((void *)0);
    }
    return SQLITE_OK;
}

int sqlite3_clear_bindings(sqlite3_stmt *pStmt){
    if(prepare_stmt)
    {
        free(prepare_stmt);
        prepare_stmt = ((void *)0);
    }
    return SQLITE_OK;
}

int sqlite3_bind_int(sqlite3_stmt *p, int i, int iValue){
    return SQLITE_OK;
}

const unsigned char *sqlite3_column_text(sqlite3_stmt *pStmt, int i){
    return "Some Text";
}

int sqlite3_column_bytes(sqlite3_stmt *pStmt, int i){
    return SQLITE_OK;
}

int sqlite3_open_v2(
  const char *filename,   /* Database filename (UTF-8) */
  sqlite3 **ppDb,         /* OUT: SQLite db handle */
  int flags,              /* Flags */
  const char *zVfs        /* Name of VFS module to use */
){
    return SQLITE_OK;
}

int sqlite3_bind_int64(sqlite3_stmt *pStmt, int i, sqlite_int64 iValue){
    return SQLITE_OK;
}

int sqlite3_close_v2(sqlite3* sql){
    return SQLITE_OK;
}

int sqlite3_finalize(sqlite3_stmt *pStmt){
    if(prepare_stmt)
    {
        free(prepare_stmt);
        prepare_stmt = ((void *)0);
    }
    return SQLITE_OK;
}

sqlite_int64 sqlite3_column_int64(sqlite3_stmt *pStmt, int i){
    return SQLITE_OK;
}

int sqlite3_bind_blob(
  sqlite3_stmt *pStmt,
  int i,
  const void *zData,
  int nData,
  void (*xDel)(void*)
){
    return SQLITE_OK;
}

int sqlite3_changes(sqlite3 *db){
  return 0;
}

int sqlite3_enable_shared_cache(int enable){
  return SQLITE_OK;
}

char *sqlite3_mprintf(const char *zFormat, ...){
    return "SomeString";
}

int sqlite3_bind_null(sqlite3_stmt *pStmt, int i){
    return SQLITE_OK;
}

int sqlite3_column_count(sqlite3_stmt *pStmt){
    return SQLITE_OK;
}

int sqlite3_column_type(sqlite3_stmt *pStmt, int i){
    return SQLITE_OK;
}

const void *sqlite3_column_blob(sqlite3_stmt *pStmt, int i){
    char * str = "MyStr";
    return (const void *)str;
}

void sqlite3_interrupt(sqlite3 *db){
}

int sqlite3_create_function(
  sqlite3 *db,
  const char *zFunctionName,
  int nArg,
  int enc,
  void *p,
  void (*xFunc)(sqlite3_context*,int,sqlite3_value **),
  void (*xStep)(sqlite3_context*,int,sqlite3_value **),
  void (*xFinal)(sqlite3_context*)
){
    return SQLITE_OK;
}

const unsigned char *sqlite3_value_text(sqlite3_value *pVal){
    char * str = "MyStr";
    return (const unsigned char *)str;
}

void sqlite3_result_int(sqlite3_context *pCtx, int iVal){
}

sqlite3_vfs *sqlite3_vfs_find(const char *zVfs){
    sqlite3_vfs vfs;
    return &vfs;
}

int sqlite3_vfs_register(sqlite3_vfs *pVfs, int makeDflt){
    return SQLITE_OK;
}

int sqlite3_os_ofs_init(void)
{
    return SQLITE_OK;
}
int sqlite3_value_int(sqlite3_value * value)
{
    return SQLITE_OK;
}


void sqlite3_free(void *p){
}

SQLITE_API char *sqlite3_snprintf(int n, char *zBuf, const char *zFormat, ...){
    char *z;
    return z;
}



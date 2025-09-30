/****************************************************
 *  vws_mock_qlite.c
 *  Created on: 12-Aug-2014 3:22:54 PM
 *  Implementation of the sqlite apis mock
 *  Original author: selvakumarv
 ****************************************************/
#include "sqlite3.h"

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


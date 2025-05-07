
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>

/* system includes */
#include "sqlite3.h"

int sqlite3_bind_blob(sqlite3_stmt *pstLocstmt, int intparam2, const void* pvparam1, int intparam1, void(*pfnParam)(void*) )

{
	return 0;
}
int sqlite3_bind_int(sqlite3_stmt *pstLocstmt , int param1, int param2)
{
	return 0;
}

int sqlite3_bind_null(sqlite3_stmt *pstLocstmt, int param1 )
{
	return 0;
}
int sqlite3_bind_text(sqlite3_stmt *pstLocstmt, int intparam1, const char* pchParam1, int intparam2, void(*pfnParam)(void*) )
{
	return 0;
}

int sqlite3_close(sqlite3 *pstLocstmt)
{
	return 0;
}

const void *sqlite3_column_blob(sqlite3_stmt *pstLocstmt, int iCol)
{
	return NULL;
}
int sqlite3_column_bytes(sqlite3_stmt *pStmt, int iCol)
{
	return 0;
}

int sqlite3_column_count(sqlite3_stmt *pStmt)
{
	return 0;
}
int sqlite3_column_int(sqlite3_stmt *pstLocstmt, int iCol)

{
	return 0;
}

const unsigned char *sqlite3_column_text(sqlite3_stmt *pstLocstmt, int iCol)
{
	return NULL;
}

int sqlite3_column_type(sqlite3_stmt *pstLocstmt, int iCol)
{
	return 0;
}

int sqlite3_create_function( sqlite3 *db, const char *zFunctionName, int nArg,
  int eTextRep,  void *pApp,  void (*xFunc)(sqlite3_context*,int,sqlite3_value**),
  void (*xStep)(sqlite3_context*,int,sqlite3_value**),  void (*xFinal)(sqlite3_context*) )
{
	return 0;
}

const char *sqlite3_errmsg(sqlite3 *db)
{
	return NULL;
}

int sqlite3_exec(  sqlite3 *db, const char *sql, int (*callback)(void*,int,char**,char**),
	void *pvparam1, char **errmsg )
{
	return 0;
}

int sqlite3_finalize(sqlite3_stmt *pStmt)
{
	return 0;
}

void sqlite3_interrupt(sqlite3 *pStmt)
{
	return;
}

int sqlite3_open_v2( const char *filename, sqlite3 **ppDb, int flags, const char *zVfs )
{
	return 0;
}

int sqlite3_prepare_v2( sqlite3 *db, const char *zSql, int nByte,
  sqlite3_stmt **ppStmt, const char **pzTail )
{
	return 0;
}

int sqlite3_reset(sqlite3_stmt *pStmt)
{
	return 0;
}

void sqlite3_result_int(sqlite3_context *psqcontxt, int intparam1)
{
	return;
}

int sqlite3_step(sqlite3_stmt *pStmt)
{
	return 0;
}

const unsigned char *sqlite3_value_text(sqlite3_value *psqlval)
{
	return NULL;
}